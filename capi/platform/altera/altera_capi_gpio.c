/*
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/**
 * @file
 * @brief Altera platform GPIO driver implementation (Avalon PIO).
 *
 * Register map (altera_avalon_pio, default parameters):
 *   0x0 data      - read: input pins, write: output latch
 *   0x4 direction - 1=output, 0=input (INOUT mode only)
 *
 * The output latch can't be read back, so writes go through a shadow kept in
 * the handle. The backend assumes it is the only writer of the PIO outputs;
 * the shadow is seeded at init (see port_init).
 */
#include <capi_gpio.h>
#include <altera_capi_gpio_priv.h>
#include <capi_alloc.h>
#include <string.h>
#include <errno.h>
#include <stdint.h>
#include <io.h>

#define ALTERA_PIO_DATA_OFFSET		0x0
#define ALTERA_PIO_DIRECTION_OFFSET	0x4
#define ALTERA_PIO_MAX_PINS		32U

static int capi_gpio_altera_port_init(struct capi_gpio_port_handle **handle,
				      const struct capi_gpio_port_config *config);
static int capi_gpio_altera_port_deinit(struct capi_gpio_port_handle **handle);
static int capi_gpio_altera_port_set_direction(struct capi_gpio_port_handle
		*handle, uint64_t direction_bitmask);
static int capi_gpio_altera_port_get_direction(struct capi_gpio_port_handle
		*handle, uint64_t *direction_bitmask);
static int capi_gpio_altera_port_set_value(struct capi_gpio_port_handle *handle,
		uint64_t value_bitmask);
static int capi_gpio_altera_port_get_value(struct capi_gpio_port_handle *handle,
		uint64_t *value_bitmask);
static int capi_gpio_altera_port_set_raw_value(struct capi_gpio_port_handle
		*handle, uint64_t value_bitmask);
static int capi_gpio_altera_port_get_raw_value(struct capi_gpio_port_handle
		*handle, uint64_t *value_bitmask);
static int capi_gpio_altera_port_toggle(struct capi_gpio_port_handle *handle,
					uint64_t pins_bitmask);
static int capi_gpio_altera_pin_set_direction(struct capi_gpio_pin *pin,
		uint8_t direction);
static int capi_gpio_altera_pin_get_direction(struct capi_gpio_pin *pin,
		uint8_t *direction);
static int capi_gpio_altera_pin_set_value(struct capi_gpio_pin *pin,
		uint8_t value);
static int capi_gpio_altera_pin_get_value(struct capi_gpio_pin *pin,
		uint8_t *value);
static int capi_gpio_altera_pin_set_raw_value(struct capi_gpio_pin *pin,
		uint8_t value);
static int capi_gpio_altera_pin_get_raw_value(struct capi_gpio_pin *pin,
		uint8_t *value);
static int capi_gpio_altera_pin_toggle(struct capi_gpio_pin *pin);

const struct capi_gpio_ops capi_gpio_altera_ops = {
	.port_init = capi_gpio_altera_port_init,
	.port_deinit = capi_gpio_altera_port_deinit,
	.port_set_direction = capi_gpio_altera_port_set_direction,
	.port_get_direction = capi_gpio_altera_port_get_direction,
	.port_set_value = capi_gpio_altera_port_set_value,
	.port_get_value = capi_gpio_altera_port_get_value,
	.port_set_raw_value = capi_gpio_altera_port_set_raw_value,
	.port_get_raw_value = capi_gpio_altera_port_get_raw_value,
	.port_toggle = capi_gpio_altera_port_toggle,
	.pin_set_direction = capi_gpio_altera_pin_set_direction,
	.pin_get_direction = capi_gpio_altera_pin_get_direction,
	.pin_set_value = capi_gpio_altera_pin_set_value,
	.pin_get_value = capi_gpio_altera_pin_get_value,
	.pin_set_raw_value = capi_gpio_altera_pin_set_raw_value,
	.pin_get_raw_value = capi_gpio_altera_pin_get_raw_value,
	.pin_toggle = capi_gpio_altera_pin_toggle
};

static uint32_t pio_mask(const struct capi_gpio_altera_port_handle *ahandle)
{
	return ahandle->num_pins == ALTERA_PIO_MAX_PINS ? UINT32_MAX :
	       (1U << ahandle->num_pins) - 1U;
}

/* Write the CAPI direction cache to the PIO (inverted polarity). */
static void pio_write_direction(const struct capi_gpio_altera_port_handle
				*ahandle)
{
	IOWR_32DIRECT(ahandle->base, ALTERA_PIO_DIRECTION_OFFSET,
		      ~ahandle->direction & pio_mask(ahandle));
}

