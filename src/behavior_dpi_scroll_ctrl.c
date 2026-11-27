/*
 * DevH shared ZMK module: control behaviors of the DPI/scroll processor.
 * One driver, one node per button. Each node has no keymap parameter; its
 * action is fixed in the `action` property (see
 * include/dt-bindings/zmk/dpi_scroll.h and REQUIREMENTS.md).
 *
 * Version 2 (2026-11-26). NOT YET COMPILED OR FLASHED, see the note at the
 * top of src/input_processor_dpi_scroll.c.
 */

#define DT_DRV_COMPAT zmk_behavior_dpi_scroll_ctrl

#include <stdbool.h>
#include <stdint.h>
#include <errno.h>
#include <zephyr/device.h>
#include <zephyr/kernel.h>
#include <drivers/behavior.h>
#include <zmk/behavior.h>

#include <dt-bindings/zmk/dpi_scroll.h>

#if DT_HAS_COMPAT_STATUS_OKAY(DT_DRV_COMPAT)

/* Implemented in input_processor_dpi_scroll.c */
extern void dpi_scroll_cycle(void);
extern void dpi_scroll_step_up(void);
extern void dpi_scroll_step_down(void);
extern void dpi_scroll_toggle_mode(void);
extern void dpi_scroll_set_mode(bool on);

struct dpi_scroll_ctrl_config {
    uint8_t action;
};

static int dpi_scroll_ctrl_init(const struct device *dev) {
    return 0;
}

static int on_keymap_binding_pressed(struct zmk_behavior_binding *binding,
                                      struct zmk_behavior_binding_event event) {
    const struct device *dev = zmk_behavior_get_binding(binding->behavior_dev);
    if (dev == NULL) {
        return -ENODEV;
    }
    const struct dpi_scroll_ctrl_config *cfg = dev->config;

    switch (cfg->action) {
    case DPI_CYC:
        dpi_scroll_cycle();
        break;
    case DPI_STEP_UP:
        dpi_scroll_step_up();
        break;
    case DPI_STEP_DOWN:
        dpi_scroll_step_down();
        break;
    case SCRL_TOG:
        dpi_scroll_toggle_mode();
        break;
    case SCRL_HOLD:
        dpi_scroll_set_mode(true);
        break;
    default:
        return -ENOTSUP;
    }
    return 0;
}

static int on_keymap_binding_released(struct zmk_behavior_binding *binding,
                                       struct zmk_behavior_binding_event event) {
    const struct device *dev = zmk_behavior_get_binding(binding->behavior_dev);
    if (dev == NULL) {
        return -ENODEV;
    }
    const struct dpi_scroll_ctrl_config *cfg = dev->config;

    if (cfg->action == SCRL_HOLD) {
        dpi_scroll_set_mode(false);
    }
    return 0;
}

static const struct behavior_driver_api dpi_scroll_ctrl_driver_api = {
    .binding_pressed = on_keymap_binding_pressed,
    .binding_released = on_keymap_binding_released,
};

#define DPI_SCROLL_CTRL_INST(n)                                                                   \
    static const struct dpi_scroll_ctrl_config dpi_scroll_ctrl_config_##n = {                     \
        .action = DT_INST_PROP(n, action),                                                        \
    };                                                                                            \
    BEHAVIOR_DT_INST_DEFINE(n, dpi_scroll_ctrl_init, NULL, NULL, &dpi_scroll_ctrl_config_##n,     \
                             POST_KERNEL, CONFIG_KERNEL_INIT_PRIORITY_DEFAULT,                    \
                             &dpi_scroll_ctrl_driver_api);

DT_INST_FOREACH_STATUS_OKAY(DPI_SCROLL_CTRL_INST)

#endif /* DT_HAS_COMPAT_STATUS_OKAY(DT_DRV_COMPAT) */
