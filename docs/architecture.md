# HAL architecture

Implements *Nuvoton 8051 HAL Architecture Specification v1.1*.

## Layers

```
Application      app/        (product code, not in this repo yet)
                 examples/<name>/          per-module test programs; both use hal.h + board.h
   ↓
Board            board/                    board_<function>(), HAL API only
   ↓
HAL              include/  src/            hal_<module>_<action>(), device independent
   ↓
Port             port/port_<module>.h      port_<module>_<action>() interface
                 port/common/              code shared by the Nuvoton 1T-8051 family
                 port/<device>/            port_cfg.h (constants), port_device.h, device-specific code
   ↓
Device           device/<device>/          own SFR definitions (<device>_sfr.h)
   ↓
SFR / Hardware
```

### Application layer: `app/` vs `examples/`

| Folder | Content | Status |
|---|---|---|
| `examples/<name>/` | Test program of one HAL module, written in workflow step 4 "Test Example" (e.g. `core_basic`). It exercises the module API and reports pass/fail. It has no product function. Selected with `make EXAMPLE=<name>`. | present |
| `app/` | Product application built on the HAL: the spec's `app/` layer. It can live in this repo or in a separate repo that uses HAL-8051. | not created yet |

Both are application-layer code and follow the same portability rule as `board/`: they are not modified when
switching between N76E003 and MS51 (only `make DEVICE=...` changes).

### Rules

| Rule | How it is enforced |
|---|---|
| HAL, board, app never touch SFRs | compiled without `device/` and `port/common/` in the include path |
| HAL sees device *capabilities* only | `port/<dev>/port_cfg.h` = constants, no SFR, no code |
| Switching device changes nothing above `port/` | device chosen only by `make DEVICE=...` (picks port/device dirs) |
| BSP independence | no file references OpenNuvoton; verified by an isolated build |
| TA write timing | `tools/check_ta.py` on every build (`make check`) |
| Shared GPIO registers changed by one RMW instruction only | `tools/check_rmw.py` on every build (`make check`) |

### Port-wide invariants (`port/common/port_nu8051.h`)

1. **SFR page 0** is selected outside critical sections. Page 1 is only used inside a critical section.
   ISRs therefore never save/restore `SFRS`.
2. **TA writes** run with interrupts disabled and use `PORT_TA_WRITE(sfr, val)` (inline asm, 4-clock window
   guaranteed in every memory model).
3. **Registers shared by several pins or modules** (`Px`, `PxM1/2`, `PxS`, `PxSR`, `P2S`, pin-interrupt registers)
   are only modified with `ORL/ANL/XRL direct`, never written as a whole (`port_gpio.c`, datasheet 7.5).

## Naming

| Kind | Pattern | Example |
|---|---|---|
| HAL function | `hal_<module>_<object>_<action>()` / `hal_<module>_<action>()` | `hal_core_clock_config()` |
| Board function | `board_<function>()` | `board_init()` |
| Port function | `port_<module>_<object>_<action>()` | `port_core_clock_config()` |
| Type | `hal_<name>_t` | `hal_core_clk_src_t` |
| Enum / constant | `HAL_<MODULE>_<VALUE>` | `HAL_CORE_CLK_HIRC_16M` |
| Config option | `HAL_CFG_<NAME>` | `HAL_CFG_ECLK_HZ` |
| Device capability | `PORT_CFG_<NAME>` | `PORT_CFG_FSYS_MAX_HZ` |

## Memory policy (SDCC)

* Persistent HAL state: `HAL_STATE` (= `HAL_CFG_STATE_MEM`, default `__xdata`).
* Slow-path temporaries (32-bit math) are `HAL_STATE` locals; at most one parameter for such helpers
  (SDCC passes the 2nd+ parameters in internal RAM).
* No static buffers by default; drivers that need one take it from the caller.
* Supported models: small, medium, large (all built by `make all-targets`).

## Adding a module

Follow the spec workflow and record it in `docs/modules/NN_<module>.md`:
Architecture review → `include/hal_<m>.h` → `src/hal_<m>.c` → example → port N76E003 → port MS51 →
self review (incl. `make check`) → freeze → next module.

## Adding a device

1. `device/<dev>/<dev>_sfr.h` from the device datasheet/TRM.
2. `port/<dev>/port_cfg.h` (capabilities) and `port/<dev>/port_device.h` (includes the SFR header).
3. Device-specific port sources (`port/<dev>/*_dev.c`); reuse `port/common` where the hardware is identical.
4. Memory sizes in the `Makefile`.
