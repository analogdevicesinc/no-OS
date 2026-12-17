/*
 * Copyright (c) 2025-2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include "stm32_capi_dma_priv.h"
#include "capi_alloc.h"
#include <errno.h>
#include <string.h>

#define MAX_DMA_CHANNELS STM32_CAPI_DMA_MAX_CHANS

static struct capi_dma_handle *dma_handle_singleton = NULL;
static struct stm32_dma_chan_priv *chan_priv_map[MAX_DMA_CHANNELS];

/**
 * @brief Find channel private data by HAL DMA handle.
 * @param hdma - Pointer to the HAL DMA handle.
 * @return Pointer to the matching channel private data, or NULL if not found.
 */
static struct stm32_dma_chan_priv *find_chan_priv_by_hdma(
	DMA_HandleTypeDef *hdma)
{
	uint32_t i;

	for (i = 0; i < MAX_DMA_CHANNELS; i++) {
		if (chan_priv_map[i] && &chan_priv_map[i]->hdma == hdma)
			return chan_priv_map[i];
	}

	return NULL;
}

/**
 * @brief HAL DMA transfer complete callback.
 * @param hdma - Pointer to the HAL DMA handle that completed.
 */
static void stm32_capi_dma_xfer_cplt_callback(DMA_HandleTypeDef *hdma)
{
	struct stm32_dma_chan_priv *chan_priv;

	chan_priv = find_chan_priv_by_hdma(hdma);
	if (!chan_priv || !chan_priv->capi_chan)
		return;

	chan_priv->running = false;
	chan_priv->completed = true;

	if (chan_priv->capi_chan->xfer_complete_cb)
		chan_priv->capi_chan->xfer_complete_cb(0,
						       chan_priv->capi_chan->xfer_complete_ctx);
}

/**
 * @brief HAL DMA transfer error callback.
 * @param hdma - Pointer to the HAL DMA handle that errored.
 */
static void stm32_capi_dma_xfer_error_callback(DMA_HandleTypeDef *hdma)
{
	struct stm32_dma_chan_priv *chan_priv;

#if defined(STM32F2) || defined(STM32F4) || defined(STM32F7)
	/*
	 * HAL_DMA_Start_IT() enables the FIFO-error interrupt whatever the mode,
	 * and enabling the stream can raise it before xfer_start() has cleared
	 * it again. In direct mode the FIFO is unused, so a FIFO error alone is
	 * not a failure and the HAL does not abort the stream for it. Drop it,
	 * and clear it from the handle: ErrorCode is sticky, so it would be
	 * reported again at every later interrupt of this stream.
	 */
	if (hdma->ErrorCode == HAL_DMA_ERROR_FE &&
	    hdma->Init.FIFOMode == DMA_FIFOMODE_DISABLE) {
		hdma->ErrorCode = HAL_DMA_ERROR_NONE;
		return;
	}
#endif

	chan_priv = find_chan_priv_by_hdma(hdma);
	if (!chan_priv)
		return;

	chan_priv->running = false;
	chan_priv->completed = true;

	if (chan_priv->capi_chan && chan_priv->capi_chan->error_cb)
		chan_priv->capi_chan->error_cb(hdma->ErrorCode,
					       chan_priv->capi_chan->error_ctx);
}

/**
 * @brief Initialize the STM32 DMA controller.
 * @param handle - Pointer to the DMA handle pointer to be allocated.
 * @param config - Pointer to the DMA configuration structure.
 * @return 0 on success, -EINVAL on bad arguments or when num_chans exceeds
 *         STM32_CAPI_DMA_MAX_CHANS, another negative error code otherwise.
 */
