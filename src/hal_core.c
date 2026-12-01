/**
 * @file    hal_core.c
 * @brief   HAL Core module - device-independent layer.
 *
 * Responsibilities of this layer:
 *   - argument validation against the device capabilities (port_cfg.h);
 *   - bookkeeping of the current system clock;
 *   - calibration of the busy-wait delays.
 * All register accesses are delegated to port_core_xxx().
 */
#include "hal_core.h"
#include "port_core.h"

/* ======================================================================== */
/*  Private state  (HAL_STATE = __xdata by default: 0 byte of internal RAM) */
/* ======================================================================== */

static HAL_STATE uint32_t           s_fsys_hz;      /* current FSYS       */
static HAL_STATE hal_core_clk_src_t s_clk_src;      /* current FOSC src   */
static HAL_STATE uint16_t           s_loops_ms;     /* loops per 1 ms     */
static HAL_STATE uint16_t           s_loops_256us;  /* loops per 256 us   */
static HAL_STATE uint8_t            s_loops_us_q4;  /* loops per 16 us    */

/*
 * Busy-wait calibration
 * ---------------------
 * One port_core_delay_loops(L) call costs (PORT_CFG_DELAY_LOOP_CYCLES = C):
 *     C * L                 inner DJNZ
 *   + C * (L / 256 + 1)     outer DJNZ
 *   + OVH                   loop control, LCALL/RET, register save/restore
 * so for a block of T clocks:  L = (T - OVH - C) * 256 / (257 * C).
 *
 * OVH was counted on the SDCC 4.5.0 output (build/<dev>-<model>/.../
 * hal_core.asm) with the N76E003 cycle table (Table 30-1). It depends on the
 * memory model because the loop counter lives in xdata for medium/large.
 * The heartbeat of examples/core_basic verifies the result on hardware.
 */
#if defined(__SDCC_MODEL_LARGE) || defined(__SDCC_MODEL_MEDIUM)
#define DELAY_MS_OVH        90u     /* clocks per hal_core_delay_ms() pass  */
#define DELAY_256US_OVH     62u     /* clocks per 256 us block              */
#define DELAY_REM_OVH       156u    /* remainder incl. call entry/exit      */
#else
#define DELAY_MS_OVH        74u
#define DELAY_256US_OVH     62u
#define DELAY_REM_OVH       136u
#endif

/* ======================================================================== */
/*  Private helpers                                                         */
/* ======================================================================== */

/** Nominal FOSC of @p src in Hz, 0 when not available on this device. */
static uint32_t osc_hz(hal_core_clk_src_t src)
{
    switch (src)
    {
    case HAL_CORE_CLK_HIRC_16M:  return PORT_CFG_HIRC_16M_HZ;
    case HAL_CORE_CLK_HIRC_16M6: return PORT_CFG_HIRC_16M6_HZ;
    case HAL_CORE_CLK_HIRC_24M:  return PORT_CFG_HIRC_24M_HZ;
    case HAL_CORE_CLK_LIRC:      return PORT_CFG_LIRC_HZ;
    case HAL_CORE_CLK_ECLK:
#if (HAL_CFG_ECLK_HZ >= PORT_CFG_ECLK_MIN_HZ) && (HAL_CFG_ECLK_HZ <= PORT_CFG_ECLK_MAX_HZ)
        return HAL_CFG_ECLK_HZ;
#else
        return 0UL;                     /* not fitted or out of range      */
#endif
    default:                     return 0UL;
    }
}

/* Calibration runs rarely but needs 32-bit arithmetic. Its temporaries are
 * placed in HAL_STATE memory (xdata by default) and parameters are kept to
 * one per function, so the slow path costs no internal RAM.             */
static HAL_STATE uint32_t s_fsys_new;       /* FSYS being committed        */

/**
 * Loop count so that one delay call lasts @p net clocks, where
 * net = block length - per-call overhead OVH (see the model above).
 */
static uint16_t loops_for(uint32_t net)
{
    HAL_STATE uint32_t l;

    if (net <= PORT_CFG_DELAY_LOOP_CYCLES)
    {
        return 0u;
    }
    l = ((net - PORT_CFG_DELAY_LOOP_CYCLES) * 256UL) / (257UL * PORT_CFG_DELAY_LOOP_CYCLES);
    /* exact cost uses floor(l / 256): step up until the busy-wait is never
     * shorter than requested (1-2 iterations)                             */
    while ((l < 0xFFFFUL) &&
           ((PORT_CFG_DELAY_LOOP_CYCLES * (l + (l >> 8) + 1UL)) < net))
    {
        l++;
    }
    return (uint16_t)l;
}

/**
 * Compute the delay calibration for s_fsys_new, then publish the new clock
 * state atomically (ISRs may read it). Slow: 32-bit divisions run outside
 * the critical section.
 */
