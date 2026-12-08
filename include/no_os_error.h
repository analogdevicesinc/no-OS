/***************************************************************************//**
 *   @file   no_os_error.h
 *   @brief  Error codes definition
 *   @author DBogdan (dragos.bogdan@analog.com)
********************************************************************************
 * Copyright (c) 2019-2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/

#ifndef NO_OS_ERROR_H_
#define NO_OS_ERROR_H_

#include <errno.h>

#ifndef __NO_OS_ELASTERROR
#define __NO_OS_ELASTERROR 2000
#endif

#define NO_OS_EOVERRUN	(__NO_OS_ELASTERROR + 1) /* Circular buffer overrun */


#define NO_OS_IS_ERR_VALUE(x)	((x) < 0)
#define NO_OS_IS_ERR(x)		(NO_OS_IS_ERR_VALUE((unsigned long)x))
#define NO_OS_PTR_ERR(x)	((long)x)
#define NO_OS_ERR_CAST(x)	((void *) x)

#endif // NO_OS_ERROR_H_
