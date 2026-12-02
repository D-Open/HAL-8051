/**
 * @file    n76e003_sfr.h
 * @brief   N76E003 Special Function Register definitions (SDCC).
 *
 * Source : N76E003 Datasheet Rev 1.09, Table 6-1 "SFR Memory Map" and
 *          Table 6-2 "SFR Definitions and Reset Values".
 *
 * Conventions:
 *   - Register names follow the datasheet.
 *   - [TA]  : write requires the Timed Access sequence (TA = AAh, 55h).
 *   - [P1]  : register lives on SFR page 1 (select with SFRS = 1).
 *   - Bit masks are named <REGISTER>_<BIT>; multi-bit fields add _Msk/_Pos.
 *   - Bit masks are added incrementally as each HAL module is implemented.
 *
 * This file is private to port/n76e003. It must not be included by HAL,
 * board or application code.
 */
#ifndef N76E003_SFR_H
#define N76E003_SFR_H

#if !defined(__SDCC_mcs51)
#error "n76e003_sfr.h requires SDCC (mcs51)"
#endif

/* ======================================================================== */
/*  Memory sizes                                                            */
/* ======================================================================== */
#define N76E003_APROM_SIZE      18432u  /* 18 KB APROM (incl. data flash)   */
#define N76E003_IRAM_SIZE       256u
#define N76E003_XRAM_SIZE       768u
#define N76E003_FLASH_PAGE_SIZE 128u