static void pio_write_outputs(struct capi_gpio_altera_port_handle *ahandle,
			      uint32_t value)
{
	ahandle->out_shadow = value;
	IOWR_32DIRECT(ahandle->base, ALTERA_PIO_DATA_OFFSET, value);
}

/* Output-only pins have no readback path, so report the shadow instead. */
static uint32_t pio_read_raw(const struct capi_gpio_altera_port_handle
			     *ahandle)
{
	uint32_t in;

	if (ahandle->mode == CAPI_GPIO_ALTERA_PIO_OUTPUT)
		in = ahandle->out_shadow;
	else
		in = IORD_32DIRECT(ahandle->base, ALTERA_PIO_DATA_OFFSET);

	return in & pio_mask(ahandle);
}

/* Check that a direction bitmask is allowed for the PIO mode. */
static int pio_check_direction(const struct capi_gpio_altera_port_handle
			       *ahandle, uint32_t direction)
{
	uint32_t mask = pio_mask(ahandle);

	switch (ahandle->mode) {
	case CAPI_GPIO_ALTERA_PIO_INPUT:
		return ((direction & mask) == mask) ? 0 : -ENOTSUP;
	case CAPI_GPIO_ALTERA_PIO_OUTPUT:
		return ((direction & mask) == 0) ? 0 : -ENOTSUP;
	default:
		return 0;
	}
}

/* Dispatcher already checks pin != NULL and port_handle != NULL. */
static int gpio_validate_pin(const struct capi_gpio_altera_port_handle
			     *ahandle, const struct capi_gpio_pin *pin)
{
	if (ahandle == NULL || !ahandle->initialized ||
	    pin->number >= ahandle->num_pins)
		return -EINVAL;

	return 0;
}

static bool gpio_pin_active_low(const struct capi_gpio_altera_port_handle
				*ahandle, const struct capi_gpio_pin *pin)
{
	uint32_t flags = pin->flags;

	if (ahandle->pin_flags != NULL)
		flags |= ahandle->pin_flags[pin->number];

	return flags & CAPI_GPIO_ACTIVE_LOW;
}

static void altera_gpio_free_allocated_handle(struct capi_gpio_port_handle
		**handle)
{
	if (handle == NULL || *handle == NULL)
		return;

	capi_free((*handle)->priv);
	capi_free(*handle);
	*handle = NULL;
}

/**
 * @brief Initialize a GPIO port.
 *
 * INOUT: the direction cache is seeded from the PIO direction register and
 * the output shadow from the current pin levels of the output pins, so
 * pins already driven keep their level. INPUT/OUTPUT: the direction is fixed
 * by the hardware; the output shadow starts at 0 (PIO reset value).
 *
 * @param[in,out] handle GPIO port handle pointer (allocated if *handle NULL).
 * @param[in] config GPIO port configuration; identifier = PIO base address.
 * @return 0 on success, -EINVAL, -EBUSY or -ENOMEM.
 */
