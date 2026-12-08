/***************************************************************************//**
 *   @file   no_os_fifo.h
 *   @brief  Header file of fifo
 *   @author Cristian Pop (cristian.pop@analog.com)
********************************************************************************
 * Copyright (c) 2019-2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/
#ifndef NO_OS_FIFO_H_
#define NO_OS_FIFO_H_

#include <stdint.h>

/**
 * @struct no_os_fifo_element
 * @brief Structure holding the fifo element parameters.
 */
struct no_os_fifo_element {
	/** next FIFO element */
	struct no_os_fifo_element *next;
	/** FIFO data pointer */
	char *data;
	/** FIFO length */
	uint32_t len;
};

/* Insert element to fifo tail. */
int32_t no_os_fifo_insert(struct no_os_fifo_element **p_fifo, char *buff,
			  uint32_t len);

/* Remove fifo head. */
struct no_os_fifo_element *no_os_fifo_remove(struct no_os_fifo_element *p_fifo);

#endif // NO_OS_FIFO_H_