static int stm32_capi_dma_init(struct capi_dma_handle **handle,
			       const struct capi_dma_config *config)
{
	struct capi_dma_handle *dma_handle;
	struct stm32_dma_priv_handle *dma_priv;

	if (!handle || !config)
		return -EINVAL;

	/* Channels past the callback lookup table would never be reported. */
	if (config->num_chans > MAX_DMA_CHANNELS)
		return -EINVAL;

	if (dma_handle_singleton) {
		*handle = dma_handle_singleton;
		return 0;
	}

	if (*handle == NULL) {
		dma_handle = (struct capi_dma_handle *)capi_calloc(1, sizeof(*dma_handle));
		if (!dma_handle)
			return -ENOMEM;

		dma_priv = (struct stm32_dma_priv_handle *)capi_calloc(1, sizeof(*dma_priv));
		if (!dma_priv) {
			capi_free(dma_handle);
			return -ENOMEM;
		}

		dma_handle->priv = dma_priv;
		dma_handle->init_allocated = true;
	} else {
		dma_handle = *handle;
		dma_handle->init_allocated = false;

		if (!dma_handle->priv)
			return -EINVAL;

		dma_priv = dma_handle->priv;
	}

	dma_priv->num_chans = config->num_chans;
	if (config->extra)
		dma_priv->chan_irq_nums =
			((struct stm32_dma_extra_config *)config->extra)->chan_irq_nums;
	dma_priv->chan_privs = (struct stm32_dma_chan_priv **)capi_calloc(
				       config->num_chans, sizeof(struct stm32_dma_chan_priv *));
	if (!dma_priv->chan_privs) {
		if (dma_handle->init_allocated) {
			capi_free(dma_priv);
			capi_free(dma_handle);
		}
		return -ENOMEM;
	}

	dma_handle->ops = config->ops;

	dma_handle_singleton = dma_handle;
	*handle = dma_handle;

	return 0;
}

static int stm32_capi_dma_deinit_chan(struct capi_dma_chan *chan);

/**
 * @brief Deinitialize the STM32 DMA controller.
 *
 * Any channel still open is closed here, so the channel pointers the caller
 * holds are invalid once this returns.
 *
 * @param handle - Pointer to the DMA handle to deinitialize.
 * @return 0 on success, negative error code otherwise.
 */
static int stm32_capi_dma_deinit(struct capi_dma_handle *handle)
{
	struct stm32_dma_priv_handle *dma_priv;
	uint32_t i;

	if (!handle)
		return -EINVAL;

	dma_priv = handle->priv;

	if (dma_priv) {
		/*
		 * init_chan() allocates the channel and its private data
		 * whoever owns the handle, so release them through the same
		 * path as an explicit deinit_chan().
		 */
		for (i = 0; dma_priv->chan_privs && i < dma_priv->num_chans; i++) {
			if (dma_priv->chan_privs[i])
				stm32_capi_dma_deinit_chan(
					dma_priv->chan_privs[i]->capi_chan);
		}

		/* init() allocates the array even for a caller-owned handle. */
		capi_free(dma_priv->chan_privs);
		dma_priv->chan_privs = NULL;
	}

	memset(chan_priv_map, 0, sizeof(chan_priv_map));

	if (handle->init_allocated) {
		capi_free(dma_priv);
		capi_free(handle);
	}

	dma_handle_singleton = NULL;

	return 0;
}

/**
 * @brief Initialize a DMA channel.
 * @param handle - Pointer to the DMA handle.
 * @param chan_ptr - Pointer to the channel pointer to be allocated.
 * @param id - Channel identifier.
 * @return 0 on success, negative error code otherwise.
 */
static int stm32_capi_dma_init_chan(struct capi_dma_handle *handle,
				    struct capi_dma_chan **chan_ptr,
				    uint32_t id)
{
	struct capi_dma_chan *chan;
	struct stm32_dma_chan_priv *chan_priv;
	struct stm32_dma_priv_handle *dma_priv;

	if (!handle || !chan_ptr)
		return -EINVAL;

	dma_priv = handle->priv;
	if (!dma_priv)
		return -EINVAL;

	if (id >= dma_priv->num_chans)
		return -EINVAL;

	if (dma_priv->chan_privs[id])
		return -EBUSY;

	chan = (struct capi_dma_chan *)capi_calloc(1, sizeof(*chan));
	if (!chan)
		return -ENOMEM;

	chan_priv = (struct stm32_dma_chan_priv *)capi_calloc(1, sizeof(*chan_priv));
	if (!chan_priv) {
		capi_free(chan);
		return -ENOMEM;
	}

	chan->owned_by_app = false;
	chan->handle = handle;
	chan->id = id;
	chan->irq_num = dma_priv->chan_irq_nums ? dma_priv->chan_irq_nums[id] : 0;
	chan->extra = chan_priv;

	chan_priv->capi_chan = chan;
	chan_priv->completed = true;

	dma_priv->chan_privs[id] = chan_priv;

	if (id < MAX_DMA_CHANNELS)
		chan_priv_map[id] = chan_priv;

	*chan_ptr = chan;

	return 0;
}

