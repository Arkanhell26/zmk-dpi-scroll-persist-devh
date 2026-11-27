# DevH shared ZMK module: DPI cycling + scroll hold/toggle + persistence.
# Ported concept from QMK Modules/cirque-trackpad/logic.c.

zephyr_include_directories(include)

zephyr_library()

zephyr_library_sources_ifdef(CONFIG_DPI_SCROLL_MODULE src/input_processor_dpi_scroll.c)
zephyr_library_sources_ifdef(CONFIG_DPI_SCROLL_MODULE src/behavior_dpi_scroll_ctrl.c)
