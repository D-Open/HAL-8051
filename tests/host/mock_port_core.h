#ifndef MOCK_PORT_CORE_H
#define MOCK_PORT_CORE_H

#include <string.h>
#include "port_core.h"

typedef struct
{
    hal_status_t       init_ret;
    hal_status_t       clock_ret;
    unsigned           init_calls;
    unsigned           clock_calls;
    hal_core_clk_src_t last_src;
    uint8_t            last_ckdiv;
    bool               clo;
    uint8_t            ea;
    unsigned long      delay_calls;
    unsigned long      delay_loops_total;
    unsigned long      delay_cycles_total; /* inner + outer DJNZ clocks */
    uint8_t            reset_cause;
    unsigned           sw_reset_calls;
    hal_core_boot_t    sw_reset_target;
    unsigned           idle_calls;
    unsigned           pd_calls;
} mock_port_core_t;

extern mock_port_core_t mock;

void mock_reset(void);

#endif
