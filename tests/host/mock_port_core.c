/**
 * @file    mock_port_core.c
 * @brief   Recording mock of port_core.h for host unit tests of hal_core.c.
 */
#include "mock_port_core.h"

mock_port_core_t mock;

void mock_reset(void)
{
    memset(&mock, 0, sizeof(mock));
    mock.init_ret  = HAL_OK;
    mock.clock_ret = HAL_OK;
    mock.ea        = 1u;
}

hal_status_t port_core_init(void)
{
    mock.init_calls++;
    return mock.init_ret;
}

hal_status_t port_core_clock_config(hal_core_clk_src_t src, uint8_t ckdiv)
{
    mock.clock_calls++;
    mock.last_src   = src;
    mock.last_ckdiv = ckdiv;
    return mock.clock_ret;
}

void port_core_clock_set_output(bool enable)
{
    mock.clo = enable;
}

hal_critical_t port_core_critical_enter(void)
{
    hal_critical_t s = mock.ea;
    mock.ea = 0u;
    return s;
}

void port_core_critical_exit(hal_critical_t state)
{
    if (state != 0u)
    {
        mock.ea = 1u;
    }
}

void port_core_delay_loops(uint16_t loops)
{
    mock.delay_calls++;
    mock.delay_loops_total += loops;
    if (loops != 0u)
    {
        mock.delay_cycles_total += (unsigned long)PORT_CFG_DELAY_LOOP_CYCLES *
                                   ((unsigned long)loops + loops / 256u + 1u);
    }
}

uint8_t port_core_reset_get_cause(void)
{
    return mock.reset_cause;
}

void port_core_reset_clear_cause(void)
{
    mock.reset_cause = 0u;
}

void port_core_reset_software(hal_core_boot_t target)
{
    mock.sw_reset_calls++;
    mock.sw_reset_target = target;
}

void port_core_power_idle(void)
{
    mock.idle_calls++;
}

void port_core_power_down(void)
{
    mock.pd_calls++;
}
