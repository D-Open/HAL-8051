# Module 2 — GPIO

| Item | Value |
|---|---|
| Status | **API FROZEN v0.1.0** (2026-12-01) |
| Public header | `include/hal_gpio.h` |
| HAL layer | `src/hal_gpio.c` |
| Port interface | `port/port_gpio.h` |
| Port implementation | `port/common/port_gpio.c` (shared, no device-specific code needed) |
| Device capabilities | `port/<dev>/port_cfg.h` (`PORT_CFG_GPIO_*`) |
| Device registers | `device/<dev>/<dev>_sfr.h` (GPIO bit definitions) |
| Board functions | `board_led_set()`, `board_led_toggle()`, `board_key_read()` (`board/`) |
| Test example | `examples/gpio_basic/main.c` (+ CLO and LED heartbeat added to `examples/core_basic`) |
| Automated tests | `tests/host` (gcc: HAL + **real port code** on simulated SFRs), `tools/check_rmw.py`, `tools/check_ta.py` |

Workflow record (spec §"AI Development Workflow"):

| Step | Result |
|---|---|
| 1 Architecture Review | §1 below |
| 2 Header Generation | `include/hal_gpio.h`, `port/port_gpio.h`, `PORT_CFG_GPIO_*` |
| 3 Source Generation | `src/hal_gpio.c` |
| 4 Test Example | `examples/gpio_basic`, board LED/key, host tests (§4) |
| 5 Port N76E003 | `port/common/port_gpio.c`, `port/n76e003/port_cfg.h`, `device/n76e003/n76e003_sfr.h` |
| 6 Port MS51 | same shared port; `port/ms51/port_cfg.h`, `device/ms51/ms51_sfr.h` |
| 7 Self Review | §5 below |
| 8 Freeze API | §6 below |

Decisions taken with the user before step 1: both pin-level **and** port-level API; pin-interrupt
**configuration** in GPIO, interrupt request / ISR / callback in the Interrupt module (module 4).
The per-pin functions are named `hal_gpio_pin_<action>()` (proposal said `hal_gpio_write()`) to follow the
`hal_<module>_<object>_<action>()` rule used by Core.

---

## 1. Architecture Review

### 1.1 Sources

| Source | Use |
|---|---|
| N76E003 Datasheet Rev 1.09 | Primary: ch.7 I/O port structure (Table 7-1 modes, 7.5 read-modify-write, 7.6 registers), ch.16 pin interrupt, 25.8 I/O state after reset |
| MS51FB9AE/XB9AE/XB9BE Datasheet Rev 1.03 | Primary: 6.4 GPIO modes (same Table 6.4-1), pin list (P2.0 = nRESET, P3.0 = OSCIN), I/O slew-rate characteristics. **No register chapter.** |
| OpenNuvoton MS51 16K BSP | Secondary: register map / page of `P0S..P3SR`, `P2S`, `PICON` layout, absence of `PxUP/PxDN` on the 16K series |

### 1.2 Register analysis

| Register | Addr | Page | Use |
|---|---|---|---|
| `P0`, `P1`, `P3` | 80h, 90h, B0h | – | Write = output latch, read = **pin** level. P3 has P3.0 only |
| `P2` | A0h | – | Read only, bit 0 = P2.0 (input only, only when CONFIG0.RPD = 0; else always 0) |
| `PxM1` / `PxM2` | B1h–B4h, ACh–ADh | 0 | Mode: 00 quasi, 01 push-pull, 10 input, 11 open-drain. Reset: M1 = FFh → **input** |
| `PxS` | B1h, B3h, ACh | **1** | Schmitt (1) / TTL (0) input |
| `PxSR` | B2h, B4h, ADh | **1** | Fast (1) / normal (0) slew rate |
| `P2S` | B5h | both | bit 7 `P20UP` P2.0 pull-up, bit 0 P2.0 Schmitt; **bits 3/2 `T1OE/T0OE` belong to the Timer module** |
| `PICON` | E9h | – | `PIPS[1:0]` port for all 8 channels; `PIT0..PIT3`, `PIT45`, `PIT67` level/edge |
| `PINEN` / `PIPEN` | EAh / EBh | – | Per-channel low-level/falling and high-level/rising enable |
| `PIF` | ECh | – | Per-channel flag. Edge: set by hardware, cleared by software. Level: read only, follows the pin |

