# HAL-8051 — Nuvoton 8051 HAL (N76E003 / MS51 16K)

Device-independent HAL for Nuvoton 1T-8051 microcontrollers, built with SDCC.
Independent from the OpenNuvoton BSP (reference material only).

## Module status

| # | Module | Status | Record |
|---|---|---|---|
| 1 | Core (clock, delay, critical section, reset, power) | **Frozen v0.1.0** | [docs/modules/01_core.md](docs/modules/01_core.md) |
| 2 | GPIO | next | |
| 3 | Timer | – | |
| 4 | Interrupt | – | |
| 5 | UART | – | |
| 6 | ADC | – | |
| 7 | PWM | – | |
| 8 | SPI | – | |
| 9 | I2C | – | |
| 10 | EEPROM/IAP | – | |
| 11 | WDT | – | |

## Layout

```
include/        public HAL headers (hal.h umbrella)
config/         hal_config.h (build-time options, override per application)
src/            HAL layer (device independent)
board/          board layer (HAL API only)
port/           port interface; common/ = shared family code; n76e003/, ms51/ = device ports
device/         own SFR definitions per device
examples/       per-module test programs (product code goes to app/, see architecture.md)
tests/host/     unit tests of the HAL layer on the PC (gcc + mock port)
tests/sim/      uCsim (s51) tests of hand-written assembly
tools/          build-time checkers (check_ta.py)
docs/           architecture and per-module review records
```

See [docs/architecture.md](docs/architecture.md) for the layer rules.

## Build

Requirements: SDCC ≥ 4.0 (tested 4.5.0), GNU make, Python 3; gcc for host tests.

```sh
make DEVICE=n76e003 MODEL=small EXAMPLE=core_basic   # -> build/n76e003-small/core_basic/core_basic.hex
make DEVICE=ms51    MODEL=large EXAMPLE=core_basic
make check      # all devices x models + TA timing check + host unit tests + s51 simulation
make clean
```

## Minimal application

```c
#include "board.h"

void main(void)
{
    uint8_t cause = hal_core_reset_get_cause();
    hal_core_reset_clear_cause();

    board_init();                                   /* HIRC 16 MHz by default */
    hal_core_clock_config(HAL_CORE_CLK_HIRC_16M6, 0);

    for (;;) {
        hal_core_delay_ms(500);
    }
}
```
