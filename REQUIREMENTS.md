# DPI Cycle + Scroll + Persistence Module (ZMK)

**Author:** Miguel A. Moreno (IDORU)  
**Date:** November 21, 2026 (version 1) — Updated November 27, 2026 (version 2.1)  
**Firmware:** ZMK v0.3  
**Status:** compiles in the Corne clone and is used by its trackpad listener (build #9 green). Not tested on hardware yet (test sent to the armador on 2026-11-27).

Ported idea from `QMK Modules/cirque-trackpad/logic.c`. ZMK has no built-in
way to change the trackpad speed or the cursor/scroll mode from a key press,
so this is a real out-of-tree Zephyr module with C code: one **input
processor** that keeps the state, and one **behavior** that changes it.

## 1. What it does

- **DPI presets**: 3 speeds, a multiplier on what the trackpad reports:

  | Preset | Multiplier | Same as today's keyboard |
  |--------|-----------|--------------------------|
  | Slow | x1 | `zip_xy_scaler 1 1` |
  | Normal (default) | x3 | `zip_xy_scaler 3 1` |
  | Fast | x6 | `zip_xy_scaler 6 1` |

- **DPI persistence**: the selected preset is saved and survives a reboot.
- **Scroll mode**: the trackpad X/Y movement becomes horizontal/vertical
  scroll. It always starts off after a reboot.
- No keymap layer is involved. All state lives inside the processor.

## 2. Buttons (behaviors)

One driver, one node per button. No parameter in the keymap. The action is
fixed in the node's `action` property.

| Action (`dpi_scroll.h`) | What it does | Used on the Corne? |
|-------------------------|--------------|--------------------|
| `DPI_CYC` | Next preset, wraps around | Yes, **DPI Cycle** |
| `SCRL_HOLD` | Scroll while the key is held, cursor again on release | Yes, **Scroll (hold)** |
| `SCRL_TOG` | Press to switch scroll on/off | No (code kept) |
| `DPI_STEP_UP` / `DPI_STEP_DOWN` | Next / previous preset, stops at the ends | No (for a board with an encoder) |

Why no parameter: ZMK Studio has to show each button in a list. A button
without parameter needs nothing else to be chosen. (Reasoned, not verified.)

## 3. How to add it to a keyboard repo

1. In `config/west.yml`, add this repo as a project (it must be public).
2. The `Kconfig` option `DPI_SCROLL_MODULE` is `y` by default when
   `ZMK_POINTING` and `SETTINGS` are on. No `.conf` line is needed.
3. In the keymap, declare one processor and the buttons you use:

   ```dts
   #include <dt-bindings/zmk/dpi_scroll.h>

   / {
       input_processors {
           dpi_scroll_proc: dpi_scroll_proc {
               compatible = "zmk,input-processor-dpi-scroll";
               #input-processor-cells = <0>;
           };
       };

       behaviors {
           dpi_cycle: dpi_cycle {
               compatible = "zmk,behavior-dpi-scroll-ctrl";
               #binding-cells = <0>;
               display-name = "DPI Cycle";
               action = <DPI_CYC>;
           };
           scroll_hold: scroll_hold {
               compatible = "zmk,behavior-dpi-scroll-ctrl";
               #binding-cells = <0>;
               display-name = "Scroll (hold)";
               action = <SCRL_HOLD>;
           };
       };
   };
   ```
4. In the trackpad's input listener, use the processor instead of the
   per-layer `zip_xy_scaler` and scroll nodes:
   `input-processors = <&dpi_scroll_proc>;`
5. Put `&dpi_cycle` and `&scroll_hold` on keys. Add more nodes the same way
   for other actions.

## 4. Files

| File | Role |
|------|------|
| `zephyr/module.yml` | Makes the folder a module. `dts_root: .` lets the build find `dts/bindings` and `include/dt-bindings` |
| `CMakeLists.txt`, `Kconfig` | Build the two C files when `DPI_SCROLL_MODULE` is on |
| `include/dt-bindings/zmk/dpi_scroll.h` | Action constants |
| `dts/bindings/behaviors/...ctrl.yaml` | Binding of the button (zero parameters, `action` property) |
| `dts/bindings/input/...dpi-scroll.yaml` | Binding of the processor |
| `src/input_processor_dpi_scroll.c` | State, saving, and the movement handler |
| `src/behavior_dpi_scroll_ctrl.c` | The buttons |

## 5. Not verified (check on the first build and on hardware)

These could not be checked here (GitHub pages were not readable by the
tool). A compile error or odd behavior in them is expected, not a design problem.

- Name of the ZMK binding files this module relies on (`zero_param.yaml` for
  the behavior). The processor binding was made self-contained (`base.yaml`)
  to avoid guessing a ZMK file name.
- ZMK v0.3 input-processor API: `drivers/input_processor.h`,
  `zmk_input_processor_driver_api`, the `handle_event` signature. The C code
  compiled (build #7). The binding was missing `track-remainders`, read by
  ZMK's input listener (ERR-006). Other listener requirements, if any, show up
  one at a time in the build.
- ZMK v0.3 behavior API: `zmk_behavior_get_binding()`,
  `BEHAVIOR_DT_INST_DEFINE` arguments.
- That ZMK loads saved settings at boot (so the preset comes back).
- Scroll direction (`DPI_SCROLL_INVERT_Y` in the processor file).
- That the stock scroll mapper and this module scroll at the same speed.
- That ZMK Studio lists the buttons.
