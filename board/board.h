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
 * @brief  Initialise the board: core clock and on-board peripherals.
 * @return HAL_OK, or the first failing HAL status.
 */
hal_status_t board_init(void);

#endif /* BOARD_H */
