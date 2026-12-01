/*
 * SCR_SETTINGS — full-screen scrollable settings list. Reached from the menu
 * face (scr_menu.c's "Settings" row); swipe right returns there. Wi-Fi and
 * software-update controls live on their own menu sub-screens (scr_wifi.c /
 * scr_about.c), so this list is only the preference + account rows.
 *
 * Rows >=72px tall: label (Mont 24) left, value (Mont 16) right-aligned,
 * living in a rotor list (dial_list.h — snap-centered focus row, edge rows
 * zoomed/faded for the round panel; knob walks one row per detent, a finger
 * drag free-scrolls then snaps). Tap activates a row. The two destructive
 * rows (re-link/factory reset) use a tap-twice-within-3s confirm pattern
 * instead of firing immediately. "Brightness" is a plain navigation row,
 * like Scale/Units/Rotation/Haptics: a tap opens the SCR_BRIGHTNESS_MENU
 * submenu (scr_brightness_menu.c), which holds the actual Day/Night rows —
 * collapsed out of this list (M7) so a single value cell here never has to
 * summarize two independent percentages.
 *
 * Row order (owner-approved): Back, Brightness, Scale, Units, Haptics,
 * Rotation, Factory reset. Settings a user returns to sit on top —
 * brightness on a bedside device is the one people actually revisit most.
 * Install-once display prefs (Scale/Units/Haptics/Rotation) sit below that;
 * the destructive row stays last. ("Adjustment mode" used to open this list
 * — see below for why it's hidden now, not why it's gone from the order.)
 *
 * Away mode and Re-link Orion were removed along with the rest of the Orion
 * OAuth/MCP pipeline (see components/dial_somnus): the pad's local API has
 * no away-mode endpoint, and dial_somnus is an unauthenticated local client
 * with no token to re-link.
 *
 * "Adjustment mode" (Schedule/Hold) is HIDDEN from this list, not removed
 * (2026-09-02, bring-up log 9.6 / docs/SPEC-dial-side-scheduling.md item 1):
 * its only consumers, main.c's temp_write_phase()/sleep_phase_now(), did not
 * survive the Somnus port's worker_task rewrite and were never replaced, so
 * the preference is currently read by nothing outside the UI — a user could
 * change it here and nothing downstream would act on it. The pref, its NVS
 * key, and scr_adjust_mode.c all stay in the tree exactly as they are (same
 * dormant treatment as app_state_t.away above), ready to start working again
 * the moment a real write path exists — see docs/SPEC-dial-side-scheduling.md.
 * This is a Settings-list change only: the screen itself (SCR_ADJUST_MODE)
 * is still fully reachable via scr_dial.c's power-disc long-press, so it is
 * not dead code and nothing about it needed deleting.
 *
 * "Night mode" (docs/SPEC-night-window.md) sits directly below Brightness:
 * brightness, night mode and screen timeout are all "what the dial does in a
 * dark room". Opens the Off/preset picker sub-screen (scr_night_mode.c) like
 * Timezone/Pad Address do their own sub-screens — three choices don't fit a
 * value column plus a tap-to-cycle idiom the way Rotation's four do. Value
 * cell can carry the §7 "no clock" / "set timezone" annotation, which is
 * also why this isn't a plain in-place toggle.
 *
 * "Screen timeout" (the lock-screen/standby idle threshold, dial_power's
 * STANDBY level — owner request: "a configurable lock screen timer... in an
 * appropriate location") sits right after Night mode: all three rows
 * govern what the panel is doing when nobody's touching it, so they read as
 * one group rather than being split across the list. Tap cycles through the
 * four values dial_state.h's DIAL_SCR_TIMEOUT_CHOICES offers (5s/15s/30s/1m
 * — same idiom as Rotation below, not a submenu; four values don't need
 * one).
 *
 * "Standby face" (docs/SPEC-standby-face.md §3/§4) sits directly under
 * Screen timeout because it describes what the timeout leads to:
 * Temperature (the dial face, dimmed) or Clock (scr_standby.c). Opens the
 * two-choice picker sub-screen (scr_standby_face.c) in Night face's shape.
 * Always present, unlike Night face — the standby tier is reached by day
 * and by night alike, so there is no state in which the row would lie.
 *
 * "Timezone" (docs/SPEC-timezone-source.md) sits right after Rotation, still
 * inside the install-once display-prefs group (Scale/Units/Haptics/Rotation)
 * rather than mixed in with Pad Address/Bed Mode below: it's a device/display
 * setting like those four, not a pad-connection one. Opens the curated
 * picker sub-screen (scr_timezone.c) like Pad Address does its own text
 * entry — a value column here can't show 12 choices, and the on-device
 * picker is the whole point (the Wi-Fi setup portal already sets this for
 * anyone who provisioned through a browser; this row is the backstop for
 * everyone else, and the ONLY way to change it after initial setup at all).
 *
 * "Pad Address" and "Bed Mode" (replacing the compile-time SOMNUS_DEFAULT_*
 * macros dial_somnus.h's own header note asks for a real Settings row to
 * replace) sit right after Timezone: like Scale/Units/Haptics/Rotation
 * they're install-once — set when the dial first meets its pad, rarely
 * touched again — but they're pad-connection settings, not display prefs, so
 * they get their own pair at the end of that group rather than being mixed
 * into it. Pad Address opens the text-entry sub-screen (scr_pad_address.c);
 * Bed Mode is a plain in-place toggle, same idiom as Scale/Units. Both apply
 * live via CMD_PAD_SETTINGS_CHANGED — see main.c's handle_immediate_cmd —
 * with no reboot required.
 */
