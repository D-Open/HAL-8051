/**
 * @file    main.c
 * @brief   GPIO module test example (runs unchanged on N76E003 and MS51).
 *
 * Hardware: LED on BOARD_LED_PIN, key on BOARD_KEY_PIN (board_config.h).
 * Build:    make EXAMPLE=gpio_basic DEVICE=n76e003|ms51
 *
 * Results are stored in the XRAM structure g_gpio_test (inspect with the
 * Nu-Link debugger) and shown on the LED:
 *   - g_gpio_test.done == 0xA5   -> all steps executed
 *   - g_gpio_test.fail == 0x0000 -> every check passed (bit = TEST_xxx)
 *   - LED blinks every 500 ms when all checks passed, every 100 ms when a
 *     check failed; it stays on while the key is pressed.
 *   - g_gpio_test.presses counts key presses detected by the pin-interrupt
 *     edge flag (polled; the interrupt request belongs to module 4).
 *   - P1.1 outputs FSYS (CLO), measure 16 MHz with a scope / counter.
 */
#include "board.h"

#define TEST_BOARD          0x0001u
#define TEST_PARAM          0x0002u
#define TEST_CAPS           0x0004u
#define TEST_PIN_RW         0x0008u
#define TEST_PORT_RW        0x0010u
#define TEST_INPUT_SLEW     0x0020u
#define TEST_IRQ_ALLOC      0x0040u
#define TEST_IRQ_KEY        0x0080u
#define TEST_CLO            0x0100u

typedef struct
{
    uint8_t  done;
    uint16_t fail;
    uint8_t  presses;           /* falling edges seen on the key pin       */
    uint8_t  key_level;         /* last raw key pin level                  */
    uint16_t loops;             /* main loop passes (10 ms each)           */
} gpio_test_t;

HAL_XDATA gpio_test_t g_gpio_test;

static void check(bool ok, uint16_t id)
{
    if (!ok)
    {
        g_gpio_test.fail |= id;
    }
}

/* ---- Pin read-back on the LED pin (push-pull: pin follows the latch) --- */
static void test_pin_rw(void)
{
    hal_gpio_pin_write(BOARD_LED_PIN, HAL_GPIO_HIGH);
    check(hal_gpio_pin_read(BOARD_LED_PIN) == HAL_GPIO_HIGH, TEST_PIN_RW);
    hal_gpio_pin_write(BOARD_LED_PIN, HAL_GPIO_LOW);
    check(hal_gpio_pin_read(BOARD_LED_PIN) == HAL_GPIO_LOW, TEST_PIN_RW);
    hal_gpio_pin_toggle(BOARD_LED_PIN);
    check(hal_gpio_pin_read(BOARD_LED_PIN) == HAL_GPIO_HIGH, TEST_PIN_RW);
    board_led_set(false);
}

static void test_port_rw(void)
{
    hal_gpio_port_t port = HAL_GPIO_PIN_PORT(BOARD_LED_PIN);
    uint8_t         bit  = (uint8_t)(1u << HAL_GPIO_PIN_BIT(BOARD_LED_PIN));

    hal_gpio_port_write(port, bit, 0xFFu);
    check((hal_gpio_port_read(port) & bit) != 0u, TEST_PORT_RW);
    hal_gpio_port_write(port, bit, 0x00u);
    check((hal_gpio_port_read(port) & bit) == 0u, TEST_PORT_RW);
    hal_gpio_port_toggle(port, bit);
    check((hal_gpio_port_read(port) & bit) != 0u, TEST_PORT_RW);
    board_led_set(false);
}

/* ---- Pin-interrupt channel allocation on port 0 (P0.4 / P0.5 stay in
 *      their reset INPUT mode; no interrupt request is enabled) --------- */
static void test_irq_alloc(void)
{
    check(hal_gpio_irq_config(HAL_GPIO_P04, HAL_GPIO_IRQ_FALLING) == HAL_OK, TEST_IRQ_ALLOC);
    /* channel pair 4/5 shares the edge/level selection */
    check(hal_gpio_irq_config(HAL_GPIO_P05, HAL_GPIO_IRQ_LOW_LEVEL) == HAL_BUSY, TEST_IRQ_ALLOC);
    /* all channels on one port */
    check(hal_gpio_irq_config(HAL_GPIO_P10, HAL_GPIO_IRQ_FALLING) == HAL_BUSY, TEST_IRQ_ALLOC);
    check(hal_gpio_irq_config(HAL_GPIO_P04, HAL_GPIO_IRQ_DISABLE) == HAL_OK, TEST_IRQ_ALLOC);
    check(hal_gpio_irq_config(HAL_GPIO_P05, HAL_GPIO_IRQ_LOW_LEVEL) == HAL_OK, TEST_IRQ_ALLOC);
    check(hal_gpio_irq_config(HAL_GPIO_P05, HAL_GPIO_IRQ_DISABLE) == HAL_OK, TEST_IRQ_ALLOC);
    hal_gpio_irq_clear_flags(0xFFu);
}

