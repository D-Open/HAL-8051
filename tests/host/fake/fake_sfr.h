/**
 * @file    fake_sfr.h
 * @brief   Simulated SFRs of the GPIO block for host tests.
 *
 * Every paged register is accessed through a hook function that checks the
 * SFR page (and, for page 1, that interrupts are disabled), so the tests
 * verify the port-wide invariants of port_nu8051.h. The mode registers
 * record the (M1, M2) state of their port at every access, which exposes
 * the intermediate state between the two register updates of a mode change.
 *
 * Limitation: C cannot distinguish "MOV A,Px" (reads the pin) from an RMW
 * (reads the latch); the fake port registers model the latch only. The
 * real instruction choice is verified on the SDCC output by
 * tools/check_rmw.py.
 */
#ifndef FAKE_SFR_H
#define FAKE_SFR_H

#include <stdint.h>

#define FAKE_HIST_MAX   16

typedef struct
{
    uint8_t  p[4];          /* port latches P0..P3 (P2: pin, read only)    */
    uint8_t  m1[4];         /* PxM1 (index 2 unused)                       */
    uint8_t  m2[4];         /* PxM2                                        */
    uint8_t  s[4];          /* PxS   [page 1]                              */
    uint8_t  sr[4];         /* PxSR  [page 1]                              */
    uint8_t  p2s;
    uint8_t  picon;
    uint8_t  pinen;
    uint8_t  pipen;
    uint8_t  pif;
    uint8_t  sfrs;
    uint8_t  ea;
    uint8_t  ta;
    unsigned page_errors;   /* access on the wrong SFR page                */
    unsigned ea_errors;     /* page switch / page-1 access with EA = 1     */
    int      hist_port;     /* port whose mode accesses are recorded       */
    int      hist_n;
    uint8_t  hist_m1[FAKE_HIST_MAX];
    uint8_t  hist_m2[FAKE_HIST_MAX];
} fake_sfr_t;

extern fake_sfr_t fsfr;

/** Load the hardware reset values (datasheet 7.6). */
void fake_sfr_reset(void);

uint8_t *fake_page0(uint8_t *reg);
uint8_t *fake_page1(uint8_t *reg);
uint8_t *fake_mode(int port, uint8_t *reg);
uint8_t *fake_sfrs(void);

/* ---- register names used by port code -------------------------------- */
#define P0      fsfr.p[0]
#define P1      fsfr.p[1]
#define P2      fsfr.p[2]
#define P3      fsfr.p[3]
#define P0M1    (*fake_mode(0, &fsfr.m1[0]))
#define P0M2    (*fake_mode(0, &fsfr.m2[0]))
#define P1M1    (*fake_mode(1, &fsfr.m1[1]))
#define P1M2    (*fake_mode(1, &fsfr.m2[1]))
#define P3M1    (*fake_mode(3, &fsfr.m1[3]))
#define P3M2    (*fake_mode(3, &fsfr.m2[3]))
#define P0S     (*fake_page1(&fsfr.s[0]))
#define P1S     (*fake_page1(&fsfr.s[1]))
#define P3S     (*fake_page1(&fsfr.s[3]))
#define P0SR    (*fake_page1(&fsfr.sr[0]))
#define P1SR    (*fake_page1(&fsfr.sr[1]))
#define P3SR    (*fake_page1(&fsfr.sr[3]))
#define P2S     fsfr.p2s                  /* on both pages                */
#define PICON   (*fake_page0(&fsfr.picon))
#define PINEN   (*fake_page0(&fsfr.pinen))
#define PIPEN   (*fake_page0(&fsfr.pipen))
#define PIF     (*fake_page0(&fsfr.pif))
#define SFRS    (*fake_sfrs())
#define TA      fsfr.ta
#define EA      fsfr.ea

/* ---- bit definitions: copied from device/<dev>/<dev>_sfr.h ----------- */
#define SFRS_SFRPAGE        0x01u
#define P2S_P20UP           0x80u
#define P2S_T1OE            0x08u
#define P2S_T0OE            0x04u
#define P2S_P2S0            0x01u
#define PICON_PIT67         0x80u
#define PICON_PIT45         0x40u
#define PICON_PIT3          0x20u
#define PICON_PIT2          0x10u
#define PICON_PIT1          0x08u
#define PICON_PIT0          0x04u
#define PICON_PIPS_Msk      0x03u

#endif /* FAKE_SFR_H */