static void state_commit(hal_core_clk_src_t src)
{
    HAL_STATE uint32_t t;
    HAL_STATE uint16_t ms;
    HAL_STATE uint16_t b256;
    uint8_t            q4;
    hal_critical_t     cs;

    /* clocks per ms, rounded up */
    t  = (s_fsys_new + 999UL) / 1000UL;
    ms = loops_for((t > DELAY_MS_OVH) ? (t - DELAY_MS_OVH) : 0UL);

    /* clocks per 256 us = FSYS * 32 / 125000, rounded up (no overflow
     * below 134 MHz)                                                      */
    t    = (s_fsys_new * 32UL + 124999UL) / 125000UL;
    b256 = loops_for((t > DELAY_256US_OVH) ? (t - DELAY_256US_OVH) : 0UL);

    /* loops per 16 us = FSYS * 16 / (1e6 * C), rounded up */
    t  = (s_fsys_new + (62500UL * PORT_CFG_DELAY_LOOP_CYCLES - 1UL))
         / (62500UL * PORT_CFG_DELAY_LOOP_CYCLES);
    q4 = (t > 0xFFUL) ? 0xFFu : (uint8_t)t;

    cs = port_core_critical_enter();
    s_clk_src     = src;
    s_fsys_hz     = s_fsys_new;
    s_loops_ms    = ms;
    s_loops_256us = b256;
    s_loops_us_q4 = q4;
    port_core_critical_exit(cs);
}

/* ======================================================================== */
/*  Initialisation                                                          */
/* ======================================================================== */

hal_status_t hal_core_init(void)
{
    hal_status_t st = port_core_init();

    /* Even on failure the CPU runs from HIRC (reset default): calibrate
     * for 16 MHz so that delays remain usable for error reporting.        */
    s_fsys_new = PORT_CFG_HIRC_16M_HZ;
    state_commit(HAL_CORE_CLK_HIRC_16M);
    return st;
}

/* ======================================================================== */
/*  System clock                                                            */
/* ======================================================================== */

hal_status_t hal_core_clock_config(hal_core_clk_src_t src, uint8_t ckdiv)
{
    hal_status_t st;

    HAL_CHECK_PARAM(src <= HAL_CORE_CLK_ECLK);

    /* FOSC limits are enforced by osc_hz(): HIRC options exist only where
     * the device supports them, ECLK is range-checked at compile time.
     * Note: N76E003 HIRC_16M6 is slightly above the 16 MHz operating limit
     * (31.2) but is the vendor-recommended setting of datasheet 13.5.     */
    s_fsys_new = osc_hz(src);
    if (s_fsys_new == 0UL)
    {
        return HAL_UNSUPPORTED;
    }
    if (ckdiv != 0u)
    {
        s_fsys_new /= ((uint32_t)ckdiv << 1);
    }

    st = port_core_clock_config(src, ckdiv);
    if (st == HAL_OK)
    {
        state_commit(src);
    }
    return st;
}

uint32_t hal_core_clock_get_hz(void)
{
    return s_fsys_hz;
}

hal_core_clk_src_t hal_core_clock_get_source(void)
{
    return s_clk_src;
}

void hal_core_clock_set_output(bool enable)
{
    port_core_clock_set_output(enable);
}

/* ======================================================================== */
/*  Busy-wait delays                                                        */
/* ======================================================================== */

void hal_core_delay_us(uint16_t us)
{
    uint8_t  blocks = HAL_HIGH_BYTE(us);    /* number of 256 us blocks     */
    uint8_t  rem    = HAL_LOW_BYTE(us);     /* 0..255 us                   */
    uint16_t loops;

    /* remainder: rem * loops_per_16us / 16 - one 8x8 MUL AB, no library  */
    loops = (uint16_t)(rem * s_loops_us_q4) >> 4;
    if (loops > (DELAY_REM_OVH / PORT_CFG_DELAY_LOOP_CYCLES))
    {
        port_core_delay_loops(loops - (DELAY_REM_OVH / PORT_CFG_DELAY_LOOP_CYCLES));
    }

    loops = s_loops_256us;
    while (blocks != 0u)
    {
        port_core_delay_loops(loops);
        blocks--;
    }
}

void hal_core_delay_ms(uint16_t ms)
{
    uint16_t loops = s_loops_ms;

    while (ms != 0u)
    {
        port_core_delay_loops(loops);
        ms--;
    }
}

/* ======================================================================== */
/*  Critical sections                                                       */
/* ======================================================================== */

hal_critical_t hal_core_critical_enter(void)
{
    return port_core_critical_enter();
}

void hal_core_critical_exit(hal_critical_t state)
{
    port_core_critical_exit(state);
}

/* ======================================================================== */
/*  Reset                                                                   */
/* ======================================================================== */

uint8_t hal_core_reset_get_cause(void)
{
    return port_core_reset_get_cause();
}

void hal_core_reset_clear_cause(void)
{
    port_core_reset_clear_cause();
}

void hal_core_reset_software(hal_core_boot_t target)
{
    port_core_reset_software(target);
}

/* ======================================================================== */
/*  CPU power modes                                                         */
/* ======================================================================== */

void hal_core_power_idle(void)
{
    port_core_power_idle();
}

void hal_core_power_down(void)
{
    port_core_power_down();
}
