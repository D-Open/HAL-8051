/**
 * @file    port_cfg.h
 * @brief   N76E003 capabilities visible to the HAL layer.
 *
 * Contains only constants: no SFR, no code. The HAL layer uses these values
 * to validate arguments and compute timing. Source: N76E003 Datasheet 1.09.
 */
#ifndef PORT_CFG_H
#define PORT_CFG_H

#define PORT_CFG_DEVICE_N76E003     1

/* ---- Core / clock (datasheet ch.23, 31.2) ------------------------------ */
#define PORT_CFG_FSYS_MAX_HZ        16000000UL  /* "F = 0 to 16 MHz"        */
#define PORT_CFG_HAS_HIRC_24M       0
#define PORT_CFG_ECLK_MIN_HZ        1UL         /* no minimum specified     */
#define PORT_CFG_ECLK_MAX_HZ        16000000UL

/* Nominal oscillator frequencies (Hz) */
#define PORT_CFG_HIRC_16M_HZ        16000000UL
#define PORT_CFG_HIRC_16M6_HZ       16600000UL  /* trim - 15 steps (13.5)   */
#define PORT_CFG_HIRC_24M_HZ        0UL         /* not available            */
#define PORT_CFG_LIRC_HZ            10000UL

/* Busy loop: DJNZ Rn,rel = 4 clocks (datasheet Table 30-1) */
#define PORT_CFG_DELAY_LOOP_CYCLES  4u

/* ---- GPIO (datasheet ch.7, ch.16) -------------------------------------- */
/* Per-port bit masks. Ports: 0..PORT_CFG_GPIO_PORT_COUNT-1.               */
#define PORT_CFG_GPIO_PORT_COUNT    4u
#define PORT_CFG_GPIO_P0_PINS       0xFFu       /* existing pins            */
#define PORT_CFG_GPIO_P1_PINS       0xFFu
#define PORT_CFG_GPIO_P2_PINS       0x01u       /* P2.0 (needs RPD = 0)     */
#define PORT_CFG_GPIO_P3_PINS       0x01u
#define PORT_CFG_GPIO_P0_OUT        0xFFu       /* pins usable as output    */
#define PORT_CFG_GPIO_P1_OUT        0xFFu
#define PORT_CFG_GPIO_P2_OUT        0x00u       /* P2.0 is input only       */
#define PORT_CFG_GPIO_P3_OUT        0x01u
#define PORT_CFG_GPIO_P0_SLEW       0xFFu       /* PxSR present             */
#define PORT_CFG_GPIO_P1_SLEW       0xFFu
#define PORT_CFG_GPIO_P2_SLEW       0x00u
#define PORT_CFG_GPIO_P3_SLEW       0x01u
#define PORT_CFG_GPIO_P0_PULLUP     0x00u       /* internal pull-up         */
#define PORT_CFG_GPIO_P1_PULLUP     0x00u
#define PORT_CFG_GPIO_P2_PULLUP     0x01u       /* P2S.P20UP                */
#define PORT_CFG_GPIO_P3_PULLUP     0x00u
#define PORT_CFG_GPIO_P0_PULLDOWN   0x00u       /* no pull-down on any pin  */
#define PORT_CFG_GPIO_P1_PULLDOWN   0x00u
#define PORT_CFG_GPIO_P2_PULLDOWN   0x00u
#define PORT_CFG_GPIO_P3_PULLDOWN   0x00u
/* Pin shared with the external clock input (OSCIN while FOSC = ECLK) */
#define PORT_CFG_GPIO_ECLK_PORT     3u
#define PORT_CFG_GPIO_ECLK_MASK     0x01u
/* Pin interrupt: 8 channels on ONE selected port (PICON.PIPS); channels in
 * this mask share the level/edge selection pairwise (4/5, 6/7: PIT45/67). */
#define PORT_CFG_GPIO_IRQ_PAIRED    0xF0u

#endif /* PORT_CFG_H */
