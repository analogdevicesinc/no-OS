/***************************************************************************//**
 * @file dma_fault_platform.c
 * @brief Fault injection for the STM32 CAPI DMA error path.
 *
 * Copyright (c) 2026 Analog Devices, Inc.
 * SPDX-License-Identifier: BSD-3-Clause
 *******************************************************************************/

#include <stddef.h>
#include "parameters.h"

#ifdef DMA_HAS_ERR_INJECT

#include "stm32_capi_dma_priv.h"

/**
 * @brief Report a DMA error on a channel as the HAL interrupt handler would.
 *
 * The HAL records the error in the handle and calls the error callback; a
 * FIFO error cannot be raised on demand, so do the same two steps by hand.
 *
 * @param chan - Pointer to the DMA channel.
 * @param err - HAL error code to report.
 * @return The error code left in the handle after the callback ran.
 */
uint32_t dma_platform_inject_error(struct capi_dma_chan *chan, uint32_t err)
{
	struct stm32_dma_chan_priv *chan_priv = chan->extra;

	chan_priv->hdma.ErrorCode = err;
	chan_priv->hdma.XferErrorCallback(&chan_priv->hdma);

	return chan_priv->hdma.ErrorCode;
}

#endif /* DMA_HAS_ERR_INJECT */