### 1.3 Peripheral limitations and pitfalls found

1. **Read of `Px` returns the pin, RMW instructions use the latch** (7.5). A C sequence
   `Px = (Px & ~m) | v` compiles to `MOV A,Px` (pin) + `MOV Px,A`: external levels on quasi / open-drain pins
   are copied into the latch (an output pulled low externally stays locked low) and an ISR updating another bit in
   between is lost. → every latch / mode update is one `ORL`/`ANL`/`XRL direct`; enforced by `tools/check_rmw.py`.
2. **Mode = two registers.** Changing `M1` and `M2` takes two instructions; the intermediate mode is driven for
   one instruction time. The wrong order turns e.g. quasi → open-drain into a short **push-pull** pulse (host test
   finds it, see §4). → order rule in §3.
3. **All pins are input-only after reset** (not quasi like a classic 8051). The latch is 1 after reset, so writing
   the level before switching to an output avoids a start-up pulse; `board_init()` does this.
4. **P2.0** is input-only, only exists when RPD = 0 (otherwise nRESET, reads 0), has a pull-up (`P20UP`) and a
   Schmitt bit in `P2S`, no slew-rate bit, no mode register.
5. **P3.0** is OSCIN when FOSC = ECLK; writes are ignored by hardware. → configuration returns `HAL_BUSY` while
   `hal_core_clock_get_source() == HAL_CORE_CLK_ECLK`.
6. `PxS` / `PxSR` share addresses with `PxM1` / `PxM2` on **page 1** → page switch (TA protected) inside a critical
   section, page 0 restored (port-wide invariant 1).
7. **Pin interrupt: one port for 8 channels** (`PIPS`) and **channels 4/5 and 6/7 share the edge/level bit**.
   A naive API silently re-routes or re-types channels already in use. → allocation checks in the HAL (`HAL_BUSY`).
8. Level-triggered `PIF` bits cannot be cleared; edge flags can be stale from a previous use → cleared when a
   channel is (re)enabled, after the type is set and before polarity is enabled.
9. `P2S` is shared with the Timer module (`T0OE/T1OE`) → single-instruction RMW only.

### 1.4 N76E003 vs MS51 (16K) differences

| Aspect | N76E003 | MS51FB9AE/XB9AE/XB9BE | Handled in |
|---|---|---|---|
| Pins | P0.0–7, P1.0–7, P2.0, P3.0 | identical (TSSOP20/QFN20) | `PORT_CFG_GPIO_Px_PINS` |
| Mode / Schmitt / slew registers, pages | identical | identical | `port/common` |
| Pull-up / pull-down | P2.0 pull-up only | P2.0 pull-up only (*) | `PORT_CFG_GPIO_Px_PULLUP/PULLDOWN` |
| Pin interrupt (`PICON` with `PIPS[1:0]`) | yes | yes, same layout | `port/common` |

(*) The MS51 datasheet feature list mentions I/O pull-up/pull-down resistors and a 43-pin P0–P5 GPIO text — copied
from the larger MS51 parts. The 16K register map has no `PxUP/PxDN` (only the MS51 32K has them). The HAL API
already contains `hal_gpio_pin_set_pull()` with `HAL_GPIO_PULL_UP/DOWN`, so a future device with real resistors
only needs a new `port_cfg.h` + port code; the application does not change.

### 1.5 Portability decisions

* No device-specific GPIO port file: the whole port is in `port/common/port_gpio.c`. A device with other pins or
  resistors changes `port_cfg.h` masks (and adds a `port/<dev>/` file if registers differ).
* Capabilities are **per-port bit masks** in `port_cfg.h` (pins, output-capable, slew, pull-up, pull-down,
  ECLK pin, paired interrupt channels); the HAL reads them from 8 code-memory tables.