static int capi_gpio_altera_port_init(struct capi_gpio_port_handle **handle,
				      const struct capi_gpio_port_config *config)
{
	const struct capi_gpio_altera_config *acfg;
	struct capi_gpio_altera_port_handle *ahandle;
	struct capi_gpio_port_handle *h;
	bool alloc_handle;
	uint32_t dir_reg;
	uint32_t mask;

	if (handle == NULL || config == NULL)
		return -EINVAL;

	if (config->num_pins == 0 || config->num_pins > ALTERA_PIO_MAX_PINS)
		return -EINVAL;

	acfg = config->extra;
	if (acfg != NULL && acfg->mode > CAPI_GPIO_ALTERA_PIO_OUTPUT)
		return -EINVAL;

	alloc_handle = (*handle == NULL);
	h = *handle;

	if (alloc_handle) {
		h = capi_calloc(1, sizeof(*h));
		if (h == NULL)
			return -ENOMEM;

		ahandle = capi_calloc(1, sizeof(*ahandle));
		if (ahandle == NULL) {
			capi_free(h);
			return -ENOMEM;
		}
		h->priv = ahandle;
		*handle = h;
	} else {
		ahandle = h->priv;
		if (ahandle == NULL)
			return -EINVAL;
		if (h->ops != NULL || ahandle->initialized ||
		    ahandle->pin_flags != NULL)
			return -EBUSY;
	}

	memset(ahandle, 0, sizeof(*ahandle));
	ahandle->num_pins = config->num_pins;
	ahandle->mode = acfg ? acfg->mode : CAPI_GPIO_ALTERA_PIO_INOUT;

	ahandle->pin_flags = capi_calloc(config->num_pins, sizeof(uint32_t));
	if (ahandle->pin_flags == NULL) {
		if (alloc_handle)
			altera_gpio_free_allocated_handle(handle);
		return -ENOMEM;
	}
	if (config->flags != NULL)
		memcpy(ahandle->pin_flags, config->flags,
		       config->num_pins * sizeof(uint32_t));

	for (uint8_t i = 0; i < config->num_pins; i++) {
		if (ahandle->pin_flags[i] & CAPI_GPIO_ACTIVE_LOW)
			ahandle->active_low_mask |= (1U << i);
	}

	ahandle->base = (uintptr_t)config->identifier;
	ahandle->initialized = true;
	mask = pio_mask(ahandle);

	switch (ahandle->mode) {
	case CAPI_GPIO_ALTERA_PIO_INPUT:
		ahandle->direction = mask;
		break;
	case CAPI_GPIO_ALTERA_PIO_OUTPUT:
		ahandle->direction = 0;
		break;
	default:
		dir_reg = IORD_32DIRECT(ahandle->base,
					ALTERA_PIO_DIRECTION_OFFSET);
		ahandle->direction = ~dir_reg & mask;
		ahandle->out_shadow = IORD_32DIRECT(ahandle->base,
						    ALTERA_PIO_DATA_OFFSET) &
				      dir_reg & mask;
		break;
	}

	h->init_allocated = alloc_handle;
	h->ops = config->ops;
	h->priv = ahandle;

	return 0;
}

/**
 * @brief Deinitialize a GPIO port. Pin levels and directions are left as is.
 *
 * @param[in,out] handle GPIO port handle pointer, set to NULL if allocated.
 * @return 0 on success, -EINVAL if handle is NULL.
 */
static int capi_gpio_altera_port_deinit(struct capi_gpio_port_handle **handle)
{
	struct capi_gpio_altera_port_handle *ahandle;
	struct capi_gpio_port_handle *h;

	if (handle == NULL || *handle == NULL)
		return -EINVAL;

	h = *handle;
	ahandle = h->priv;
	if (ahandle == NULL)
		return -EINVAL;

	capi_free(ahandle->pin_flags);
	ahandle->pin_flags = NULL;
	ahandle->base = 0;
	ahandle->initialized = false;

	if (h->init_allocated) {
		altera_gpio_free_allocated_handle(handle);
	} else {
		h->ops = NULL;
	}

	return 0;
}

/**
 * @brief Set GPIO port direction.
 *
 * @param[in] handle GPIO port handle.
 * @param[in] direction_bitmask 1=input, 0=output per pin.
 * @return 0 on success, -EINVAL, or -ENOTSUP if the PIO mode forbids it.
 */
static int capi_gpio_altera_port_set_direction(struct capi_gpio_port_handle
		*handle, uint64_t direction_bitmask)
{
	struct capi_gpio_altera_port_handle *ahandle;
	uint32_t direction;
	int ret;

	if (handle == NULL || handle->priv == NULL)
		return -EINVAL;

	ahandle = handle->priv;
	direction = (uint32_t)direction_bitmask & pio_mask(ahandle);

	ret = pio_check_direction(ahandle, direction);
	if (ret)
		return ret;

	ahandle->direction = direction;
	if (ahandle->mode == CAPI_GPIO_ALTERA_PIO_INOUT)
		pio_write_direction(ahandle);

	return 0;
}

/**
 * @brief Get GPIO port direction (cached).
 *
 * @param[in] handle GPIO port handle.
 * @param[out] direction_bitmask 1=input, 0=output per pin.
 * @return 0 on success, -EINVAL if NULL.
 */
static int capi_gpio_altera_port_get_direction(struct capi_gpio_port_handle
		*handle, uint64_t *direction_bitmask)
{
	struct capi_gpio_altera_port_handle *ahandle;

	if (handle == NULL || handle->priv == NULL || direction_bitmask == NULL)
		return -EINVAL;

	ahandle = handle->priv;
	*direction_bitmask = ahandle->direction & pio_mask(ahandle);

	return 0;
}

/**
 * @brief Set GPIO port raw output value (no ACTIVE_LOW inversion).
 *
 * @param[in] handle GPIO port handle.
 * @param[in] value_bitmask Raw value per pin.
 * @return 0 on success, -EINVAL, or -ENOTSUP on an input-only PIO.
 */