/* ======================================================================== */
/*  SFR map  (page 0 unless marked [P1])                                    */
/* ======================================================================== */
/* 0x80 */
__sfr __at(0x80) P0;
__sfr __at(0x81) SP;
__sfr __at(0x82) DPL;
__sfr __at(0x83) DPH;
__sfr __at(0x84) RCTRIM0;   /* [TA] HIRC trim [8:1]                         */
__sfr __at(0x85) RCTRIM1;   /* [TA] HIRC trim [0]                           */
__sfr __at(0x86) RWK;
__sfr __at(0x87) PCON;
/* 0x88 */
__sfr __at(0x88) TCON;
__sfr __at(0x89) TMOD;
__sfr __at(0x8A) TL0;
__sfr __at(0x8B) TL1;
__sfr __at(0x8C) TH0;
__sfr __at(0x8D) TH1;
__sfr __at(0x8E) CKCON;
__sfr __at(0x8F) WKCON;
/* 0x90 */
__sfr __at(0x90) P1;
__sfr __at(0x91) SFRS;      /* [TA] SFR page select                         */
__sfr __at(0x92) CAPCON0;
__sfr __at(0x93) CAPCON1;
__sfr __at(0x94) CAPCON2;
__sfr __at(0x95) CKDIV;
__sfr __at(0x96) CKSWT;     /* [TA]                                         */
__sfr __at(0x97) CKEN;      /* [TA]                                         */
/* 0x98 */
__sfr __at(0x98) SCON;
__sfr __at(0x99) SBUF;
__sfr __at(0x9A) SBUF_1;
__sfr __at(0x9B) EIE;
__sfr __at(0x9C) EIE1;
__sfr __at(0x9F) CHPCON;    /* [TA]                                         */
/* 0xA0 */
__sfr __at(0xA0) P2;
__sfr __at(0xA2) AUXR1;
__sfr __at(0xA3) BODCON0;   /* [TA]                                         */
__sfr __at(0xA4) IAPTRG;    /* [TA]                                         */
__sfr __at(0xA5) IAPUEN;    /* [TA]                                         */
__sfr __at(0xA6) IAPAL;
__sfr __at(0xA7) IAPAH;
/* 0xA8 */
__sfr __at(0xA8) IE;
__sfr __at(0xA9) SADDR;
__sfr __at(0xAA) WDCON;     /* [TA]                                         */
__sfr __at(0xAB) BODCON1;   /* [TA]                                         */
__sfr __at(0xAC) P3M1;
__sfr __at(0xAC) P3S;       /* [P1]                                         */
__sfr __at(0xAD) P3M2;
__sfr __at(0xAD) P3SR;      /* [P1]                                         */
__sfr __at(0xAE) IAPFD;
__sfr __at(0xAF) IAPCN;
/* 0xB0 */
__sfr __at(0xB0) P3;
__sfr __at(0xB1) P0M1;
__sfr __at(0xB1) P0S;       /* [P1]                                         */
__sfr __at(0xB2) P0M2;
__sfr __at(0xB2) P0SR;      /* [P1]                                         */
__sfr __at(0xB3) P1M1;
__sfr __at(0xB3) P1S;       /* [P1]                                         */
__sfr __at(0xB4) P1M2;
__sfr __at(0xB4) P1SR;      /* [P1]                                         */
__sfr __at(0xB5) P2S;
__sfr __at(0xB7) IPH;
__sfr __at(0xB7) PWMINTC;   /* [P1]                                         */
/* 0xB8 */
__sfr __at(0xB8) IP;
__sfr __at(0xB9) SADEN;
__sfr __at(0xBA) SADEN_1;
__sfr __at(0xBB) SADDR_1;
__sfr __at(0xBC) I2DAT;
__sfr __at(0xBD) I2STAT;
__sfr __at(0xBE) I2CLK;
__sfr __at(0xBF) I2TOC;
/* 0xC0 */
__sfr __at(0xC0) I2CON;
__sfr __at(0xC1) I2ADDR;
__sfr __at(0xC2) ADCRL;
__sfr __at(0xC3) ADCRH;
__sfr __at(0xC4) T3CON;
__sfr __at(0xC4) PWM4H;     /* [P1]                                         */
__sfr __at(0xC5) RL3;
__sfr __at(0xC5) PWM5H;     /* [P1]                                         */
__sfr __at(0xC6) RH3;
__sfr __at(0xC6) PIOCON1;   /* [P1]                                         */
__sfr __at(0xC7) TA;        /* Timed Access                                 */
/* 0xC8 */
__sfr __at(0xC8) T2CON;
__sfr __at(0xC9) T2MOD;
__sfr __at(0xCA) RCMP2L;
__sfr __at(0xCB) RCMP2H;
__sfr __at(0xCC) TL2;
__sfr __at(0xCC) PWM4L;     /* [P1]                                         */
__sfr __at(0xCD) TH2;
__sfr __at(0xCD) PWM5L;     /* [P1]                                         */
__sfr __at(0xCE) ADCMPL;
__sfr __at(0xCF) ADCMPH;
/* 0xD0 */
__sfr __at(0xD0) PSW;
__sfr __at(0xD1) PWMPH;
__sfr __at(0xD2) PWM0H;
__sfr __at(0xD3) PWM1H;
__sfr __at(0xD4) PWM2H;
__sfr __at(0xD5) PWM3H;
__sfr __at(0xD6) PNP;
__sfr __at(0xD7) FBD;
/* 0xD8 */
__sfr __at(0xD8) PWMCON0;
__sfr __at(0xD9) PWMPL;
__sfr __at(0xDA) PWM0L;
__sfr __at(0xDB) PWM1L;
__sfr __at(0xDC) PWM2L;
__sfr __at(0xDD) PWM3L;
__sfr __at(0xDE) PIOCON0;
__sfr __at(0xDF) PWMCON1;
/* 0xE0 */
__sfr __at(0xE0) ACC;
__sfr __at(0xE1) ADCCON1;
__sfr __at(0xE2) ADCCON2;
__sfr __at(0xE3) ADCDLY;
__sfr __at(0xE4) C0L;
__sfr __at(0xE5) C0H;
__sfr __at(0xE6) C1L;
__sfr __at(0xE7) C1H;
/* 0xE8 */
__sfr __at(0xE8) ADCCON0;
__sfr __at(0xE9) PICON;
__sfr __at(0xEA) PINEN;
__sfr __at(0xEB) PIPEN;
__sfr __at(0xEC) PIF;
__sfr __at(0xED) C2L;
__sfr __at(0xEE) C2H;
__sfr __at(0xEF) EIP;
/* 0xF0 */
__sfr __at(0xF0) B;
__sfr __at(0xF1) CAPCON3;
__sfr __at(0xF2) CAPCON4;
__sfr __at(0xF3) SPCR;
__sfr __at(0xF3) SPCR2;     /* [P1]                                         */
__sfr __at(0xF4) SPSR;
__sfr __at(0xF5) SPDR;
__sfr __at(0xF6) AINDIDS;
__sfr __at(0xF7) EIPH;
/* 0xF8 */
__sfr __at(0xF8) SCON_1;
__sfr __at(0xF9) PDTEN;     /* [TA]                                         */
__sfr __at(0xFA) PDTCNT;    /* [TA]                                         */
__sfr __at(0xFB) PMEN;
__sfr __at(0xFC) PMD;
__sfr __at(0xFE) EIP1;
__sfr __at(0xFF) EIPH1;

/* ======================================================================== */
/*  Bit-addressable bits used by the HAL                                    */
/* ======================================================================== */
/* IE (0xA8) */
__sbit __at(0xAF) EA;       /* global interrupt enable                      */

/* ======================================================================== */
/*  Bit definitions - Core module                                           */
/* ======================================================================== */

/* PCON - Power Control (0x87) */
#define PCON_SMOD           0x80u
#define PCON_SMOD0          0x40u
#define PCON_POF            0x10u   /* power-on reset flag                  */
#define PCON_GF1            0x08u
#define PCON_GF0            0x04u
#define PCON_PD             0x02u   /* power-down mode                      */
#define PCON_IDL            0x01u   /* idle mode                            */

/* CKCON - Clock Control (0x8E) */
#define CKCON_PWMCKS        0x40u
#define CKCON_T1M           0x10u
#define CKCON_T0M           0x08u
#define CKCON_CLOEN         0x02u   /* system clock output on P1.1          */

