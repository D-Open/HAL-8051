/**
 * @file    hal_gpio.h
 * @brief   HAL GPIO module: pin/port mode, data access, input type, slew
 *          rate, pull resistors and pin-interrupt configuration.
 *
 * API status: FROZEN v0.1.0 (2026-12-01) - see docs/modules/02_gpio.md.
 * Changes after freeze require a documented API review.
 *
 * Device support (N76E003 and MS51 16K are identical):
 *   | Pin        | Modes          | Schmitt | Slew | Pull-up | Pin IRQ |
 *   |------------|----------------|---------|------|---------|---------|
 *   | P0.0-P0.7  | all 4          |   yes   | yes  |   no    |  ch 0-7 |
 *   | P1.0-P1.7  | all 4          |   yes   | yes  |   no    |  ch 0-7 |
 *   | P2.0 [1]   | input only     |   yes   |  no  |   yes   |  ch 0   |
 *   | P3.0 [2]   | all 4          |   yes   | yes  |   no    |  ch 0   |
 *   [1] only when CONFIG0.RPD = 0; otherwise nRESET and always read as 0.
 *   [2] OSCIN while the system clock is ECLK: configuration returns HAL_BUSY.
 *   Pull-down: not available on these devices (HAL_UNSUPPORTED).
 *
 * After any reset every pin is in INPUT mode (high impedance).
 *
 * Usage:
 * @code
 *   hal_gpio_pin_write(HAL_GPIO_P12, HAL_GPIO_LOW);       // latch first
 *   hal_gpio_pin_config(HAL_GPIO_P12, HAL_GPIO_MODE_PUSH_PULL);
 *   hal_gpio_pin_toggle(HAL_GPIO_P12);
 *   if (hal_gpio_pin_read(HAL_GPIO_P17) == HAL_GPIO_LOW) { ... }
 * @endcode
 */
#ifndef HAL_GPIO_H
#define HAL_GPIO_H

#include "hal_def.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ======================================================================== */
/*  Types                                                                   */
/* ======================================================================== */

/** GPIO port. */
typedef enum
{
    HAL_GPIO_PORT_0 = 0u,
    HAL_GPIO_PORT_1 = 1u,
    HAL_GPIO_PORT_2 = 2u,
    HAL_GPIO_PORT_3 = 3u
} hal_gpio_port_t;

/**
 * Pin identifier, 1 byte: bits [5:3] = port, bits [2:0] = bit number.
 * Build with HAL_GPIO_PIN() or use the HAL_GPIO_Pxy constants.
 */
typedef uint8_t hal_gpio_pin_t;

#define HAL_GPIO_PIN(port, bit)     ((hal_gpio_pin_t)((((uint8_t)(port)) << 3) | ((uint8_t)(bit) & 0x07u)))
#define HAL_GPIO_PIN_PORT(pin)      ((hal_gpio_port_t)((uint8_t)(pin) >> 3))
#define HAL_GPIO_PIN_BIT(pin)       ((uint8_t)((uint8_t)(pin) & 0x07u))

#define HAL_GPIO_P00    HAL_GPIO_PIN(0u, 0u)
#define HAL_GPIO_P01    HAL_GPIO_PIN(0u, 1u)
#define HAL_GPIO_P02    HAL_GPIO_PIN(0u, 2u)
#define HAL_GPIO_P03    HAL_GPIO_PIN(0u, 3u)
#define HAL_GPIO_P04    HAL_GPIO_PIN(0u, 4u)
#define HAL_GPIO_P05    HAL_GPIO_PIN(0u, 5u)
#define HAL_GPIO_P06    HAL_GPIO_PIN(0u, 6u)
#define HAL_GPIO_P07    HAL_GPIO_PIN(0u, 7u)
#define HAL_GPIO_P10    HAL_GPIO_PIN(1u, 0u)
#define HAL_GPIO_P11    HAL_GPIO_PIN(1u, 1u)
#define HAL_GPIO_P12    HAL_GPIO_PIN(1u, 2u)
#define HAL_GPIO_P13    HAL_GPIO_PIN(1u, 3u)
#define HAL_GPIO_P14    HAL_GPIO_PIN(1u, 4u)
#define HAL_GPIO_P15    HAL_GPIO_PIN(1u, 5u)
#define HAL_GPIO_P16    HAL_GPIO_PIN(1u, 6u)
#define HAL_GPIO_P17    HAL_GPIO_PIN(1u, 7u)
#define HAL_GPIO_P20    HAL_GPIO_PIN(2u, 0u)
#define HAL_GPIO_P30    HAL_GPIO_PIN(3u, 0u)

