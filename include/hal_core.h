/**
 * @file    hal_core.h
 * @brief   HAL Core module: system clock, busy-wait delay, critical sections,
 *          reset management and CPU power modes.
 *
 * API status: FROZEN v0.1.0 (2026-12-01) - see docs/modules/01_core.md.
 * Changes after freeze require a documented API review.
 *
 * Device support:
 *   | Feature                   | N76E003 | MS51 (16K) |
 *   |---------------------------|---------|------------|
 *   | HAL_CORE_CLK_HIRC_16M     |   yes   |    yes     |
 *   | HAL_CORE_CLK_HIRC_16M6    |   yes   |    yes     |
 *   | HAL_CORE_CLK_HIRC_24M     |   no    |    yes     |
 *   | HAL_CORE_CLK_LIRC         |   yes   |    yes     |
 *   | HAL_CORE_CLK_ECLK         |  <=16M  |   4..24M   |
 *
 * Usage:
 * @code
 *   hal_core_init();                                  // mandatory, first call
 *   hal_core_clock_config(HAL_CORE_CLK_HIRC_16M6, 0); // optional
 *   hal_core_delay_ms(100);
 * @endcode
 */
#ifndef HAL_CORE_H
#define HAL_CORE_H

#include "hal_def.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================== */
/*  Types                                                                   */
/* ======================================================================== */

/** System clock (FOSC) source selection. */
typedef enum
{
    HAL_CORE_CLK_HIRC_16M  = 0u, /**< Internal RC, factory trim 16 MHz (reset default) */
    HAL_CORE_CLK_HIRC_16M6 = 1u, /**< Internal RC re-trimmed to ~16.6 MHz (low UART baud error) */
    HAL_CORE_CLK_HIRC_24M  = 2u, /**< Internal RC, factory trim 24 MHz (MS51 only) */
    HAL_CORE_CLK_LIRC      = 3u, /**< Internal low-speed RC, ~10 kHz (+/-10 %) */
    HAL_CORE_CLK_ECLK      = 4u  /**< External clock input on XIN/P3.0, HAL_CFG_ECLK_HZ */
} hal_core_clk_src_t;

/** Reset cause flags returned by hal_core_reset_get_cause() (bit mask). */
#define HAL_CORE_RESET_POR        0x01u  /**< Power-on reset (cold start)      */
#define HAL_CORE_RESET_BOR        0x02u  /**< Brown-out reset                  */
#define HAL_CORE_RESET_PIN        0x04u  /**< External nRESET pin              */
#define HAL_CORE_RESET_WDT        0x08u  /**< Watchdog time-out reset          */
#define HAL_CORE_RESET_SOFTWARE   0x10u  /**< hal_core_reset_software()        */
#define HAL_CORE_RESET_HARDFAULT  0x20u  /**< PC exceeded flash size           */

/** Boot target for hal_core_reset_software(). */
typedef enum
{
    HAL_CORE_BOOT_APROM = 0u,   /**< Restart the application (APROM)       */
    HAL_CORE_BOOT_LDROM = 1u    /**< Restart into the boot loader (LDROM)  */
} hal_core_boot_t;

/** Saved interrupt state returned by hal_core_critical_enter(). */
typedef uint8_t hal_critical_t;

/* ======================================================================== */
/*  Initialisation                                                          */
/* ======================================================================== */

/**
 * @brief  Bring the core into a known state. Must be the first HAL call.
 *
 * - selects SFR page 0;
 * - reloads the factory 16 MHz HIRC trim (RCTRIM survives warm resets, so a
 *   previous 16.6/24 MHz setting would otherwise persist after a software or
 *   WDT reset);
 * - selects HIRC 16 MHz, CKDIV = 0, and calibrates the delay functions.
 *
 * Reset cause flags are NOT modified.
 *
 * @return HAL_OK
 *         HAL_TIMEOUT  HIRC did not become stable
 *         HAL_ERROR    factory trim data unreadable (trim left unchanged)
 *         In every case the HAL is calibrated for 16 MHz afterwards.
 */
hal_status_t hal_core_init(void);

/* ======================================================================== */
/*  System clock                                                            */
/* ======================================================================== */

