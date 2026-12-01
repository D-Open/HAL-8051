/**
 * @file    hal_compiler.h
 * @brief   Compiler abstraction for the Nuvoton 8051 HAL.
 *
 * Every compiler-specific keyword used by the HAL is isolated here so that the
 * rest of the code base never uses a raw SDCC keyword directly.
 *
 * Supported toolchain: SDCC >= 4.0 (mcs51 port).
 *
 * Memory model notes (SDCC):
 *   - small model : default storage = __data  (fast, consumes internal RAM)
 *   - medium model: default storage = __pdata
 *   - large model : default storage = __xdata (slow, saves internal RAM)
 *   The HAL places its own persistent state with an explicit qualifier
 *   (see HAL_CFG_STATE_MEM in hal_config.h), so its RAM placement does not
 *   depend on the selected memory model.
 */
#ifndef HAL_COMPILER_H
#define HAL_COMPILER_H

#if defined(__SDCC_mcs51)

/* ---- Memory space qualifiers ------------------------------------------- */
#define HAL_DATA        __data      /* direct internal RAM 0x00-0x7F       */
#define HAL_IDATA       __idata     /* indirect internal RAM 0x00-0xFF     */
#define HAL_PDATA       __pdata     /* paged external RAM (256 bytes)      */
#define HAL_XDATA       __xdata     /* external (on-chip XRAM)             */
#define HAL_CODE        __code      /* program memory (const tables)       */
#define HAL_BIT         __bit       /* bit-addressable RAM                 */

/* ---- Function attributes ----------------------------------------------- */
#define HAL_REENTRANT   __reentrant /* locals on stack; ISR-shareable      */
#define HAL_NAKED       __naked     /* no prologue / epilogue              */

/* Interrupt service routine definition.
 * SDCC requires the ISR prototype to be visible in the file that holds
 * main(); the Interrupt module will provide a dedicated header for that. */
#define HAL_ISR(name, vector)               void name(void) __interrupt(vector)
#define HAL_ISR_USING(name, vector, bank)   void name(void) __interrupt(vector) __using(bank)

/* ---- Intrinsics -------------------------------------------------------- */
#define HAL_NOP()       __asm__("nop")

#elif defined(HAL_HOST_TEST)
/* ---- Host build: unit tests of the device-independent HAL layer only ---
 * (tests/host). Port and device code are never compiled in this mode.    */
#define HAL_DATA
#define HAL_IDATA
#define HAL_PDATA
#define HAL_XDATA
#define HAL_CODE
#define HAL_BIT         unsigned char
#define HAL_REENTRANT
#define HAL_NAKED
#define HAL_ISR(name, vector)               void name(void)
#define HAL_ISR_USING(name, vector, bank)   void name(void)
#define HAL_NOP()       do { } while (0)

#else
#error "hal_compiler.h: unsupported compiler. Only SDCC (mcs51) is supported."
#endif

#endif /* HAL_COMPILER_H */
