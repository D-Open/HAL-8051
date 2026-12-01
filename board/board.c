/**
 * @file    board.c
 * @brief   Board layer implementation (HAL API only - no SFR access).
 */
#include "board.h"

hal_status_t board_init(void)
{
    hal_status_t st;

    st = hal_core_init();
    if (st != HAL_OK)
    {
        return st;
    }

    return hal_core_clock_config(BOARD_CLOCK_SOURCE, BOARD_CLOCK_DIV);
}
