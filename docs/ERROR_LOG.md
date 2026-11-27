# Error Log — zmk-dpi-scroll-persist-devh

Errors found in this module, with cause, fix and rule.

**Author:** Miguel A. Moreno (IDORU)  
**Date:** November 26, 2026 — Updated November 27, 2026  
**Firmware:** ZMK v0.3

ERR-001 to ERR-005 were found by **reviewing the code before the first
build**. ERR-006 was the first error seen in Actions. Build errors go below
as ERR-007 and up.

| ID | Title | Type | Severity |
|----|-------|------|----------|
| ERR-001 | `module.yml` without `dts_root` | Review | Fatal |
| ERR-002 | Behavior binding contradicts itself | Review | Fatal |
| ERR-003 | Processor binding includes an unconfirmed file name | Review | Fatal |
| ERR-004 | DPI presets do not match the working keyboard | Review | Functional |
| ERR-005 | Scroll only toggles; production scrolls while held | Review | Functional |
| ERR-006 | Processor binding without `track-remainders`: `..._P_track_remainders undeclared` | Compilation | Fatal |

---

## ERR-001 · `module.yml` without `dts_root`

**Type:** Review  
**Severity:** Fatal

**Root Cause:**  
`zephyr/module.yml` only had `build: cmake` and `kconfig`. Without
`settings: dts_root: .`, Zephyr does not look for devicetree bindings in the
module's `dts/bindings`, nor for `#include <dt-bindings/...>` headers in its
`include/`. The two compatibles would have no binding and the keymap could
not include `dpi_scroll.h`.

**Resolution:**  
Added `settings:` with `dts_root: .` to `zephyr/module.yml`.

**Rule:** A module that ships devicetree bindings or `dt-bindings` headers needs `dts_root: .`.

---

## ERR-002 · Behavior binding contradicts itself

**Type:** Review  
**Severity:** Fatal

**Root Cause:**  
`zmk,behavior-dpi-scroll-ctrl.yaml` had `include: zero_param.yaml`, which
fixes `#binding-cells` at 0, and then set `#binding-cells: const: 1`.

**Resolution:**  
Redesigned: the behavior has zero parameters (`include: zero_param.yaml`
alone) and the action is an `action` property of each node.

**Rule:** Do not override in a binding what its included base file fixes.

---

## ERR-003 · Processor binding includes an unconfirmed file name

**Type:** Review  
**Severity:** Fatal (if the file does not exist)

**Root Cause:**  
`zmk,input-processor-dpi-scroll.yaml` had `include: input-processor.yaml`. I
could not confirm that ZMK v0.3 has a file with that name (the ZMK source on
GitHub was not readable from the review tool).

**Resolution:**  
The binding no longer includes a ZMK-specific file. It uses Zephyr's
`base.yaml` and declares `#input-processor-cells` itself (const 0).

**Rule:** Do not use a base binding file name that was not seen in the ZMK source. If the build says the processor binding is wrong, check this file first.

---

## ERR-004 · DPI presets do not match the working keyboard

**Type:** Review  
**Severity:** Functional

**Root Cause:**  
Version 1 assumed "Normal" was the sensor's native resolution (x1) with
presets x0.5, x1, x1.5, x2. The working Corne already uses x1 / x3 / x6
(`zip_xy_scaler 1 1`, `3 1`, `6 1`, default `3 1`). The default would have
felt 3 times slower. The `x1 / 2` ratio also rounds a 1-pixel move to 0.
"Turbo" was added without a recorded reason.

**Resolution:**  
3 presets: x1, x3, x6, with Normal (x3) as default and no division.

**Rule:** Take the values for a new module from the keyboard that already works.

---

## ERR-005 · Scroll only toggles; production scrolls while held

**Type:** Review  
**Severity:** Functional

**Root Cause:**  
The module copied the QMK `SCR_TOG` (press to switch). The keyboard in
production scrolls only while `SCR` is held (`&mo SCROLL`). Moving to toggle
would change how DevH's customers use it, and was not decided.

**Resolution:**  
Added the `SCRL_HOLD` action: scroll on at press, off at release. The
toggle action stays in the code, unused on the Corne.

**Rule:** A new module must keep the keyboard's current behavior unless a change is decided.

---

## ERR-006 · Processor binding without `track-remainders`: `..._P_track_remainders undeclared`

**Type:** Compilation (first build where a keyboard listener used the processor: Corne clone, build #8, commit `bc36406`)  
**Severity:** Fatal (the right half does not build)

**Symptom:**  
The build stops inside ZMK's own file `app/src/pointing/input_listener.c`:

```
error: 'DT_N_S_input_processors_S_dpi_scroll_proc_P_track_remainders' undeclared here
(not in a function); did you mean 'DT_N_S_input_processors_S_dpi_scroll_proc_P_compatible'?
```

**Root Cause:**  
ZMK's input listener reads the boolean `track-remainders` from **every** processor node in `input-processors` (`DT_PROP(DT_PHANDLE_BY_IDX(n, input_processors, idx), track_remainders)`) to size its remainder storage. ZMK's own processors declare the property in their bindings (ZMK v0.3 docs of the scaler: "`track-remainders`: boolean flag that indicates callers should allow the processor to track remainders between events"). After ERR-003 the binding of this module is self-contained and did not declare it, so the macro does not exist. Build #7 did not fail because no listener used the processor yet; build #8 was the first one that did.

**Resolution:**  
`dts/bindings/input/zmk,input-processor-dpi-scroll.yaml` now declares `track-remainders` (boolean, not required). The node leaves it unset, which means false: this processor does not track remainders.
Verified: Corne clone build #9 (commit `1e5b4b4`) is green.

**Rule:** A custom input processor binding must declare every property that ZMK's listener reads from a processor node. Making the binding self-contained (ERR-003) means copying what ZMK's own bindings provide. The first build where a listener uses the processor is the real test, and the listener macros may report more missing pieces, one at a time.
