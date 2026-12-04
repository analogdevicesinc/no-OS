/*
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/**
 * @file capi_stream.h
 * @brief The format of a stream buffer: how each channel's value is stored
 *        in a scan, exactly as the part gives or takes it, and how to decode
 *        or encode it.
 *
 * A stream buffer is a run of scans of the same size. A scan holds one value
 * per channel of the stream, each in a storage word at a byte offset of the
 * scan: storage_bits of it, in the word's byte order, the data real_bits
 * wide, shift bits above bit 0. The driver copies scans as the part gives
 * or takes them, so bits the format does not describe (status, tags,
 * padding) are left in the buffer.
 */

#ifndef _CAPI_STREAM_H_
#define _CAPI_STREAM_H_

#include <stdbool.h>
#include <stdint.h>

#if defined(__cplusplus)
extern "C" {
#endif /* __cplusplus */

/** A stream call's timeout_ms that waits as long as it takes. */
#define CAPI_STREAM_WAIT_FOREVER UINT32_MAX

/**
 * @struct capi_stream_chan_format
 * @brief How one channel's value is stored in each scan of a stream buffer.
 */
struct capi_stream_chan_format {
	/** Byte offset of the storage word within the scan. */
	uint16_t offset;
	/** Size of the storage word, in bits: 8, 16, 24 or 32. */
	uint8_t storage_bits;
	/** Data bits in the word: 1 to 32 when is_signed, else 1 to 31. */
	uint8_t real_bits;
	/** Bits below the data in the word; shift + real_bits <= storage_bits. */
	uint8_t shift;
	/** The data is two's complement. */
	bool is_signed;
	/** The word's most significant byte comes first. */
	bool big_endian;
};

/**
 * @brief Whether a channel format can be decoded: as the fields of
 *        capi_stream_chan_format say.
 *
 * @param [in] f The channel format.
 * @return bool True if f is valid.
 */
static inline bool capi_stream_chan_format_valid(const struct capi_stream_chan_format *f)
{
	if (f->storage_bits != 8 && f->storage_bits != 16 && f->storage_bits != 24 &&
	    f->storage_bits != 32) {
		return false;
	}
	if (!f->real_bits || f->real_bits + f->shift > f->storage_bits) {
		return false;
	}
	return f->is_signed || f->real_bits < 32;
}

/**
 * @brief Whether a stream's format can be used: a scan of scan_bytes, and
 *        each of the nb channel formats capi_stream_chan_format_valid() with
 *        its storage word within the scan.
 *
 * @param [in] fmts The channel formats.
 * @param [in] nb Number of channel formats.
 * @param [in] scan_bytes The size of a scan, in bytes.
 * @return bool True if the format is valid.
 */
static inline bool capi_stream_formats_valid(const struct capi_stream_chan_format *fmts,
					     uint32_t nb, uint32_t scan_bytes)
{
	uint32_t k;

	if (!scan_bytes) {
		return false;
	}
	for (k = 0; k < nb; k++) {
		if (!capi_stream_chan_format_valid(&fmts[k]) ||
		    (uint32_t)fmts[k].offset + fmts[k].storage_bits / 8u > scan_bytes) {
			return false;
		}
	}
	return true;
}

/**
 * @brief A channel's code in one scan: its storage word loaded in its byte
 *        order, shifted down, masked to real_bits and sign extended when
 *        is_signed.
 *
 * @param [in] f The channel format, capi_stream_chan_format_valid().
 * @param [in] scan The scan's first byte.
 * @return int32_t The code.
 */
static inline int32_t capi_stream_decode(const struct capi_stream_chan_format *f, const void *scan)
{
	const uint8_t *p = (const uint8_t *)scan + f->offset;
	uint32_t nbytes = f->storage_bits / 8;
	uint32_t word = 0;
	uint32_t mask;
	uint32_t i;

	for (i = 0; i < nbytes; i++) {
		word = (word << 8) | p[f->big_endian ? i : nbytes - 1 - i];
	}
	word >>= f->shift;
	if (f->real_bits < 32) {
		mask = ((uint32_t)1 << f->real_bits) - 1;
		word &= mask;
		if (f->is_signed && (word >> (f->real_bits - 1))) {
			word |= ~mask;
		}
	}
	return (int32_t)word;
}

/**
 * @brief Store a channel's code in one scan: its low real_bits, shifted up,
 *        into its storage word in its byte order. The word's other bits are
 *        kept, so a client zeroes a scan, or sets the bits the format does
 *        not describe, first.
 *
 * @param [in] f The channel format, capi_stream_chan_format_valid().
 * @param [in,out] scan The scan's first byte.
 * @param [in] code The code.
 */
static inline void capi_stream_encode(const struct capi_stream_chan_format *f, void *scan,
				      int32_t code)
{
	uint8_t *p = (uint8_t *)scan + f->offset;
	uint32_t nbytes = f->storage_bits / 8;
	uint32_t mask = f->real_bits < 32 ? ((uint32_t)1 << f->real_bits) - 1 : UINT32_MAX;
	uint32_t word = 0;
	uint32_t i;

	for (i = 0; i < nbytes; i++) {
		word = (word << 8) | p[f->big_endian ? i : nbytes - 1 - i];
	}
	word = (word & ~(mask << f->shift)) | (((uint32_t)code & mask) << f->shift);
	for (i = 0; i < nbytes; i++) {
		p[f->big_endian ? nbytes - 1 - i : i] = (uint8_t)(word >> (8 * i));
	}
}

#if defined(__cplusplus)
}
#endif

#endif /* _CAPI_STREAM_H_ */
