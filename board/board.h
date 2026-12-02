/**
 * @file    board.h
 * @brief   Board layer interface.
 *
 * The board layer maps application-level functions (LED, key, ...) to HAL
 * calls. It uses the HAL API only, so this file and board.c stay unchanged
 * when switching between N76E003 and MS51.
 *
 * Board functions are added module by module (GPIO adds LED / key).
 */
#ifndef BOARD_H
#define BOARD_H

#include "hal.h"
#include "board_config.h"

/**
 * @brief  Initialise the board: core clock, LED (off) and key input.
 * @return HAL_OK, or the first failing HAL status.
 */
hal_status_t board_init(void);

/** @brief Switch the LED on (@p on = true) or off. */
void board_led_set(bool on);

/** @brief Invert the LED state. */
void board_led_toggle(void);

/** @brief true while the key is pressed (no debouncing). */
bool board_key_read(void);

#endif /* BOARD_H */
