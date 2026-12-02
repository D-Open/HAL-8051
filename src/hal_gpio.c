/**
 * @file    hal_gpio.c
 * @brief   HAL GPIO module - device-independent layer.
 *
 * Responsibilities of this layer:
 *   - argument validation against the device capabilities (port_cfg.h);
 *   - pin -> (port, mask) translation;
 *   - pin-interrupt channel allocation (one port, paired trigger types).
 * All register accesses are delegated to port_gpio_xxx().
 */
#include "hal_gpio.h"
#include "hal_core.h"
#include "port_gpio.h"

/* ======================================================================== */
/*  Device capability tables (code memory, indexed by port)                 */
/* ======================================================================== */

static const HAL_CODE uint8_t s_cap_pins[PORT_CFG_GPIO_PORT_COUNT] = {
    PORT_CFG_GPIO_P0_PINS, PORT_CFG_GPIO_P1_PINS,
    PORT_CFG_GPIO_P2_PINS, PORT_CFG_GPIO_P3_PINS
};
static const HAL_CODE uint8_t s_cap_out[PORT_CFG_GPIO_PORT_COUNT] = {
    PORT_CFG_GPIO_P0_OUT, PORT_CFG_GPIO_P1_OUT,
    PORT_CFG_GPIO_P2_OUT, PORT_CFG_GPIO_P3_OUT
};
static const HAL_CODE uint8_t s_cap_slew[PORT_CFG_GPIO_PORT_COUNT] = {
    PORT_CFG_GPIO_P0_SLEW, PORT_CFG_GPIO_P1_SLEW,
    PORT_CFG_GPIO_P2_SLEW, PORT_CFG_GPIO_P3_SLEW
};
static const HAL_CODE uint8_t s_cap_pullup[PORT_CFG_GPIO_PORT_COUNT] = {
    PORT_CFG_GPIO_P0_PULLUP, PORT_CFG_GPIO_P1_PULLUP,
    PORT_CFG_GPIO_P2_PULLUP, PORT_CFG_GPIO_P3_PULLUP
};
static const HAL_CODE uint8_t s_cap_pulldown[PORT_CFG_GPIO_PORT_COUNT] = {
    PORT_CFG_GPIO_P0_PULLDOWN, PORT_CFG_GPIO_P1_PULLDOWN,
    PORT_CFG_GPIO_P2_PULLDOWN, PORT_CFG_GPIO_P3_PULLDOWN
};

/** 1 << n without a shift loop (the 8051 has no barrel shifter). */
static const HAL_CODE uint8_t s_bit[8] = {
    0x01u, 0x02u, 0x04u, 0x08u, 0x10u, 0x20u, 0x40u, 0x80u
};

#if (PORT_CFG_GPIO_PORT_COUNT != 4u)
#error "hal_gpio.c: capability tables expect 4 ports"
#endif

/* ======================================================================== */
/*  Pin-interrupt allocation state (HAL_STATE: 3 bytes, xdata by default)   */
/*  Initialised to the hardware reset state (PICON = PINEN = PIPEN = 0).    */
/* ======================================================================== */

static HAL_STATE uint8_t s_irq_port = 0u;   /* port routed to the channels */
static HAL_STATE uint8_t s_irq_en   = 0u;   /* enabled channels            */
static HAL_STATE uint8_t s_irq_edge = 0u;   /* edge-triggered channels     */

/* ======================================================================== */
/*  Private helpers                                                         */
/* ======================================================================== */

/** Existing pins of @p port, 0 for an invalid port (memory safe lookup). */
static uint8_t pins_of(uint8_t port)
{
    return (port < PORT_CFG_GPIO_PORT_COUNT) ? s_cap_pins[port] : 0u;
}

/** Bit mask of @p pin, 0 when the pin does not exist on this device. */
static uint8_t pin_mask(hal_gpio_pin_t pin)
{
    return (uint8_t)(s_bit[HAL_GPIO_PIN_BIT(pin)] & pins_of((uint8_t)HAL_GPIO_PIN_PORT(pin)));
}

/** True when @p mask of @p port contains the OSCIN pin and FOSC = ECLK. */
static bool eclk_owns(uint8_t port, uint8_t mask)
{
    return (port == PORT_CFG_GPIO_ECLK_PORT) &&
           ((mask & PORT_CFG_GPIO_ECLK_MASK) != 0u) &&
           (hal_core_clock_get_source() == HAL_CORE_CLK_ECLK);
}

/* ======================================================================== */
/*  Port access                                                             */
/* ======================================================================== */