/**
 * @brief Deinitialize a DMA channel.
 *
 * Stops the stream if it is still enabled and drops an interrupt that has
 * already latched in the NVIC, so a handler cannot run for the channel once
 * it is freed. The interrupt line itself stays under the caller's control:
 * mask it before closing the channel if a handler may be running.
 *
 * @param chan - Pointer to the DMA channel to deinitialize.
 * @return 0 on success, negative error code otherwise.
 */
static int stm32_capi_dma_deinit_chan(struct capi_dma_chan *chan)
{
	struct stm32_dma_chan_priv *chan_priv;
	struct stm32_dma_priv_handle *dma_priv;

	if (!chan || !chan->handle)
		return -EINVAL;

	chan_priv = chan->extra;
	dma_priv = chan->handle->priv;

	if (chan_priv) {
		/*
		 * HAL_DMA_DeInit() only asks the stream to stop. Abort first, which
		 * waits for it, so the DMA is no longer writing memory when the
		 * caller releases the buffers.
		 */
		if (chan_priv->hdma.Instance &&
		    chan_priv->hdma.State == HAL_DMA_STATE_BUSY)
			HAL_DMA_Abort(&chan_priv->hdma);

		if (chan_priv->hdma.Instance)
			HAL_DMA_DeInit(&chan_priv->hdma);

		/* A completion latched before the stop would still be taken later. */
		if (chan->irq_num)
			HAL_NVIC_ClearPendingIRQ((IRQn_Type)chan->irq_num);

		if (chan->id < MAX_DMA_CHANNELS)
			chan_priv_map[chan->id] = NULL;

		if (dma_priv && chan->id < dma_priv->num_chans)
			dma_priv->chan_privs[chan->id] = NULL;

		capi_free(chan_priv);
	}

	if (!chan->owned_by_app)
		capi_free(chan);

	return 0;
}

#if defined(STM32H5)
/**
 * @brief Fill the GPDMA HAL init structure from a CAPI transfer descriptor.
 *
 * STM32H5 uses GPDMA, whose DMA_InitTypeDef describes source/destination
 * increment and data width directly instead of memory/peripheral roles.
 * Circular mode needs a linked-list setup, which is not supported yet.
 *
 * @param chan_priv - Pointer to the channel private data.
 * @param xfer - Pointer to the DMA transfer descriptor.
 * @return 0 on success, negative error code otherwise.
 */
