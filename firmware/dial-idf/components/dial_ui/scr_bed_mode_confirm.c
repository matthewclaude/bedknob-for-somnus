/*
 * SCR_BED_MODE_CONFIRM — "Dual sides?" confirmation, raised by Settings ›
 * Bed Mode when the user switches One Bed -> Dual Sides
 * (docs/REPORT-local-api-audit.md M2). The Local API has no zone-mode field,
 * so the dial cannot check the pad itself. On a single-zone pad a side1
 * write is undefined, and on the bench a side1 power-on switched both sides
 * (bench-logs/2026-09-30-sidepick-attach5.log). So the setting is only saved
 * once the user confirms it matches the Somnus app. Switching back to One
 * Bed is the safe direction and needs no confirmation (scr_settings.c).
 *
 * Layout and behaviour reuse scr_update_prompt.c's confirmation sheet:
 * full-screen sheet, title, short wrapped body, a >=88px primary button and
 * a >=72px secondary button, and the same short input guard so the second
 * tap of a quick double-tap on the Settings row cannot land on Confirm.
 * Unlike that sheet it is reached by a deliberate tap and returns to
 * SCR_SETTINGS either way. Swipe right is Cancel, like every other Settings
 * sub-screen's back gesture. Leaving any other way (standby, a phase change)
 * saves nothing, so the bed mode stays One Bed.
 */
#include "ui_screens_internal.h"
#include "dial_haptics.h"

#define SCREEN_W  360
#define SHEET_H   360
#define CONFIRM_GUARD_MS 400   // same value and reason as OTA_PROMPT_GUARD_MS

static lv_obj_t *s_sheet;
static lv_obj_t *s_title_lbl, *s_body_lbl;
static lv_obj_t *s_btn_ok, *s_btn_ok_lbl;
static lv_obj_t *s_btn_cancel, *s_btn_cancel_lbl;
static uint32_t  s_created_at_tick;

static void back_to_settings(void)
{
    ui_router_go(SCR_SETTINGS, NULL, LV_SCR_LOAD_ANIM_MOVE_RIGHT);
}

// Saves Dual Sides exactly the way scr_settings.c's row_bed_mode_cb saves a
// bed-mode change: persist, then apply live on the worker task.
static void btn_ok_cb(lv_event_t *e)
{
    (void)e;
    if (lv_tick_elaps(s_created_at_tick) < CONFIRM_GUARD_MS) return;
    dial_haptics_play(HAPTIC_CONFIRM);
    dial_state_set_zone_mode(false);
    app_cmd_t cmd = { .kind = CMD_PAD_SETTINGS_CHANGED };
    dial_cmd_post(&cmd);
    back_to_settings();
}

static void btn_cancel_cb(lv_event_t *e)
{
    (void)e;
    if (lv_tick_elaps(s_created_at_tick) < CONFIRM_GUARD_MS) return;
    dial_haptics_play(HAPTIC_TICK);
    back_to_settings();
}

static void apply_palette(void)
{
    const dial_palette_t *pal = PAL();
    lv_obj_set_style_bg_color(s_sheet, pal->surface, 0);
    lv_obj_set_style_text_color(s_title_lbl, pal->ink_primary, 0);
    lv_obj_set_style_text_color(s_body_lbl, pal->ink_secondary, 0);
    // Primary / secondary looks: same tokens as scr_update_prompt.c.
    lv_obj_set_style_bg_color(s_btn_ok, pal->surface, 0);
    lv_obj_set_style_border_color(s_btn_ok, pal->ink_primary, 0);
    lv_obj_set_style_text_color(s_btn_ok_lbl, pal->ink_primary, 0);
    lv_obj_set_style_bg_color(s_btn_cancel, pal->surface, 0);
    lv_obj_set_style_border_color(s_btn_cancel, pal->track, 0);
    lv_obj_set_style_text_color(s_btn_cancel_lbl, pal->ink_secondary, 0);
}

static lv_obj_t *make_btn(lv_coord_t w, lv_coord_t h, lv_coord_t border, lv_coord_t y,
                          const char *txt, lv_event_cb_t cb, lv_obj_t **lbl_out)
{
    lv_obj_t *btn = dial_btn_create(s_sheet);
    lv_obj_set_size(btn, w, h);
    lv_obj_set_style_radius(btn, 20, 0);
    lv_obj_set_style_border_width(btn, border, 0);
    lv_obj_align(btn, LV_ALIGN_TOP_MID, 0, y);
    lv_obj_add_event_cb(btn, cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t *lbl = lv_label_create(btn);
    lv_obj_set_style_text_font(lbl, &lv_font_montserrat_20, 0);
    lv_label_set_text(lbl, txt);
    lv_obj_center(lbl);
    *lbl_out = lbl;
    return btn;
}

static void create(lv_obj_t *scr, void *arg)
{
    (void)arg;
    s_created_at_tick = lv_tick_get();
    lv_obj_set_style_bg_color(scr, PAL()->bg, 0);

    s_sheet = lv_obj_create(scr);
    lv_obj_set_size(s_sheet, SCREEN_W, SHEET_H);
    lv_obj_set_pos(s_sheet, 0, 0);
    lv_obj_set_style_radius(s_sheet, 0, 0);
    lv_obj_set_style_border_width(s_sheet, 0, 0);
    lv_obj_set_style_bg_opa(s_sheet, LV_OPA_COVER, 0);
    lv_obj_clear_flag(s_sheet, LV_OBJ_FLAG_SCROLLABLE);

    s_title_lbl = lv_label_create(s_sheet);
    lv_obj_set_style_text_font(s_title_lbl, &lv_font_montserrat_20, 0);
    lv_label_set_text(s_title_lbl, "Dual sides?");
    lv_obj_align(s_title_lbl, LV_ALIGN_TOP_MID, 0, 30);

    // Line breaks are explicit so every line stays inside the round panel's
    // chord at its own height (the top band narrows fast).
    s_body_lbl = lv_label_create(s_sheet);
    lv_obj_set_width(s_body_lbl, 300);
    lv_label_set_long_mode(s_body_lbl, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_font(s_body_lbl, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_align(s_body_lbl, LV_TEXT_ALIGN_CENTER, 0);
    lv_label_set_text(s_body_lbl,
                      "Must match the pad's setting\n"
                      "in the Somnus app. On a one-zone\n"
                      "pad, a side 2 change can\n"
                      "switch both sides.");
    lv_obj_align(s_body_lbl, LV_ALIGN_TOP_MID, 0, 62);

    s_btn_ok     = make_btn(300, 88, 2, 140, "Confirm", btn_ok_cb, &s_btn_ok_lbl);
    s_btn_cancel = make_btn(220, 72, 1, 238, "Cancel", btn_cancel_cb, &s_btn_cancel_lbl);

    apply_palette();
}

static void destroy(void)
{
    s_sheet = s_title_lbl = s_body_lbl = NULL;
    s_btn_ok = s_btn_ok_lbl = s_btn_cancel = s_btn_cancel_lbl = NULL;
}

static void on_state(const app_state_t *st)
{
    (void)st;
    if (s_sheet) apply_palette();
}

// Two buttons, no list: nothing for the knob to walk (same as
// scr_update_prompt.c).
static bool on_knob(int detents) { (void)detents; return false; }

static bool on_gesture(lv_dir_t dir)
{
    if (dir != LV_DIR_RIGHT) return false;
    back_to_settings();   // swipe back = Cancel; nothing saved
    return true;
}

const ui_screen_t scr_bed_mode_confirm = {
    .create = create, .destroy = destroy, .on_state = on_state,
    .on_knob = on_knob, .on_gesture = on_gesture,
};
