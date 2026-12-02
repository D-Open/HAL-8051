/**
 * @file    test_hal_gpio.c
 * @brief   Host tests of the GPIO module: HAL layer (src/hal_gpio.c) linked
 *          with the REAL shared port (port/common/port_gpio.c) running on
 *          simulated SFRs (fake/fake_sfr.h).
 *
 * Built once per device capability set and configuration - see Makefile.
 */
#include <stdio.h>
#include <stdlib.h>
#include "hal_core.h"
#include "hal_gpio.h"
#include "mock_port_core.h"
#include "fake/fake_sfr.h"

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

#if (HAL_CFG_PARAM_CHECK != 0)
#define EXPECT_PARAM(expr)  EXPECT_EQ((expr), HAL_INVALID_PARAM)
#else
#define EXPECT_PARAM(expr)  do { (void)(expr); } while (0)
#endif

static void setup(void)
{
    mock_reset();
    fake_sfr_reset();
    EXPECT_EQ(hal_core_init(), HAL_OK);
}

/* Port invariants after every API call: page 0, EA restored, no error. */
static void check_invariants(void)
{
    EXPECT_EQ(fsfr.sfrs, 0);
    EXPECT_EQ(fsfr.ea, 1);
    EXPECT_EQ(fsfr.page_errors, 0);
    EXPECT_EQ(fsfr.ea_errors, 0);
}

static hal_gpio_mode_t mode_of(int port, int bit)
{
    return (hal_gpio_mode_t)((((fsfr.m1[port] >> bit) & 1u) << 1) |
                             ((fsfr.m2[port] >> bit) & 1u));
}

/* ------------------------------------------------------------------------ */

static void test_invalid_pins(void)
{
    static const hal_gpio_pin_t bad[] = {
        HAL_GPIO_PIN(2u, 1u), HAL_GPIO_PIN(2u, 7u), HAL_GPIO_PIN(3u, 1u),
        HAL_GPIO_PIN(4u, 0u), 0xFFu
    };
    size_t i;

    setup();
    for (i = 0; i < sizeof(bad); i++)
    {
        EXPECT_EQ(hal_gpio_pin_config(bad[i], HAL_GPIO_MODE_QUASI), HAL_INVALID_PARAM);
        EXPECT_EQ(hal_gpio_pin_set_input(bad[i], HAL_GPIO_INPUT_SCHMITT), HAL_INVALID_PARAM);
        EXPECT_EQ(hal_gpio_pin_set_slew(bad[i], HAL_GPIO_SLEW_FAST), HAL_INVALID_PARAM);
        EXPECT_EQ(hal_gpio_pin_set_pull(bad[i], HAL_GPIO_PULL_NONE), HAL_INVALID_PARAM);
        EXPECT_EQ(hal_gpio_irq_config(bad[i], HAL_GPIO_IRQ_FALLING), HAL_INVALID_PARAM);
        EXPECT_EQ(hal_gpio_pin_read(bad[i]), HAL_GPIO_LOW);
        hal_gpio_pin_write(bad[i], HAL_GPIO_LOW);       /* ignored        */
        hal_gpio_pin_toggle(bad[i]);
    }
    EXPECT_EQ(hal_gpio_port_config((hal_gpio_port_t)4, 0x01u, HAL_GPIO_MODE_QUASI), HAL_INVALID_PARAM);
    EXPECT_EQ(hal_gpio_port_config((hal_gpio_port_t)200, 0x01u, HAL_GPIO_MODE_QUASI), HAL_INVALID_PARAM);
    EXPECT_EQ(hal_gpio_port_read((hal_gpio_port_t)4), 0);
    hal_gpio_port_write((hal_gpio_port_t)4, 0xFFu, 0x00u);
    hal_gpio_port_toggle((hal_gpio_port_t)250, 0xFFu);

    /* nothing was touched */
    EXPECT_EQ(fsfr.p[0], 0xFF);
    EXPECT_EQ(fsfr.p[1], 0xFF);
    EXPECT_EQ(fsfr.p[3], 0x01);
    EXPECT_EQ(fsfr.m1[1], 0xFF);
    EXPECT_EQ(fsfr.m2[1], 0x00);
    EXPECT_EQ(fsfr.pinen | fsfr.pipen | fsfr.picon, 0);
    check_invariants();

    /* argument checks (HAL_CFG_PARAM_CHECK = 1); with checks disabled the
     * calls must still be memory safe                                     */
    EXPECT_PARAM(hal_gpio_port_config(HAL_GPIO_PORT_1, 0x00u, HAL_GPIO_MODE_QUASI));
    EXPECT_PARAM(hal_gpio_port_config(HAL_GPIO_PORT_2, 0x02u, HAL_GPIO_MODE_INPUT));
    EXPECT_PARAM(hal_gpio_pin_config(HAL_GPIO_P10, (hal_gpio_mode_t)4));
    EXPECT_PARAM(hal_gpio_pin_set_pull(HAL_GPIO_P20, (hal_gpio_pull_t)3));
    EXPECT_PARAM(hal_gpio_irq_config(HAL_GPIO_P10, (hal_gpio_irq_trigger_t)6));
    hal_gpio_irq_config(HAL_GPIO_P10, HAL_GPIO_IRQ_DISABLE); /* (no-check) */
    check_invariants();
}

