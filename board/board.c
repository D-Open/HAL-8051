/**
 * @file    board.c
 * @brief   Board layer implementation (HAL API only - no SFR access).
 */
#include "board.h"

#if (BOARD_LED_ACTIVE_LOW != 0)
#define LED_ON_LEVEL    HAL_GPIO_LOW
#define LED_OFF_LEVEL   HAL_GPIO_HIGH
#else
#define LED_ON_LEVEL    HAL_GPIO_HIGH
#define LED_OFF_LEVEL   HAL_GPIO_LOW
#endif

#if (BOARD_KEY_ACTIVE_LOW != 0)
#define KEY_PRESSED     HAL_GPIO_LOW
#else
#define KEY_PRESSED     HAL_GPIO_HIGH
#endif

hal_status_t board_init(void)
{
    hal_status_t st;

    st = hal_core_init();
    if (st != HAL_OK)
    {
        return st;
    }

    st = hal_core_clock_config(BOARD_CLOCK_SOURCE, BOARD_CLOCK_DIV);
    if (st != HAL_OK)
    {
        return st;
    }

    /* LED: latch first, then output mode -> no flash at start-up */
    hal_gpio_pin_write(BOARD_LED_PIN, LED_OFF_LEVEL);
    st = hal_gpio_pin_config(BOARD_LED_PIN, HAL_GPIO_MODE_PUSH_PULL);
    if (st != HAL_OK)
    {
        return st;
    }

    /* Key: quasi mode needs latch = 1 (weak pull-up), Schmitt input */
    hal_gpio_pin_write(BOARD_KEY_PIN, HAL_GPIO_HIGH);
    st = hal_gpio_pin_config(BOARD_KEY_PIN, HAL_GPIO_MODE_QUASI);
    if (st != HAL_OK)
    {
        return st;
    }
    return hal_gpio_pin_set_input(BOARD_KEY_PIN, HAL_GPIO_INPUT_SCHMITT);
}

void board_led_set(bool on)
{
    hal_gpio_pin_write(BOARD_LED_PIN, on ? LED_ON_LEVEL : LED_OFF_LEVEL);
}

void board_led_toggle(void)
{
    hal_gpio_pin_toggle(BOARD_LED_PIN);
}

bool board_key_read(void)
{
    return hal_gpio_pin_read(BOARD_KEY_PIN) == KEY_PRESSED;
}
