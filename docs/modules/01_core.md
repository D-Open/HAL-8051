# Module 1 — Core

| Item | Value |
|---|---|
| Status | **API FROZEN v0.1.0** (2026-12-01) |
| Public header | `include/hal_core.h` |
| HAL layer | `src/hal_core.c` |
| Port interface | `port/port_core.h` |
| Port implementation | `port/common/port_core.c` (shared), `port/<dev>/port_core_dev.c` (HIRC trim) |
| Device registers | `device/n76e003/n76e003_sfr.h`, `device/ms51/ms51_sfr.h` |
| Test example | `examples/core_basic/main.c` |
| Automated tests | `tests/host` (gcc, mock port), `tests/sim` (uCsim s51), `tools/check_ta.py` |

Workflow record (spec §"AI Development Workflow"):

| Step | Result |
|---|---|
| 1 Architecture Review | §1 below |
| 2 Header Generation | `hal_def.h`, `hal_compiler.h`, `hal_core.h`, `hal_config.h` |
| 3 Source Generation | `src/hal_core.c` |
| 4 Test Example | `examples/core_basic` + host/sim tests (§4) |
| 5 Port N76E003 | `port/n76e003/*`, `device/n76e003/*` |
| 6 Port MS51 | `port/ms51/*`, `device/ms51/*` |
| 7 Self Review | §5 below |
| 8 Freeze API | §6 below |

---

## 1. Architecture Review

### 1.1 Sources

| Source | Use |
|---|---|
| N76E003 Datasheet Rev 1.09 (`Datasheet/`) | Primary: SFR map (Tab. 6-1/6-2), TA (ch.19), interrupts (ch.20), IAP (ch.21), power (ch.22), clock (ch.23), reset (ch.25), instruction timing (Tab. 30-1), HIRC trim (13.5) |
| MS51FB9AE/XB9AE/XB9BE Datasheet Rev 1.03 (`Datasheet/`) | Primary: clocks (6.2.1), HIRC 16/24 MHz (8.3.1), ECLK 4–24 MHz (8.3.2), memory sizes. **No register chapter.** |
| OpenNuvoton BSP | Secondary only: cross-check of the MS51 register map, factory-trim locations in the UID area, errata. Not included, not wrapped, not required to build. |

