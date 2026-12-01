/**
 * @file    test_hal_core.c
 * @brief   Host unit tests of the device-independent HAL Core layer.
 *
 * Built once per device capability set (port/<device>/port_cfg.h) and per
 * ECLK configuration - see tests/host/Makefile.
 */
#include <stdio.h>
#include <stdlib.h>
#include "hal_core.h"
#include "mock_port_core.h"

static int g_fail;
static int g_run;

#define EXPECT(cond)                                                        \
    do {                                                                    \
        g_run++;                                                            \
        if (!(cond)) {                                                      \
            g_fail++;                                                       \
            printf("  FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);        \
        }                                                                   \
    } while (0)

#define EXPECT_EQ(a, b)                                                     \
    do {                                                                    \
        long long va_ = (long long)(a), vb_ = (long long)(b);               \
        g_run++;                                                            \
        if (va_ != vb_) {                                                   \
            g_fail++;                                                       \
            printf("  FAIL %s:%d: %s == %lld, expected %lld\n",             \
                   __FILE__, __LINE__, #a, va_, vb_);                       \
        }                                                                   \
    } while (0)

static void setup(void)
{
    mock_reset();
    EXPECT_EQ(hal_core_init(), HAL_OK);
}

/* Per-call overheads assumed by hal_core.c (small model, SDCC 4.5.0) */
#define OVH_MS      74.0
#define OVH_256US   62.0
#define OVH_REM     136.0

static double clocks_to_us(double clocks)
{
    return clocks * 1e6 / (double)hal_core_clock_get_hz();
}

/* Simulated duration of hal_core_delay_ms(ms) in us */
static double sim_delay_ms(uint16_t ms)
{
    mock.delay_cycles_total = 0;
    mock.delay_calls = 0;
    hal_core_delay_ms(ms);
    return clocks_to_us((double)mock.delay_cycles_total + OVH_MS * mock.delay_calls);
}

/* Simulated duration of hal_core_delay_us(us) in us */
static double sim_delay_us(uint16_t us)
{
    mock.delay_cycles_total = 0;
    hal_core_delay_us(us);
    return clocks_to_us((double)mock.delay_cycles_total + OVH_REM + OVH_256US * (us >> 8));
}

/* ------------------------------------------------------------------------ */

static void test_init(void)
{
    setup();
    EXPECT_EQ(mock.init_calls, 1);
    EXPECT_EQ(hal_core_clock_get_hz(), 16000000UL);
    EXPECT_EQ(hal_core_clock_get_source(), HAL_CORE_CLK_HIRC_16M);

    mock_reset();
    mock.init_ret = HAL_TIMEOUT;
    EXPECT_EQ(hal_core_init(), HAL_TIMEOUT);
}

static void test_clock_param_check(void)
{
    setup();
    EXPECT_EQ(hal_core_clock_config((hal_core_clk_src_t)5, 0), HAL_INVALID_PARAM);
    EXPECT_EQ(hal_core_clock_config((hal_core_clk_src_t)0xFF, 0), HAL_INVALID_PARAM);
    EXPECT_EQ(mock.clock_calls, 0);
    EXPECT_EQ(hal_core_clock_get_hz(), 16000000UL);
}

static void test_clock_hirc(void)
{
    setup();
    EXPECT_EQ(hal_core_clock_config(HAL_CORE_CLK_HIRC_16M6, 0), HAL_OK);
    EXPECT_EQ(mock.last_src, HAL_CORE_CLK_HIRC_16M6);
    EXPECT_EQ(hal_core_clock_get_hz(), 16600000UL);

#if PORT_CFG_HAS_HIRC_24M
    EXPECT_EQ(hal_core_clock_config(HAL_CORE_CLK_HIRC_24M, 0), HAL_OK);
    EXPECT_EQ(hal_core_clock_get_hz(), 24000000UL);
#else
    mock.clock_calls = 0;
    EXPECT_EQ(hal_core_clock_config(HAL_CORE_CLK_HIRC_24M, 0), HAL_UNSUPPORTED);
    EXPECT_EQ(mock.clock_calls, 0);              /* port not touched       */
    EXPECT_EQ(hal_core_clock_get_hz(), 16600000UL);
#endif
}

static void test_clock_divider(void)
{
    setup();
    EXPECT_EQ(hal_core_clock_config(HAL_CORE_CLK_HIRC_16M, 1), HAL_OK);
    EXPECT_EQ(hal_core_clock_get_hz(), 8000000UL);
    EXPECT_EQ(mock.last_ckdiv, 1);
    EXPECT_EQ(hal_core_clock_config(HAL_CORE_CLK_HIRC_16M, 255), HAL_OK);
    EXPECT_EQ(hal_core_clock_get_hz(), 16000000UL / 510UL);
    EXPECT_EQ(hal_core_clock_config(HAL_CORE_CLK_LIRC, 0), HAL_OK);
    EXPECT_EQ(hal_core_clock_get_hz(), 10000UL);
    EXPECT_EQ(hal_core_clock_get_source(), HAL_CORE_CLK_LIRC);
}

static void test_clock_port_failure_keeps_state(void)
{
    setup();
    mock.clock_ret = HAL_TIMEOUT;
    EXPECT_EQ(hal_core_clock_config(HAL_CORE_CLK_LIRC, 0), HAL_TIMEOUT);
    EXPECT_EQ(hal_core_clock_get_hz(), 16000000UL);
    EXPECT_EQ(hal_core_clock_get_source(), HAL_CORE_CLK_HIRC_16M);
}

static void test_clock_eclk(void)
{
    setup();
#if (HAL_CFG_ECLK_HZ == 0)
    EXPECT_EQ(hal_core_clock_config(HAL_CORE_CLK_ECLK, 0), HAL_UNSUPPORTED);
#elif (HAL_CFG_ECLK_HZ < PORT_CFG_ECLK_MIN_HZ) || (HAL_CFG_ECLK_HZ > PORT_CFG_ECLK_MAX_HZ)
    EXPECT_EQ(hal_core_clock_config(HAL_CORE_CLK_ECLK, 0), HAL_UNSUPPORTED);
    EXPECT_EQ(mock.clock_calls, 0);
#else
    EXPECT_EQ(hal_core_clock_config(HAL_CORE_CLK_ECLK, 0), HAL_OK);
    EXPECT_EQ(hal_core_clock_get_hz(), HAL_CFG_ECLK_HZ);
    EXPECT_EQ(hal_core_clock_config(HAL_CORE_CLK_ECLK, 2), HAL_OK);
    EXPECT_EQ(hal_core_clock_get_hz(), HAL_CFG_ECLK_HZ / 4UL);
#endif
}

static void test_delay_ms_calibration(void)
{
    static const hal_core_clk_src_t srcs[] = {
        HAL_CORE_CLK_HIRC_16M, HAL_CORE_CLK_HIRC_16M6, HAL_CORE_CLK_HIRC_24M,
        HAL_CORE_CLK_ECLK
    };
    static const uint8_t divs[] = { 0, 1, 4 };
    unsigned i, d;

    for (i = 0; i < sizeof(srcs) / sizeof(srcs[0]); i++)
    {
        for (d = 0; d < sizeof(divs); d++)
        {
            double t;
            setup();
            if (hal_core_clock_config(srcs[i], divs[d]) != HAL_OK)
            {
                continue;                        /* not on this device     */
            }
            t = sim_delay_ms(100);
            EXPECT_EQ(mock.delay_calls, 100);
            /* at least the requested time, at most +0.5 % */
            EXPECT(t >= 100000.0 * 0.999 && t <= 100000.0 * 1.005);
            if (!(t >= 100000.0 * 0.999 && t <= 100000.0 * 1.005))
            {
                printf("    src=%u div=%u fsys=%lu: 100 ms -> %.1f us\n", srcs[i],
                       divs[d], (unsigned long)hal_core_clock_get_hz(), t);
            }
        }
    }

    setup();
    mock.delay_calls = 0;
    hal_core_delay_ms(0);
    EXPECT_EQ(mock.delay_calls, 0);
}

static void test_delay_us_calibration(void)
{
    static const unsigned us_cases[] = { 1, 5, 10, 20, 100, 255, 256, 257, 1000, 4095, 65535 };
    static const hal_core_clk_src_t srcs[] = {
        HAL_CORE_CLK_HIRC_16M, HAL_CORE_CLK_HIRC_16M6, HAL_CORE_CLK_HIRC_24M
    };
    unsigned i, k;

    for (k = 0; k < sizeof(srcs) / sizeof(srcs[0]); k++)
    {
        setup();
        if (hal_core_clock_config(srcs[k], 0) != HAL_OK)
        {
            continue;
        }
        for (i = 0; i < sizeof(us_cases) / sizeof(us_cases[0]); i++)
        {
            double want = (double)us_cases[i];
            double t = sim_delay_us((uint16_t)us_cases[i]);
            /* never shorter than requested (- 0.5 us rounding),
             * at most +1 % plus the fixed minimum cost (~9 us at 16 MHz)  */
            int ok = (t >= want - 0.5) && (t <= want * 1.01 + clocks_to_us(OVH_REM + 8.0));
            EXPECT(ok);
            if (!ok)
            {
                printf("    fsys=%lu: delay_us(%u) -> %.2f us\n",
                       (unsigned long)hal_core_clock_get_hz(), us_cases[i], t);
            }
        }
    }

    setup();
    mock.delay_calls = 0;
    hal_core_delay_us(0);
    EXPECT_EQ(mock.delay_calls, 0);

    /* LIRC: resolution far coarser than 1 us -> no loop, must not hang    */
    EXPECT_EQ(hal_core_clock_config(HAL_CORE_CLK_LIRC, 0), HAL_OK);
    mock.delay_loops_total = 0;
    hal_core_delay_us(1000);
    EXPECT_EQ(mock.delay_loops_total, 0);
    hal_core_delay_ms(1);
    EXPECT_EQ(mock.delay_loops_total, 0);
}

static void test_critical_nesting(void)
{
    hal_critical_t a, b;

    setup();
    a = hal_core_critical_enter();
    b = hal_core_critical_enter();
    EXPECT_EQ(a, 1);
    EXPECT_EQ(b, 0);
    EXPECT_EQ(mock.ea, 0);
    hal_core_critical_exit(b);
    EXPECT_EQ(mock.ea, 0);                       /* inner exit keeps off   */
    hal_core_critical_exit(a);
    EXPECT_EQ(mock.ea, 1);
}

static void test_reset_and_power(void)
{
    setup();
    mock.reset_cause = HAL_CORE_RESET_WDT | HAL_CORE_RESET_PIN;
    EXPECT_EQ(hal_core_reset_get_cause(), HAL_CORE_RESET_WDT | HAL_CORE_RESET_PIN);
    hal_core_reset_clear_cause();
    EXPECT_EQ(hal_core_reset_get_cause(), 0);

    hal_core_reset_software(HAL_CORE_BOOT_LDROM);
    EXPECT_EQ(mock.sw_reset_target, HAL_CORE_BOOT_LDROM);

    hal_core_power_idle();
    hal_core_power_down();
    EXPECT_EQ(mock.idle_calls, 1);
    EXPECT_EQ(mock.pd_calls, 1);

    hal_core_clock_set_output(true);
    EXPECT(mock.clo);
}

int main(void)
{
    printf("test_hal_core [%s, ECLK=%lu Hz]\n",
           PORT_CFG_HAS_HIRC_24M ? "ms51 caps" : "n76e003 caps",
           (unsigned long)HAL_CFG_ECLK_HZ);

    test_init();
    test_clock_param_check();
    test_clock_hirc();
    test_clock_divider();
    test_clock_port_failure_keeps_state();
    test_clock_eclk();
    test_delay_ms_calibration();
    test_delay_us_calibration();
    test_critical_nesting();
    test_reset_and_power();

    printf("  %d checks, %d failed\n", g_run, g_fail);
    return g_fail ? EXIT_FAILURE : EXIT_SUCCESS;
}
