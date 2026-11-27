/*
 * Action codes for the &dpi_* / &scroll_* behaviors of this module.
 * They are set in the `action` property of each behavior node, not typed
 * in the keymap. See REQUIREMENTS.md.
 *
 *   DPI_CYC       next preset, wraps around (Slow > Normal > Fast > Slow)
 *   DPI_STEP_UP   next preset, stops at the last one      (for encoders)
 *   DPI_STEP_DOWN previous preset, stops at the first one (for encoders)
 *   SCRL_TOG      press = switch scroll mode on/off
 *   SCRL_HOLD     scroll mode on while the key is held, off on release
 */

#pragma once

#define DPI_CYC       0
#define DPI_STEP_UP   1
#define DPI_STEP_DOWN 2
#define SCRL_TOG      3
#define SCRL_HOLD     4