/** I/O mode. Values match the hardware PxM1:PxM2 encoding. */
typedef enum
{
    HAL_GPIO_MODE_QUASI      = 0u, /**< Quasi-bidirectional (8051 standard, weak pull-up) */
    HAL_GPIO_MODE_PUSH_PULL  = 1u, /**< Push-pull output                                  */
    HAL_GPIO_MODE_INPUT      = 2u, /**< Input only, high impedance (reset default)        */
    HAL_GPIO_MODE_OPEN_DRAIN = 3u  /**< Open-drain output (external pull-up required)     */
} hal_gpio_mode_t;

/** Pin level. */
typedef enum
{
    HAL_GPIO_LOW  = 0u,
    HAL_GPIO_HIGH = 1u
} hal_gpio_level_t;

/** Input buffer type. */
typedef enum
{
    HAL_GPIO_INPUT_TTL     = 0u,   /**< TTL level input (reset default)       */
    HAL_GPIO_INPUT_SCHMITT = 1u    /**< Schmitt trigger, better glitch filter */
} hal_gpio_input_t;

/** Output slew rate. */
typedef enum
{
    HAL_GPIO_SLEW_NORMAL = 0u,     /**< Normal slew rate (reset default)      */
    HAL_GPIO_SLEW_FAST   = 1u      /**< High-speed slew rate                  */
} hal_gpio_slew_t;

/** Internal pull resistor. */
typedef enum
{
    HAL_GPIO_PULL_NONE = 0u,
    HAL_GPIO_PULL_UP   = 1u,
    HAL_GPIO_PULL_DOWN = 2u
} hal_gpio_pull_t;

/** Pin-interrupt trigger. */
typedef enum
{
    HAL_GPIO_IRQ_DISABLE    = 0u,  /**< Channel disabled                   */
    HAL_GPIO_IRQ_LOW_LEVEL  = 1u,
    HAL_GPIO_IRQ_HIGH_LEVEL = 2u,
    HAL_GPIO_IRQ_FALLING    = 3u,
    HAL_GPIO_IRQ_RISING     = 4u,
    HAL_GPIO_IRQ_BOTH_EDGES = 5u
} hal_gpio_irq_trigger_t;

/* ======================================================================== */
/*  Pin configuration                                                       */
/* ======================================================================== */

/**
 * @brief  Set the I/O mode of one pin.
 *
 * The mode change never passes through a state that drives the pin harder
 * than the old or the new mode (see docs/modules/02_gpio.md §3).
 * Write the output level BEFORE switching to an output mode.
 *
 * @return HAL_OK
 *         HAL_INVALID_PARAM pin does not exist or mode out of range
 *         HAL_UNSUPPORTED   mode not possible on this pin (P2.0: input only)
 *         HAL_BUSY          P3.0 while the system clock is ECLK (OSCIN pin)
 */
hal_status_t hal_gpio_pin_config(hal_gpio_pin_t pin, hal_gpio_mode_t mode);

/**
 * @brief  Select TTL or Schmitt-trigger input.
 * @return HAL_OK, HAL_INVALID_PARAM, HAL_BUSY (P3.0 with ECLK)
 */
hal_status_t hal_gpio_pin_set_input(hal_gpio_pin_t pin, hal_gpio_input_t type);

/**
 * @brief  Select the output slew rate.
 * @return HAL_OK, HAL_INVALID_PARAM, HAL_UNSUPPORTED (P2.0),
 *         HAL_BUSY (P3.0 with ECLK)
 */
hal_status_t hal_gpio_pin_set_slew(hal_gpio_pin_t pin, hal_gpio_slew_t slew);

/**
 * @brief  Select the internal pull resistor.
 *
 * HAL_GPIO_PULL_NONE is accepted on every pin. On N76E003 / MS51 16K only
 * P2.0 has a pull-up (active only when P2.0 is a GPIO, CONFIG0.RPD = 0).
 *
 * @return HAL_OK, HAL_INVALID_PARAM, HAL_UNSUPPORTED (no such resistor)
 */
hal_status_t hal_gpio_pin_set_pull(hal_gpio_pin_t pin, hal_gpio_pull_t pull);

