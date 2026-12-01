/**
 * @file    hal_config.h
 * @brief   Default HAL build-time configuration.
 *
 * Copy this file into the application and put the application directory
 * BEFORE HAL-8051/config in the include path to override any value.
 * Every option is guarded with #ifndef, so -D on the command line works too.
 */
#ifndef HAL_CONFIG_H
#define HAL_CONFIG_H

/* ---- General ----------------------------------------------------------- */

/** 1 = validate API arguments (returns HAL_INVALID_PARAM), 0 = no checks. */
#ifndef HAL_CFG_PARAM_CHECK
#define HAL_CFG_PARAM_CHECK         1
#endif

/**
 * Memory space for persistent HAL state variables.
 * __xdata (default) keeps internal RAM free for the stack and application;
 * use __data for faster access when internal RAM is not a concern.
 */
#ifndef HAL_CFG_STATE_MEM
#define HAL_CFG_STATE_MEM           HAL_XDATA
#endif

/* ---- Core module ------------------------------------------------------- */

/**
 * Frequency (Hz) of the external clock fed into XIN (P3.0).
 * 0 = no external clock on this board: HAL_CORE_CLK_ECLK returns
 * HAL_UNSUPPORTED.
 */
#ifndef HAL_CFG_ECLK_HZ
#define HAL_CFG_ECLK_HZ             0UL
#endif

/**
 * Maximum number of polling iterations while waiting for an oscillator to
 * become stable. One iteration takes roughly 10 system clocks.
 * 0xFFFF at 16 MHz ~ 40 ms; HIRC needs < 5 us, ECLK depends on the source.
 */
#ifndef HAL_CFG_CLOCK_TIMEOUT
#define HAL_CFG_CLOCK_TIMEOUT       0xFFFFu
#endif

#endif /* HAL_CONFIG_H */
