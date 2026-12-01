/**
 * @file    port_core.c
 * @brief   Core port implementation shared by the Nuvoton 1T-8051 family
 *          (N76E003, MS51 16K). Device differences are isolated in
 *          port/<device>/port_core_dev.c and port/<device>/port_cfg.h.
 *
 * References (N76E003 Datasheet Rev 1.09; the MS51 16K uses the same
 * registers):
 *   ch.19  Timed Access      ch.22 Power management
 *   ch.23  Clock system      ch.25 Reset
 *   ch.21  IAP (UID / DID read)
 */
#include "port_core.h"
#include "port_device.h"

/* Staging byte of PORT_TA_WRITE: 1 byte of direct RAM, shared by every
 * port module. Safe because TA writes only run with interrupts disabled. */
volatile HAL_DATA uint8_t port_ta_val;

/* ======================================================================== */
/*  Local helpers                                                           */
/* ======================================================================== */

/** Wait until all bits of @p mask are set in CKSWT. */
static bool wait_ckswt_set(uint8_t mask)
{
    uint16_t n = HAL_CFG_CLOCK_TIMEOUT;

    while ((CKSWT & mask) != mask)
    {
        if (--n == 0u)
        {
            return false;
        }
    }
    return true;
}

/** Wait until the clock switch fault flag CKSWTF is cleared by hardware. */
static bool wait_switch_done(void)
{
    uint16_t n = HAL_CFG_CLOCK_TIMEOUT;

    while ((CKEN & CKEN_CKSWTF) != 0u)
    {
        if (--n == 0u)
        {
            return false;
        }
    }
    return true;
}

/** Division factor represented by a CKDIV value (0 -> 1, n -> 2n). */
static uint16_t ckdiv_factor(uint8_t ckdiv)
{
    return (ckdiv == 0u) ? 1u : ((uint16_t)ckdiv << 1);
}

/* ======================================================================== */
/*  IAP read (shared)                                                       */
/* ======================================================================== */

uint8_t port_iap_read_byte(uint8_t cmd, uint16_t addr)
{
    uint8_t chp = (uint8_t)(CHPCON & (uint8_t)~CHPCON_SWRST);
    uint8_t val;

    PORT_TA_WRITE(CHPCON, chp | CHPCON_IAPEN);  /* also forces HIRC on   */
    IAPCN = cmd;
    IAPAH = HAL_HIGH_BYTE(addr);
    IAPAL = HAL_LOW_BYTE(addr);
    PORT_TA_WRITE(IAPTRG, IAPTRG_IAPGO);        /* CPU held until done   */
    val = IAPFD;
    PORT_TA_WRITE(CHPCON, chp);                 /* restore IAPEN state   */
    return val;
}

/* ======================================================================== */
/*  Init                                                                    */
/* ======================================================================== */

hal_status_t port_core_init(void)
{
    hal_critical_t cs;

    PORT_CRITICAL_ENTER(cs);
    PORT_SFR_PAGE0();
    PORT_CRITICAL_EXIT(cs);

    /* Every reset selects HIRC with CKDIV = 0, but RCTRIM is reloaded by
     * power-on reset only: a warm reset after a 16.6/24 MHz setting keeps
     * the modified trim. Selecting HIRC_16M reloads the factory trim.     */
    return port_core_clock_config(HAL_CORE_CLK_HIRC_16M, 0u);
}

/* ======================================================================== */
/*  Clock                                                                   */
/* ======================================================================== */

hal_status_t port_core_clock_config(hal_core_clk_src_t src, uint8_t ckdiv)
{
    hal_critical_t cs;
    hal_status_t   st     = HAL_OK;
    uint8_t        osc    = CKSWT_OSC_HIRC;
    uint8_t        stable = 0u;
    bool           div_first;

    /* Slow down before switching, speed up after: FSYS never overshoots.  */
    div_first = (ckdiv_factor(ckdiv) >= ckdiv_factor(CKDIV));
    if (div_first)
    {
        CKDIV = ckdiv;
    }

    /* ---- 1. enable the target oscillator and wait until stable -------- */
    switch (src)
    {
    case HAL_CORE_CLK_HIRC_16M:
    case HAL_CORE_CLK_HIRC_16M6:
    case HAL_CORE_CLK_HIRC_24M:
        PORT_CRITICAL_ENTER(cs);
        st = port_core_dev_hirc_trim((uint8_t)src);
        if (st == HAL_OK)
        {
            PORT_TA_WRITE(CKEN, CKEN | CKEN_HIRCEN);
        }
        PORT_CRITICAL_EXIT(cs);
        osc    = CKSWT_OSC_HIRC;
        stable = CKSWT_HIRCST;
        break;

    case HAL_CORE_CLK_LIRC:                 /* LIRC is always running      */
        osc    = CKSWT_OSC_LIRC;
        stable = CKSWT_LIRCST;
        break;

    case HAL_CORE_CLK_ECLK:
        PORT_CRITICAL_ENTER(cs);
        PORT_TA_WRITE(CKEN, CKEN | CKEN_EXTEN_XIN);
        PORT_CRITICAL_EXIT(cs);
        osc    = CKSWT_OSC_ECLK;
        stable = CKSWT_ECLKST;
        break;

    default:
        st = HAL_INVALID_PARAM;
        break;
    }

    if ((st == HAL_OK) && !wait_ckswt_set(stable))
    {
        st = HAL_TIMEOUT;
    }

    /* ---- 2. switch: OSC[1:0] is write-only, write the full value ------- */
    if (st == HAL_OK)
    {
        PORT_CRITICAL_ENTER(cs);
        PORT_TA_WRITE(CKSWT, osc);
        PORT_CRITICAL_EXIT(cs);

        if (!wait_switch_done())
        {
            st = HAL_TIMEOUT;
        }
    }

    /* ---- 3. switch off oscillators that are no longer used ------------ */
    /* Hardware ignores a request to disable the active source (23.2), so
     * this is also safe when the switch failed.                           */
    PORT_CRITICAL_ENTER(cs);
    if ((st == HAL_OK) && (osc != CKSWT_OSC_HIRC))
    {
        PORT_TA_WRITE(CKEN, CKEN & (uint8_t)~CKEN_HIRCEN);
    }
    if ((st != HAL_OK) || (osc != CKSWT_OSC_ECLK))
    {
        PORT_TA_WRITE(CKEN, CKEN & (uint8_t)~CKEN_EXTEN_Msk);
    }
    PORT_CRITICAL_EXIT(cs);

    if (!div_first)
    {
        CKDIV = ckdiv;
    }
    return st;
}