#include "ui_screens_internal.h"
#include "dial_haptics.h"
#include "dial_list.h"
#include "dial_display.h"
#include "dial_time.h"

#define CY 180
#define ROW_H          76
#define CONFIRM_WINDOW_MS 3000

static lv_obj_t *s_title_lbl;
static lv_obj_t *s_list;
static lv_obj_t *s_val_scale, *s_val_units, *s_val_haptics, *s_val_rotation;
static lv_obj_t *s_val_night_mode;
// s_row_night_face doubles as "does the Night face row currently exist" —
// NULL while night_on is false (see sync_night_face_row).
static lv_obj_t *s_row_night_face;
static lv_obj_t *s_val_night_face;
static lv_obj_t *s_val_screen_timeout;
static lv_obj_t *s_val_standby_face;
static lv_obj_t *s_val_timezone;
static lv_obj_t *s_val_pad_address, *s_val_bed_mode;

typedef enum { CONFIRM_FACTORY = 0, CONFIRM_COUNT } confirm_id_t;
static lv_obj_t   *s_val_confirm[CONFIRM_COUNT];
static confirm_id_t s_armed = CONFIRM_COUNT;   // CONFIRM_COUNT = "none armed"
static uint32_t     s_armed_at_ms;
static lv_timer_t   *s_confirm_timer;

/* ---- row factory --------------------------------------------------------*/