static int stm32_capi_dma_fill_init(struct stm32_dma_chan_priv *chan_priv,
				    const struct capi_dma_transfer *xfer)
{
	DMA_InitTypeDef *init = &chan_priv->hdma.Init;
	uint32_t mem_width;
	uint32_t per_width;

	if (chan_priv->dma_mode != CAPI_DMA_NORMAL_MODE)
		return -ENOTSUP;

	switch (chan_priv->mem_data_alignment) {
	case CAPI_DMA_DATA_ALIGN_HALF_WORD:
		mem_width = DMA_SRC_DATAWIDTH_HALFWORD;
		break;
	case CAPI_DMA_DATA_ALIGN_WORD:
		mem_width = DMA_SRC_DATAWIDTH_WORD;
		break;
	default:
		mem_width = DMA_SRC_DATAWIDTH_BYTE;
		break;
	}

	switch (chan_priv->per_data_alignment) {
	case CAPI_DMA_DATA_ALIGN_HALF_WORD:
		per_width = DMA_SRC_DATAWIDTH_HALFWORD;
		break;
	case CAPI_DMA_DATA_ALIGN_WORD:
		per_width = DMA_SRC_DATAWIDTH_WORD;
		break;
	default:
		per_width = DMA_SRC_DATAWIDTH_BYTE;
		break;
	}

	switch (xfer->xfer_type) {
	case CAPI_DMA_MEM_TO_MEM:
		init->Request = DMA_REQUEST_SW;
		init->Direction = DMA_MEMORY_TO_MEMORY;
		break;
	case CAPI_DMA_MEM_TO_DEV:
		init->Request = chan_priv->ch_num;
		init->Direction = DMA_MEMORY_TO_PERIPH;
		break;
	case CAPI_DMA_DEV_TO_MEM:
		init->Request = chan_priv->ch_num;
		init->Direction = DMA_PERIPH_TO_MEMORY;
		break;
	default:
		return -EINVAL;
	}

	/*
	 * The source side is the peripheral for DEV_TO_MEM and (keeping the
	 * legacy backend's convention) for MEM_TO_MEM; the destination side is
	 * the peripheral for MEM_TO_DEV. Width constants for source and
	 * destination share the same encoding.
	 */
	if (xfer->xfer_type == CAPI_DMA_MEM_TO_DEV) {
		init->SrcDataWidth = mem_width;
		init->DestDataWidth = per_width << (DMA_CTR1_DDW_LOG2_Pos -
						    DMA_CTR1_SDW_LOG2_Pos);
	} else {
		init->SrcDataWidth = per_width;
		init->DestDataWidth = mem_width << (DMA_CTR1_DDW_LOG2_Pos -
						    DMA_CTR1_SDW_LOG2_Pos);
	}

	init->SrcInc = (xfer->src_inc == CAPI_DMA_BYTE_INCREMENT) ?
		       DMA_SINC_INCREMENTED : DMA_SINC_FIXED;
	init->DestInc = (xfer->dst_inc == CAPI_DMA_BYTE_INCREMENT) ?
			DMA_DINC_INCREMENTED : DMA_DINC_FIXED;

	init->BlkHWRequest = DMA_BREQ_SINGLE_BURST;
	init->Priority = DMA_LOW_PRIORITY_LOW_WEIGHT;
	init->SrcBurstLength = 1;
	init->DestBurstLength = 1;
	init->TransferAllocatedPort = DMA_SRC_ALLOCATED_PORT0 |
				      DMA_DEST_ALLOCATED_PORT0;
	init->TransferEventMode = DMA_TCEM_BLOCK_TRANSFER;
	init->Mode = DMA_NORMAL;

	return 0;
}
#endif /* STM32H5 */

/**
 * @brief Configure a DMA transfer.
 * @param chan - Pointer to the DMA channel.
 * @param xfer - Pointer to the DMA transfer descriptor.
 * @return 0 on success, negative error code otherwise.
 */
static int stm32_capi_dma_config_xfer(struct capi_dma_chan *chan,
				      struct capi_dma_transfer *xfer)
{
	struct stm32_dma_chan_priv *chan_priv;
	struct stm32_dma_chan_extra_config *chan_extra;
	int ret;

	if (!chan || !xfer || !chan->extra)
		return -EINVAL;

	chan_priv = chan->extra;
	chan_extra = xfer->extra;

	/*
	 * Re-initializing a running stream stops it without any callback, and
	 * the handle copy below would overwrite the state the HAL is using.
	 */
	if (chan_priv->running)
		return -EBUSY;