> **Gap:** no MS51 16K Technical Reference Manual is in `Datasheet/`. The MS51 register map is taken from the vendor
> register definitions (spec source #3) and is address-identical to the N76E003. Items marked *TODO TRM* in
> `ms51_sfr.h` / `port/ms51/port_core_dev.c` must be re-checked when the TRM is added.

### 1.2 Register analysis

| Register | Addr | TA | Use in Core |
|---|---|---|---|
| `TA` | C7h | – | Timed Access unlock (AAh, 55h) |
| `SFRS` | 91h | yes | SFR page select (page 0 forced at init) |
| `CKSWT` | 96h | yes | `OSC[1:0]` (write-only!), `HIRCST/LIRCST/ECLKST` status |
| `CKEN` | 97h | yes | `EXTEN[1:0]`, `HIRCEN`, `CKSWTF` (switch fault) |
| `CKDIV` | 95h | – | FSYS = FOSC / (2·CKDIV), 0 = /1 |
| `RCTRIM0/1` | 84h/85h | yes | 9-bit HIRC trim, **reloaded by power-on only** |
| `CKCON.CLOEN` | 8Eh.1 | – | FSYS output on P1.1 |
| `PCON` | 87h | – | `IDL`, `PD`, `POF` (power-on flag) |
| `AUXR1` | A2h | – | `SWRF`, `RSTPINF`, `HardF` |
| `BODCON0.BORF` | A3h.1 | yes | brown-out reset flag |
| `WDCON.WDTRF` | AAh.3 | yes | WDT reset flag |
| `CHPCON` | 9Fh | yes | `SWRST`, `BS`, `IAPEN` |
| `IAPCN/IAPAH/IAPAL/IAPFD/IAPTRG` | AFh/A7h/A6h/AEh/A4h | IAPTRG | UID / DID read for factory trim |

All 132 SFR addresses in `n76e003_sfr.h` were checked automatically against the "Address: xxH" lines of the
datasheet register descriptions: **0 mismatch** (RCTRIM0/1 checked manually, ACC/B are standard).

### 1.3 Peripheral limitations and pitfalls found

1. **TA window = 4 clocks, single instruction.** The protected write must be the instruction immediately after
   `MOV TA,#55h` (datasheet Example 2: a NOP in between voids the write). C code alone cannot guarantee this —
   see §5.4 (bug found in the medium model).
2. **`OSC[1:0]` is write-only**; read-back "may not correspond". Read-modify-write on CKSWT (as the vendor macros do)
   is therefore unsafe → the HAL always writes the full value.
3. **RCTRIM survives warm resets.** After a 16.6/24 MHz setting, a software/WDT/pin reset keeps the modified trim,
   so the "16 MHz after reset" assumption breaks. `hal_core_init()` reloads the factory 16 MHz trim.
4. The datasheet method for 16.6 MHz (`RCTRIM − 15`, gated by POF) is **not idempotent** and **consumes the POF
   reset-cause flag**. The HAL derives the value from the factory trim in the UID area instead.
5. Datasheet text says `OSC = 11` selects HIRC, the register table says `00`. The table (and the vendor code)
   are consistent → `00`.
6. N76E003: **WDT reset cannot wake from Power-down when CKDIV ≠ 0** (25.5) — documented on `hal_core_power_down()`.
7. N76E003 FSYS limit is 0–16 MHz, but 16.6 MHz is the vendor-recommended UART setting (13.5) → allowed.
8. After reset all I/O are **input-only** (25.8), not quasi-bidirectional (relevant for the GPIO module).
9. IAP enable forces HIRC on (`CKEN` note) — the trim read works even when running from LIRC.

### 1.4 N76E003 vs MS51 (16K) differences

| Aspect | N76E003 | MS51FB9AE/XB9AE/XB9BE | Handled in |
|---|---|---|---|
| APROM / XRAM | 18 KB / 768 B | 16 KB / 1 KB | Makefile, `*_sfr.h` |
| Max FSYS | 16 MHz | 24 MHz | `port_cfg.h` |
| HIRC options | 16, (16.6) | 16, 24, (16.6) | `port_core_dev.c` |
| 24 MHz factory trim | – | UID 0x38/0x39 | `port/ms51/port_core_dev.c` |
| 16.6 MHz offset | −15 steps (datasheet), −16 on N76S003 (DID 5067h) | −14 steps (vendor ref.) | `port_core_dev.c` |
| ECLK range | ≤ 16 MHz | 4 – 24 MHz | `port_cfg.h`, compile-time check |
| SFR map / reset flags / TA / PCON | identical | identical | `port/common` |

### 1.5 Portability decisions

* **Device selection is purely structural**: the build picks `port/<dev>` and `device/<dev>`. No `#ifdef DEVICE`
  in HAL, board or application code.
* **Layer isolation is enforced by include paths** (Makefile): HAL/board/app are compiled *without*
  `device/` and `port/common/` → any SFR access above the port layer fails to compile.
* `port/<dev>/port_cfg.h` exposes *constants only* (frequencies, limits) to the HAL layer.
* Family-identical logic lives once in `port/common`, only real differences in `port/<dev>`.
* Device-dependent features return `HAL_UNSUPPORTED` at run time (e.g. `HIRC_24M` on N76E003), so the same
  application binary logic runs on both devices.

---

## 2. Public API (frozen)

```c
hal_status_t       hal_core_init(void);

hal_status_t       hal_core_clock_config(hal_core_clk_src_t src, uint8_t ckdiv);
uint32_t           hal_core_clock_get_hz(void);
hal_core_clk_src_t hal_core_clock_get_source(void);
void               hal_core_clock_set_output(bool enable);

void               hal_core_delay_us(uint16_t us);
void               hal_core_delay_ms(uint16_t ms);

hal_critical_t     hal_core_critical_enter(void);
void               hal_core_critical_exit(hal_critical_t state);

uint8_t            hal_core_reset_get_cause(void);      /* HAL_CORE_RESET_xxx mask */
void               hal_core_reset_clear_cause(void);
void               hal_core_reset_software(hal_core_boot_t target);

void               hal_core_power_idle(void);
void               hal_core_power_down(void);
```

Types / constants: `hal_status_t` (`HAL_OK`, `HAL_ERROR`, `HAL_BUSY`, `HAL_TIMEOUT`, `HAL_INVALID_PARAM`,
`HAL_UNSUPPORTED`), `hal_core_clk_src_t` (`HAL_CORE_CLK_HIRC_16M`, `_HIRC_16M6`, `_HIRC_24M`, `_LIRC`, `_ECLK`),
`hal_core_boot_t` (`HAL_CORE_BOOT_APROM`, `_LDROM`), `hal_critical_t`, `HAL_CORE_RESET_POR/BOR/PIN/WDT/SOFTWARE/HARDFAULT`.

Build-time configuration (`config/hal_config.h`): `HAL_CFG_PARAM_CHECK`, `HAL_CFG_STATE_MEM`, `HAL_CFG_ECLK_HZ`,
`HAL_CFG_CLOCK_TIMEOUT`.

## 3. Implementation notes

* **Clock switch** follows datasheet 23.2: enable target → poll stable bit (bounded) → write `OSC` → poll `CKSWTF`
  → disable the unused oscillators. CKDIV is written *before* the switch when slowing down and *after* when speeding
  up, so FSYS never overshoots.
* **Delay**: `port_core_delay_loops()` is a hand-written DJNZ pair (4 clocks/iteration). The HAL computes loop counts
  per FSYS at clock change (32-bit math, slow path) and compensates call overhead counted from the SDCC output.
  The delay is guaranteed **never shorter** than requested (round-up + exact-cost correction).
* **Reset cause**: when POF is set only `HAL_CORE_RESET_POR` is returned; flags are sticky until
  `hal_core_reset_clear_cause()`.

## 4. Tests

| Test | What it proves | Result |
|---|---|---|
| `make all-targets` | 2 devices × small/medium/large build, no warning | 6/6 OK, 0 warnings |
| `tools/check_ta.py` | every TA unlock is followed by exactly one ≤4-clock protected write | 84/84 sequences OK |
| `tests/host` | HAL layer logic: parameter checks, device capabilities, ECLK range, state on failure, delay calibration at all clocks/dividers, critical nesting | 6 variants, 674 checks, 0 failed |
| `tests/sim` | the asm delay loop executes exactly N iterations for every boundary of the 16-bit split (0, 1, 255, 256, 257, 511, 512, 513, 0x7F00, …) | 12/12 OK |
| Isolated build | full build in a copy without `OpenNuvoton/` | 6/6 OK |
| `examples/core_basic` | on-target check of every API (results in `g_core_test`, see file header) | **pending hardware** |

### Hardware verification still required (cannot be done without a board)

1. Run `core_basic` on N76E003 and MS51: expect `done == 0xA5`, `fail == 0`,
   `st_24m == HAL_UNSUPPORTED (5)` on N76E003 / `HAL_OK (0)` on MS51.
2. Measure the `heartbeat` period (500 ms) → validates `DELAY_*_OVH` and the MS51 1T timing assumption.
3. Measure CLO on P1.1: 16.00 / 16.6 / 24 MHz (`core_basic` sets P1.1 to push-pull since the GPIO module).

## 5. Self Review

### 5.1 API consistency
* All public functions follow `hal_core_<object>_<action>()`; during review 5 functions were renamed for consistency
  (`hal_core_get_reset_cause` → `hal_core_reset_get_cause`, `…clear_reset_cause` → `…reset_clear_cause`,
  `…software_reset` → `…reset_software`, `…idle` → `…power_idle`, `…clock_output` → `…clock_set_output`).
* Port API mirrors the HAL API 1:1 (`port_core_<object>_<action>()`).
* Every function that can fail returns `hal_status_t`; getters return values directly.

### 5.2 SDCC compatibility
* Builds with SDCC 4.5.0 in small, medium and large models, `--std-c11`, zero warnings.
* Enums are 1 byte (verified: SDCC sizes enums to fit).
* Inline assembly uses only SDCC syntax; the 16-bit argument of the asm loop uses the documented DPL/DPH convention,
  valid in every memory model.
* HAL functions are non-reentrant (SDCC default). Documented on the delay functions.

### 5.3 Memory usage (small model, N76E003)

| Object | CODE | DATA | XDATA |
|---|---|---|---|
| `hal_core.c` | 1061 B | 10 B (params/overlay) | 14 B |
| `port_core.c` | 664 B | 6 B (incl. `port_ta_val`) | 0 |
| `port_core_dev.c` | 229 B (MS51: 149 B) | 0 | 0 |
| **Core total** | **~1.95 KB** + 32-bit runtime | **16 B** | **14 B** |

* Review finding: the first implementation used **41 B of internal RAM** for 32-bit calibration temporaries
  (non-overlayable because they call `_divulong`). Fixed by single-parameter helpers and `HAL_STATE` locals →
  10 B. Stack now starts at 0x21 in every model (223 B free).
* No buffers; persistent state in xdata by default (`HAL_CFG_STATE_MEM`).

### 5.4 Interrupt safety
* Every TA write runs with EA = 0 (`PORT_CRITICAL_*`); `CLR EA` blocks the interrupt LCALL at its own end
  (datasheet 20.4), so no ISR can slip in.
* **Bug found and fixed:** the C macro `TA=AAh; TA=55h; SFR=v;` compiled correctly in small/large but in the
  **medium model** SDCC loaded `v` from pdata *after* the unlock (`MOV R0,#` + `MOVX` + `MOV`, ~9 clocks) → the clock
  switch would have been silently discarded. Now: value staged in a fixed `__data` byte, unlock + `MOV sfr,direct`
  (4 clocks) in inline asm. `check_ta.py` is part of `make check`, so every future module is verified the same way.
* SFR page invariant: page 1 only inside critical sections → ISRs never need to save SFRS (the vendor ISRs do; the
  vendor TA macros also share one global `BIT_TMP`, which is not reentrant — avoided here: EA is saved per call).
* Clock state (`s_fsys_hz` + calibration) is published atomically; heavy math is done before the critical section.
* Single-instruction RMW (`ORL/ANL direct`) used for shared SFRs (`PCON`, `CKCON`, `AUXR1`).
* Known residual race (documented): an ISR calling a delay *during* `hal_core_clock_config()` may use the previous
  calibration for one call.

### 5.5 Portability
* `board/` and `examples/core_basic/` are byte-identical for both devices (same sources, device chosen by `DEVICE=`).
* No device macro is visible above `port/`.

### 5.6 Documentation
* Every public function documents parameters, return codes, device differences and caveats in `hal_core.h`.
* Register header annotates TA-protected and page-1 registers.
* Sources cite datasheet sections for each hardware decision.

### 5.7 Vendor reference (BSP) observations — not reproduced
| Observation | HAL decision |
|---|---|
| `SFRS = 0` written without TA in `sys.c` (register is TA-protected) | always TA |
| `ClockSwitch(FSYS_OSCIN_P30)` writes `ECLKST` (a read-only status bit) instead of `OSC` | write `OSC = 01` |
| RMW on write-only `OSC[1:0]` | full write |
| 9-bit trim handled in `uint8_t` (bit 8 lost) | 16-bit math |
| Global `BIT_TMP` used to save EA in every TA macro | per-call saved state |
| 16.6 MHz offset 14 (N76E003) vs datasheet 15 | datasheet 15 |

## 6. Freeze

The API listed in §2 is frozen at v0.1.0. Additions are allowed (new functions/enum values appended);
changes to existing signatures or semantics require a review entry in this file.

### Open items (do not block the freeze)
* MS51 TRM: confirm register map, UID trim offsets (0x30/0x38) and the −14 step for 16.6 MHz.
* Hardware confirmation of the delay overhead constants (`DELAY_*_OVH`) and MS51 instruction timing.
* Optional optimisation: precomputed calibration table for the fixed HIRC frequencies (would remove the 32-bit
  runtime, ~0.5 KB) — revisit if code space becomes critical.