hal_status_t hal_gpio_port_config(hal_gpio_port_t port, uint8_t mask, hal_gpio_mode_t mode)
{
    uint8_t p = (uint8_t)port;

    HAL_CHECK_PARAM(mask != 0u);
    HAL_CHECK_PARAM((mask & (uint8_t)~pins_of(p)) == 0u);
    HAL_CHECK_PARAM((uint8_t)mode <= (uint8_t)HAL_GPIO_MODE_OPEN_DRAIN);

    /* Pin existence is always checked: it also guards the table lookups. */
    if (p >= PORT_CFG_GPIO_PORT_COUNT)
    {
        return HAL_INVALID_PARAM;
    }
    if ((mode != HAL_GPIO_MODE_INPUT) && ((mask & (uint8_t)~s_cap_out[p]) != 0u))
    {
        return HAL_UNSUPPORTED;             /* input-only pin (P2.0)       */
    }
    if (eclk_owns(p, mask))
    {
        return HAL_BUSY;
    }

    port_gpio_set_mode(p, mask, mode);
    return HAL_OK;
}

void hal_gpio_port_write(hal_gpio_port_t port, uint8_t mask, uint8_t value)
{
    uint8_t p = (uint8_t)port;

    if (p >= PORT_CFG_GPIO_PORT_COUNT)
    {
        return;
    }
    mask &= s_cap_out[p];
    if ((mask & value) != 0u)
    {
        port_gpio_set_bits(p, (uint8_t)(mask & value));
    }
    if ((mask & (uint8_t)~value) != 0u)
    {
        port_gpio_clear_bits(p, (uint8_t)(mask & (uint8_t)~value));
    }
}

uint8_t hal_gpio_port_read(hal_gpio_port_t port)
{
    uint8_t p = (uint8_t)port;

    if (p >= PORT_CFG_GPIO_PORT_COUNT)
    {
        return 0u;
    }
    return (uint8_t)(port_gpio_read(p) & s_cap_pins[p]);
}

void hal_gpio_port_toggle(hal_gpio_port_t port, uint8_t mask)
{
    uint8_t p = (uint8_t)port;

    if (p >= PORT_CFG_GPIO_PORT_COUNT)
    {
        return;
    }
    mask &= s_cap_out[p];
    if (mask != 0u)
    {
        port_gpio_toggle_bits(p, mask);
    }
}

/* ======================================================================== */
/*  Pin configuration                                                       */
/* ======================================================================== */

hal_status_t hal_gpio_pin_config(hal_gpio_pin_t pin, hal_gpio_mode_t mode)
{
    uint8_t m = pin_mask(pin);

    if (m == 0u)
    {
        return HAL_INVALID_PARAM;
    }
    return hal_gpio_port_config(HAL_GPIO_PIN_PORT(pin), m, mode);
}

hal_status_t hal_gpio_pin_set_input(hal_gpio_pin_t pin, hal_gpio_input_t type)
{
    uint8_t m = pin_mask(pin);
    uint8_t p = (uint8_t)HAL_GPIO_PIN_PORT(pin);

    if (m == 0u)
    {
        return HAL_INVALID_PARAM;
    }
    if (eclk_owns(p, m))
    {
        return HAL_BUSY;
    }
    port_gpio_set_schmitt(p, m, type != HAL_GPIO_INPUT_TTL);
    return HAL_OK;
}

hal_status_t hal_gpio_pin_set_slew(hal_gpio_pin_t pin, hal_gpio_slew_t slew)
{
    uint8_t m = pin_mask(pin);
    uint8_t p = (uint8_t)HAL_GPIO_PIN_PORT(pin);

    if (m == 0u)
    {
        return HAL_INVALID_PARAM;
    }
    if ((m & s_cap_slew[p]) == 0u)
    {
        return HAL_UNSUPPORTED;
    }
    if (eclk_owns(p, m))
    {
        return HAL_BUSY;
    }
    port_gpio_set_slew(p, m, slew != HAL_GPIO_SLEW_NORMAL);
    return HAL_OK;
}

hal_status_t hal_gpio_pin_set_pull(hal_gpio_pin_t pin, hal_gpio_pull_t pull)
{
    uint8_t m = pin_mask(pin);
    uint8_t p = (uint8_t)HAL_GPIO_PIN_PORT(pin);
    uint8_t avail;

    HAL_CHECK_PARAM((uint8_t)pull <= (uint8_t)HAL_GPIO_PULL_DOWN);
    if (m == 0u)
    {
        return HAL_INVALID_PARAM;
    }

    switch (pull)
    {
    case HAL_GPIO_PULL_UP:   avail = s_cap_pullup[p];   break;
    case HAL_GPIO_PULL_DOWN: avail = s_cap_pulldown[p]; break;
    default:                 /* NONE: switch off whatever exists, OK if none */
        avail = (uint8_t)(s_cap_pullup[p] | s_cap_pulldown[p]);
        if ((m & avail) != 0u)
        {
            port_gpio_set_pull(p, m, HAL_GPIO_PULL_NONE);
        }
        return HAL_OK;
    }

    if ((m & avail) == 0u)
    {
        return HAL_UNSUPPORTED;
    }
    port_gpio_set_pull(p, m, pull);
    return HAL_OK;
}