	if (chan_extra) {
		chan_priv->ch_num = chan_extra->ch_num;
		chan_priv->mem_increment = chan_extra->mem_increment;
		chan_priv->per_increment = chan_extra->per_increment;
		chan_priv->mem_data_alignment = chan_extra->mem_data_alignment;
		chan_priv->per_data_alignment = chan_extra->per_data_alignment;
		chan_priv->dma_mode = chan_extra->dma_mode;
		chan_priv->trig = chan_extra->trig;

		if (chan_extra->hdma)
			memcpy(&chan_priv->hdma, chan_extra->hdma, sizeof(DMA_HandleTypeDef));
	}

#if defined(STM32F2) || defined(STM32F4) || defined(STM32F7)
	chan_priv->hdma.Init.Channel = chan_priv->ch_num;
#else
	chan_priv->hdma.Init.Request = chan_priv->ch_num;
#endif

	if (!chan_priv->hdma.Instance)
		return -EINVAL;

#if defined(STM32H5)
	ret = stm32_capi_dma_fill_init(chan_priv, xfer);
	if (ret)
		return ret;
#else
	switch (chan_priv->dma_mode) {
	case CAPI_DMA_NORMAL_MODE:
		chan_priv->hdma.Init.Mode = DMA_NORMAL;
		break;
	case CAPI_DMA_CIRCULAR_MODE:
		chan_priv->hdma.Init.Mode = DMA_CIRCULAR;
		break;
	default:
		chan_priv->hdma.Init.Mode = DMA_NORMAL;
		break;
	}

	switch (xfer->xfer_type) {
	case CAPI_DMA_MEM_TO_MEM:
		chan_priv->hdma.Init.Direction = DMA_MEMORY_TO_MEMORY;
		chan_priv->hdma.Init.MemInc = (xfer->dst_inc == CAPI_DMA_BYTE_INCREMENT) ?
					      DMA_MINC_ENABLE : DMA_MINC_DISABLE;
		chan_priv->hdma.Init.PeriphInc = (xfer->src_inc == CAPI_DMA_BYTE_INCREMENT) ?
						 DMA_PINC_ENABLE : DMA_PINC_DISABLE;
		break;
	case CAPI_DMA_MEM_TO_DEV:
		chan_priv->hdma.Init.Direction = DMA_MEMORY_TO_PERIPH;
		chan_priv->hdma.Init.MemInc = (xfer->src_inc == CAPI_DMA_BYTE_INCREMENT) ?
					      DMA_MINC_ENABLE : DMA_MINC_DISABLE;
		chan_priv->hdma.Init.PeriphInc = (xfer->dst_inc == CAPI_DMA_BYTE_INCREMENT) ?
						 DMA_PINC_ENABLE : DMA_PINC_DISABLE;
		break;
	case CAPI_DMA_DEV_TO_MEM:
		chan_priv->hdma.Init.Direction = DMA_PERIPH_TO_MEMORY;
		chan_priv->hdma.Init.MemInc = (xfer->dst_inc == CAPI_DMA_BYTE_INCREMENT) ?
					      DMA_MINC_ENABLE : DMA_MINC_DISABLE;
		chan_priv->hdma.Init.PeriphInc = (xfer->src_inc == CAPI_DMA_BYTE_INCREMENT) ?
						 DMA_PINC_ENABLE : DMA_PINC_DISABLE;
		break;
	default:
		return -EINVAL;
	}

	switch (chan_priv->mem_data_alignment) {
	case CAPI_DMA_DATA_ALIGN_BYTE:
		chan_priv->hdma.Init.MemDataAlignment = DMA_MDATAALIGN_BYTE;
		break;
	case CAPI_DMA_DATA_ALIGN_HALF_WORD:
		chan_priv->hdma.Init.MemDataAlignment = DMA_MDATAALIGN_HALFWORD;
		break;
	case CAPI_DMA_DATA_ALIGN_WORD:
		chan_priv->hdma.Init.MemDataAlignment = DMA_MDATAALIGN_WORD;
		break;
	default:
		chan_priv->hdma.Init.MemDataAlignment = DMA_MDATAALIGN_BYTE;
		break;
	}

