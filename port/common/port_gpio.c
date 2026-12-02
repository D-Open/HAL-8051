/**
 * @file    port_gpio.c
 * @brief   GPIO port implementation shared by the Nuvoton 1T-8051 family
 *          (N76E003, MS51 16K): identical registers, addresses and pages.
 *          Device differences are limited to port/<device>/port_cfg.h.
 *
 * References (N76E003 Datasheet Rev 1.09):
 *   ch.7   I/O port structure: modes (Table 7-1), RMW instructions (7.5),
 *          control registers (7.6): Px, PxM1/PxM2 (page 0), PxS/PxSR
 *          (page 1), P2S (P2.0 Schmitt + pull-up)
 *   ch.16  Pin interrupt: PICON, PINEN, PIPEN, PIF
 *
 * 8051 pitfall respected here: "MOV A,Px" reads the PIN, whereas the RMW
 * instructions (ORL/ANL/XRL direct) read the LATCH (7.5). Latch updates
 * therefore always use ORL/ANL/XRL on the port register, never
 * "Px = (Px & ~m) | v", which would copy external pin levels into the latch
 * (e.g. lock an open-drain/quasi output low that is pulled low externally).
 */
#include "port_gpio.h"
#include "port_device.h"

/* ======================================================================== */
/*  Mode                                                                    */
/* ======================================================================== */

#define MODE_M1     0x02u   /* hal_gpio_mode_t bit 1 = PxM1 */
#define MODE_M2     0x01u   /* hal_gpio_mode_t bit 0 = PxM2 */

/*
 * Order of the two register updates (see port_gpio.h):
 *   target M1 = 1 (INPUT / OPEN_DRAIN): M1 first -> intermediate is INPUT
 *       or OPEN_DRAIN (never drives high);
 *   target M1 = 0 (QUASI / PUSH_PULL): M2 first, M1 cleared last ->
 *       intermediate has M1 = 1 if it had before (INPUT / OPEN_DRAIN), or
 *       the switch is a single write (QUASI <-> PUSH_PULL).
 */
#define PORT_MODE_SEQ(m1, m2, set, clr, mode)                               \
    do {                                                                    \
        if (((uint8_t)(mode) & MODE_M1) != 0u) {                            \
            (m1) |= (set);                                                  \
            if (((uint8_t)(mode) & MODE_M2) != 0u) { (m2) |= (set); }       \
            else                                   { (m2) &= (clr); }       \
        } else {                                                            \
            if (((uint8_t)(mode) & MODE_M2) != 0u) { (m2) |= (set); }       \
            else                                   { (m2) &= (clr); }       \
            (m1) &= (clr);                                                  \
        }                                                                   \
    } while (0)

void port_gpio_set_mode(uint8_t port, uint8_t mask, hal_gpio_mode_t mode)
{
    uint8_t nmask = (uint8_t)~mask;

    switch (port)
    {
    case 0u: PORT_MODE_SEQ(P0M1, P0M2, mask, nmask, mode); break;
    case 1u: PORT_MODE_SEQ(P1M1, P1M2, mask, nmask, mode); break;
    case 3u: PORT_MODE_SEQ(P3M1, P3M2, mask, nmask, mode); break;
    default: break;                 /* P2.0 is input only: no mode register */
    }
}

/* ======================================================================== */
/*  Input type / slew rate (page 1) and pull-up                             */
/* ======================================================================== */

/** Set (@p on) or clear @p mask in a register, single RMW instruction. */
#define PORT_RMW(reg, mask, nmask, on)                                      \
    do { if (on) { (reg) |= (mask); } else { (reg) &= (nmask); } } while (0)

void port_gpio_set_schmitt(uint8_t port, uint8_t mask, bool enable)
{
    hal_critical_t cs;
    uint8_t        nmask = (uint8_t)~mask;

    if (port == 2u)
    {
        /* P2S is on both pages; T0OE/T1OE share the register -> RMW      */
        PORT_RMW(P2S, P2S_P2S0, (uint8_t)~P2S_P2S0, enable);
        return;
    }

    PORT_CRITICAL_ENTER(cs);
    PORT_SFR_PAGE1();
    switch (port)
    {
    case 0u: PORT_RMW(P0S, mask, nmask, enable); break;
    case 1u: PORT_RMW(P1S, mask, nmask, enable); break;
    case 3u: PORT_RMW(P3S, mask, nmask, enable); break;
    default: break;
    }
    PORT_SFR_PAGE0();
    PORT_CRITICAL_EXIT(cs);
}