* Unavailable features return `HAL_UNSUPPORTED` at run time, so the same application runs on both devices.

---

## 2. Public API (frozen)

```c
/* pin identifiers: HAL_GPIO_P00 .. HAL_GPIO_P17, HAL_GPIO_P20, HAL_GPIO_P30, HAL_GPIO_PIN(port, bit) */
hal_status_t     hal_gpio_pin_config(hal_gpio_pin_t pin, hal_gpio_mode_t mode);
hal_status_t     hal_gpio_pin_set_input(hal_gpio_pin_t pin, hal_gpio_input_t type);
hal_status_t     hal_gpio_pin_set_slew(hal_gpio_pin_t pin, hal_gpio_slew_t slew);
hal_status_t     hal_gpio_pin_set_pull(hal_gpio_pin_t pin, hal_gpio_pull_t pull);
void             hal_gpio_pin_write(hal_gpio_pin_t pin, hal_gpio_level_t level);
hal_gpio_level_t hal_gpio_pin_read(hal_gpio_pin_t pin);
void             hal_gpio_pin_toggle(hal_gpio_pin_t pin);

hal_status_t     hal_gpio_port_config(hal_gpio_port_t port, uint8_t mask, hal_gpio_mode_t mode);
void             hal_gpio_port_write(hal_gpio_port_t port, uint8_t mask, uint8_t value);
uint8_t          hal_gpio_port_read(hal_gpio_port_t port);
void             hal_gpio_port_toggle(hal_gpio_port_t port, uint8_t mask);

hal_status_t     hal_gpio_irq_config(hal_gpio_pin_t pin, hal_gpio_irq_trigger_t trigger);
uint8_t          hal_gpio_irq_get_flags(void);          /* bit n = channel n = pin bit n */
void             hal_gpio_irq_clear_flags(uint8_t mask);
```

Types: `hal_gpio_pin_t` (1 byte, `port << 3 | bit`; helpers `HAL_GPIO_PIN()`, `HAL_GPIO_PIN_PORT()`,
`HAL_GPIO_PIN_BIT()`), `hal_gpio_port_t` (`HAL_GPIO_PORT_0..3`), `hal_gpio_mode_t` (`QUASI`, `PUSH_PULL`, `INPUT`,
`OPEN_DRAIN` = hardware M1:M2 encoding), `hal_gpio_level_t` (`LOW`, `HIGH`), `hal_gpio_input_t` (`TTL`, `SCHMITT`),
`hal_gpio_slew_t` (`NORMAL`, `FAST`), `hal_gpio_pull_t` (`NONE`, `UP`, `DOWN`), `hal_gpio_irq_trigger_t`
(`DISABLE`, `LOW_LEVEL`, `HIGH_LEVEL`, `FALLING`, `RISING`, `BOTH_EDGES`).

Return codes: `HAL_INVALID_PARAM` (pin does not exist / bad enum / empty mask), `HAL_UNSUPPORTED` (feature not on
this pin), `HAL_BUSY` (P3.0 owned by ECLK, pin-interrupt channel resource in use).
Data functions (`write/read/toggle`) return no status: invalid pins are ignored / read as 0 (hot path).

## 3. Implementation notes

* **Mode change order** (`port_gpio_set_mode`): target with M1 = 1 (input / open-drain) → set M1 first; target with
  M1 = 0 (quasi / push-pull) → update M2 first, clear M1 last. The intermediate state is then always input or
  open-drain, or the change is a single write (quasi ↔ push-pull). Verified for all 16 transitions (§4).
* **Port write** = `ORL` with the 1-bits then `ANL` with the 0-bits (2 instructions, documented in the header): the
  only way to change several latch bits without reading the pins.
* **Pin interrupt allocation** in the HAL with a 3-byte mirror (`HAL_STATE`, xdata): port in use, enabled channels,
  edge channels. Rules: other port while channels are enabled → `HAL_BUSY`; level/edge mismatch with the enabled
  pair channel (4/5, 6/7) → `HAL_BUSY`; a channel alone may move to another port; `PIPS` is rewritten whenever no
  other channel is in use (resynchronises hardware and mirror).