static void test_mode_encoding(void)
{
    hal_gpio_mode_t m;

    setup();
    for (m = HAL_GPIO_MODE_QUASI; m <= HAL_GPIO_MODE_OPEN_DRAIN; m++)
    {
        EXPECT_EQ(hal_gpio_pin_config(HAL_GPIO_P12, m), HAL_OK);
        EXPECT_EQ(mode_of(1, 2), m);
        EXPECT_EQ(fsfr.m1[1] & 0xFBu, 0xFB);            /* others INPUT   */
        EXPECT_EQ(fsfr.m2[1] & 0xFBu, 0x00);
    }
    /* table 7-1 */
    EXPECT_EQ(hal_gpio_pin_config(HAL_GPIO_P05, HAL_GPIO_MODE_PUSH_PULL), HAL_OK);
    EXPECT_EQ(fsfr.m1[0], 0xDF);
    EXPECT_EQ(fsfr.m2[0], 0x20);
    EXPECT_EQ(hal_gpio_port_config(HAL_GPIO_PORT_0, 0x0Fu, HAL_GPIO_MODE_QUASI), HAL_OK);
    EXPECT_EQ(fsfr.m1[0], 0xD0);
    EXPECT_EQ(fsfr.m2[0], 0x20);
    EXPECT_EQ(hal_gpio_pin_config(HAL_GPIO_P30, HAL_GPIO_MODE_OPEN_DRAIN), HAL_OK);
    EXPECT_EQ(fsfr.m1[3], 0x01);
    EXPECT_EQ(fsfr.m2[3], 0x01);
    check_invariants();
}

/* Drive strength: high side (PP 2, QUASI 1, else 0), low side (all but INPUT). */
static int drive_high(int m) { return (m == HAL_GPIO_MODE_PUSH_PULL) ? 2 : (m == HAL_GPIO_MODE_QUASI) ? 1 : 0; }
static int drive_low(int m)  { return (m == HAL_GPIO_MODE_INPUT) ? 0 : 1; }

static void test_mode_transitions_glitch_free(void)
{
    int from;
    int to;
    int k;

    for (from = 0; from < 4; from++)
    {
        for (to = 0; to < 4; to++)
        {
            setup();
            EXPECT_EQ(hal_gpio_pin_config(HAL_GPIO_P03, (hal_gpio_mode_t)from), HAL_OK);
            fsfr.hist_port = 0;
            fsfr.hist_n    = 0;
            EXPECT_EQ(hal_gpio_pin_config(HAL_GPIO_P03, (hal_gpio_mode_t)to), HAL_OK);
            fsfr.hist_port = -1;
            EXPECT_EQ(mode_of(0, 3), to);
            EXPECT(fsfr.hist_n >= 2);
            /* every state seen during the update (snapshot before each
             * register access) must not drive harder than old or new    */
            for (k = 0; k < fsfr.hist_n; k++)
            {
                int m = (((fsfr.hist_m1[k] >> 3) & 1) << 1) | ((fsfr.hist_m2[k] >> 3) & 1);
                int hi = drive_high(from) > drive_high(to) ? drive_high(from) : drive_high(to);
                int lo = drive_low(from) > drive_low(to) ? drive_low(from) : drive_low(to);
                if ((drive_high(m) > hi) || (drive_low(m) > lo))
                {
                    printf("  glitch %d -> %d via %d\n", from, to, m);
                }
                EXPECT(drive_high(m) <= hi);
                EXPECT(drive_low(m) <= lo);
            }
        }
    }
}