static int capi_gpio_altera_port_set_raw_value(struct capi_gpio_port_handle
		*handle, uint64_t value_bitmask)
{
	struct capi_gpio_altera_port_handle *ahandle;
	uint32_t mask;

	if (handle == NULL || handle->priv == NULL)
		return -EINVAL;

	ahandle = handle->priv;
	if (ahandle->mode == CAPI_GPIO_ALTERA_PIO_INPUT)
		return -ENOTSUP;

	mask = pio_mask(ahandle);
	pio_write_outputs(ahandle, (ahandle->out_shadow & ~mask) |
			  ((uint32_t)value_bitmask & mask));

	return 0;
}

/**
 * @brief Set GPIO port output value (applies ACTIVE_LOW inversion).
 *
 * @param[in] handle GPIO port handle.
 * @param[in] value_bitmask Logical value per pin.
 * @return 0 on success, -EINVAL, or -ENOTSUP on an input-only PIO.
 */
static int capi_gpio_altera_port_set_value(struct capi_gpio_port_handle *handle,
		uint64_t value_bitmask)
{
	struct capi_gpio_altera_port_handle *ahandle;

	if (handle == NULL || handle->priv == NULL)
		return -EINVAL;

	ahandle = handle->priv;

	return capi_gpio_altera_port_set_raw_value(handle, value_bitmask ^
			ahandle->active_low_mask);
}

/**
 * @brief Get GPIO port raw value (no ACTIVE_LOW inversion).
 *
 * @param[in] handle GPIO port handle.
 * @param[out] value_bitmask Raw value per pin.
 * @return 0 on success, -EINVAL.
 */
static int capi_gpio_altera_port_get_raw_value(struct capi_gpio_port_handle
		*handle, uint64_t *value_bitmask)
{
	if (handle == NULL || handle->priv == NULL || value_bitmask == NULL)
		return -EINVAL;

	*value_bitmask = pio_read_raw(handle->priv);

	return 0;
}

/**
 * @brief Get GPIO port value (applies ACTIVE_LOW inversion).
 *
 * @param[in] handle GPIO port handle.
 * @param[out] value_bitmask Logical value per pin.
 * @return 0 on success, -EINVAL.
 */
static int capi_gpio_altera_port_get_value(struct capi_gpio_port_handle *handle,
		uint64_t *value_bitmask)
{
	struct capi_gpio_altera_port_handle *ahandle;

	if (handle == NULL || handle->priv == NULL || value_bitmask == NULL)
		return -EINVAL;

	ahandle = handle->priv;
	*value_bitmask = (pio_read_raw(ahandle) ^ ahandle->active_low_mask) &
			 pio_mask(ahandle);

	return 0;
}

/**
 * @brief Toggle the output latch of the given pins.
 *
 * Toggling the raw bit toggles the logical value whatever the polarity.
 *
 * @param[in] handle GPIO port handle.
 * @param[in] pins_bitmask Bitmask of pins to toggle.
 * @return 0 on success, -EINVAL, or -ENOTSUP on an input-only PIO.
 */
static int capi_gpio_altera_port_toggle(struct capi_gpio_port_handle *handle,
					uint64_t pins_bitmask)
{
	struct capi_gpio_altera_port_handle *ahandle;

	if (handle == NULL || handle->priv == NULL)
		return -EINVAL;

	ahandle = handle->priv;
	if (ahandle->mode == CAPI_GPIO_ALTERA_PIO_INPUT)
		return -ENOTSUP;

	pio_write_outputs(ahandle, ahandle->out_shadow ^
			  ((uint32_t)pins_bitmask & pio_mask(ahandle)));

	return 0;
}

/**
 * @brief Set GPIO pin direction.
 *
 * @param[in] pin GPIO pin descriptor.
 * @param[in] direction CAPI_GPIO_INPUT or CAPI_GPIO_OUTPUT.
 * @return 0 on success, -EINVAL, or -ENOTSUP if the PIO mode forbids it.
 */
static int capi_gpio_altera_pin_set_direction(struct capi_gpio_pin *pin,
		uint8_t direction)
{
	struct capi_gpio_altera_port_handle *ahandle = pin->port_handle->priv;
	uint32_t new_dir;

	if (gpio_validate_pin(ahandle, pin))
		return -EINVAL;

	if (direction != CAPI_GPIO_INPUT && direction != CAPI_GPIO_OUTPUT)
		return -EINVAL;

	if (direction == CAPI_GPIO_INPUT)
		new_dir = ahandle->direction | (1U << pin->number);
	else
		new_dir = ahandle->direction & ~(1U << pin->number);

	return capi_gpio_altera_port_set_direction(pin->port_handle, new_dir);
}

