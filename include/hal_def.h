/**
 * @file    hal_def.h
 * @brief   Common definitions shared by every HAL module.
 *
 * This header is device independent. It must never include a device or port
 * header.
 */
#ifndef HAL_DEF_H
#define HAL_DEF_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#include "hal_compiler.h"
#include "hal_config.h"

/* ---- HAL version ------------------------------------------------------- */
#define HAL_VERSION_MAJOR   0u
#define HAL_VERSION_MINOR   1u
#define HAL_VERSION_PATCH   0u

/* ---- Return status ----------------------------------------------------- */
/**
 * @brief Status code returned by every HAL function that can fail.
 * @note  SDCC stores this enum in 1 byte (values < 256).
 */
typedef enum
{
    HAL_OK            = 0u, /**< Operation completed successfully          */
    HAL_ERROR         = 1u, /**< Generic hardware / operation failure      */
    HAL_BUSY          = 2u, /**< Resource is busy, retry later             */
    HAL_TIMEOUT       = 3u, /**< Operation did not complete in time        */
    HAL_INVALID_PARAM = 4u, /**< Argument out of range                     */
    HAL_UNSUPPORTED   = 5u  /**< Feature not available on this device     */
} hal_status_t;

/* ---- Parameter checking ------------------------------------------------ */
#if (HAL_CFG_PARAM_CHECK != 0)
/** Return HAL_INVALID_PARAM from the calling function when @p cond is false. */
#define HAL_CHECK_PARAM(cond)   do { if (!(cond)) { return HAL_INVALID_PARAM; } } while (0)
#else
#define HAL_CHECK_PARAM(cond)   do { } while (0)
#endif

/* ---- Helpers ----------------------------------------------------------- */
#define HAL_UNUSED(x)       ((void)(x))
#define HAL_BIT_MASK(n)     ((uint8_t)(1u << (n)))
#define HAL_LOW_BYTE(w)     ((uint8_t)((uint16_t)(w) & 0xFFu))
#define HAL_HIGH_BYTE(w)    ((uint8_t)((uint16_t)(w) >> 8))

/** Storage qualifier used for persistent HAL driver state. */
#define HAL_STATE           HAL_CFG_STATE_MEM

#endif /* HAL_DEF_H */