static void test_capabilities(void)
{
    setup();
    /* P2.0: input only, Schmitt + pull-up, no slew */
    EXPECT_EQ(hal_gpio_pin_config(HAL_GPIO_P20, HAL_GPIO_MODE_PUSH_PULL), HAL_UNSUPPORTED);
    EXPECT_EQ(hal_gpio_pin_config(HAL_GPIO_P20, HAL_GPIO_MODE_QUASI), HAL_UNSUPPORTED);
    EXPECT_EQ(hal_gpio_pin_config(HAL_GPIO_P20, HAL_GPIO_MODE_INPUT), HAL_OK);
    EXPECT_EQ(hal_gpio_pin_set_slew(HAL_GPIO_P20, HAL_GPIO_SLEW_FAST), HAL_UNSUPPORTED);
    EXPECT_EQ(hal_gpio_port_config(HAL_GPIO_PORT_1, 0xFFu, HAL_GPIO_MODE_PUSH_PULL), HAL_OK);

    fsfr.p2s = P2S_T0OE | P2S_T1OE;             /* owned by Timer module  */
    EXPECT_EQ(hal_gpio_pin_set_input(HAL_GPIO_P20, HAL_GPIO_INPUT_SCHMITT), HAL_OK);
    EXPECT_EQ(fsfr.p2s, P2S_T0OE | P2S_T1OE | P2S_P2S0);
    EXPECT_EQ(hal_gpio_pin_set_pull(HAL_GPIO_P20, HAL_GPIO_PULL_UP), HAL_OK);
    EXPECT_EQ(fsfr.p2s, P2S_T0OE | P2S_T1OE | P2S_P2S0 | P2S_P20UP);
    EXPECT_EQ(hal_gpio_pin_set_pull(HAL_GPIO_P20, HAL_GPIO_PULL_DOWN), HAL_UNSUPPORTED);
    EXPECT_EQ(hal_gpio_pin_set_pull(HAL_GPIO_P20, HAL_GPIO_PULL_NONE), HAL_OK);
    EXPECT_EQ(fsfr.p2s, P2S_T0OE | P2S_T1OE | P2S_P2S0);
    EXPECT_EQ(hal_gpio_pin_set_input(HAL_GPIO_P20, HAL_GPIO_INPUT_TTL), HAL_OK);
    EXPECT_EQ(fsfr.p2s, P2S_T0OE | P2S_T1OE);

    /* no pull resistor on the other pins of these devices */
    EXPECT_EQ(hal_gpio_pin_set_pull(HAL_GPIO_P10, HAL_GPIO_PULL_UP), HAL_UNSUPPORTED);
    EXPECT_EQ(hal_gpio_pin_set_pull(HAL_GPIO_P10, HAL_GPIO_PULL_DOWN), HAL_UNSUPPORTED);
    EXPECT_EQ(hal_gpio_pin_set_pull(HAL_GPIO_P10, HAL_GPIO_PULL_NONE), HAL_OK);
    check_invariants();
}

