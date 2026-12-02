/**
 * @file    board_config.h
 * @brief   Board-level configuration (pin assignment, clock choice).
 *
 * Default values describe a generic N76E003 / MS51 TSSOP20 board.
 * Override with -D or by providing another board_config.h earlier in the
 * include path.
 */
#ifndef BOARD_CONFIG_H
#define BOARD_CONFIG_H

/** System clock selected by board_init(). */
#ifndef BOARD_CLOCK_SOURCE
#define BOARD_CLOCK_SOURCE      HAL_CORE_CLK_HIRC_16M
#endif

/** CKDIV value applied by board_init(): FSYS = FOSC / (2 * n), 0 = none. */
#ifndef BOARD_CLOCK_DIV
#define BOARD_CLOCK_DIV         0u
#endif

/** LED pin (push-pull output). */
#ifndef BOARD_LED_PIN
#define BOARD_LED_PIN           HAL_GPIO_P12
#endif

/** 1 = LED lights when the pin is low (LED to VDD), 0 = LED to GND. */
#ifndef BOARD_LED_ACTIVE_LOW
#define BOARD_LED_ACTIVE_LOW    0
#endif

/** Key pin: quasi-bidirectional input (internal weak pull-up), Schmitt. */
#ifndef BOARD_KEY_PIN
#define BOARD_KEY_PIN           HAL_GPIO_P17
#endif

/** 1 = key shorts the pin to GND when pressed. */
#ifndef BOARD_KEY_ACTIVE_LOW
#define BOARD_KEY_ACTIVE_LOW    1
#endif

#endif /* BOARD_CONFIG_H */
