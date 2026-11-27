# Development Log — zmk-dpi-scroll-persist-devh

Record of every change made to this module, with the reason and the files touched.

**Author:** Miguel A. Moreno (IDORU)  
**Date:** November 26, 2026 (start) — Updated November 27, 2026  
**Firmware:** ZMK v0.3  
**Status:** compiles in the Corne clone and is used by its trackpad listener (clone build #9 green, commit `1e5b4b4`). Test firmware sent to the armador on 2026-11-27, result pending.

---

## Table of Contents

1. [Version 1: written (2026-11-21)](#1-version-1-written-2026-11-21)
2. [Version 2: review and fixes, own repo (2026-11-26)](#2-version-2-review-and-fixes-own-repo-2026-11-26)
3. [Version 2.1: first listener build, `track-remainders` (2026-11-27)](#3-version-21-first-listener-build-track-remainders-2026-11-27)
4. [Lessons Learned](#lessons-learned)

---

## 1. Version 1: written (2026-11-21)

Written in `ZMK Modules/dpi-scroll-persist/` as an idea ported from the QMK
module: a custom input processor (DPI presets, scroll mode, saved preset)
and one behavior with a parameter (4 actions). Never compiled.

---

## 2. Version 2: review and fixes, own repo (2026-11-26)

### Context
The module is needed in the Corne clone (`zmk-corne-cirque-devh-clone-test`)
to remove the empty DPI/Scroll layers 3–6. GitHub Actions can only use a
**public repo** listed in `west.yml`, so the module moved to its own repo.
Before that, version 1 was reviewed against the working Corne firmware.

### Findings and decisions (details in `ERROR_LOG.md`)
- ERR-001: `module.yml` had no `dts_root`.
- ERR-002: behavior binding contradicted itself (`zero_param.yaml` and `#binding-cells` = 1).
- ERR-003: processor binding included a file name that could not be confirmed.
- ERR-004: presets (x0.5, x1, x1.5, x2) did not match the working keyboard (x1, x3, x6).
- ERR-005: scroll only toggled; the keyboard in production scrolls while the key is held.
- Decision: 3 speeds, not 4 ("Turbo" was added without a reason).
- Decision: one parameterless button per action (2 used on the Corne), because ZMK Studio may not offer a value picker for a custom parameter.
- Decision: `DPI_STEP_UP`, `DPI_STEP_DOWN` and `SCRL_TOG` stay in the code for a future board with an encoder, with no button on the Corne.
- Hardening: a saved preset that is not valid is ignored.

### Files Changed
| File | Change |
|------|--------|
| `zephyr/module.yml` | Added `settings: dts_root: .` |
| `include/dt-bindings/zmk/dpi_scroll.h` | Added `SCRL_HOLD` |
| `dts/bindings/behaviors/zmk,behavior-dpi-scroll-ctrl.yaml` | Zero parameters, new `action` property |
| `dts/bindings/input/zmk,input-processor-dpi-scroll.yaml` | Self-contained (`base.yaml`) |
| `src/input_processor_dpi_scroll.c` | 3 presets (1/3/6), `dpi_scroll_set_mode()`, valid-index check, `DPI_SCROLL_INVERT_Y` |
| `src/behavior_dpi_scroll_ctrl.c` | Reads `action` from the node, handles `SCRL_HOLD` on press and release |
| `Kconfig` | Help text only |
| `CMakeLists.txt` | Comment only |
| `README.md`, `REQUIREMENTS.md`, `docs/*` | New / rewritten |

### Status
Pending: first build in the Corne clone (roadmap step 3a), then hardware tests (step 3b).

---

## 3. Version 2.1: first listener build, `track-remainders` (2026-11-27)

### Context
The module was added to the Corne clone in two steps. Build #6 (module only in `west.yml`) and build #7 (nodes declared in the keymap, so the C code really compiled) were green. Build #8 switched the trackpad listener to `&dpi_scroll_proc` and failed in ZMK's `input_listener.c`.

### Finding
ERR-006: ZMK's input listener reads `track-remainders` from every processor node, and this module's binding did not declare it.

### Files Changed
| File | Change |
|------|--------|
| `dts/bindings/input/zmk,input-processor-dpi-scroll.yaml` | New property `track-remainders` (boolean, not required) |
| `docs/ERROR_LOG.md` | New ERR-006, index, header |
| `docs/DEVELOPMENT_LOG.md` | This section, status |
| `REQUIREMENTS.md` | Status line, section 5 |

### Status
Corne clone build #9 green (2m 51s, 3 jobs, clone commit `1e5b4b4`): the fix works and the listener builds with the processor. Hardware test sent to the armador on 2026-11-27, result pending (results table in the clone's `docs/DPI_SCROLL.md`).

---

## Lessons Learned

1. Check a new module against the values the working keyboard already uses before reusing its defaults (ERR-004).
2. A module that adds bindings needs `dts_root` in `module.yml` (ERR-001).
3. A binding file that includes a base file must not override what that base file fixes (ERR-002).
4. A processor binding must declare what ZMK's listener reads from it (ERR-006). A green build proves little until a listener really uses the node.