void main(void)
{
    uint8_t  key_bit;
    uint16_t period;
    uint16_t t = 0u;

    check(board_init() == HAL_OK, TEST_BOARD);

    /* ---- argument validation ------------------------------------------- */
    check(hal_gpio_pin_config(HAL_GPIO_PIN(2u, 3u), HAL_GPIO_MODE_QUASI) == HAL_INVALID_PARAM, TEST_PARAM);
    check(hal_gpio_pin_config(HAL_GPIO_PIN(4u, 0u), HAL_GPIO_MODE_QUASI) == HAL_INVALID_PARAM, TEST_PARAM);
    check(hal_gpio_pin_config(HAL_GPIO_P10, (hal_gpio_mode_t)9) == HAL_INVALID_PARAM, TEST_PARAM);
    check(hal_gpio_port_config(HAL_GPIO_PORT_3, 0x02u, HAL_GPIO_MODE_QUASI) == HAL_INVALID_PARAM, TEST_PARAM);

    /* ---- device capabilities ------------------------------------------- */
    check(hal_gpio_pin_config(HAL_GPIO_P20, HAL_GPIO_MODE_PUSH_PULL) == HAL_UNSUPPORTED, TEST_CAPS);
    check(hal_gpio_pin_set_slew(HAL_GPIO_P20, HAL_GPIO_SLEW_FAST) == HAL_UNSUPPORTED, TEST_CAPS);
    check(hal_gpio_pin_set_pull(HAL_GPIO_P10, HAL_GPIO_PULL_UP) == HAL_UNSUPPORTED, TEST_CAPS);
    check(hal_gpio_pin_set_pull(HAL_GPIO_P10, HAL_GPIO_PULL_NONE) == HAL_OK, TEST_CAPS);

    /* ---- data paths ----------------------------------------------------- */
    test_pin_rw();
    test_port_rw();

    /* ---- input type / slew (page-1 registers) -------------------------- */
    check(hal_gpio_pin_set_slew(BOARD_LED_PIN, HAL_GPIO_SLEW_FAST) == HAL_OK, TEST_INPUT_SLEW);
    check(hal_gpio_pin_set_slew(BOARD_LED_PIN, HAL_GPIO_SLEW_NORMAL) == HAL_OK, TEST_INPUT_SLEW);
    check(hal_gpio_pin_set_input(HAL_GPIO_P05, HAL_GPIO_INPUT_SCHMITT) == HAL_OK, TEST_INPUT_SLEW);
    check(hal_gpio_pin_set_input(HAL_GPIO_P05, HAL_GPIO_INPUT_TTL) == HAL_OK, TEST_INPUT_SLEW);

    /* ---- pin interrupt -------------------------------------------------- */
    test_irq_alloc();
    check(hal_gpio_irq_config(BOARD_KEY_PIN, HAL_GPIO_IRQ_FALLING) == HAL_OK, TEST_IRQ_KEY);
    key_bit = (uint8_t)(1u << HAL_GPIO_PIN_BIT(BOARD_KEY_PIN));
    hal_gpio_irq_clear_flags(key_bit);

    /* ---- FSYS on CLO (P1.1) for frequency measurement ------------------ */
    check(hal_gpio_pin_config(HAL_GPIO_P11, HAL_GPIO_MODE_PUSH_PULL) == HAL_OK, TEST_CLO);
    hal_core_clock_set_output(true);

    g_gpio_test.done = 0xA5u;
    period = (g_gpio_test.fail == 0u) ? 50u : 10u;     /* x 10 ms          */

    for (;;)
    {
        hal_core_delay_ms(10);
        g_gpio_test.loops++;

        if ((hal_gpio_irq_get_flags() & key_bit) != 0u)
        {
            hal_gpio_irq_clear_flags(key_bit);
            g_gpio_test.presses++;
        }
        g_gpio_test.key_level = (uint8_t)hal_gpio_pin_read(BOARD_KEY_PIN);

        if (board_key_read())
        {
            board_led_set(true);
            t = 0u;
        }
        else if (++t >= period)
        {
            t = 0u;
            board_led_toggle();
        }
    }
}