static lv_obj_t *make_row(lv_obj_t *parent, const char *label_txt, lv_event_cb_t cb, lv_obj_t **value_out)
{
    lv_obj_t *row = lv_obj_create(parent);
    lv_obj_set_size(row, LV_PCT(100), ROW_H);
    lv_obj_set_style_bg_opa(row, LV_OPA_TRANSP, 0);
    lv_obj_set_style_radius(row, 0, 0);
    lv_obj_set_style_border_width(row, 1, 0);
    lv_obj_set_style_border_side(row, LV_BORDER_SIDE_BOTTOM, 0);
    // 36px side insets, not 20: rows near the top/bottom of the list sit
    // where the round panel's chord is narrower, and 20 put label/value
    // ends outside the visible circle (owner-reported clipping).
    lv_obj_set_style_pad_hor(row, 36, 0);
    lv_obj_clear_flag(row, LV_OBJ_FLAG_SCROLLABLE);
    if (cb) lv_obj_add_event_cb(row, cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *lbl = lv_label_create(row);
    lv_obj_set_style_text_font(lbl, &lv_font_montserrat_24, 0);
    lv_label_set_text(lbl, label_txt);
    lv_obj_align(lbl, LV_ALIGN_LEFT_MID, 0, 0);

    lv_obj_t *val = lv_label_create(row);
    lv_obj_set_style_text_font(val, &lv_font_montserrat_16, 0);
    lv_label_set_text(val, "");
    lv_obj_align(val, LV_ALIGN_RIGHT_MID, 0, 0);
    if (value_out) *value_out = val;

    return row;
}

/* ---- confirm-row helper (re-link / Wi-Fi reset / factory reset) --------- */

static void confirm_set_label(confirm_id_t id, const char *txt)
{
    if (s_val_confirm[id]) lv_label_set_text(s_val_confirm[id], txt);
}

static void confirm_disarm(void)
{
    if (s_armed != CONFIRM_COUNT) confirm_set_label(s_armed, "");
    s_armed = CONFIRM_COUNT;
}

// Ticks while a confirm row is armed, so the "tap again" prompt reverts if
// the 3s window lapses without a second tap.
static void confirm_timer_cb(lv_timer_t *t)
{
    (void)t;
    if (s_armed != CONFIRM_COUNT && lv_tick_elaps(s_armed_at_ms) >= CONFIRM_WINDOW_MS)
        confirm_disarm();
}

// Returns true if this tap landed within the window of a matching prior tap
// (i.e. the action should fire now).
static bool confirm_tap(confirm_id_t id)
{
    if (s_armed == id && lv_tick_elaps(s_armed_at_ms) < CONFIRM_WINDOW_MS) {
        confirm_disarm();
        return true;
    }
    confirm_disarm();
    s_armed = id;
    s_armed_at_ms = lv_tick_get();
    confirm_set_label(id, "Tap again to confirm");
    return false;
}

/* ---- row actions ---------------------------------------------------------*/

// Row 0 on every menu sub-screen: swiping right still works, but the gesture
// isn't discoverable on its own (owner feedback), and a row is the one back
// affordance that can't occlude the list it sits in.
static void row_back_cb(lv_event_t *e)
{
    (void)e;
    dial_haptics_play(HAPTIC_TICK);
    ui_router_go(SCR_MENU, NULL, LV_SCR_LOAD_ANIM_MOVE_RIGHT);
}

// Which way is "up" is a property of the room, not the device: the dial's cable
// exits one edge, and on a nightstand that edge is as likely to point at the
// bed as away from it. Cycles 0 -> 90 -> 180 -> 270 and applies immediately, so
// the effect of the tap is the thing you're looking at.
static void row_rotation_cb(lv_event_t *e)
{
    (void)e;
    app_state_t st;
    dial_state_get(&st);
    uint8_t next = (st.rotation + 1) & 3;
    if (!dial_display_set_rotation(next)) {
        dial_haptics_play(HAPTIC_ERROR);   // 90/270 scratch missing since boot (OOM)
        return;
    }
    dial_state_set_rotation(next);
    dial_haptics_play(HAPTIC_TICK);
}

// Setpoint scale: Absolute (°F/°C) <-> Relative (−10…+10 levels). Independent
// of Units below, which continues to govern the absolute readouts (the water
// caption) in either scale.
static void row_scale_cb(lv_event_t *e)
{
    (void)e;
    app_state_t st;
    dial_state_get(&st);
    dial_haptics_play(HAPTIC_TICK);
    dial_state_set_rel_mode(!st.rel_mode);
}

static void row_units_cb(lv_event_t *e)
{
    (void)e;
    app_state_t st;
    dial_state_get(&st);
    dial_haptics_play(HAPTIC_TICK);
    dial_state_set_units_c(!st.units_c);
}

// row_adjust_mode_cb (the "Adjustment mode" row's tap handler) was removed
// from here 2026-09-02 along with the row itself — see this file's header
// comment for why the row is hidden. scr_adjust_mode.c is untouched and
// still reachable via scr_dial.c's power-disc long-press (arg 1+zone); only
// this screen's own entry point (arg 0) lost its row.

// Off -> Low -> High -> Auto -> Off, same cycle-through-a-fixed-set idiom
// row_rotation_cb uses for its four values (just not a plain modulo, since
// the stored numeric values are the legacy NVS encoding — see dial_state.h's
// app_state_t.haptics_level — not this cycle's own display ordering).
static uint8_t next_haptics_level(uint8_t cur)
{
    switch ((haptic_level_t)cur) {
    case HAPTIC_LEVEL_OFF:  return HAPTIC_LEVEL_LOW;
    case HAPTIC_LEVEL_LOW:  return HAPTIC_LEVEL_HIGH;
    case HAPTIC_LEVEL_HIGH: return HAPTIC_LEVEL_AUTO;
    case HAPTIC_LEVEL_AUTO:
    default:                return HAPTIC_LEVEL_OFF;
    }
}

static void row_haptics_cb(lv_event_t *e)
{
    (void)e;
    app_state_t st;
    dial_state_get(&st);
    uint8_t next = next_haptics_level(st.haptics_level);
    // Set the level BEFORE playing the confirm, so the confirm itself is felt
    // at the level the user just chose (silent if they just landed on Off —
    // that silence IS the confirmation there).
    dial_haptics_set_level((haptic_level_t)next);
    dial_state_set_haptics_level(next);
    dial_haptics_play(HAPTIC_CONFIRM);
}

// Opens the Day/Night brightness submenu (scr_brightness_menu.c) — plain
// navigation, same as every other row on this screen. No value label: a
// single cell here can't summarize two independent percentages without
// reading as noise, so the submenu's own Day/Night rows carry those.
static void row_brightness_cb(lv_event_t *e)
{
    (void)e;
    dial_haptics_play(HAPTIC_TICK);
    ui_router_go(SCR_BRIGHTNESS_MENU, NULL, LV_SCR_LOAD_ANIM_MOVE_LEFT);
}

// Opens the Off/preset picker (scr_night_mode.c, docs/SPEC-night-window.md)
// — plain navigation, same as Brightness above. Value cell shows the
// current window (or "Off"), annotated per §7 when the clock the setting
// depends on isn't valid (see on_state).
static void row_night_mode_cb(lv_event_t *e)
{
    (void)e;
    dial_haptics_play(HAPTIC_TICK);
    ui_router_go(SCR_NIGHT_MODE, NULL, LV_SCR_LOAD_ANIM_MOVE_LEFT);
}

// Opens the Number-only/Full picker (scr_night_face.c, docs/SPEC-night-
// face.md §4) — plain navigation, same as Night mode above. Value cell
// shows the current choice. The row itself only exists while night_on is
// true (sync_night_face_row below) — see this file's header comment.
static void row_night_face_cb(lv_event_t *e)
{
    (void)e;
    dial_haptics_play(HAPTIC_TICK);
    ui_router_go(SCR_NIGHT_FACE, NULL, LV_SCR_LOAD_ANIM_MOVE_LEFT);
}

// Present only while night_on is true (docs/SPEC-night-face.md §4: "a
// night-face row on a dial that never enters night is sched_follow's
// grave") — added/removed as a single row, not HIDDEN, same reasoning and
// same mechanism as scr_brightness_menu.c's sync_night_rows: dial_list's
// rotor math derives the focused row from raw child count and
// `index * row_h`, and a hidden child still counts toward both while
// contributing no scroll height, so a HIDDEN row here would silently
// desync the knob from every row beneath it. Unlike that pair, this row
// sits in the MIDDLE of the list (directly under Night mode, docs/SPEC-
// night-face.md §4), not at the end — lv_obj_move_to_index places it right
// after Night mode (row index 3: Back=0, Brightness=1, Night mode=2) every
// time it's (re-)created, so nothing after it ever has to reorder itself.
static void sync_night_face_row(bool want)
{
    if (want && !s_row_night_face) {
        s_row_night_face = make_row(s_list, "Night face", row_night_face_cb, &s_val_night_face);
        lv_obj_move_to_index(s_row_night_face, 3);
        lv_obj_update_layout(s_list);
        lv_event_send(s_list, LV_EVENT_SCROLL, NULL);   // re-run dial_list's zoom/fade pass
    } else if (!want && s_row_night_face) {
        lv_obj_del(s_row_night_face);
        s_row_night_face = NULL;
        s_val_night_face = NULL;
        lv_obj_update_layout(s_list);
        lv_event_send(s_list, LV_EVENT_SCROLL, NULL);
    }
}

// Opens the Temperature/Clock picker (scr_standby_face.c, docs/SPEC-
// standby-face.md §4) — plain navigation like Night face above. Always
// present (see this file's header comment).
static void row_standby_face_cb(lv_event_t *e)
{
    (void)e;
    dial_haptics_play(HAPTIC_TICK);
    ui_router_go(SCR_STANDBY_FACE, NULL, LV_SCR_LOAD_ANIM_MOVE_LEFT);
}

// Screen (lock/standby) timeout: how long the dial sits idle before
// dial_power drops the display to its dim standby face (the dial itself or
// the clock — Standby face, the next row). Cycles
// through the five values dial_state.h's DIAL_SCR_TIMEOUT_CHOICES offers
// (30s/1m/2m/5m/10m — no "Never", see that table's comment), same
// tap-to-advance idiom as Rotation above. Applies immediately with nothing
// further to poke here: dial_power's power_task reads the preference LIVE
// on every 100ms tick (see dial_power.h's dial_power_brightness_changed
// comment for why this pref, unlike brightness, needs no separate "changed"
// call).
static void row_screen_timeout_cb(lv_event_t *e)
{
    (void)e;
    app_state_t st;
    dial_state_get(&st);
    uint16_t next = dial_scr_timeout_next(st.screen_timeout_s);
    dial_haptics_play(HAPTIC_TICK);
    dial_state_set_screen_timeout_s(next);
}

// Opens the curated timezone picker (scr_timezone.c, docs/SPEC-timezone-
// source.md) — plain navigation, same as Adjustment mode/Brightness above.
// Value cell shows the current zone's curated label, the raw IANA string if
// a zone was set but isn't one of the 11 curated choices, or "Not set" if
// none has ever been persisted (see on_state) — the picker itself is where
// the actual choice happens, this row just shows where things stand.
static void row_timezone_cb(lv_event_t *e)
{
    (void)e;
    dial_haptics_play(HAPTIC_TICK);
    ui_router_go(SCR_TIMEZONE, NULL, LV_SCR_LOAD_ANIM_MOVE_LEFT);
}

// Opens the Pad Address text-entry screen (scr_pad_address.c) — plain
// navigation, same as Adjustment mode/Brightness above. Value cell shows the
// currently persisted address (see on_state), scheme stripped for brevity.
static void row_pad_address_cb(lv_event_t *e)
{
    (void)e;
    dial_haptics_play(HAPTIC_TICK);
    ui_router_go(SCR_PAD_ADDRESS, NULL, LV_SCR_LOAD_ANIM_MOVE_LEFT);
}

// "Bed Mode": Somnus app terminology exactly ("One Bed"/"Dual Sides"), not
// the internal single_zone naming dial_somnus.h/app_state_t use — this is
// the one row a user actually reads, so it gets their words, not ours. A
// plain in-place toggle, same idiom as Scale/Units above, not a sub-screen:
// it's one binary choice with no further explanation needed the way
// Adjustment mode's two options do.
//
// One Bed -> Dual Sides is not saved here: it opens SCR_BED_MODE_CONFIRM
// (scr_bed_mode_confirm.c), which saves only on Confirm. The API cannot tell
// the dial the pad's zone mode, and a side1 write to a single-zone pad can
// switch both sides (docs/REPORT-local-api-audit.md M2). Dual Sides -> One
// Bed is the safe direction and saves at once, as before.
static void row_bed_mode_cb(lv_event_t *e)
{
    (void)e;
    bool next_single = !dial_state_get_zone_mode();
    dial_haptics_play(HAPTIC_TICK);
    if (!next_single) {
        ui_router_go(SCR_BED_MODE_CONFIRM, NULL, LV_SCR_LOAD_ANIM_MOVE_LEFT);
        return;
    }
    dial_state_set_zone_mode(next_single);
    // Applied live, not on next boot: dial_somnus_set_zone_mode() must run on
    // the worker task, never here (dial_somnus.h's threading contract), so
    // post through the command queue rather than calling it directly.
    app_cmd_t cmd = { .kind = CMD_PAD_SETTINGS_CHANGED };
    dial_cmd_post(&cmd);
}

static void row_factory_reset_cb(lv_event_t *e)
{
    (void)e;
    if (!confirm_tap(CONFIRM_FACTORY)) return;
    dial_haptics_play(HAPTIC_CONFIRM);
    app_cmd_t cmd = { .kind = CMD_FACTORY_RESET };
    dial_cmd_post(&cmd);
}

/* ---- palette --------------------------------------------------------------*/

static void apply_palette(lv_obj_t *scr)
{
    const dial_palette_t *pal = PAL();
    lv_obj_set_style_bg_color(scr, pal->bg, 0);
    if (s_title_lbl) lv_obj_set_style_text_color(s_title_lbl, pal->ink_secondary, 0);

    uint32_t n = lv_obj_get_child_cnt(s_list);
    for (uint32_t i = 0; i < n; i++) {
        lv_obj_t *row = lv_obj_get_child(s_list, i);
        lv_obj_set_style_border_color(row, pal->track, 0);
        uint32_t rc = lv_obj_get_child_cnt(row);
        for (uint32_t j = 0; j < rc; j++) {
            lv_obj_t *lbl = lv_obj_get_child(row, j);
            lv_obj_set_style_text_color(lbl, j == 0 ? pal->ink_primary : pal->ink_secondary, 0);
        }
    }
}

/* ---- vtable ----------------------------------------------------------------*/

static void create(lv_obj_t *scr, void *arg)
{
    (void)arg;
    s_armed = CONFIRM_COUNT;
    const dial_palette_t *pal = PAL();
    lv_obj_set_style_bg_color(scr, pal->bg, 0);

    app_state_t st_now;
    dial_state_get(&st_now);

    s_list = dial_list_create(scr, ROW_H);

    // No "My side" row: the side is set by swiping on the dial, which sets
    // (and persists) ui_zone, so there is no Settings row for it.
    make_row(s_list, LV_SYMBOL_LEFT "  Back", row_back_cb, NULL);

    // "Adjustment mode" row intentionally omitted here — hidden, not
    // deleted; see this file's header comment and
    // docs/SPEC-dial-side-scheduling.md for why. scr_adjust_mode.c, its NVS
    // pref, and its other entry point (scr_dial.c's power-disc long-press)
    // are untouched.

    make_row(s_list, "Brightness",    row_brightness_cb,    NULL);

    // Night mode's value carries the §7 clock annotation ("9 pm - 7 am - set
    // timezone", up to 224px at Mont 16) — beside the 147px label that is
    // 76px of overprint (2026-09-04 layout audit §2a). So it gets Pad
    // Address's stacked shape below (label nudged up, value on its own
    // full-width LONG_DOT line), and gets it UNCONDITIONALLY: the row's
    // shape must not reflow when the annotation comes and goes.
    lv_obj_t *night_row = make_row(s_list, "Night mode", row_night_mode_cb, &s_val_night_mode);
    lv_obj_align(lv_obj_get_child(night_row, 0), LV_ALIGN_LEFT_MID, 0, -16);
    lv_obj_set_width(s_val_night_mode, LV_PCT(100));
    lv_label_set_long_mode(s_val_night_mode, LV_LABEL_LONG_DOT);
    lv_obj_align(s_val_night_mode, LV_ALIGN_LEFT_MID, 0, 16);
    sync_night_face_row(st_now.night_on);   // present only while night_on (see that function's comment)
    make_row(s_list, "Screen timeout", row_screen_timeout_cb, &s_val_screen_timeout);
    make_row(s_list, "Standby face",  row_standby_face_cb,  &s_val_standby_face);
    make_row(s_list, "Scale",         row_scale_cb,         &s_val_scale);
    make_row(s_list, "Units",         row_units_cb,         &s_val_units);
    make_row(s_list, "Haptics",       row_haptics_cb,       &s_val_haptics);
    make_row(s_list, "Rotation",      row_rotation_cb,      &s_val_rotation);

    // Timezone's raw fallbacks (an IANA name outside the curated 11, or a
    // dial-v1.4.x POSIX rule — see on_state) are 177–187px, past the 120px
    // label's right edge by 9–19px (audit §2b). Same stacked shape as Night
    // mode above, same unconditional rule.
    lv_obj_t *tz_row = make_row(s_list, "Timezone", row_timezone_cb, &s_val_timezone);
    lv_obj_align(lv_obj_get_child(tz_row, 0), LV_ALIGN_LEFT_MID, 0, -16);
    lv_obj_set_width(s_val_timezone, LV_PCT(100));
    lv_label_set_long_mode(s_val_timezone, LV_LABEL_LONG_DOT);
    lv_obj_align(s_val_timezone, LV_ALIGN_LEFT_MID, 0, 16);

    // Pad Address's value is a full URL — too long to share Adjustment
    // mode's label with a right-aligned value, so it gets the same
    // stacked-second-line treatment (label nudged up, value dropped below,
    // full row width, dot-truncated if it still overruns).
    lv_obj_t *pad_row = make_row(s_list, "Pad Address", row_pad_address_cb, &s_val_pad_address);
    lv_obj_align(lv_obj_get_child(pad_row, 0), LV_ALIGN_LEFT_MID, 0, -16);
    lv_obj_set_width(s_val_pad_address, LV_PCT(100));
    lv_label_set_long_mode(s_val_pad_address, LV_LABEL_LONG_DOT);
    lv_obj_align(s_val_pad_address, LV_ALIGN_LEFT_MID, 0, 16);

    make_row(s_list, "Bed Mode",      row_bed_mode_cb,      &s_val_bed_mode);
    make_row(s_list, "Factory reset", row_factory_reset_cb, &s_val_confirm[CONFIRM_FACTORY]);

    // "Tap again to confirm" is too long to share one line with "Factory
    // reset" — right-aligned beside it it ran INTO it (same collision
    // scr_about.c's Software update row had). So this row's value label sits
    // on a second left-aligned line under the label instead (scr_about.c's
    // stacked treatment), width-capped with LONG_DOT. It holds "" except
    // while armed, so every other state keeps the two-column label+value
    // look of the rest of the list untouched.
    for (int i = 0; i < CONFIRM_COUNT; i++) {
        lv_obj_set_width(s_val_confirm[i], LV_PCT(100));
        lv_label_set_long_mode(s_val_confirm[i], LV_LABEL_LONG_DOT);
        lv_obj_align(s_val_confirm[i], LV_ALIGN_LEFT_MID, 0, 26);
    }

    // Created AFTER the list so it draws over rows scrolling beneath it —
    // same fixed title slot the other menu sub-screens use.
    s_title_lbl = lv_label_create(scr);
    lv_obj_set_style_text_font(s_title_lbl, &lv_font_montserrat_16, 0);
    lv_label_set_text(s_title_lbl, "SETTINGS");
    lv_obj_align(s_title_lbl, LV_ALIGN_CENTER, 0, 64 - CY);

    apply_palette(scr);
    // Open on "Brightness" (index 1), not on Back. This used to say
    // "Adjustment mode" — that row held index 1 before it was hidden
    // 2026-09-02 (see header comment); Brightness inherited the slot for
    // free once the row above it was removed, so no index change was
    // needed here, only this comment.
    dial_list_settle(s_list, 1);
    s_confirm_timer = lv_timer_create(confirm_timer_cb, 250, NULL);
}

static void destroy(void)
{
    s_val_standby_face = NULL;
    if (s_confirm_timer) { lv_timer_del(s_confirm_timer); s_confirm_timer = NULL; }
    s_list = NULL;
    s_title_lbl = NULL;
    s_val_scale = s_val_units = s_val_haptics = s_val_rotation = NULL;
    s_val_night_mode = NULL;
    s_row_night_face = NULL;
    s_val_night_face = NULL;
    s_val_screen_timeout = NULL;
    s_val_timezone = NULL;
    s_val_pad_address = s_val_bed_mode = NULL;
    for (int i = 0; i < CONFIRM_COUNT; i++) s_val_confirm[i] = NULL;
    s_armed = CONFIRM_COUNT;
}

static void on_state(const app_state_t *st)
{
    if (!s_list) return;
    apply_palette(lv_obj_get_parent(s_list));

    // A night_on flip WHILE this screen is open (only reachable via
    // SCR_NIGHT_MODE, but a generation bump from there still lands here on
    // return) has to add/remove the row live, not just on the next visit —
    // same reasoning as scr_brightness_menu.c's own sync_night_rows call.
    sync_night_face_row(st->night_on);
    if (s_val_night_face)
        lv_label_set_text(s_val_night_face, st->night_face_min ? "Number only" : "Full");

    static const char *ROT[] = { "0\xC2\xB0", "90\xC2\xB0", "180\xC2\xB0", "270\xC2\xB0" };
    lv_label_set_text(s_val_rotation, ROT[st->rotation & 3]);

    lv_label_set_text(s_val_scale, st->rel_mode ? "Relative" : "Absolute");
    // In relative mode Units governs only the water readout, so qualify it —
    // otherwise tapping Units with the hero in levels looks like it did nothing.
    if (st->rel_mode)
        lv_label_set_text(s_val_units, st->units_c ? "\xC2\xB0" "C (water)" : "\xC2\xB0" "F (water)");
    else
        lv_label_set_text(s_val_units, st->units_c ? "\xC2\xB0" "C" : "\xC2\xB0" "F");
    // No s_val_adjust_mode update here: that row is hidden (see header
    // comment) and its label object no longer exists.
    // Night mode's value (docs/SPEC-night-window.md §5/§7) -- shared with
    // scr_night_mode.c's own subtitle so the row and the picker can't drift
    // out of agreement (see ui_screens_internal.h's dial_night_row_value).
    {
        char buf[40];
        dial_night_row_value(st, buf, sizeof buf);
        lv_label_set_text(s_val_night_mode, buf);
    }
    lv_label_set_text(s_val_screen_timeout, dial_scr_timeout_label(st->screen_timeout_s));
    lv_label_set_text(s_val_standby_face,
                      st->standby_face == DIAL_SB_FACE_CLOCK ? "Clock" : "Temperature");
    // Indexed directly by the stored value (see app_state_t.haptics_level):
    // 0=Off, 1=Auto, 2=Low, 3=High.
    static const char *HAPTICS_TXT[] = { "Off", "Low", "Auto", "High" };   // index == haptic_level_t
    lv_label_set_text(s_val_haptics,
        HAPTICS_TXT[st->haptics_level <= HAPTIC_LEVEL_HIGH ? st->haptics_level : HAPTIC_LEVEL_AUTO]);

    // Priority order (docs/SPEC-timezone-source.md's "Displaying the
    // current value"): the curated label if the persisted IANA string
    // matches one of the 11 rows scr_timezone.c offers; the raw IANA string
    // itself if a zone WAS set but isn't one of those 11 (e.g. the Wi-Fi
    // portal applied a browser-detected zone outside this list) — never
    // silently hidden or mapped to the wrong row; the raw POSIX rule string
    // if a TZ is applied but has no IANA name behind it (a device flashed
    // over from the dial-v1.4.x line, which persisted only "posix_tz" --
    // docs/REVIEW-2026-09-02.md F2: its clock is right, so "Not set" would
    // be a lie); "Not set" only when neither getter reports anything, which
    // is this device's actual, current, honest state.
    char tz_iana[48];
    char tz_posix[64];
    if (dial_time_get_iana_tz(tz_iana, sizeof tz_iana)) {
        const char *label = NULL;
        for (int i = 0; i < DIAL_TZ_COUNT; i++)
            if (strcmp(tz_iana, DIAL_TZ_IANA[i]) == 0) { label = DIAL_TZ_LABEL[i]; break; }
        lv_label_set_text(s_val_timezone, label ? label : tz_iana);
    } else if (dial_time_get_posix_tz(tz_posix, sizeof tz_posix)) {
        lv_label_set_text(s_val_timezone, tz_posix);
    } else {
        lv_label_set_text(s_val_timezone, "Not set");
    }

    // Scheme stripped for the subtitle: the row is already labeled "Pad
    // Address", so "http://" is implied, not informative, and every
    // character saved here is one more of the actual address visible before
    // LONG_DOT has to start eating the tail.
    const char *url = st->pad_base_url;
    if (strncmp(url, "http://", 7) == 0) url += 7;
    lv_label_set_text(s_val_pad_address, url);
    lv_label_set_text(s_val_bed_mode, st->pad_single_zone ? "One Bed" : "Dual Sides");
}

// The knob walks the focused row (one per detent, dial_list's rotor snap) —
// nothing on this screen is itself an adjustable control anymore (brightness
// lives behind its own Brightness submenu -> full-screen SCR_BRIGHTNESS
// picker).
static bool on_knob(int detents)
{
    if (!s_list || detents == 0) return false;
    int r = dial_list_knob(s_list, detents);
    if (r < 0) dial_haptics_play_soft(HAPTIC_STOP);   // rotor hit its first/last row
    return true;
}

static bool on_gesture(lv_dir_t dir)
{
    if (dir != LV_DIR_RIGHT) return false;
    ui_router_go(SCR_MENU, NULL, LV_SCR_LOAD_ANIM_MOVE_RIGHT);
    return true;
}

const ui_screen_t scr_settings = {
    .create = create, .destroy = destroy, .on_state = on_state,
    .on_knob = on_knob, .on_gesture = on_gesture,
};