static void test_input_type_and_slew(void)
{
    setup();
    EXPECT_EQ(hal_gpio_pin_set_input(HAL_GPIO_P05, HAL_GPIO_INPUT_SCHMITT), HAL_OK);
    EXPECT_EQ(fsfr.s[0], 0x20);
    check_invariants();
    EXPECT_EQ(hal_gpio_pin_set_input(HAL_GPIO_P17, HAL_GPIO_INPUT_SCHMITT), HAL_OK);
    EXPECT_EQ(hal_gpio_pin_set_input(HAL_GPIO_P30, HAL_GPIO_INPUT_SCHMITT), HAL_OK);
    EXPECT_EQ(fsfr.s[1], 0x80);
    EXPECT_EQ(fsfr.s[3], 0x01);
    EXPECT_EQ(hal_gpio_pin_set_input(HAL_GPIO_P05, HAL_GPIO_INPUT_TTL), HAL_OK);
    EXPECT_EQ(fsfr.s[0], 0x00);

    EXPECT_EQ(hal_gpio_pin_set_slew(HAL_GPIO_P11, HAL_GPIO_SLEW_FAST), HAL_OK);
    EXPECT_EQ(hal_gpio_pin_set_slew(HAL_GPIO_P00, HAL_GPIO_SLEW_FAST), HAL_OK);
    EXPECT_EQ(hal_gpio_pin_set_slew(HAL_GPIO_P30, HAL_GPIO_SLEW_FAST), HAL_OK);
    EXPECT_EQ(fsfr.sr[1], 0x02);
    EXPECT_EQ(fsfr.sr[0], 0x01);
    EXPECT_EQ(fsfr.sr[3], 0x01);
    EXPECT_EQ(hal_gpio_pin_set_slew(HAL_GPIO_P11, HAL_GPIO_SLEW_NORMAL), HAL_OK);
    EXPECT_EQ(fsfr.sr[1], 0x00);
    check_invariants();

    /* called inside a critical section: EA must stay 0 afterwards */
    fsfr.ea = 0u;
    EXPECT_EQ(hal_gpio_pin_set_slew(HAL_GPIO_P12, HAL_GPIO_SLEW_FAST), HAL_OK);
    EXPECT_EQ(fsfr.ea, 0);
    EXPECT_EQ(fsfr.sfrs, 0);
    fsfr.ea = 1u;
    check_invariants();
}

static void test_data(void)
{
    setup();
    hal_gpio_pin_write(HAL_GPIO_P12, HAL_GPIO_LOW);
    EXPECT_EQ(fsfr.p[1], 0xFB);
    EXPECT_EQ(hal_gpio_pin_read(HAL_GPIO_P12), HAL_GPIO_LOW);
    EXPECT_EQ(hal_gpio_pin_read(HAL_GPIO_P13), HAL_GPIO_HIGH);
    hal_gpio_pin_toggle(HAL_GPIO_P12);
    EXPECT_EQ(fsfr.p[1], 0xFF);
    hal_gpio_pin_toggle(HAL_GPIO_P12);
    hal_gpio_pin_write(HAL_GPIO_P12, HAL_GPIO_HIGH);
    EXPECT_EQ(fsfr.p[1], 0xFF);

    hal_gpio_port_write(HAL_GPIO_PORT_0, 0x0Fu, 0x05u);
    EXPECT_EQ(fsfr.p[0], 0xF5);
    hal_gpio_port_write(HAL_GPIO_PORT_0, 0xF0u, 0x00u);
    EXPECT_EQ(fsfr.p[0], 0x05);
    hal_gpio_port_write(HAL_GPIO_PORT_0, 0xFFu, 0xA0u);
    EXPECT_EQ(fsfr.p[0], 0xA0);
    EXPECT_EQ(hal_gpio_port_read(HAL_GPIO_PORT_0), 0xA0);
    hal_gpio_port_toggle(HAL_GPIO_PORT_0, 0x81u);
    EXPECT_EQ(fsfr.p[0], 0x21);

    /* P3 has one pin, P2 is read only */
    hal_gpio_port_write(HAL_GPIO_PORT_3, 0xFFu, 0x00u);
    EXPECT_EQ(fsfr.p[3], 0x00);
    hal_gpio_port_toggle(HAL_GPIO_PORT_3, 0xFFu);
    EXPECT_EQ(fsfr.p[3], 0x01);
    fsfr.p[2] = 0xFFu;                          /* unused bits never set  */
    EXPECT_EQ(hal_gpio_port_read(HAL_GPIO_PORT_2), 0x01);
    EXPECT_EQ(hal_gpio_pin_read(HAL_GPIO_P20), HAL_GPIO_HIGH);
    hal_gpio_pin_write(HAL_GPIO_P20, HAL_GPIO_LOW);
    hal_gpio_port_write(HAL_GPIO_PORT_2, 0xFFu, 0x00u);
    EXPECT_EQ(fsfr.p[2], 0xFF);                 /* untouched              */
    check_invariants();
}

