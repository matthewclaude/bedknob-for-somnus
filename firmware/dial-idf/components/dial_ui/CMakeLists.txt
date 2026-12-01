idf_component_register(
    SRCS "ui_router.c" "ui_screens.c" "scr_connecting.c" "scr_pad_discovery.c" "scr_setup.c" "scr_dial.c"
         "scr_netpick.c" "scr_passkey.c"
         "scr_menu.c" "scr_wifi.c" "scr_about.c" "scr_update.c" "scr_updating.c" "scr_update_prompt.c"
         "scr_standby.c" "scr_welcome.c"
         "scr_settings.c" "scr_bed_mode_confirm.c" "scr_pad_address.c" "scr_adjust_mode.c" "scr_brightness_menu.c" "scr_brightness.c" "scr_night_mode.c" "scr_night_face.c" "scr_standby_face.c" "scr_timezone.c" "dial_palette.c" "dial_list.c" "dial_font_num_88.c" "dial_font_num_140.c" "dial_font_icons_16.c" "dial_font_icons_20.c"
    INCLUDE_DIRS "."
    REQUIRES dial_state
    PRIV_REQUIRES esp_timer dial_haptics dial_power dial_display esp_app_format dial_ota esp_wifi dial_net dial_time)

# lv_font_conv emits a font source that includes "lvgl.h" directly (not via
# the project's lv_conf-relative path) unless told to use the simple include.
set_source_files_properties(dial_font_num_88.c dial_font_num_140.c dial_font_icons_16.c
    dial_font_icons_20.c PROPERTIES
    COMPILE_OPTIONS -DLV_LVGL_H_INCLUDE_SIMPLE)
