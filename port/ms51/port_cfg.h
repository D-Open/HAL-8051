/**
 * @file    port_cfg.h
 * @brief   MS51 16K series capabilities visible to the HAL layer.
 *
 * Contains only constants: no SFR, no code. The HAL layer uses these values
 * to validate arguments and compute timing.
 * Source: MS51FB9AE/MS51XB9AE/MS51XB9BE Datasheet Rev 1.03.
 */
#ifndef PORT_CFG_H
#define PORT_CFG_H

#define PORT_CFG_DEVICE_MS51        1

/* ---- Core / clock (datasheet 6.2.1, 8.3) ------------------------------- */
#define PORT_CFG_FSYS_MAX_HZ        24000000UL
#define PORT_CFG_HAS_HIRC_24M       1
#define PORT_CFG_ECLK_MIN_HZ        4000000UL   /* Table 8.3-3              */
#define PORT_CFG_ECLK_MAX_HZ        24000000UL

/* Nominal oscillator frequencies (Hz) */
#define PORT_CFG_HIRC_16M_HZ        16000000UL
#define PORT_CFG_HIRC_16M6_HZ       16600000UL
#define PORT_CFG_HIRC_24M_HZ        24000000UL
#define PORT_CFG_LIRC_HZ            10000UL

/* Busy loop: DJNZ Rn,rel = 4 clocks.
 * The MS51 datasheet has no instruction timing table; the MS51 uses the same
 * 1T core as the N76E003 (Table 30-1). To be confirmed on hardware with
 * examples/core_basic (CLO / LED period measurement). */
#define PORT_CFG_DELAY_LOOP_CYCLES  4u

#endif /* PORT_CFG_H */