static void test_eclk_owns_p30(void)
{
#if (HAL_CFG_ECLK_HZ >= PORT_CFG_ECLK_MIN_HZ) && (HAL_CFG_ECLK_HZ <= PORT_CFG_ECLK_MAX_HZ) && (HAL_CFG_ECLK_HZ > 0)
    setup();
    EXPECT_EQ(hal_core_clock_config(HAL_CORE_CLK_ECLK, 0u), HAL_OK);
    EXPECT_EQ(hal_gpio_pin_config(HAL_GPIO_P30, HAL_GPIO_MODE_PUSH_PULL), HAL_BUSY);
    EXPECT_EQ(hal_gpio_port_config(HAL_GPIO_PORT_3, 0x01u, HAL_GPIO_MODE_QUASI), HAL_BUSY);
    EXPECT_EQ(hal_gpio_pin_set_input(HAL_GPIO_P30, HAL_GPIO_INPUT_SCHMITT), HAL_BUSY);
    EXPECT_EQ(hal_gpio_pin_set_slew(HAL_GPIO_P30, HAL_GPIO_SLEW_FAST), HAL_BUSY);
    EXPECT_EQ(fsfr.m1[3], 0x01);
    EXPECT_EQ(fsfr.m2[3], 0x00);
    EXPECT_EQ(hal_gpio_pin_config(HAL_GPIO_P10, HAL_GPIO_MODE_PUSH_PULL), HAL_OK);
    EXPECT_EQ(hal_core_clock_config(HAL_CORE_CLK_HIRC_16M, 0u), HAL_OK);
    EXPECT_EQ(hal_gpio_pin_config(HAL_GPIO_P30, HAL_GPIO_MODE_PUSH_PULL), HAL_OK);
    check_invariants();
#else
    setup();
    EXPECT_EQ(hal_gpio_pin_config(HAL_GPIO_P30, HAL_GPIO_MODE_PUSH_PULL), HAL_OK);
#endif
}