void port_core_clock_set_output(bool enable)
{
    if (enable)
    {
        CKCON |= CKCON_CLOEN;               /* ORL direct,#data: atomic    */
    }
    else
    {
        CKCON &= (uint8_t)~CKCON_CLOEN;
    }
}

/* ======================================================================== */
/*  Critical section                                                        */
/* ======================================================================== */

hal_critical_t port_core_critical_enter(void)
{
    hal_critical_t s;

    PORT_CRITICAL_ENTER(s);
    return s;
}

void port_core_critical_exit(hal_critical_t state)
{
    PORT_CRITICAL_EXIT(state);
}

/* ======================================================================== */
/*  Busy loop                                                               */
/* ======================================================================== */

/*
 * loops arrives in DPH:DPL (SDCC calling convention, 16-bit argument).
 * Total = 4 * loops + 4 * (outer passes) + ~12 clocks call overhead.
 *   DJNZ Rn,rel = 4 clocks  (Table 30-1)
 * The 16-bit count is decomposed as lo + 256 * hi: "inc r6" makes the first
 * outer pass consume the low byte, every following pass 256 iterations.
 */
void port_core_delay_loops(uint16_t loops) HAL_NAKED
{
    HAL_UNUSED(loops);
#if defined(__SDCC)             /* hidden from IDE parsers (compile_flags.txt) */
    __asm
        mov     r7, dpl
        mov     r6, dph
        mov     a, r7
        orl     a, r6
        jz      00003$          ; loops == 0 -> return
        mov     a, r7
        jz      00001$          ; low byte 0 -> exactly hi * 256
        inc     r6
    00001$:
        djnz    r7, 00001$
        djnz    r6, 00001$
    00003$:
        ret
    __endasm;
#endif
}

/* ======================================================================== */
/*  Reset                                                                   */
/* ======================================================================== */

uint8_t port_core_reset_get_cause(void)
{
    uint8_t cause = 0u;
    uint8_t aux;

    if ((PCON & PCON_POF) != 0u)
    {
        return HAL_CORE_RESET_POR;          /* other flags undefined       */
    }

    aux = AUXR1;
    if ((aux & AUXR1_SWRF) != 0u)    { cause |= HAL_CORE_RESET_SOFTWARE;  }
    if ((aux & AUXR1_RSTPINF) != 0u) { cause |= HAL_CORE_RESET_PIN;       }
    if ((aux & AUXR1_HARDF) != 0u)   { cause |= HAL_CORE_RESET_HARDFAULT; }
    if ((BODCON0 & BODCON0_BORF) != 0u) { cause |= HAL_CORE_RESET_BOR;    }
    if ((WDCON & WDCON_WDTRF) != 0u)    { cause |= HAL_CORE_RESET_WDT;    }
    return cause;
}

void port_core_reset_clear_cause(void)
{
    hal_critical_t cs;

    PORT_CRITICAL_ENTER(cs);
    PCON  &= (uint8_t)~PCON_POF;
    AUXR1 &= (uint8_t)~(AUXR1_SWRF | AUXR1_RSTPINF | AUXR1_HARDF);
    PORT_TA_WRITE(BODCON0, BODCON0 & (uint8_t)~BODCON0_BORF);
    /* WDCLR is masked so the WDT counter is not cleared as a side effect */
    PORT_TA_WRITE(WDCON, WDCON & (uint8_t)~(WDCON_WDTRF | WDCON_WDCLR));
    PORT_CRITICAL_EXIT(cs);
}

void port_core_reset_software(hal_core_boot_t target)
{
    uint8_t v = CHPCON_SWRST;

    if (target == HAL_CORE_BOOT_LDROM)
    {
        v |= CHPCON_BS;
    }
    EA = 0;
    AUXR1 &= (uint8_t)~AUXR1_SWRF;          /* datasheet 25.6 demo code    */
    PORT_TA_WRITE(CHPCON, v);
    for (;;)
    {
        /* reset is asserted by the previous instruction */
    }
}

/* ======================================================================== */
/*  Power modes                                                             */
/* ======================================================================== */

void port_core_power_idle(void)
{
    PCON |= PCON_IDL;
    HAL_NOP();
    HAL_NOP();
}

void port_core_power_down(void)
{
    PCON |= PCON_PD;
    HAL_NOP();                              /* let the wake-up path settle */
    HAL_NOP();
}