/* ======================================================================== */
/*  Pin data                                                                */
/* ======================================================================== */

void hal_gpio_pin_write(hal_gpio_pin_t pin, hal_gpio_level_t level)
{
    uint8_t p = (uint8_t)HAL_GPIO_PIN_PORT(pin);
    uint8_t m;

    if (p >= PORT_CFG_GPIO_PORT_COUNT)
    {
        return;
    }
    m = (uint8_t)(s_bit[HAL_GPIO_PIN_BIT(pin)] & s_cap_out[p]);
    if (m == 0u)
    {
        return;
    }
    if (level != HAL_GPIO_LOW)
    {
        port_gpio_set_bits(p, m);
    }
    else
    {
        port_gpio_clear_bits(p, m);
    }
}

hal_gpio_level_t hal_gpio_pin_read(hal_gpio_pin_t pin)
{
    uint8_t m = pin_mask(pin);

    if (m == 0u)
    {
        return HAL_GPIO_LOW;
    }
    return ((port_gpio_read((uint8_t)HAL_GPIO_PIN_PORT(pin)) & m) != 0u) ? HAL_GPIO_HIGH
                                                                          : HAL_GPIO_LOW;
}

void hal_gpio_pin_toggle(hal_gpio_pin_t pin)
{
    uint8_t p = (uint8_t)HAL_GPIO_PIN_PORT(pin);

    if (p >= PORT_CFG_GPIO_PORT_COUNT)
    {
        return;
    }
    hal_gpio_port_toggle((hal_gpio_port_t)p, s_bit[HAL_GPIO_PIN_BIT(pin)]);
}

/* ======================================================================== */
/*  Pin interrupt                                                           */
/* ======================================================================== */

/** Channels sharing the trigger type with channel @p ch (incl. itself). */
static uint8_t irq_pair(uint8_t ch)
{
    uint8_t m = s_bit[ch];

    if ((m & PORT_CFG_GPIO_IRQ_PAIRED) != 0u)
    {
        m |= s_bit[ch ^ 1u];
    }
    return m;
}

hal_status_t hal_gpio_irq_config(hal_gpio_pin_t pin, hal_gpio_irq_trigger_t trigger)
{
    uint8_t m    = pin_mask(pin);
    uint8_t p    = (uint8_t)HAL_GPIO_PIN_PORT(pin);
    uint8_t ch   = HAL_GPIO_PIN_BIT(pin);
    uint8_t peer;
    uint8_t edge;

    HAL_CHECK_PARAM((uint8_t)trigger <= (uint8_t)HAL_GPIO_IRQ_BOTH_EDGES);
    if (m == 0u)
    {
        return HAL_INVALID_PARAM;
    }

    /* ---- disable --------------------------------------------------------- */
    if (trigger == HAL_GPIO_IRQ_DISABLE)
    {
        if ((p == s_irq_port) && ((s_irq_en & m) != 0u))
        {
            port_gpio_irq_set_channel(ch, HAL_GPIO_IRQ_DISABLE);
            s_irq_en &= (uint8_t)~m;
        }
        return HAL_OK;
    }

    /* ---- enable: check the shared resources --------------------------- */
    edge = ((uint8_t)trigger >= (uint8_t)HAL_GPIO_IRQ_FALLING) ? m : 0u;

    if ((s_irq_en & (uint8_t)~m) != 0u)
    {
        if (p != s_irq_port)
        {
            return HAL_BUSY;                /* channels owned by another port */
        }
    }
    else if (((s_irq_en & m) == 0u) || (p != s_irq_port))
    {
        /* No other channel in use: (re)select the port. PIPS is rewritten
         * even when unchanged, so the hardware is resynchronised with the
         * HAL state. A channel moving to another port is switched off
         * first; a channel re-configured in place keeps its port.         */
        if ((s_irq_en & m) != 0u)
        {
            port_gpio_irq_set_channel(ch, HAL_GPIO_IRQ_DISABLE);
            s_irq_en &= (uint8_t)~m;
        }
        port_gpio_irq_select_port(p);
        s_irq_port = p;
    }

    peer = (uint8_t)(irq_pair(ch) & (uint8_t)~m & s_irq_en);
    if ((peer != 0u) && (((s_irq_edge & peer) != 0u) != (edge != 0u)))
    {
        return HAL_BUSY;                    /* pair uses the other type     */
    }

    port_gpio_irq_set_channel(ch, trigger);
    s_irq_en  |= m;
    s_irq_edge = (uint8_t)((s_irq_edge & (uint8_t)~m) | edge);
    return HAL_OK;
}

uint8_t hal_gpio_irq_get_flags(void)
{
    return port_gpio_irq_get_flags();
}

void hal_gpio_irq_clear_flags(uint8_t mask)
{
    if (mask != 0u)
    {
        port_gpio_irq_clear_flags(mask);
    }
}