static void test_irq(void)
{
    setup();
    /* P1.4 falling: port 1, PIT45 = edge, negative polarity */
    fsfr.pif = 0x10u;                           /* stale flag             */
    EXPECT_EQ(hal_gpio_irq_config(HAL_GPIO_P14, HAL_GPIO_IRQ_FALLING), HAL_OK);
    EXPECT_EQ(fsfr.picon & PICON_PIPS_Msk, 1);
    EXPECT_EQ(fsfr.picon & PICON_PIT45, PICON_PIT45);
    EXPECT_EQ(fsfr.pinen, 0x10);
    EXPECT_EQ(fsfr.pipen, 0x00);
    EXPECT_EQ(fsfr.pif, 0x00);

    /* pair 4/5 shares the type: level on P1.5 refused, edge accepted */
    EXPECT_EQ(hal_gpio_irq_config(HAL_GPIO_P15, HAL_GPIO_IRQ_LOW_LEVEL), HAL_BUSY);
    EXPECT_EQ(hal_gpio_irq_config(HAL_GPIO_P15, HAL_GPIO_IRQ_RISING), HAL_OK);
    EXPECT_EQ(fsfr.pipen, 0x20);
    EXPECT_EQ(fsfr.pinen, 0x10);
    /* re-configure an enabled channel in place */
    EXPECT_EQ(hal_gpio_irq_config(HAL_GPIO_P14, HAL_GPIO_IRQ_BOTH_EDGES), HAL_OK);
    EXPECT_EQ(fsfr.pinen, 0x10);
    EXPECT_EQ(fsfr.pipen, 0x30);
    /* P1.3 level is independent (own PIT3) */
    EXPECT_EQ(hal_gpio_irq_config(HAL_GPIO_P13, HAL_GPIO_IRQ_HIGH_LEVEL), HAL_OK);
    EXPECT_EQ(fsfr.picon & PICON_PIT3, 0);
    EXPECT_EQ(fsfr.pipen, 0x38);

    /* other port while port 1 owns the channels */
    EXPECT_EQ(hal_gpio_irq_config(HAL_GPIO_P01, HAL_GPIO_IRQ_FALLING), HAL_BUSY);
    EXPECT_EQ(hal_gpio_irq_config(HAL_GPIO_P30, HAL_GPIO_IRQ_FALLING), HAL_BUSY);
    /* disabling a channel of another port is a no-op */
    EXPECT_EQ(hal_gpio_irq_config(HAL_GPIO_P04, HAL_GPIO_IRQ_DISABLE), HAL_OK);
    EXPECT_EQ(fsfr.pinen | fsfr.pipen, 0x38);

    /* flags */
    fsfr.pif = 0x31u;
    EXPECT_EQ(hal_gpio_irq_get_flags(), 0x31);
    hal_gpio_irq_clear_flags(0x10u);
    EXPECT_EQ(fsfr.pif, 0x21);
    hal_gpio_irq_clear_flags(0x00u);
    EXPECT_EQ(fsfr.pif, 0x21);
    fsfr.pif = 0u;

    /* release port 1 -> port 0 */
    EXPECT_EQ(hal_gpio_irq_config(HAL_GPIO_P14, HAL_GPIO_IRQ_DISABLE), HAL_OK);
    EXPECT_EQ(hal_gpio_irq_config(HAL_GPIO_P15, HAL_GPIO_IRQ_DISABLE), HAL_OK);
    EXPECT_EQ(hal_gpio_irq_config(HAL_GPIO_P13, HAL_GPIO_IRQ_DISABLE), HAL_OK);
    EXPECT_EQ(fsfr.pinen | fsfr.pipen, 0);
    EXPECT_EQ(hal_gpio_irq_config(HAL_GPIO_P06, HAL_GPIO_IRQ_HIGH_LEVEL), HAL_OK);
    EXPECT_EQ(fsfr.picon & PICON_PIPS_Msk, 0);
    EXPECT_EQ(fsfr.picon & PICON_PIT67, 0);
    EXPECT_EQ(hal_gpio_irq_config(HAL_GPIO_P07, HAL_GPIO_IRQ_FALLING), HAL_BUSY);
    EXPECT_EQ(hal_gpio_irq_config(HAL_GPIO_P06, HAL_GPIO_IRQ_DISABLE), HAL_OK);
    EXPECT_EQ(hal_gpio_irq_config(HAL_GPIO_P07, HAL_GPIO_IRQ_FALLING), HAL_OK);
    EXPECT_EQ(fsfr.picon & PICON_PIT67, PICON_PIT67);
    EXPECT_EQ(fsfr.pinen, 0x80);
    EXPECT_EQ(hal_gpio_irq_config(HAL_GPIO_P00, HAL_GPIO_IRQ_RISING), HAL_OK);
    EXPECT_EQ(fsfr.picon & PICON_PIT0, PICON_PIT0);
    EXPECT_EQ(hal_gpio_irq_config(HAL_GPIO_P07, HAL_GPIO_IRQ_DISABLE), HAL_OK);

    /* the same channel moves to another port: P0.0 -> P3.0 */
    EXPECT_EQ(hal_gpio_irq_config(HAL_GPIO_P30, HAL_GPIO_IRQ_LOW_LEVEL), HAL_OK);
    EXPECT_EQ(fsfr.picon & PICON_PIPS_Msk, 3);
    EXPECT_EQ(fsfr.picon & PICON_PIT0, 0);
    EXPECT_EQ(fsfr.pinen, 0x01);
    EXPECT_EQ(fsfr.pipen, 0x00);
    /* P2.0 uses channel 0 of port 2 */
    EXPECT_EQ(hal_gpio_irq_config(HAL_GPIO_P30, HAL_GPIO_IRQ_DISABLE), HAL_OK);
    EXPECT_EQ(hal_gpio_irq_config(HAL_GPIO_P20, HAL_GPIO_IRQ_FALLING), HAL_OK);
    EXPECT_EQ(fsfr.picon & PICON_PIPS_Msk, 2);
    EXPECT_EQ(hal_gpio_irq_config(HAL_GPIO_P20, HAL_GPIO_IRQ_DISABLE), HAL_OK);
    EXPECT_EQ(fsfr.pinen | fsfr.pipen, 0);
    check_invariants();
}

int main(void)
{
    printf("test_hal_gpio [%s caps, ECLK=%lu Hz, PARAM_CHECK=%d]\n",
           PORT_CFG_HAS_HIRC_24M ? "ms51" : "n76e003",
           (unsigned long)HAL_CFG_ECLK_HZ, HAL_CFG_PARAM_CHECK);

    test_invalid_pins();
    test_mode_encoding();
    test_mode_transitions_glitch_free();
    test_capabilities();
    test_input_type_and_slew();
    test_data();
    test_eclk_owns_p30();
    test_irq();

    printf("  %d checks, %d failed\n", g_run, g_fail);
    return g_fail ? EXIT_FAILURE : EXIT_SUCCESS;
}
