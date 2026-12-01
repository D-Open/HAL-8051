/**
 * @file    test_delay_loops.c
 * @brief   uCsim (s51) test of the hand-written port_core_delay_loops().
 *
 * s51 simulates a classic 12T 8051, so absolute timing differs from the 1T
 * Nuvoton core, but the *instruction sequence* is identical. Timer0 counts
 * machine cycles; tests/sim/run_sim.py converts the counts back into the
 * number of inner DJNZ iterations and checks it equals the requested count
 * for every boundary case of the 16-bit decomposition.
 *
 * Results: XRAM 0x0100.. = { uint16 n, uint16 cycles } x CASES, then 0x5A5A.
 */
#include "port_core.h"

/* standard 8051 timer SFRs (s51 "8051" CPU) */
__sfr  __at(0x88) TCON_;
__sfr  __at(0x89) TMOD_;
__sfr  __at(0x8A) TL0_;
__sfr  __at(0x8C) TH0_;
__sbit __at(0x8C) TR0_;

static const uint16_t __code cases[] = {
    0u, 1u, 2u, 255u, 256u, 257u, 511u, 512u, 513u, 1000u, 0x1234u, 0x7F00u
};
#define N_CASES (sizeof(cases) / sizeof(cases[0]))

__xdata __at(0x0100) uint16_t result[N_CASES * 2u + 1u];

/* run_sim.py sets a breakpoint here */
void sim_end(void)
{
    for (;;)
    {
    }
}

void main(void)
{
    uint8_t i;

    TMOD_ = 0x01u;                          /* Timer0 mode 1, 16-bit       */
    for (i = 0u; i < N_CASES; i++)
    {
        TR0_ = 0;
        TL0_ = 0u;
        TH0_ = 0u;
        TR0_ = 1;
        port_core_delay_loops(cases[i]);
        TR0_ = 0;
        result[2u * i]      = cases[i];
        result[2u * i + 1u] = ((uint16_t)TH0_ << 8) | TL0_;
    }
    result[N_CASES * 2u] = 0x5A5Au;

    sim_end();
}
