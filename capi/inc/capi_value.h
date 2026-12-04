/*
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/**
 * @file capi_value.h
 * @brief An exact value (a scale, an offset, a rate ...): a whole number, a
 *        number with millionths or billionths, or a fraction.
 */

#ifndef _CAPI_VALUE_H_
#define _CAPI_VALUE_H_

#include <stdbool.h>
#include <stdint.h>

#if defined(__cplusplus)
extern "C" {
#endif /* __cplusplus */

/**
 * @brief How val and val2 of a capi_value make the value.
 *
 * For CAPI_VALUE_INT_PLUS_MICRO and _NANO, val2 is the fraction, below one
 * whole (1000000 or 1000000000), and the sign is val's, or val2's when val is
 * 0: -110.497238 is {-110, 497238}, -0.5 is {0, -500000}. Each value then has
 * one encoding of the type.
 */
enum capi_value_type {
	/** val */
	CAPI_VALUE_INT,
	/** val + val2 / 1000000 */
	CAPI_VALUE_INT_PLUS_MICRO,
	/** val + val2 / 1000000000 */
	CAPI_VALUE_INT_PLUS_NANO,
	/** val / val2 */
	CAPI_VALUE_FRACTIONAL,
	/** val / 2^val2, val2 from 0 to 62 (vref / 2^bits ...) */
	CAPI_VALUE_FRACTIONAL_LOG2,
};

/**
 * @struct capi_value
 * @brief A value, as val and val2 combined the way type says.
 */
struct capi_value {
	/** How val and val2 make the value. */
	enum capi_value_type type;
	/** The whole part, or the numerator. */
	int32_t val;
	/** The fraction, the denominator, or the power of 2 (see type). */
	int32_t val2;
};

/**
 * @brief Whether a value can be computed: a known type, a
 *        CAPI_VALUE_INT_PLUS_MICRO's or _NANO's val2 a fraction as
 *        enum capi_value_type says (below one whole, negative only when val
 *        is 0), a CAPI_VALUE_FRACTIONAL's val2 not 0, a
 *        CAPI_VALUE_FRACTIONAL_LOG2's val2 from 0 to 62. Functions taking a
 *        value return -EINVAL for one that is not.
 *
 * @param [in] value The value.
 * @return bool True if value is valid.
 */
static inline bool capi_value_valid(const struct capi_value *value)
{
	switch (value->type) {
	case CAPI_VALUE_INT:
		return true;
	case CAPI_VALUE_INT_PLUS_MICRO:
		return value->val2 > -1000000 && value->val2 < 1000000 &&
		       (!value->val || value->val2 >= 0);
	case CAPI_VALUE_INT_PLUS_NANO:
		return value->val2 > -1000000000 && value->val2 < 1000000000 &&
		       (!value->val || value->val2 >= 0);
	case CAPI_VALUE_FRACTIONAL:
		return value->val2 != 0;
	case CAPI_VALUE_FRACTIONAL_LOG2:
		return value->val2 >= 0 && value->val2 <= 62;
	default:
		return false;
	}
}

/**
 * @brief A value in billionths, truncated toward zero. Two values of any
 *        types compare equal when these are.
 *
 * @param [in] value The value.
 * @return int64_t The value times 1000000000 (0 for a value that is not
 *         capi_value_valid()).
 */
static inline int64_t capi_value_nano(const struct capi_value *value)
{
	int64_t sign = (value->val < 0 || (!value->val && value->val2 < 0)) ? -1 : 1;
	int64_t whole = value->val < 0 ? -(int64_t)value->val : value->val;
	int64_t frac = value->val2 < 0 ? -(int64_t)value->val2 : value->val2;

	if (!capi_value_valid(value)) {
		return 0;
	}

	switch (value->type) {
	case CAPI_VALUE_INT:
		return (int64_t)value->val * 1000000000;
	case CAPI_VALUE_INT_PLUS_MICRO:
		return sign * (whole * 1000000000 + frac * 1000);
	case CAPI_VALUE_INT_PLUS_NANO:
		return sign * (whole * 1000000000 + frac);
	case CAPI_VALUE_FRACTIONAL:
		return (int64_t)value->val * 1000000000 / value->val2;
	case CAPI_VALUE_FRACTIONAL_LOG2:
		/* truncated toward zero */
		return (int64_t)value->val * 1000000000 / ((int64_t)1 << value->val2);
	default:
		return 0;
	}
}

/**
 * @brief A value in millionths, truncated toward zero.
 *
 * @param [in] value The value, as capi_value_nano() takes it.
 * @return int64_t The value times 1000000.
 */
static inline int64_t capi_value_micro(const struct capi_value *value)
{
	return capi_value_nano(value) / 1000;
}

#if defined(__cplusplus)
}
#endif

#endif /* _CAPI_VALUE_H_ */
