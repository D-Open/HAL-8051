/**
 * @file    fake_sfr.c
 * @brief   Simulated SFRs for host tests (see fake_sfr.h).
 */
#include <string.h>
#include "fake_sfr.h"
#include "hal_def.h"

fake_sfr_t fsfr;

/* Staging byte of PORT_TA_WRITE (defined in port_core.c on the target). */
volatile uint8_t port_ta_val;

void fake_sfr_reset(void)
{
    memset(&fsfr, 0, sizeof(fsfr));
    fsfr.p[0]  = 0xFFu;
    fsfr.p[1]  = 0xFFu;
    fsfr.p[2]  = 0x00u;
    fsfr.p[3]  = 0x01u;
    fsfr.m1[0] = 0xFFu;             /* every pin INPUT after reset         */
    fsfr.m1[1] = 0xFFu;
    fsfr.m1[3] = 0x01u;
    fsfr.ea    = 1u;
    fsfr.hist_port = -1;
}

uint8_t *fake_page0(uint8_t *reg)
{
    if (fsfr.sfrs != 0u)
    {
        fsfr.page_errors++;
    }
    return reg;
}

uint8_t *fake_page1(uint8_t *reg)
{
    if (fsfr.sfrs != SFRS_SFRPAGE)
    {
        fsfr.page_errors++;
    }
    if (fsfr.ea != 0u)
    {
        fsfr.ea_errors++;
    }
    return reg;
}

uint8_t *fake_mode(int port, uint8_t *reg)
{
    if ((port == fsfr.hist_port) && (fsfr.hist_n < FAKE_HIST_MAX))
    {
        fsfr.hist_m1[fsfr.hist_n] = fsfr.m1[port];
        fsfr.hist_m2[fsfr.hist_n] = fsfr.m2[port];
        fsfr.hist_n++;
    }
    return fake_page0(reg);
}

uint8_t *fake_sfrs(void)
{
    if (fsfr.ea != 0u)
    {
        fsfr.ea_errors++;           /* SFRS is TA protected: EA must be 0  */
    }
    return &fsfr.sfrs;
}
