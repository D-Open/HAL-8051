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

#endif /* PORT_CFG_H */