	switch (chan_priv->per_data_alignment) {
	case CAPI_DMA_DATA_ALIGN_BYTE:
		chan_priv->hdma.Init.PeriphDataAlignment = DMA_PDATAALIGN_BYTE;
		break;
	case CAPI_DMA_DATA_ALIGN_HALF_WORD:
		chan_priv->hdma.Init.PeriphDataAlignment = DMA_PDATAALIGN_HALFWORD;
		break;
	case CAPI_DMA_DATA_ALIGN_WORD:
		chan_priv->hdma.Init.PeriphDataAlignment = DMA_PDATAALIGN_WORD;
		break;
	default:
		chan_priv->hdma.Init.PeriphDataAlignment = DMA_PDATAALIGN_BYTE;
		break;
	}
#endif /* STM32H5 */

	chan_priv->src = xfer->src;
	chan_priv->dst = xfer->dst;
	chan_priv->length = xfer->length;

	chan->xfer = xfer;

	chan_priv->hdma.XferCpltCallback = stm32_capi_dma_xfer_cplt_callback;
	chan_priv->hdma.XferErrorCallback = stm32_capi_dma_xfer_error_callback;

	ret = HAL_DMA_Init(&chan_priv->hdma);
	if (ret != HAL_OK)
		return -EIO;

	/* Armed: not completed until the transfer has been started and ended. */
	chan_priv->completed = false;

	return 0;
}

/**
 * @brief Start a DMA transfer.
 * @param chan - Pointer to the DMA channel.
 * @return 0 on success, negative error code otherwise.
 */
static int stm32_capi_dma_xfer_start(struct capi_dma_chan *chan)
{
	struct stm32_dma_chan_priv *chan_priv;
	int ret;

	if (!chan || !chan->extra)
		return -EINVAL;

	chan_priv = chan->extra;

	if (chan_priv->running)
		return -EBUSY;

	/*
	 * Mark the channel busy before enabling the stream: with interrupts
	 * the completion can run before HAL_DMA_Start_IT() returns, and it
	 * must find the flag already set so that it can clear it.
	 */
	chan_priv->completed = false;
	chan_priv->running = true;

	if (chan->irq_num) {
		ret = HAL_DMA_Start_IT(&chan_priv->hdma,
				       (uint32_t)chan_priv->src,
				       (uint32_t)chan_priv->dst,
				       chan_priv->length);
#if defined(STM32F2) || defined(STM32F4) || defined(STM32F7)
		/*
		 * HAL_DMA_Start_IT() unconditionally enables the FIFO-error
		 * interrupt. In direct mode the FIFO is unused, so the resulting
		 * FE report is not a real failure but would abort the transfer.
		 */
		if (ret == HAL_OK &&
		    chan_priv->hdma.Init.FIFOMode == DMA_FIFOMODE_DISABLE)
			chan_priv->hdma.Instance->FCR &= ~DMA_IT_FE;
#endif
	} else {
		ret = HAL_DMA_Start(&chan_priv->hdma,
				    (uint32_t)chan_priv->src,
				    (uint32_t)chan_priv->dst,
				    chan_priv->length);
		if (ret == HAL_OK) {
			ret = HAL_DMA_PollForTransfer(&chan_priv->hdma,
						      HAL_DMA_FULL_TRANSFER,
						      1000);
			if (ret != HAL_OK)
				/* Do not leave a timed-out stream running. */
				HAL_DMA_Abort(&chan_priv->hdma);
			chan_priv->running = false;
			if (ret == HAL_OK)
				chan_priv->completed = true;
		}
	}

	if (ret != HAL_OK) {
		/* Nothing is in flight: do not leave the channel looking busy. */
		chan_priv->running = false;
		chan_priv->completed = true;
		return -EIO;
	}

	return 0;
}

/**
 * @brief Abort an ongoing DMA transfer.
 * @param chan - Pointer to the DMA channel.
 * @return 0 on success, negative error code otherwise.
 */
static int stm32_capi_dma_xfer_abort(struct capi_dma_chan *chan)
{
	struct stm32_dma_chan_priv *chan_priv;
	int ret;

	if (!chan || !chan->extra)
		return -EINVAL;

	chan_priv = chan->extra;

	ret = HAL_DMA_Abort(&chan_priv->hdma);

	if ((ret != HAL_OK) &&
	    (chan_priv->hdma.ErrorCode != HAL_DMA_ERROR_NO_XFER))
		return -EIO;

	chan_priv->running = false;
	chan_priv->completed = true;

	return 0;
}