/**
 * @brief  Select the system clock source and divider.
 *
 * FSYS = FOSC                   when ckdiv == 0
 * FSYS = FOSC / (2 * ckdiv)     when ckdiv == 1..255
 *
 * The switch follows the datasheet sequence: enable target, wait stable,
 * switch, verify. HIRC is switched off when LIRC or ECLK is selected.
 *
 * @param  src    clock source, see hal_core_clk_src_t
 * @param  ckdiv  clock divider register value (0..255)
 * @return HAL_OK
 *         HAL_UNSUPPORTED   source not available on this device/board
 *         HAL_INVALID_PARAM src out of range
 *         HAL_TIMEOUT       target oscillator not stable; previous clock kept
 *
 * @note   Peripherals clocked from FSYS (UART baud, timers) must be
 *         re-configured after a clock change.
 */
hal_status_t hal_core_clock_config(hal_core_clk_src_t src, uint8_t ckdiv);

/** @brief Current system clock frequency (FSYS) in Hz (nominal value). */
uint32_t hal_core_clock_get_hz(void);

/** @brief Currently selected clock source. */
hal_core_clk_src_t hal_core_clock_get_source(void);

/**
 * @brief  Enable/disable system clock output (FSYS) on the CLO pin (P1.1).
 * @note   The pin must be configured as an output by the GPIO module.
 */
void hal_core_clock_set_output(bool enable);

/* ======================================================================== */
/*  Busy-wait delays                                                        */
/* ======================================================================== */

/**
 * @brief  Busy-wait at least @p us microseconds.
 *
 * Calibrated from the current FSYS (call overhead compensated). Never
 * shorter than requested; at most +1 % plus a fixed minimum cost of about
 * 140 clocks (~9 us at 16 MHz, ~6 us at 24 MHz). Use the Timer module for
 * precise timing. Interrupts lengthen the delay.
 *
 * @warning Not reentrant: do not call from both main code and an ISR.
 */
void hal_core_delay_us(uint16_t us);

/**
 * @brief  Busy-wait at least @p ms milliseconds.
 *
 * Never shorter than requested; at most +1 % at FSYS >= 1 MHz
 * (typically +0.05 % at 16 MHz).
 * With LIRC (10 kHz) one pass costs ~7 ms (call overhead only).
 *
 * @warning Not reentrant: do not call from both main code and an ISR.
 */
void hal_core_delay_ms(uint16_t ms);

/* ======================================================================== */
/*  Critical sections                                                       */
/* ======================================================================== */

/**
 * @brief  Disable all interrupts and return the previous global state.
 * @code
 *   hal_critical_t cs = hal_core_critical_enter();
 *   ... shared data access ...
 *   hal_core_critical_exit(cs);
 * @endcode
 * Nesting is supported: each level restores what it saved.
 */
hal_critical_t hal_core_critical_enter(void);

/** @brief Restore the global interrupt state saved by hal_core_critical_enter(). */
void hal_core_critical_exit(hal_critical_t state);

/* ======================================================================== */
/*  Reset                                                                   */
/* ======================================================================== */

/**
 * @brief  Return the reset cause(s) as a mask of HAL_CORE_RESET_xxx.
 *
 * Flags are sticky in hardware: they accumulate across warm resets until
 * cleared with hal_core_reset_clear_cause(). When HAL_CORE_RESET_POR is set,
 * only POR is reported (the other flags are meaningless after power-up).
 * Returns 0 when no flag is set (e.g. flags cleared and a reset that leaves
 * no trace, such as an OCD reset).
 */
uint8_t hal_core_reset_get_cause(void);

/** @brief Clear all reset cause flags (call once after reading them). */
void hal_core_reset_clear_cause(void);

/**
 * @brief  Trigger a software reset. Does not return.
 * @param  target  boot area to restart from.
 */
void hal_core_reset_software(hal_core_boot_t target);

/* ======================================================================== */
/*  CPU power modes                                                         */
/* ======================================================================== */

/**
 * @brief  Enter Idle mode: the CPU stops, peripherals keep running.
 *         Returns after any enabled interrupt has been serviced.
 */
void hal_core_power_idle(void);

/**
 * @brief  Enter Power-down mode: all clocks stop.
 *         Returns after a wake-up interrupt (external INT0/INT1, pin
 *         interrupt, WKT, WDT, BOD) has been serviced.
 * @note   The caller must enable a wake-up source first or the device sleeps
 *         until reset.
 * @note   N76E003: the WDT reset cannot wake the device when CKDIV != 0
 *         (datasheet 25.5). Use WKT for wake-up in that case.
 */
void hal_core_power_down(void);

#ifdef __cplusplus
}
#endif

#endif /* HAL_CORE_H */