* **Channel programming** (`port_gpio_irq_set_channel`): polarity off → type bit → clear flag → polarity on.
* **Parameter checks**: pin existence is always checked (it guards the capability-table lookups, so the code stays
  memory safe with `HAL_CFG_PARAM_CHECK = 0`); enum ranges and empty masks are `HAL_CHECK_PARAM`. Two-value enums
  (`hal_gpio_input_t`, `hal_gpio_slew_t`) are not range checked: SDCC proves the check always true and warns
  (warning 110/126); any non-zero value selects the second option.

## 4. Tests

| Test | What it proves | Result |
|---|---|---|
| `make all-targets` | 2 examples × 2 devices × small/medium/large, no warning | 12/12 OK, 0 warnings |
| `tools/check_ta.py` | every TA unlock (incl. the new page switches in `port_gpio.c`) is a valid ≤4-clock sequence | 216/216 OK |
| `tools/check_rmw.py` (new) | no `MOV/SETB/CLR/...` write to a shared GPIO / pin-interrupt register, only `ORL/ANL/XRL` | 636 RMW writes, 0 errors; negative test (injected `mov _P0,a`, `setb _P1M1`) detected |
| `tests/host` gpio_* | HAL **plus the real `port/common/port_gpio.c`** on simulated SFRs (`tests/host/fake/`): parameter checks, capabilities (P2.0, pull, slew), mode encoding (Table 7-1), page-1 access only with page 1 + EA = 0, page 0 and EA restored (also when called with EA = 0), latch operations, ECLK ownership of P3.0, complete pin-interrupt allocation | 5 variants (n76e003, n76e003 + ECLK, n76e003 `PARAM_CHECK=0`, ms51, ms51 + ECLK): 1801 checks, 0 failed |
| Glitch-free mode change | all 16 old→new mode pairs: every intermediate (M1,M2) state drives no harder than old or new mode | OK. Mutation test (M1/M2 order swapped) → detected (`quasi → open-drain via push-pull`) |
| `tests/host` core_* | Core regression | 6 variants, 674 checks, 0 failed |
| `tests/sim` | Core delay loop regression | 12/12 OK |
| `examples/gpio_basic` | on-target check of every API, results in `g_gpio_test` and on the LED | **pending hardware** |

### Hardware verification still required

1. Run `gpio_basic` on N76E003 and MS51: `done == 0xA5`, `fail == 0`, LED blinks at 1 Hz (500 ms toggle;
   10 Hz means a check failed), LED on while the key is pressed, `presses` increments once per press (+ bounces —
   no debouncing).
2. Measure P1.1 (CLO) = 16 MHz in `gpio_basic`; in `core_basic` CLO shows 16.6 / 24 / LIRC / 2 MHz phases
   (Core open item, now possible).
3. Scope a mode change of a pin with an external pull-down (quasi → open-drain): no high pulse.
4. MS51: confirm `P2S` / `PICON` layout against the TRM when available (see Core open items).

## 5. Self Review

### 5.1 API consistency
* `hal_gpio_<object>_<action>()` with objects `pin`, `port`, `irq`; setters `set_<property>`, mirrored by
  `port_gpio_set_<property>()`.
* Status returned by every configuration function; data path functions are `void` / value (no failure mode except
  programming errors, which are ignored safely).
* `hal_gpio_mode_t` values equal the hardware encoding → no translation table.

### 5.2 SDCC compatibility
* Builds with SDCC 4.5.0, small / medium / large, `--std-c11`, 0 warnings (after removing the two always-true checks,
  §3).
* Port registers are selected with `switch` (SFRs cannot be addressed indirectly); every case compiles to a single
  `ORL/ANL/XRL _Px,a` (checked by `check_rmw.py` on all 12 builds).
* `1 << n` replaced by an 8-byte code table (the 8051 has no barrel shifter).