/* ======================================================================== */
/*  Pin data                                                                */
/* ======================================================================== */

/**
 * @brief  Write the output latch of one pin.
 *         Single read-modify-write instruction: safe against ISRs writing
 *         other pins of the same port. Invalid pins are ignored.
 */
void hal_gpio_pin_write(hal_gpio_pin_t pin, hal_gpio_level_t level);

/**
 * @brief  Read the pin level (the pin state, not the output latch).
 *         Returns HAL_GPIO_LOW for an invalid pin and for P2.0 used as nRESET.
 */
hal_gpio_level_t hal_gpio_pin_read(hal_gpio_pin_t pin);

/** @brief Invert the output latch of one pin (single RMW instruction). */
void hal_gpio_pin_toggle(hal_gpio_pin_t pin);

/* ======================================================================== */
/*  Port access (several pins at once)                                      */
/* ======================================================================== */

/**
 * @brief  Set the I/O mode of every pin selected by @p mask.
 * @return HAL_OK
 *         HAL_INVALID_PARAM port out of range, mask empty or selects a pin
 *                           that does not exist
 *         HAL_UNSUPPORTED   mode not possible on a selected pin
 *         HAL_BUSY          P3.0 selected while the system clock is ECLK
 */
hal_status_t hal_gpio_port_config(hal_gpio_port_t port, uint8_t mask, hal_gpio_mode_t mode);

/**
 * @brief  Write @p value to the latch bits selected by @p mask.
 *
 * Implemented as two read-modify-write instructions on the latch (set the
 * 1-bits, then clear the 0-bits), so the selected bits do not change in the
 * same clock: for one or two instruction times the new 1-bits are already
 * set while the new 0-bits are still set. Bits outside @p mask and bits
 * written by ISRs are never disturbed. Invalid bits are ignored.
 */
void hal_gpio_port_write(hal_gpio_port_t port, uint8_t mask, uint8_t value);

/** @brief Read the pin levels of a port (0 for an invalid port). */
uint8_t hal_gpio_port_read(hal_gpio_port_t port);

/** @brief Invert the latch bits selected by @p mask (single RMW instruction). */
void hal_gpio_port_toggle(hal_gpio_port_t port, uint8_t mask);

/* ======================================================================== */
/*  Pin interrupt (configuration only)                                      */
/* ======================================================================== */
/*
 * The device has 8 pin-interrupt channels. Channel n watches bit n of ONE
 * selected port, so:
 *   - all enabled channels must be on the same port (else HAL_BUSY);
 *   - channels 4/5 and 6/7 share their level/edge selection: an edge and a
 *     level trigger cannot be active together in a pair (else HAL_BUSY).
 * The channel number of a pin is HAL_GPIO_PIN_BIT(pin); the flags returned
 * by hal_gpio_irq_get_flags() use the same bit positions.
 *
 * The interrupt request itself (enable, priority, ISR) belongs to the
 * Interrupt module. Edge flags are set even with the interrupt disabled, so
 * they can be polled.
 */

/**
 * @brief  Enable a pin-interrupt channel for @p pin with @p trigger, or
 *         disable it (HAL_GPIO_IRQ_DISABLE).
 *
 * The pin mode is not changed: configure the pin as input (INPUT or QUASI)
 * first. Disabling a pin that is not enabled returns HAL_OK.
 * Enabling clears the stale flag of the channel.
 *
 * @warning Not reentrant (allocation state): call from main code only.
 *
 * @return HAL_OK
 *         HAL_INVALID_PARAM pin does not exist or trigger out of range
 *         HAL_BUSY          another port already uses the channels, or the
 *                           paired channel uses the other trigger type
 */
hal_status_t hal_gpio_irq_config(hal_gpio_pin_t pin, hal_gpio_irq_trigger_t trigger);

/**
 * @brief  Pending pin-interrupt flags, bit n = channel n.
 *
 * Edge channels: latched by hardware until cleared by software.
 * Level channels: driven by the pin level (datasheet ch.16: "follows the
 * inverse of the input signal's logic level"); read only, cannot be cleared.
 */
uint8_t hal_gpio_irq_get_flags(void);

/** @brief Clear the edge flags selected by @p mask (single RMW instruction). */
void hal_gpio_irq_clear_flags(uint8_t mask);

#ifdef __cplusplus
}
#endif

#endif /* HAL_GPIO_H */