/**
 * @brief Check if a DMA channel transfer is completed.
 * @param chan - Pointer to the DMA channel.
 * @return true if the transfer is completed, false otherwise.
 */
static bool stm32_capi_dma_chan_is_completed(const struct capi_dma_chan *chan)
{
	struct stm32_dma_chan_priv *chan_priv;

	if (!chan || !chan->extra)
		return true;

	chan_priv = chan->extra;

	return chan_priv->completed;
}

/**
 * @brief DMA controller interrupt handler.
 * @param handle - Pointer to the DMA handle.
 * @return 0 on success, negative error code otherwise.
 */
static int stm32_capi_dma_isr(struct capi_dma_handle *handle)
{
	struct stm32_dma_priv_handle *dma_priv;
	uint32_t i;

	if (!handle || !handle->priv)
		return -EINVAL;

	dma_priv = handle->priv;

	for (i = 0; i < dma_priv->num_chans; i++) {
		if (dma_priv->chan_privs[i] &&
		    dma_priv->chan_privs[i]->hdma.Instance)
			HAL_DMA_IRQHandler(&dma_priv->chan_privs[i]->hdma);
	}

	return 0;
}

/**
 * @brief DMA channel interrupt handler.
 * @param chan - Pointer to the DMA channel.
 * @return 0 on success, negative error code otherwise.
 */
static int stm32_capi_dma_isr_chan(struct capi_dma_chan *chan)
{
	struct stm32_dma_chan_priv *chan_priv;

	if (!chan || !chan->extra)
		return -EINVAL;

	chan_priv = chan->extra;

	HAL_DMA_IRQHandler(&chan_priv->hdma);

	return 0;
}

/**
 * @brief Register the transfer-completion callback for a DMA channel.
 * @param chan - Pointer to the DMA channel.
 * @param callback - Callback invoked on transfer completion.
 * @param xfer_complete_ctx - User context passed to the callback.
 * @return 0 on success, negative error code otherwise.
 */
static int stm32_capi_dma_register_complete_callback(struct capi_dma_chan *chan,
		capi_dma_xfer_complete_cb callback,
		void *xfer_complete_ctx)
{
	if (!chan)
		return -EINVAL;

	chan->xfer_complete_cb = callback;
	chan->xfer_complete_ctx = xfer_complete_ctx;

	return 0;
}

/**
 * @brief Register the error callback for a DMA channel.
 * @param chan - Pointer to the DMA channel.
 * @param callback - Callback invoked on a DMA transfer error; receives the
 *                   HAL DMA error code as the event.
 * @param error_ctx - User context passed to the callback.
 * @return 0 on success, negative error code otherwise.
 */
static int stm32_capi_dma_register_error_callback(struct capi_dma_chan *chan,
		capi_dma_error_cb callback,
		void *error_ctx)
{
	if (!chan)
		return -EINVAL;

	chan->error_cb = callback;
	chan->error_ctx = error_ctx;

	return 0;
}

const struct capi_dma_ops stm32_capi_dma_ops = {
	.init = stm32_capi_dma_init,
	.deinit = stm32_capi_dma_deinit,
	.init_chan = stm32_capi_dma_init_chan,
	.deinit_chan = stm32_capi_dma_deinit_chan,
	.config_xfer = stm32_capi_dma_config_xfer,
	.xfer_start = stm32_capi_dma_xfer_start,
	.xfer_abort = stm32_capi_dma_xfer_abort,
	.chan_is_completed = stm32_capi_dma_chan_is_completed,
	.isr = stm32_capi_dma_isr,
	.isr_chan = stm32_capi_dma_isr_chan,
	.register_complete_callback = stm32_capi_dma_register_complete_callback,
	.register_error_callback = stm32_capi_dma_register_error_callback,
};
