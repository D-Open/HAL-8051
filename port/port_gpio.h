/**
 * @file    port_gpio.h
 * @brief   Port interface of the GPIO module.
 *
 * Every device port implements these functions. Only the HAL layer
 * (src/hal_gpio.c) calls them.
 *
 * Contract common to all port functions:
 *   - Called with SFR page 0 selected; return with SFR page 0 selected.
 *   - Arguments are already validated by the HAL layer against
 *     PORT_CFG_GPIO_xxx; masks only select bits that support the feature.
 *   - An unknown @p port value is ignored (reads return 0), so the port
 *     stays memory safe when HAL_CFG_PARAM_CHECK = 0.
 *   - Every latch / mode update is a single read-modify-write instruction
 *     per register, so ISRs that touch other bits of the same register are
 *     never disturbed.
 */
#ifndef PORT_GPIO_H
#define PORT_GPIO_H

#include "hal_def.h"
#include "hal_gpio.h"
#include "port_cfg.h"

/**
 * Set the mode of the pins in @p mask (PxM1/PxM2). The two registers are
 * updated in the order that never drives harder than the old or the new
 * mode: when the target has M1 = 1 (input/open-drain) M1 is set first,
 * otherwise M2 is updated first and M1 cleared last.
 */
void port_gpio_set_mode(uint8_t port, uint8_t mask, hal_gpio_mode_t mode);

/** Schmitt trigger (true) or TTL (false) input for the pins in @p mask. */
void port_gpio_set_schmitt(uint8_t port, uint8_t mask, bool enable);

/** Fast (true) or normal (false) slew rate for the pins in @p mask. */
void port_gpio_set_slew(uint8_t port, uint8_t mask, bool fast);

/** Program the pull resistors of the pins in @p mask. */
void port_gpio_set_pull(uint8_t port, uint8_t mask, hal_gpio_pull_t pull);

/** Set the latch bits in @p mask (single ORL). */
void port_gpio_set_bits(uint8_t port, uint8_t mask);

/** Clear the latch bits in @p mask (single ANL). */
void port_gpio_clear_bits(uint8_t port, uint8_t mask);

/** Invert the latch bits in @p mask (single XRL). */
void port_gpio_toggle_bits(uint8_t port, uint8_t mask);

/** Read the pin levels of @p port. */
uint8_t port_gpio_read(uint8_t port);

/**
 * Route the 8 pin-interrupt channels to @p port (PICON.PIPS).
 * The HAL calls it only while no channel is enabled.
 */
void port_gpio_irq_select_port(uint8_t port);

/**
 * Program channel @p ch (0..7) with @p trigger (HAL_GPIO_IRQ_DISABLE turns
 * it off). Sequence: polarity off -> type -> clear flag -> polarity on, so
 * no stale or spurious flag survives the change. The HAL guarantees that
 * the shared type bit of a channel pair is not changed under an enabled
 * peer channel.
 */
void port_gpio_irq_set_channel(uint8_t ch, hal_gpio_irq_trigger_t trigger);

/** Read the pin-interrupt flags (PIF). */
uint8_t port_gpio_irq_get_flags(void);

/** Clear the pin-interrupt flags in @p mask (single ANL). */
void port_gpio_irq_clear_flags(uint8_t mask);

#endif /* PORT_GPIO_H */