/* SFRS - SFR Page Selection (0x91) [TA] */
#define SFRS_SFRPAGE        0x01u

/* CKSWT - Clock Switch (0x96) [TA] */
#define CKSWT_HIRCST        0x20u   /* HIRC stable (read only)              */
#define CKSWT_LIRCST        0x10u   /* LIRC stable (read only)              */
#define CKSWT_ECLKST        0x08u   /* ECLK stable (read only)              */
#define CKSWT_OSC_Pos       1u
#define CKSWT_OSC_Msk       0x06u   /* write only, read-back not reliable   */
#define CKSWT_OSC_HIRC      0x00u
#define CKSWT_OSC_ECLK      0x02u
#define CKSWT_OSC_LIRC      0x04u

/* CKEN - Clock Enable (0x97) [TA] */
#define CKEN_EXTEN_Msk      0xC0u
#define CKEN_EXTEN_XIN      0xC0u   /* 11 = external clock on XIN (P3.0)    */
#define CKEN_HIRCEN         0x20u
#define CKEN_CKSWTF         0x01u   /* clock switch fault (read only)       */

/* CHPCON - Chip Control (0x9F) [TA] */
#define CHPCON_SWRST        0x80u
#define CHPCON_IAPFF        0x40u
#define CHPCON_BS           0x02u   /* boot select: 1 = LDROM               */
#define CHPCON_IAPEN        0x01u

/* AUXR1 - Auxiliary Register 1 (0xA2) */
#define AUXR1_SWRF          0x80u   /* software reset flag                  */
#define AUXR1_RSTPINF       0x40u   /* external reset pin flag              */
#define AUXR1_HARDF         0x20u   /* hard fault reset flag                */
#define AUXR1_GF2           0x08u
#define AUXR1_UART0PX       0x04u
#define AUXR1_DPS           0x01u

/* BODCON0 - Brown-out Detection Control 0 (0xA3) [TA] */
#define BODCON0_BODEN       0x80u
#define BODCON0_BOV_Msk     0x30u
#define BODCON0_BOF         0x08u
#define BODCON0_BORST       0x04u
#define BODCON0_BORF        0x02u   /* brown-out reset flag                 */
#define BODCON0_BOS         0x01u

/* IAPTRG - IAP Trigger (0xA4) [TA] */
#define IAPTRG_IAPGO        0x01u

/* WDCON - Watchdog Control (0xAA) [TA] */
#define WDCON_WDTR          0x80u
#define WDCON_WDCLR         0x40u
#define WDCON_WDTF          0x20u
#define WDCON_WIDPD         0x10u
#define WDCON_WDTRF         0x08u   /* WDT reset flag                       */
#define WDCON_WDPS_Msk      0x07u

/* IAPCN - IAP command codes (0xAF), datasheet Table 21-1 */
#define IAPCN_CMD_READ_UID  0x04u   /* 96-bit UID / factory area read       */
#define IAPCN_CMD_READ_CID  0x0Bu   /* company ID read                      */
#define IAPCN_CMD_READ_DID  0x0Cu   /* device ID read                       */

/* ======================================================================== */
/*  Bit definitions - GPIO module                                           */
/* ======================================================================== */

/* P2S - P2.0 Setting and Timer0/1 Output Enable (0xB5, both pages) */
#define P2S_P20UP           0x80u   /* P2.0 pull-up (valid when RPD = 0)    */
#define P2S_T1OE            0x08u   /* owned by the Timer module            */
#define P2S_T0OE            0x04u   /* owned by the Timer module            */
#define P2S_P2S0            0x01u   /* P2.0 Schmitt trigger input           */

/* PICON - Pin Interrupt Control (0xE9) */
#define PICON_PIT67         0x80u   /* channels 6/7: 1 = edge, 0 = level    */
#define PICON_PIT45         0x40u   /* channels 4/5                         */
#define PICON_PIT3          0x20u
#define PICON_PIT2          0x10u
#define PICON_PIT1          0x08u
#define PICON_PIT0          0x04u
#define PICON_PIPS_Msk      0x03u   /* port routed to the 8 channels        */

/* ======================================================================== */
/*  Identification                                                          */
/* ======================================================================== */
#define N76E003_CID         0xDAu
#define N76E003_DID         0x3650u /* DID read: low byte 50h, high byte 36h */
#define N76S003_DID         0x5067u /* pin-compatible variant, other HIRC step */

/* ======================================================================== */
/*  Factory data in the UID area (IAP READ_UID)                             */
/* ======================================================================== */
/* 0x00..0x0B : 96-bit UID (datasheet 26.1)                                 */
/* 0x0C..0x0D : band-gap calibration (datasheet 18.1.4)                     */
/* 0x30..0x31 : factory RCTRIM0/RCTRIM1 for 16 MHz. Not documented in the   */
/*              datasheet; location cross-checked with the vendor reference */
/*              code. Used to restore the trim after a warm reset.          */
#define N76E003_UID_HIRC16_TRIM 0x30u

#endif /* N76E003_SFR_H */
