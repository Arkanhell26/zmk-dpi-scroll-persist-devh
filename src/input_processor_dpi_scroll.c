/*
 * DevH shared ZMK module: stateful DPI-scaling / scroll-mode input
 * processor. Concept ported from QMK Modules/cirque-trackpad/logic.c
 * (pointing_device_task_user scroll swap + cycle_dpi + EEPROM persistence).
 * See REQUIREMENTS.md.
 *
 * Version 2 (2026-11-26). NOT YET COMPILED OR FLASHED. The names below follow
 * ZMK's input-processor driver API but have not been built against a real
 * ZMK v0.3 checkout. Expect small fixes on the first build (ERROR_LOG.md).
 */

#define DT_DRV_COMPAT zmk_input_processor_dpi_scroll

#include <stdbool.h>
#include <stdint.h>
#include <errno.h>
#include <string.h>
#include <zephyr/device.h>
#include <zephyr/kernel.h>
#include <zephyr/input/input.h>
#include <zephyr/dt-bindings/input/input-event-codes.h>
#include <zephyr/settings/settings.h>
#include <zephyr/logging/log.h>

#include <drivers/input_processor.h>
#include <dt-bindings/zmk/dpi_scroll.h>

LOG_MODULE_REGISTER(dpi_scroll_proc, CONFIG_ZMK_LOG_LEVEL);

#if DT_HAS_COMPAT_STATUS_OKAY(DT_DRV_COMPAT)

/* ---------------------------------------------------------------
 * DPI PRESETS: a multiplier applied to what the trackpad reports.
 * Same values the working keyboard uses today (zip_xy_scaler 1 1,
 * 3 1, 6 1 in cornecirque_right.overlay). Normal is the default.
 * --------------------------------------------------------------- */
#define DPI_PRESET_COUNT   3
#define DPI_PRESET_DEFAULT 1 /* Normal */

struct dpi_scale_factor {
    uint8_t mul;
    uint8_t div;
};

static const struct dpi_scale_factor dpi_scale[DPI_PRESET_COUNT] = {
    {1, 1}, /* Slow   */
    {3, 1}, /* Normal */
    {6, 1}, /* Fast   */
};

/* Scroll direction. If scrolling feels backwards on the keyboard, change
 * 1 to 0 here (one-line fix). Not checked on hardware yet. */
#define DPI_SCROLL_INVERT_Y 1

/* ---------------------------------------------------------------
 * PERSISTED STATE
 * Only dpi_index survives a reboot. Scroll mode always starts off.
 * --------------------------------------------------------------- */
struct dpi_scroll_settings {
    uint8_t dpi_index;
} __packed;

static struct dpi_scroll_settings persisted = {.dpi_index = DPI_PRESET_DEFAULT};
static bool scroll_mode = false;

static void dpi_scroll_save(void) {
    settings_save_one("dpi_scroll/cfg", &persisted, sizeof(persisted));
}

static int dpi_scroll_settings_set(const char *name, size_t len, settings_read_cb read_cb,
                                    void *cb_arg) {
    if (strcmp(name, "cfg") == 0 && len == sizeof(persisted)) {
        struct dpi_scroll_settings loaded;
        int rc = read_cb(cb_arg, &loaded, sizeof(loaded));
        if (rc < 0) {
            return rc;
        }
        /* Ignore a stored value that is not a valid preset. */
        if (loaded.dpi_index < DPI_PRESET_COUNT) {
            persisted = loaded;
        }
        return 0;
    }
    return -ENOENT;
}

SETTINGS_STATIC_HANDLER_DEFINE(dpi_scroll, "dpi_scroll", NULL, dpi_scroll_settings_set, NULL,
                                NULL);

/* ---------------------------------------------------------------
 * CONTROL FUNCTIONS: called by behavior_dpi_scroll_ctrl.c.
 * --------------------------------------------------------------- */
void dpi_scroll_cycle(void) {
    persisted.dpi_index = (persisted.dpi_index + 1) % DPI_PRESET_COUNT;
    dpi_scroll_save();
}

void dpi_scroll_step_up(void) {
    if (persisted.dpi_index < DPI_PRESET_COUNT - 1) {
        persisted.dpi_index++;
        dpi_scroll_save();
    }
}

void dpi_scroll_step_down(void) {
    if (persisted.dpi_index > 0) {
        persisted.dpi_index--;
        dpi_scroll_save();
    }
}

void dpi_scroll_toggle_mode(void) {
    scroll_mode = !scroll_mode;
}

void dpi_scroll_set_mode(bool on) {
    scroll_mode = on;
}

/* ---------------------------------------------------------------
 * INPUT EVENT HANDLING: runs on every trackpad movement event.
 * --------------------------------------------------------------- */
static int dpi_scroll_handle_event(const struct device *dev, struct input_event *event,
                                    uint32_t param1, uint32_t param2,
                                    struct zmk_input_processor_state *state) {
    if (event->type != INPUT_EV_REL) {
        return ZMK_INPUT_PROC_CONTINUE;
    }

    if (scroll_mode) {
        /* X/Y movement becomes horizontal/vertical scroll, not scaled. */
        if (event->code == INPUT_REL_X) {
            event->code = INPUT_REL_HWHEEL;
        } else if (event->code == INPUT_REL_Y) {
            event->code = INPUT_REL_WHEEL;
            if (DPI_SCROLL_INVERT_Y) {
                event->value = -event->value;
            }
        }
        return ZMK_INPUT_PROC_CONTINUE;
    }

    if (event->code == INPUT_REL_X || event->code == INPUT_REL_Y) {
        event->value = (event->value * dpi_scale[persisted.dpi_index].mul) /
                       dpi_scale[persisted.dpi_index].div;
    }

    return ZMK_INPUT_PROC_CONTINUE;
}

static const struct zmk_input_processor_driver_api dpi_scroll_driver_api = {
    .handle_event = dpi_scroll_handle_event,
};

static int dpi_scroll_init(const struct device *dev) {
    return 0;
}

#define DPI_SCROLL_INST(n)                                                                        \
    DEVICE_DT_INST_DEFINE(n, dpi_scroll_init, NULL, NULL, NULL, POST_KERNEL, 50,                   \
                           &dpi_scroll_driver_api);

DT_INST_FOREACH_STATUS_OKAY(DPI_SCROLL_INST)

#endif /* DT_HAS_COMPAT_STATUS_OKAY(DT_DRV_COMPAT) */
