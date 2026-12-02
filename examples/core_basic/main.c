/**
 * @file    main.c
 * @brief   Core module test example (runs unchanged on N76E003 and MS51).
 *
 * Results are stored in the XRAM structure g_core_test. Inspect it with the
 * debugger (Nu-Link OCD):
 *   - g_core_test.done  == 0xA5   -> all steps executed
 *   - g_core_test.fail  == 0x0000 -> every check passed
 *   - each bit of fail identifies the failing step (TEST_xxx below)
 *
 * Optional hardware checks:
 *   - P1.1 (CLO) outputs FSYS while the clock tests run (P1.1 is set to
 *     push-pull with the GPIO module).
 *   - the main loop toggles g_core_test.heartbeat and the board LED every
 *     500 ms (1 Hz blink); measure the LED period to verify the delay
 *     calibration.
 */
#include "board.h"

#define TEST_INIT           0x0001u
#define TEST_CLK_16M        0x0002u
#define TEST_CLK_16M6       0x0004u
#define TEST_CLK_24M        0x0008u     /* MS51: OK, N76E003: UNSUPPORTED   */
#define TEST_CLK_LIRC       0x0010u
#define TEST_CLK_ECLK       0x0020u     /* UNSUPPORTED unless HAL_CFG_ECLK_HZ */
#define TEST_CLK_DIV        0x0040u
#define TEST_CLK_BADPARAM   0x0080u
#define TEST_CRITICAL       0x0100u
#define TEST_RESTORE_16M    0x0200u

typedef struct
{
    uint8_t  done;
    uint16_t fail;
    uint8_t  reset_cause;
    uint8_t  st_24m;            /* raw status of the 24 MHz request        */
    uint8_t  st_eclk;           /* raw status of the ECLK request          */
    uint32_t fsys_seen[4];      /* hal_core_clock_get_hz() samples         */
    uint16_t heartbeat;
} core_test_t;

HAL_XDATA core_test_t g_core_test;

static void check(bool ok, uint16_t id)
{
    if (!ok)
    {
        g_core_test.fail |= id;
    }
}

void main(void)
{
    hal_status_t   st;
    hal_critical_t cs1;
    hal_critical_t cs2;

    /* Read the reset cause before anything can modify the flags. */
    g_core_test.reset_cause = hal_core_reset_get_cause();
    hal_core_reset_clear_cause();

    check(board_init() == HAL_OK, TEST_INIT);
    check(hal_core_clock_get_hz() == 16000000UL, TEST_INIT);

    (void)hal_gpio_pin_config(HAL_GPIO_P11, HAL_GPIO_MODE_PUSH_PULL);  /* CLO */
    hal_core_clock_set_output(true);

    /* ---- HIRC 16.6 MHz ------------------------------------------------- */
    st = hal_core_clock_config(HAL_CORE_CLK_HIRC_16M6, 0u);
    check(st == HAL_OK, TEST_CLK_16M6);
    g_core_test.fsys_seen[0] = hal_core_clock_get_hz();
    hal_core_delay_ms(10);

    /* ---- HIRC 24 MHz: device dependent result -------------------------- */
    st = hal_core_clock_config(HAL_CORE_CLK_HIRC_24M, 0u);
    g_core_test.st_24m = (uint8_t)st;
    check((st == HAL_OK) || (st == HAL_UNSUPPORTED), TEST_CLK_24M);
    g_core_test.fsys_seen[1] = hal_core_clock_get_hz();
    hal_core_delay_ms(10);

    /* ---- LIRC and back ------------------------------------------------- */
    st = hal_core_clock_config(HAL_CORE_CLK_LIRC, 0u);
    check(st == HAL_OK, TEST_CLK_LIRC);
    check(hal_core_clock_get_source() == HAL_CORE_CLK_LIRC, TEST_CLK_LIRC);
    hal_core_delay_ms(2);

    st = hal_core_clock_config(HAL_CORE_CLK_HIRC_16M, 0u);
    check(st == HAL_OK, TEST_CLK_16M);

    /* ---- ECLK: UNSUPPORTED by default, TIMEOUT if no clock is fitted --- */
    st = hal_core_clock_config(HAL_CORE_CLK_ECLK, 0u);
    g_core_test.st_eclk = (uint8_t)st;
    check(st != HAL_ERROR, TEST_CLK_ECLK);
    check(hal_core_clock_get_source() != HAL_CORE_CLK_LIRC, TEST_CLK_ECLK);

    /* ---- divider: 16 MHz / (2*4) = 2 MHz ------------------------------- */
    st = hal_core_clock_config(HAL_CORE_CLK_HIRC_16M, 4u);
    check(st == HAL_OK, TEST_CLK_DIV);
    g_core_test.fsys_seen[2] = hal_core_clock_get_hz();
    check(g_core_test.fsys_seen[2] == 2000000UL, TEST_CLK_DIV);
    hal_core_delay_ms(5);

    /* ---- parameter validation ------------------------------------------ */
    st = hal_core_clock_config((hal_core_clk_src_t)99, 0u);
    check(st == HAL_INVALID_PARAM, TEST_CLK_BADPARAM);

    /* ---- nested critical sections -------------------------------------- */
    cs1 = hal_core_critical_enter();
    cs2 = hal_core_critical_enter();
    hal_core_critical_exit(cs2);
    hal_core_critical_exit(cs1);
    check(cs2 == 0u, TEST_CRITICAL);        /* inner level saw EA = 0      */

    /* ---- back to reset clock ------------------------------------------- */
    st = hal_core_clock_config(HAL_CORE_CLK_HIRC_16M, 0u);
    check(st == HAL_OK, TEST_RESTORE_16M);
    g_core_test.fsys_seen[3] = hal_core_clock_get_hz();
    hal_core_clock_set_output(false);

    g_core_test.done = 0xA5u;

    for (;;)
    {
        hal_core_delay_ms(500);
        g_core_test.heartbeat++;
        board_led_toggle();
    }
}
