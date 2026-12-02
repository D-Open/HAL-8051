/**
 * @file    port_nu8051.h
 * @brief   Low-level helpers shared by all Nuvoton 1T-8051 ports.
 *
 * Include only from port sources, AFTER the device SFR header
 * (port_device.h), because the macros use TA, SFRS and EA.
 *
 * ---------------------------------------------------------------------------
 * Port-wide invariants (all modules must respect them)
 * ---------------------------------------------------------------------------
 * 1. SFR page 0 is always selected outside of a critical section.
 *    Page 1 is entered only inside PORT_CRITICAL_ENTER/EXIT and left before
 *    exit. Therefore ISRs never need to save/restore SFRS.
 * 2. A Timed Access (TA) write is always executed with interrupts disabled.
 *    The protected write must be the instruction that IMMEDIATELY follows
 *    "MOV TA,#55h" and must complete within 4 clocks (datasheet ch.19).
 *    A plain C sequence is NOT sufficient: with --model-medium SDCC moves the
 *    value load (MOV R0,# / MOVX) after the unlock and the write is lost.
 *    PORT_TA_WRITE therefore stores the value in the fixed __data byte
 *    port_ta_val first and performs unlock + write in inline assembly:
 *        MOV TA,#0AAh ; MOV TA,#55h ; MOV sfr,port_ta_val  (4 clocks)
 *    No CPU register is touched, so the asm is transparent to the compiler.
 *    tools/check_ta.py verifies every sequence in the generated assembly.
 * 3. A register shared by several pins or modules (Px, PxM1/2, PxS, PxSR,
 *    P2S, PICON/PINEN/PIPEN/PIF) is only modified with one ORL/ANL/XRL
 *    direct instruction, never written as a whole (datasheet 7.5: RMW reads
 *    the latch, MOV A,Px reads the pin). tools/check_rmw.py verifies it.
 * ---------------------------------------------------------------------------
 */
#ifndef PORT_NU8051_H
#define PORT_NU8051_H

#include "hal_def.h"
#include "hal_core.h"

/* ---- Critical section (inline) ---------------------------------------- */
/* "CLR EA" blocks the interrupt LCALL at the end of its own execution
 * (datasheet 20.4 cond. 3), so no ISR can run after the macro.            */
#define PORT_CRITICAL_ENTER(s)  do { (s) = (uint8_t)EA; EA = 0; } while (0)
#define PORT_CRITICAL_EXIT(s)   do { if ((s) != 0u) { EA = 1; } } while (0)

/* ---- Timed Access ------------------------------------------------------ */
/** Staging byte for PORT_TA_WRITE (direct RAM, defined in port_core.c). */
extern volatile HAL_DATA uint8_t port_ta_val;

/**
 * Write @p val to the TA-protected SFR @p sfr (a register NAME, e.g. CKEN).
 * Interrupts MUST be disabled (see invariant 2). @p val may read @p sfr.
 */
#if defined(__SDCC)
#define PORT_TA_WRITE(sfr, val)                                             \
    do {                                                                    \
        port_ta_val = (uint8_t)(val);                                       \
        __asm__("mov _TA,#0xAA\n"                                           \
                "\tmov _TA,#0x55\n"                                         \
                "\tmov _" #sfr ",_port_ta_val");                            \
    } while (0)
#else   /* IDE / static analysis only (see compile_flags.txt) */
#define PORT_TA_WRITE(sfr, val) \
    do { port_ta_val = (uint8_t)(val); TA = 0xAAu; TA = 0x55u; (sfr) = port_ta_val; } while (0)
#endif

/* ---- SFR paging (inside a critical section only) ---------------------- */
#define PORT_SFR_PAGE1()        PORT_TA_WRITE(SFRS, SFRS_SFRPAGE)
#define PORT_SFR_PAGE0()        PORT_TA_WRITE(SFRS, 0u)

/* ---- IAP read helper (shared by Core and, later, the IAP module) ------ */
/**
 * Execute one IAP read command and return IAPFD.
 * Must be called inside a critical section. Restores the IAPEN state.
 */
uint8_t port_iap_read_byte(uint8_t cmd, uint16_t addr);

/* ---- Device hooks (implemented in port/<device>/port_core_dev.c) ------ */
/**
 * Load the HIRC trim for @p src (HAL_CORE_CLK_HIRC_xxx) into RCTRIM0/1.
 * Called inside a critical section, while HIRC may be running.
 * @return HAL_OK, HAL_UNSUPPORTED, or HAL_ERROR (factory data invalid).
 */
hal_status_t port_core_dev_hirc_trim(uint8_t src);

#endif /* PORT_NU8051_H */
