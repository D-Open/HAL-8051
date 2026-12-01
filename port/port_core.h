/**
 * @file    port_core.h
 * @brief   Port interface of the Core module.
 *
 * Every device port (port/n76e003, port/ms51, ...) implements these
 * functions. Only the HAL layer (src/hal_core.c) calls them.
 *
 * Contract common to all port functions:
 *   - Called with SFR page 0 selected; return with SFR page 0 selected.
 *   - Arguments are already validated by the HAL layer.
 */
#ifndef PORT_CORE_H
#define PORT_CORE_H

#include "hal_def.h"
#include "hal_core.h"
#include "port_cfg.h"

/** Put the core into the reset-equivalent state (see hal_core_init()). */
hal_status_t port_core_init(void);

/**
 * Switch FOSC to @p src and program CKDIV.
 * The source is guaranteed by the HAL to be supported by PORT_CFG_xxx.
 */
hal_status_t port_core_clock_config(hal_core_clk_src_t src, uint8_t ckdiv);

/** Enable/disable FSYS output on the CLO pin. */
void port_core_clock_set_output(bool enable);

/** Save EA and disable interrupts. */
hal_critical_t port_core_critical_enter(void);

/** Restore EA saved by port_core_critical_enter(). */
void port_core_critical_exit(hal_critical_t state);

/**
 * Busy loop: @p loops iterations of exactly PORT_CFG_DELAY_LOOP_CYCLES
 * system clocks each, plus a small fixed overhead. 0 returns immediately.
 */
void port_core_delay_loops(uint16_t loops);

/** Read the raw hardware reset flags, translated to HAL_CORE_RESET_xxx. */
uint8_t port_core_reset_get_cause(void);

/** Clear every hardware reset flag. */
void port_core_reset_clear_cause(void);

/** Software reset into @p target. Never returns. */
void port_core_reset_software(hal_core_boot_t target);

/** Enter Idle mode. */
void port_core_power_idle(void);

/** Enter Power-down mode. */
void port_core_power_down(void);

#endif /* PORT_CORE_H */