/**
 * @brief Get GPIO pin direction (cached).
 *
 * @param[in] pin GPIO pin descriptor.
 * @param[out] direction CAPI_GPIO_INPUT or CAPI_GPIO_OUTPUT.
 * @return 0 on success, -EINVAL.
 */
static int capi_gpio_altera_pin_get_direction(struct capi_gpio_pin *pin,
		uint8_t *direction)
{
	struct capi_gpio_altera_port_handle *ahandle = pin->port_handle->priv;

	if (direction == NULL || gpio_validate_pin(ahandle, pin))
		return -EINVAL;

	*direction = (ahandle->direction >> pin->number) & 1U;

	return 0;
}

/**
 * @brief Set GPIO pin raw output value (no ACTIVE_LOW inversion).
 *
 * @param[in] pin GPIO pin descriptor.
 * @param[in] value Raw value (0 or 1).
 * @return 0 on success, -EINVAL, or -ENOTSUP on an input-only PIO.
 */
static int capi_gpio_altera_pin_set_raw_value(struct capi_gpio_pin *pin,
		uint8_t value)
{
	struct capi_gpio_altera_port_handle *ahandle = pin->port_handle->priv;
	uint32_t bit;

	if (gpio_validate_pin(ahandle, pin))
		return -EINVAL;

	if (ahandle->mode == CAPI_GPIO_ALTERA_PIO_INPUT)
		return -ENOTSUP;

	bit = 1U << pin->number;
	pio_write_outputs(ahandle, value ? (ahandle->out_shadow | bit) :
			  (ahandle->out_shadow & ~bit));

	return 0;
}

/**
 * @brief Set GPIO pin value (applies ACTIVE_LOW inversion).
 *
 * @param[in] pin GPIO pin descriptor.
 * @param[in] value Logical value (0 or 1).
 * @return 0 on success, -EINVAL, or -ENOTSUP on an input-only PIO.
 */
static int capi_gpio_altera_pin_set_value(struct capi_gpio_pin *pin,
		uint8_t value)
{
	struct capi_gpio_altera_port_handle *ahandle = pin->port_handle->priv;

	if (gpio_validate_pin(ahandle, pin))
		return -EINVAL;

	if (gpio_pin_active_low(ahandle, pin))
		value = !value;

	return capi_gpio_altera_pin_set_raw_value(pin, value);
}

/**
 * @brief Get GPIO pin raw value (no ACTIVE_LOW inversion).
 *
 * @param[in] pin GPIO pin descriptor.
 * @param[out] value Raw value (0 or 1).
 * @return 0 on success, -EINVAL.
 */
static int capi_gpio_altera_pin_get_raw_value(struct capi_gpio_pin *pin,
		uint8_t *value)
{
	struct capi_gpio_altera_port_handle *ahandle = pin->port_handle->priv;

	if (value == NULL || gpio_validate_pin(ahandle, pin))
		return -EINVAL;

	*value = (pio_read_raw(ahandle) >> pin->number) & 1U;

	return 0;
}

/**
 * @brief Get GPIO pin value (applies ACTIVE_LOW inversion).
 *
 * @param[in] pin GPIO pin descriptor.
 * @param[out] value Logical value (0 or 1).
 * @return 0 on success, -EINVAL.
 */
static int capi_gpio_altera_pin_get_value(struct capi_gpio_pin *pin,
		uint8_t *value)
{
	struct capi_gpio_altera_port_handle *ahandle = pin->port_handle->priv;
	int ret;

	ret = capi_gpio_altera_pin_get_raw_value(pin, value);
	if (ret)
		return ret;

	if (gpio_pin_active_low(ahandle, pin))
		*value = !*value;

	return 0;
}

/**
 * @brief Toggle the output latch of a pin.
 *
 * @param[in] pin GPIO pin descriptor.
 * @return 0 on success, -EINVAL, or -ENOTSUP on an input-only PIO.
 */
static int capi_gpio_altera_pin_toggle(struct capi_gpio_pin *pin)
{
	struct capi_gpio_altera_port_handle *ahandle = pin->port_handle->priv;

	if (gpio_validate_pin(ahandle, pin))
		return -EINVAL;

	return capi_gpio_altera_port_toggle(pin->port_handle,
					    1ULL << pin->number);
}