void port_gpio_set_slew(uint8_t port, uint8_t mask, bool fast)
{
    hal_critical_t cs;
    uint8_t        nmask = (uint8_t)~mask;

    PORT_CRITICAL_ENTER(cs);
    PORT_SFR_PAGE1();
    switch (port)
    {
    case 0u: PORT_RMW(P0SR, mask, nmask, fast); break;
    case 1u: PORT_RMW(P1SR, mask, nmask, fast); break;
    case 3u: PORT_RMW(P3SR, mask, nmask, fast); break;
    default: break;                 /* P2.0 has no slew control           */
    }
    PORT_SFR_PAGE0();
    PORT_CRITICAL_EXIT(cs);
}

void port_gpio_set_pull(uint8_t port, uint8_t mask, hal_gpio_pull_t pull)
{
    /* Only P2.0 has a pull resistor (pull-up, P2S.P20UP).                 */
    if ((port == 2u) && ((mask & 0x01u) != 0u))
    {
        PORT_RMW(P2S, P2S_P20UP, (uint8_t)~P2S_P20UP, pull == HAL_GPIO_PULL_UP);
    }
}

/* ======================================================================== */
/*  Data                                                                    */
/* ======================================================================== */

void port_gpio_set_bits(uint8_t port, uint8_t mask)
{
    switch (port)
    {
    case 0u: P0 |= mask; break;
    case 1u: P1 |= mask; break;
    case 3u: P3 |= mask; break;
    default: break;
    }
}

void port_gpio_clear_bits(uint8_t port, uint8_t mask)
{
    uint8_t nmask = (uint8_t)~mask;

    switch (port)
    {
    case 0u: P0 &= nmask; break;
    case 1u: P1 &= nmask; break;
    case 3u: P3 &= nmask; break;
    default: break;
    }
}

void port_gpio_toggle_bits(uint8_t port, uint8_t mask)
{
    switch (port)
    {
    case 0u: P0 ^= mask; break;
    case 1u: P1 ^= mask; break;
    case 3u: P3 ^= mask; break;
    default: break;
    }
}

uint8_t port_gpio_read(uint8_t port)
{
    switch (port)
    {
    case 0u: return P0;
    case 1u: return P1;
    case 2u: return P2;
    case 3u: return P3;
    default: return 0u;
    }
}

/* ======================================================================== */
/*  Pin interrupt                                                           */
/* ======================================================================== */

/** PICON type bit of each channel (PIT0..PIT3, PIT45, PIT67). */
static const HAL_CODE uint8_t s_pit[8] = {
    PICON_PIT0, PICON_PIT1, PICON_PIT2, PICON_PIT3,
    PICON_PIT45, PICON_PIT45, PICON_PIT67, PICON_PIT67
};

static const HAL_CODE uint8_t s_ch[8] = {
    0x01u, 0x02u, 0x04u, 0x08u, 0x10u, 0x20u, 0x40u, 0x80u
};

void port_gpio_irq_select_port(uint8_t port)
{
    /* Two RMW instructions: PIPS passes through 00 (port 0). Harmless,
     * the HAL calls this only while every channel is disabled.           */
    PICON &= (uint8_t)~PICON_PIPS_Msk;
    PICON |= (uint8_t)(port & PICON_PIPS_Msk);
}

void port_gpio_irq_set_channel(uint8_t ch, hal_gpio_irq_trigger_t trigger)
{
    uint8_t m   = s_ch[ch & 0x07u];
    uint8_t nm  = (uint8_t)~m;
    uint8_t pit = s_pit[ch & 0x07u];

    /* 1. polarity off: the channel cannot set its flag any more          */
    PINEN &= nm;
    PIPEN &= nm;
    if (trigger == HAL_GPIO_IRQ_DISABLE)
    {
        return;
    }

    /* 2. trigger type (shared by channel pairs 4/5 and 6/7)               */
    if ((uint8_t)trigger >= (uint8_t)HAL_GPIO_IRQ_FALLING)
    {
        PICON |= pit;
    }
    else
    {
        PICON &= (uint8_t)~pit;
    }

    /* 3. drop a stale edge flag (level flags are read only)               */
    PIF &= nm;

    /* 4. polarity on                                                      */
    if ((trigger == HAL_GPIO_IRQ_LOW_LEVEL) || (trigger == HAL_GPIO_IRQ_FALLING) ||
        (trigger == HAL_GPIO_IRQ_BOTH_EDGES))
    {
        PINEN |= m;
    }
    if ((trigger == HAL_GPIO_IRQ_HIGH_LEVEL) || (trigger == HAL_GPIO_IRQ_RISING) ||
        (trigger == HAL_GPIO_IRQ_BOTH_EDGES))
    {
        PIPEN |= m;
    }
}

uint8_t port_gpio_irq_get_flags(void)
{
    return PIF;
}

void port_gpio_irq_clear_flags(uint8_t mask)
{
    PIF &= (uint8_t)~mask;
}