### 5.3 Memory usage (N76E003, SDCC 4.5.0)

| Object | CODE (small / large) | DATA (small) | BIT | XDATA |
|---|---|---|---|---|
| `hal_gpio.c` | 1089 + 28 const / 1333 + 28 | 12 B (2nd/3rd parameters of non-leaf functions) | 6 bits | 3 B (irq mirror) |
| `port_gpio.c` | 634 + 16 const / 718 + 16 | 2 B (overlay) | – | – |
| `board.c` (LED/key) | 120 / 145 | – | – | – |
| **GPIO total** | **~1.8 KB** (small) | **14 B** small, **0 B** medium/large | 1 B | 3 B |

* Stack start (`gpio_basic`): small 0x2A (214 B free), medium / large 0x22 (222 B free). Core alone was 0x21.
* Review finding: the 12 DATA bytes come from SDCC's static parameter passing — parameters 2+ of functions that call
  other functions cannot be overlaid. Alternative measured: `__reentrant` HAL functions → DATA 12 → 1 B but CODE
  +242 B (+23 %) and slower pin access. Rejected: the small model is chosen for speed; applications short of internal
  RAM use the medium/large model, where these parameters go to pdata/xdata (0 B DATA). Same trade-off as
  `hal_core_clock_config()`.

### 5.4 Interrupt safety
* Latch, mode, Schmitt, slew, `P2S`, `PICON/PINEN/PIPEN/PIF` updates are single RMW instructions → ISRs writing
  other bits of the same register are never disturbed (enforced by `check_rmw.py`).
* Page-1 accesses (`PxS`, `PxSR`) inside a critical section, page 0 restored (verified by the fake SFR hooks).
* `hal_gpio_irq_config()` is not reentrant (mirror state); call it from one context only (main code), documented on
  the function. Flags may be read / cleared from an ISR.
* `hal_gpio_port_write()`: the two-instruction update is documented; bits outside the mask are never touched.

### 5.5 Portability
* `board/`, `examples/gpio_basic/`, `examples/core_basic/` are identical for both devices.
* No GPIO code in `port/<dev>/`; device facts only in `port_cfg.h`.

### 5.6 Documentation
* Device support table, reset state and per-function return codes in `hal_gpio.h`.
* Port contract (page, masks, RMW, sequences) in `port_gpio.h`; datasheet sections cited in `port_gpio.c`.

### 5.7 Vendor reference (BSP) observations — not reproduced

| Observation (`function_define_ms51_16k.h`) | HAL decision |
|---|---|
| `ENABLE_INT_PORT0` = `PICON &= 0xFB` clears **PIT0** instead of `PIPS` (0xFC) → port 0 cannot be selected after another port and channel 0 type is lost | `PIPS` cleared with `PICON_PIPS_Msk` |
| `ENABLE_INT_PORT1/2/3` only OR `PIPS` → from port 2 to port 1 gives port 3 | clear then set `PIPS` |
| `ENABLE_BIT0_LOWLEVEL/HIGHLEVEL_TRIG` = `PICON &= 0xFD` clears `PIPS1`, not `PIT0` → changes the port, channel 0 stays edge | per-channel `PICON_PITn` table |
| Pin-interrupt macros never check channels already in use / shared `PIT45`, `PIT67` | allocation checks, `HAL_BUSY` |
| `P20_ST_ENABLE` switches to page 1 for `P2S` (register is on both pages) | no page switch |

## 6. Freeze

The API listed in §2 is frozen at v0.1.0. Additions are allowed (new functions / enum values appended); changes to
existing signatures or semantics require a review entry in this file.

### Open items (do not block the freeze)
* Hardware verification (§4).
* Interrupt module (4): pin-interrupt request enable (`EIE.EPI`), ISR binding, wake-up from Power-down.
* Optional: `HAL_CFG_GPIO_FAST` inline/macro variants of `hal_gpio_pin_write/read` if a bit-banged protocol needs
  more speed than the function call path (HAL call + table lookup + port `switch`); measure first.
