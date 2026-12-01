/*
 * SCR_DIAL — the temperature dial (design-spec.md §4, "HOME FACE").
 * Arc drag + knob detents set the target temperature (internally tenths of
 * °C, the canonical unit — see dial_state.h; °F is a render_numeral()-only
 * display conversion, never stored); tap the power disc to toggle; swipe
 * left/right to show the other side. All input posts commands to the
 * worker queue and renders optimistically; the poll reconciles later.
 *
 * The chassis ring (arc), fixed numeral anchor, and state-token colors are
 * shared vocabulary with scr_standby (same r=165 ring, same palette) — see
 * dial_palette.h and ui_screens_internal.h's dial_zone_kind/dial_zone_accent.
 */
#include "ui_screens_internal.h"
#include "dial_haptics.h"
#include "dial_ota.h"
#include <math.h>
#include <stdlib.h>
#include <time.h>

LV_FONT_DECLARE(dial_font_num_88)
LV_FONT_DECLARE(dial_font_num_140)

#define CX 180   // screen center — every position in design-spec.md §4 is
#define CY 180   // given as an absolute (x,y); we align everything to the
                 // screen's center and offset by (x-CX, y-CY).
#define ARC_R 165

static lv_obj_t *s_arc;
static lv_obj_t *s_stale_dot;
static lv_obj_t *s_zero_notch;   // neutral (level 0) landmark, relative mode only
static lv_obj_t *s_handle;       // setpoint drag handle — the ONLY temp touch target

/*
 * Water level, drawn as a VALUE STEP rather than a texture: no stripes, no
 * second material — the arc says where the water is purely by changing the
 * value of what's already there. One overlay arc, two configurations, and the
 * boundary between them IS the water level:
 *
 *   HEATING  water below the setpoint, so the water sits UNDER the accent fill.
 *            That stretch of fill is deepened (a `bg` wash over it), leaving the
 *            rest of the fill bright: dark = water that's really there, bright =
 *            the heat still to add.
 *   COOLING  water above the setpoint, so it overshoots the fill. The overshoot
 *            is the accent at low opacity over the bare track: a ghost of the
 *            fill, which is exactly what it is — heat that has to leave.
 *
 * There is nothing to alias and nothing to animate, and the water never becomes
 * a third color to decode: it's the same accent, one step down in value.
 *
 * The under-fill stretch is not deepened when cooling — the water level there is
 * already above the setpoint by definition, so the only thing worth marking is
 * where it overshoots to.
 *
 * Recomputed only when a poll moves the water or the user moves the target.
 */
// The setpoint numeral's opacity while the side is OFF, on either face, along
// with its unit suffix and the WATER caption. Pitched below everything
// else so the numeral joins the chassis rather than sitting above it: once the
// pill is hidden and the power button has gone quiet, a full-strength numeral
// is the last thing that still reads as a live setting. It also has to lose
// decisively to the power button, which keeps a full-strength ink_secondary
// ring and glyph while off -- that button is the only thing worth touching on
// an off face, so it must be the loudest, both at rest and when it breathes at
// a blocked adjustment (power_hint_pulse).
//
// From upstream 07c3d14 + cd8acf8 (Chris Meyer, 2026-08-16), which arrived at
// the same rule in two steps: relative face first, then both.
#define NUM_STANDBY_OPA LV_OPA_30

#define LEVEL_OPA_UNDER  77     // ~30%: `bg` wash deepening the fill  (heating)
#define LEVEL_OPA_OVER   82     // ~32%: accent ghost over the track   (cooling)

// Water alternation (docs/SPEC-night-face.md §3a): the night face's setpoint
// swaps with the water reading every ALT_SETPOINT_MS/ALT_WATER_MS while
// heating/cooling. Named separately (not one shared constant) because the
// spec expects them to diverge later ("if the bench says the setpoint
// should hold longer... change the two constants; do not add a setting for
// it") -- alt_timer_cb re-arms itself with whichever one applies next, so
// they don't have to stay equal for the cadence to work.
#define ALT_SETPOINT_MS 2000
#define ALT_WATER_MS    2000
// "The knob wins" (§3a): how long after the last detent or handle release
// the face stays locked to the setpoint before alternation is allowed to
// resume. Same idiom as scr_settings.c's CONFIRM_WINDOW_MS -- lv_tick_get()
// at the interaction, lv_tick_elaps() at the check.
#define ALT_KNOB_LOCK_MS 3000

static lv_obj_t  *s_level;              // the value-step overlay arc
static lv_color_t s_level_accent;       // cached: the drag path has no state snapshot
static int        s_actual_dc = -1;     // measured water temp, tenths of °C; <0 = unknown

static lv_obj_t *s_name_lbl;
static lv_obj_t *s_underline_solid, *s_underline_dash;
static lv_obj_t *s_water_lbl;
static lv_obj_t *s_num_box, *s_temp_lbl;
static lv_obj_t *s_water_word;   // "WATER" caption under the numeral (§3a) -- water phase only
static lv_obj_t *s_unit_lbl;
static lv_obj_t *s_pill, *s_pill_glyph, *s_pill_word;
static lv_obj_t *s_power_btn, *s_power_glyph;
static lv_obj_t *s_dot_a, *s_dot_b, *s_dot_menu;
static lv_obj_t *s_away_lbl;   // dormant -- see app_state_t.away's comment
static lv_obj_t *s_ota_lbl;   // OTA notice, dual-purpose: "Finalizing
                               // update..." / "Update available" — see create()
static power_glyph_t s_batt_glyph;               // docs/SPEC-power-sensing.md §10.4
static dial_power_src_t s_batt_glyph_last;        // reset PWR_UNKNOWN in create()
static lv_point_t s_dash_pts[2];

static zone_idx_t s_zone = ZONE_A;

// The setpoint currently shown (optimistic), tenths of °C — the canonical
// unit (see dial_state.h's block comment); -1 until first state arrives.
static int s_shown_dc = -1;

// Display-units cache (design-spec.md's units toggle, M4): updated from
// apply_palette_and_state on every on_state, read by render_numeral — which
// is also called mid-drag/mid-detent, where only the raw dc value is at
// hand. The store keeps the setpoint in tenths of °C regardless; °F/°C here
// only pick render_numeral()'s display format.
static bool s_units_c;

// Relative-scale cache (owner: togglable absolute/relative setpoint scale),
// same lifecycle as s_units_c: set from apply_palette_and_state, read by
// render_numeral and on_knob (both run without a fresh snapshot). The internal
// setpoint stays tenths of °C; relative is a −15…+15 level view over it
// (DIAL_REL_MIN/MAX, dial_state.h).
static bool s_rel;

// Current configured arc range, tenths of °C. Absolute mode keeps the pad's
// own 120–423 (12.0–42.3°C); relative mode widens to 100–450 so all 21
// levels are reachable (owner: widen only in relative mode, so an existing
// absolute-mode user's arc never moves). -1 forces configure_arc_range() to
// set it on the first render after each create().
static int s_arc_min = -1, s_arc_max = -1;

// Setpoint drag handle state. s_dragging is true between the handle's PRESSED
// and RELEASED so on_gesture/on_state never fight an in-progress drag;
// s_press_dc is the setpoint (tenths of °C) at press start, so a tap on the
// handle (no movement) commits nothing.
static bool s_dragging;
static int  s_press_dc;

// Chevron pulse (design-spec.md §6): only running while heating/cooling, and
// only restarted when that changes or the day/night duration changes.
static bool s_chevron_active;
static bool s_chevron_night;

// Only fade the staleness dot on an actual transition, not every on_state.
static bool s_stale_shown;

// Water alternation (docs/SPEC-night-face.md §3a). s_alt_timer exists only
// while alternating (created/deleted idempotently from
// apply_palette_and_state, and in destroy()); s_alt_water is which phase it
// last put on screen (false = setpoint, the phase it always starts on).
// Invariant maintained everywhere this is touched: s_water_word is visible
// iff s_alt_water is true -- the two are only ever set together, by
// alt_show_setpoint()/alt_show_water() below.
static lv_timer_t *s_alt_timer;
static bool        s_alt_water;
// Last on_knob detent or handle-release tick (lv_tick_get()) -- "the knob
// wins": alternation is locked to the setpoint for ALT_KNOB_LOCK_MS after
// either, on top of the whole of s_dragging. Not touched by handle PRESSED
// (only §3a's own two recording points) -- starting the 3s lock on PRESSED
// would let it lapse mid-drag on a long press-and-hold instead of counting
// from the actual release. PRESSED does still get its own immediate
// same-event correction (revision 3): see handle_event_cb, which snaps the
// DISPLAY straight to the setpoint phase without touching this tick.
static uint32_t s_last_interact_ms;

/* ---- motion helpers (design-spec.md §6) -------------------------------- */

static void set_zoom_cb(void *obj, int32_t v) { lv_obj_set_style_transform_zoom((lv_obj_t *)obj, (int16_t)v, 0); }
static void set_x_cb(void *obj, int32_t v)    { lv_obj_set_x((lv_obj_t *)obj, (lv_coord_t)v); }
static void set_opa_cb(void *obj, int32_t v)  { lv_obj_set_style_opa((lv_obj_t *)obj, (lv_opa_t)v, 0); }

// Detent zoom bump: 256->266->256 over 90ms on the numeral only.
static void anim_zoom_bump(lv_obj_t *obj)
{
    lv_anim_del(obj, set_zoom_cb);
    lv_obj_set_style_transform_zoom(obj, 256, 0);
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, obj);
    lv_anim_set_exec_cb(&a, set_zoom_cb);
    lv_anim_set_values(&a, 256, 266);
    lv_anim_set_time(&a, 45);
    lv_anim_set_playback_time(&a, 45);
    lv_anim_set_path_cb(&a, lv_anim_path_ease_out);
    lv_anim_start(&a);
}

// Range-stop nudge: instant 4px kick in the blocked direction, one-overshoot
// spring back over 140ms (numeral + indicator, design-spec.md §6).
static void anim_nudge(lv_obj_t *obj, int dir)
{
    lv_anim_del(obj, set_x_cb);
    lv_obj_set_x(obj, 4 * dir);
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, obj);
    lv_anim_set_exec_cb(&a, set_x_cb);
    lv_anim_set_values(&a, 4 * dir, 0);
    lv_anim_set_time(&a, 140);
    lv_anim_set_path_cb(&a, lv_anim_path_overshoot);
    lv_anim_start(&a);
}

// Generic opacity fade to an arbitrary target (the staleness dot's
// night-quiet level, M4) — like lv_obj_fade_in/out but not hardcoded to
// LV_OPA_COVER, reusing set_opa_cb above.
static void anim_opa(lv_obj_t *obj, lv_opa_t from, lv_opa_t to, uint32_t time_ms)
{
    lv_anim_del(obj, set_opa_cb);
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, obj);
    lv_anim_set_exec_cb(&a, set_opa_cb);
    lv_anim_set_values(&a, from, to);
    lv_anim_set_time(&a, time_ms);
    lv_anim_set_path_cb(&a, lv_anim_path_linear);
    lv_anim_start(&a);
}

// State chevron pulse: pill glyph opa 60%<->100%, 1.2s day / 2.4s night,
// ping-pong, infinite — only while heating/cooling (design-spec.md §6).
static void chevron_start(bool night)
{
    lv_anim_del(s_pill_glyph, set_opa_cb);
    uint32_t half = night ? 2400 : 1200;
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, s_pill_glyph);
    lv_anim_set_exec_cb(&a, set_opa_cb);
    lv_anim_set_values(&a, LV_OPA_60, LV_OPA_100);
    lv_anim_set_time(&a, half);
    lv_anim_set_playback_time(&a, half);
    lv_anim_set_repeat_count(&a, LV_ANIM_REPEAT_INFINITE);
    lv_anim_set_path_cb(&a, lv_anim_path_ease_in_out);
    lv_anim_start(&a);
}

static void chevron_stop(void)
{
    lv_anim_del(s_pill_glyph, set_opa_cb);
    lv_obj_set_style_opa(s_pill_glyph, LV_OPA_100, 0);
}

// Power-button hint: two slow breathes when something tries to change the
// temperature while the zone is off. Same ping-pong ease_in_out vocabulary as
// the chevron above, but finite -- it answers one input rather than
// advertising an ongoing state -- and pointed at the control that unblocks
// things instead of at the one that was just refused.
//
// From upstream 8615c3b (Chris Meyer, 2026-08-16).
static void power_hint_pulse(void)
{
    if (!s_power_btn) return;
    // Already breathing: let it finish. Restarting per detent would pin the
    // animation to its first frame for the whole of a spin.
    if (lv_anim_get(s_power_btn, set_opa_cb)) return;
    lv_obj_set_style_opa(s_power_btn, LV_OPA_COVER, 0);
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, s_power_btn);
    lv_anim_set_exec_cb(&a, set_opa_cb);
    lv_anim_set_values(&a, LV_OPA_COVER, LV_OPA_40);
    lv_anim_set_time(&a, 260);
    lv_anim_set_playback_time(&a, 260);
    lv_anim_set_repeat_count(&a, 2);
    lv_anim_set_path_cb(&a, lv_anim_path_ease_in_out);
    lv_anim_start(&a);
}

// The setpoint stays on screen while a zone is off (dimmed, as the rest of the
// face is), which is exactly what made it read as adjustable in a dark room.
// Every path that would move it asks this first.
static bool zone_is_off(void)
{
    app_state_t st;
    dial_state_get(&st);
    return !st.zones[s_zone].on;
}

/* ---- water level: value step over the arc ------------------------------ */

// Temperature (tenths of °C) -> degrees into the arc's own 0..270 sweep
// (rotation adds 135). Same mapping the setpoint indicator uses, so the
// level and the fill land on one scale. Uses the CURRENT arc range so the
// water overlay stays aligned with the (mode-dependent) indicator —
// 120–423dc in absolute, 100–450dc in relative.
static uint16_t level_angle(float dc)
{
    if (dc < s_arc_min) dc = s_arc_min;
    if (dc > s_arc_max) dc = s_arc_max;
    float d = 270.0f * (dc - s_arc_min) / (float)(s_arc_max - s_arc_min);
    return (uint16_t)lroundf(d);
}

// Point the arc (and thus level_angle) at the range the current scale needs.
// Cheap and idempotent — only touches the widget when the range actually
// changes (a mode toggle OR a fresh device-reported range landing), so it
// never disturbs an in-progress drag. Absolute mode's rails come from the
// device itself (dial_state_temp_min_dc/_max_dc — owner: use the pad's own
// min/max, not a hardcoded guess), falling back to DIAL_TEMP_MIN_DC/MAX_DC
// only before the first successful connect has run; relative mode's
// 21-level table is untouched by this and keeps its own fixed rails.
static void configure_arc_range(const app_state_t *st)
{
    int mn = s_rel ? DIAL_REL_MIN_DC : dial_state_temp_min_dc(st);
    int mx = s_rel ? DIAL_REL_MAX_DC : dial_state_temp_max_dc(st);
    if (mn != s_arc_min || mx != s_arc_max) {
        lv_arc_set_range(s_arc, mn, mx);
        s_arc_min = mn;
        s_arc_max = mx;
    }
}

/* ---- setpoint handle geometry ------------------------------------------ */
// The arc sweeps 270° starting at 135° (lower-left), clockwise over the top to
// 45° (lower-right); the remaining 90° at the bottom is the gap. Both helpers
// share that mapping so the handle rides exactly on the fill's leading edge.

// Place the handle centered ON the arc band (not on its outer edge). LVGL draws
// its own knob at the band centerline = (inner span)/2 − indic_width/2; we mirror
// that exactly, read from the live object, so the handle sits dead-center on the
// ring regardless of the arc's padding.
static void position_handle(int dc)
{
    if (!s_handle || s_arc_max <= s_arc_min) return;
    lv_coord_t span = LV_MIN(lv_obj_get_width(s_arc), lv_obj_get_height(s_arc))
                      - lv_obj_get_style_pad_left(s_arc, LV_PART_MAIN)
                      - lv_obj_get_style_pad_right(s_arc, LV_PART_MAIN);
    float r = (span > 0 ? span : 2 * ARC_R) / 2.0f
              - lv_obj_get_style_arc_width(s_arc, LV_PART_INDICATOR) / 2.0f;
    float frac = (float)(dc - s_arc_min) / (float)(s_arc_max - s_arc_min);
    if (frac < 0.0f) frac = 0.0f;
    if (frac > 1.0f) frac = 1.0f;
    float ang = (135.0f + frac * 270.0f) * (float)M_PI / 180.0f;
    int dx = (int)lroundf(r * cosf(ang));
    int dy = (int)lroundf(r * sinf(ang));
    lv_obj_align(s_handle, LV_ALIGN_CENTER, dx, dy);
}

// Map a live touch point (screen coords) back to a setpoint (tenths of °C)
// along the sweep. Angles in the bottom gap fold to whichever rail is
// nearer, so a finger that slides off the bottom pins cleanly instead of
// jumping across the gap.
static int value_from_point(lv_point_t p)
{
    float theta = atan2f((float)(p.y - CY), (float)(p.x - CX)) * 180.0f / (float)M_PI;
    if (theta < 0.0f) theta += 360.0f;              // 0..360, 0 at 3 o'clock, +cw
    float sweep = theta - 135.0f;                   // 0 at the arc's start
    if (sweep < 0.0f) sweep += 360.0f;
    if (sweep > 270.0f) sweep = (sweep > 315.0f) ? 0.0f : 270.0f;   // gap -> nearer rail
    float frac = sweep / 270.0f;
    return s_arc_min + (int)lroundf(frac * (float)(s_arc_max - s_arc_min));
}

static void level_render(int target_dc)
{
    if (!s_level) return;
    if (s_actual_dc < 0) {                      // no measurement yet
        lv_obj_add_flag(s_level, LV_OBJ_FLAG_HIDDEN);
        return;
    }

    uint16_t a_water = level_angle((float)s_actual_dc);
    uint16_t a_set   = level_angle((float)target_dc);
    bool cooling = a_water > a_set;

    uint16_t a0 = cooling ? a_set : 0;
    uint16_t a1 = a_water;
    if (a1 <= a0 + 1) {                         // at target: no step to draw
        lv_obj_add_flag(s_level, LV_OBJ_FLAG_HIDDEN);
        return;
    }

    lv_obj_set_style_arc_color(s_level, cooling ? s_level_accent : PAL()->bg, LV_PART_INDICATOR);
    lv_obj_set_style_arc_opa(s_level, cooling ? LEVEL_OPA_OVER : LEVEL_OPA_UNDER, LV_PART_INDICATOR);
    lv_arc_set_angles(s_level, a0, a1);
    lv_obj_clear_flag(s_level, LV_OBJ_FLAG_HIDDEN);
}

/* ---- identity underline (design-spec.md §4 #6, §8) --------------------- */
// ZONE_A is "yours" (always solid); ZONE_B is the partner (solid pewter by
// day, dashed warm-hue by night — the hue->pattern substitution rule).
static void apply_identity(const dial_palette_t *pal, bool night)
{
    if (s_zone == ZONE_A) {
        lv_obj_set_style_bg_color(s_underline_solid, pal->identity_home, 0);
        lv_obj_clear_flag(s_underline_solid, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(s_underline_dash, LV_OBJ_FLAG_HIDDEN);
    } else if (night) {
        lv_obj_set_style_line_color(s_underline_dash, pal->identity_partner, 0);
        lv_obj_clear_flag(s_underline_dash, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(s_underline_solid, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_set_style_bg_color(s_underline_solid, pal->identity_partner, 0);
        lv_obj_clear_flag(s_underline_solid, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(s_underline_dash, LV_OBJ_FLAG_HIDDEN);
    }
}

/* ---- numeral formatting (setpoint AND water, §3a) ----------------------- */
// The value passed in is always tenths of °C (dc) — the internal, canonical
// representation (see dial_state.h). Relative mode shows the nearest
// −15…+15 level ("+3" / "0" / "-3"); the '+' is the glyph spliced into
// dial_font_num_88 (level 0 is a bare "0", no sign) and present outright in
// dial_font_num_140 (docs/SPEC-night-face.md §5). Absolute mode shows the
// dc value directly (a trivial /10 split, exact — no rounding, since it IS
// the canonical unit) when s_units_c, or dial_dc_to_f() when not (M4 units
// toggle). A zero tenth is dropped ("34", not "34.0"): every setpoint is a
// whole degree (1.0 °C per level, level 0 = 27.0, rails 12/42), so the ".0"
// carried nothing and cost a glyph — four glyphs put the unit on the ring and
// under the handle at every °C value (A1b). A non-zero tenth is kept, which
// is what the shared water reading (below) needs: "23.4" stays "23.4".
// °F is display-only math with no bearing on what gets stored or posted: after the Q1 units fix, absolute mode steps in exact whole 1.0°C
// increments, so the °F numeral now steps IRREGULARLY (e.g. 68, 70, 72, 73,
// 75 — each is the nearest whole °F to a clean whole-°C value). That
// irregularity is the correct, expected result of the setpoint actually
// landing on the pad's own grid every time — do not smooth or interpolate
// it away here.
//
// Shared by the setpoint (s_shown_dc) and the water reading (s_actual_dc,
// §3a: "the same unit rules as the setpoint... a raw °C next to a level is
// not [comparable]") — which value a caller means is the caller's business,
// not this function's, since every branch below applies identically either
// way. render_numeral is the setpoint-only convenience every pre-existing
// call site already used and keeps using; alt_show_water (below) is the
// only other caller, and goes through render_value directly since it
// targets a value render_numeral was never written to accept.
static void render_value(int temp_dc, char *out, size_t out_sz)
{
    if (s_rel) {
        int lvl = dial_rel_from_dc(temp_dc);
        if (lvl == 0) snprintf(out, out_sz, "0");
        else          snprintf(out, out_sz, "%+d", lvl);   // "+3" / "-3"
    } else if (s_units_c) {
        // abs() on the remainder only: dc can't go negative on this pad
        // (floor 12.0 °C), but a sub-zero water reading must not print a
        // second '-' from the tenths.
        int tenths = abs(temp_dc % 10);
        if (tenths == 0) snprintf(out, out_sz, "%d", temp_dc / 10);
        else             snprintf(out, out_sz, "%d.%d", temp_dc / 10, tenths);
    } else {
        snprintf(out, out_sz, "%d", dial_dc_to_f(temp_dc));
    }
}

// The unit label (#9) is anchored to the numeral's right edge here, not to
// a fixed screen slot: at a fixed x=266 the wide numerals ("20.0" in °C,
// "+10"…"+15" in relative) ran straight through it (2026-09-04 layout
// audit §1a). OUT_RIGHT_TOP with a 22px gap and −6 lift puts the °F case
// exactly where the fixed slot had it (box x 254–275 vs 255–277 before,
// same y). After A1b the widest cases are "42 °C" and "108 °F" — three
// glyphs plus the unit — which sit well inside the chord at the unit's
// y-band (x ≤ 347); relative mode has no unit label at all, so the old
// "+15 LEVEL" case no longer exists. lv_obj_align_to
// re-lays-out the screen first, so the numeral's fresh width is what gets
// measured. The range-stop nudge animates s_num_box's x, not the label, so
// the unit stays put during a nudge exactly as before.
static void place_unit(void)
{
    lv_obj_align_to(s_unit_lbl, s_temp_lbl, LV_ALIGN_OUT_RIGHT_TOP, 22, -6);
}

static void render_numeral(int temp_dc)
{
    char t[8];
    render_value(temp_dc, t, sizeof t);
    lv_label_set_text(s_temp_lbl, t);
    place_unit();
}

/* ---- water alternation (docs/SPEC-night-face.md §3a) -------------------- */
// The two on-face states s_temp_lbl/s_water_word can be in. Factored out so
// the timer callback, apply_palette_and_state's lock/leaving-minimal
// handling, and on_knob's immediate snap all reach the same place instead
// of three copies of "which color, which text, is the word shown" drifting
// apart. Each sets s_alt_water and s_water_word's visibility together,
// maintaining the invariant that the word is shown exactly while
// s_alt_water is true (see that static's own comment).
static void alt_show_setpoint(void)
{
    s_alt_water = false;
    render_numeral(s_shown_dc);
    lv_obj_set_style_text_color(s_temp_lbl, PAL()->ink_primary, 0);
    lv_obj_add_flag(s_water_word, LV_OBJ_FLAG_HIDDEN);
}

static void alt_show_water(void)
{
    s_alt_water = true;
    char t[8];
    render_value(s_actual_dc, t, sizeof t);
    lv_label_set_text(s_temp_lbl, t);
    place_unit();
    lv_obj_set_style_text_color(s_temp_lbl, s_level_accent, 0);
    lv_label_set_text(s_water_word, "WATER");
    lv_obj_set_style_text_color(s_water_word, s_level_accent, 0);
    lv_obj_clear_flag(s_water_word, LV_OBJ_FLAG_HIDDEN);
}

// Fires every ALT_SETPOINT_MS/ALT_WATER_MS while s_alt_timer exists,
// flipping the phase — then re-arms itself for whichever period the NEW
// phase calls for, so the two constants don't have to stay equal (§3a's own
// note: "if the bench says the setpoint should hold longer... change the
// two constants"). "The knob wins": while locked, stays on (or returns to)
// the setpoint phase without advancing — the passive backstop for the lock
// window; on_knob's own call to alt_show_setpoint() is what makes a knob
// turn correct the SAME event rather than waiting for this tick.
static void alt_timer_cb(lv_timer_t *t)
{
    bool locked = s_dragging || lv_tick_elaps(s_last_interact_ms) < ALT_KNOB_LOCK_MS;
    if (locked) {
        if (s_alt_water) alt_show_setpoint();
        lv_timer_set_period(t, ALT_SETPOINT_MS);
        return;
    }
    if (s_alt_water) alt_show_setpoint();
    else             alt_show_water();
    lv_timer_set_period(t, s_alt_water ? ALT_WATER_MS : ALT_SETPOINT_MS);
}

/* ---- palette + state application --------------------------------------- */
// Re-applied from on_state every render (cheap): both device telemetry and a
// palette swap (day/night) land here, so neither needs its own code path.
static void apply_palette_and_state(const app_state_t *st)
{
    const dial_palette_t *pal = PAL();
    bool night = dial_palette_is_night();
    // Night face (docs/SPEC-night-face.md §3): number-only layout while
    // night is active AND the Settings row (§4) is set to Number only.
    bool minimal = night && st->night_face_min;
    s_units_c = st->units_c;
    s_rel     = st->rel_mode;
    configure_arc_range(st);     // point the arc at this scale's rails
    const zone_state_t *z = &st->zones[s_zone];
    zone_kind_t kind = dial_zone_kind(z, st->device_online);
    lv_color_t accent = dial_zone_accent(kind, pal);

    lv_obj_t *scr = lv_obj_get_parent(s_arc);   // s_arc's parent is the screen
    lv_obj_set_style_bg_color(scr, pal->bg, 0);

    // Arc track + indicator (design-spec.md §4 #2-3).
    lv_obj_set_style_arc_color(s_arc, pal->track, LV_PART_MAIN);
    lv_obj_set_style_arc_opa(s_arc, LV_OPA_70, LV_PART_MAIN);
    lv_obj_set_style_arc_color(s_arc, accent, LV_PART_INDICATOR);
    lv_opa_t indic_opa = (kind == ZK_OFFLINE) ? LV_OPA_TRANSP
                        : (kind == ZK_STANDBY) ? LV_OPA_30 : LV_OPA_COVER;
    lv_obj_set_style_arc_opa(s_arc, indic_opa, LV_PART_INDICATOR);

    // Water level. Cached in tenths of °C (and the accent with it) so a drag
    // or a detent can re-draw the step without waiting for the next poll —
    // the water doesn't move while you turn the knob, but the setpoint does,
    // and that's what decides which side of it the water is on.
    s_actual_dc = (z->actual_c >= 0) ? (int)lroundf(z->actual_c * 10.0f) : -1;
    s_level_accent = accent;
    level_render(s_shown_dc);

    // Water alternation (§3a). Idempotent create/delete, exactly like the
    // chevron pulse above/below handles its own on/off — a night flip, a
    // side toggle, reaching HOLDING, or losing the water reading all clean
    // up the same way "leaving minimal" does elsewhere in this function.
    bool alt_want = minimal && z->on && (kind == ZK_HEATING || kind == ZK_COOLING) && s_actual_dc >= 0;
    if (alt_want && !s_alt_timer) {
        s_alt_timer = lv_timer_create(alt_timer_cb, ALT_SETPOINT_MS, NULL);
    } else if (!alt_want && s_alt_timer) {
        lv_timer_del(s_alt_timer);
        s_alt_timer = NULL;
    }
    // "The knob wins" (§3a): a state commit (a poll, a night flip) landing
    // inside the lock window, or one that just made alt_want false, must
    // not leave a stale water value on screen either — this is the second
    // of the two enforcement points the spec names (the timer callback is
    // the other); on_knob's own call is what makes a live knob turn correct
    // immediately rather than waiting for this function's next run.
    bool alt_locked = s_dragging || lv_tick_elaps(s_last_interact_ms) < ALT_KNOB_LOCK_MS;
    if ((!alt_want || alt_locked) && s_alt_water) alt_show_setpoint();

    // Side name + identity underline.
    //
    // The text is set HERE, on every state commit, not once at create().
    // It used to be create()-only, which meant flipping Settings -> Bed Mode
    // left the face still claiming a side. dial_state_is_dual() tracks that
    // setting (main.c seeds present[ZONE_B] = !single_zone), so this is the
    // right predicate rather than a separate read of pad_single_zone.
    //
    // "BOTH SIDES" rather than "ONE BED": the label's real job on a device
    // that cannot detect zone mode from the API is to make a WRONG Bed Mode
    // setting visible. Single-zone silently skips every side1 write, so a
    // dial set to single against a dual bed leaves a partner cold with no
    // error anywhere. "BOTH SIDES" is a claim a user can falsify at a
    // glance; a mode name is not.
    lv_label_set_text(s_name_lbl, dial_state_is_dual(st)
                          ? (s_zone == ZONE_A ? "RIGHT SIDE" : "LEFT SIDE")
                          : "BOTH SIDES");
    lv_obj_set_style_text_color(s_name_lbl, pal->ink_secondary, 0);
    apply_identity(pal, night);
    // Night face (§3): side label + identity underline hidden under minimal
    // — applied after apply_identity so it overrides whichever underline
    // variant that just picked.
    if (minimal) {
        lv_obj_add_flag(s_name_lbl, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(s_underline_solid, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(s_underline_dash, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_clear_flag(s_name_lbl, LV_OBJ_FLAG_HIDDEN);
    }

    // Water caption — display-only °C conversion when units_c (M4); the
    // store keeps actual_c as-is either way.
    // Drops to the same rest tier as the numeral while the side is off: it is
    // a live measurement, so leaving it at full strength would make it the
    // brightest text on an off face and undo the rest of the quieting.
    lv_obj_set_style_text_color(s_water_lbl, pal->ink_secondary, 0);
    lv_obj_set_style_text_opa(s_water_lbl, z->on ? LV_OPA_80 : NUM_STANDBY_OPA, 0);
    char water[16];
    if (z->actual_c < 0) snprintf(water, sizeof(water), "WATER --");
    else if (st->units_c) snprintf(water, sizeof(water), "WATER %.1f\xC2\xB0", z->actual_c);
    else snprintf(water, sizeof(water), "WATER %d\xC2\xB0", dial_c_to_f(z->actual_c));
    lv_label_set_text(s_water_lbl, water);
    // Night face (§3): WATER caption hidden under minimal — a second number
    // competing with the one that matters (§7).
    if (minimal) lv_obj_add_flag(s_water_lbl, LV_OBJ_FLAG_HIDDEN);
    else         lv_obj_clear_flag(s_water_lbl, LV_OBJ_FLAG_HIDDEN);

    // Setpoint numeral — ink_primary always (never state-tinted); dimmed for
    // OFFLINE (design-spec.md's "numeral whose color never lies") and, more
    // deeply, while the side is off. Off wins over offline: NUM_STANDBY_OPA is
    // quieter than the offline tier, and a zone the user just switched off has
    // less claim on attention than one that merely lost its pad.
    // Color follows whichever phase §3a's alternation is legitimately
    // showing right now (s_alt_water is only ever true when unlocked and
    // alt_want held as of the check above) — everything else here is
    // unchanged from before §3a.
    lv_obj_set_style_text_color(s_temp_lbl, s_alt_water ? s_level_accent : pal->ink_primary, 0);
    lv_obj_set_style_text_opa(s_temp_lbl,
                              !z->on          ? NUM_STANDBY_OPA :
                              kind == ZK_OFFLINE ? 115 : LV_OPA_COVER, 0);
    // Night face (§3): font swap + box resize/recenter for the numeral.
    // s_temp_lbl is lv_obj_center()-ed inside s_num_box at create() — LVGL's
    // CENTER align re-derives on every layout pass, so resizing the box here
    // is enough to keep the label centered in it; no separate reposition of
    // s_temp_lbl itself is needed.
    if (minimal) {
        lv_obj_set_style_text_font(s_temp_lbl, &dial_font_num_140, 0);
        lv_obj_set_size(s_num_box, 340, 160);
        lv_obj_align(s_num_box, LV_ALIGN_CENTER, 0, 0);
    } else {
        lv_obj_set_style_text_font(s_temp_lbl, &dial_font_num_88, 0);
        lv_obj_set_size(s_num_box, 210, 92);
        lv_obj_align(s_num_box, LV_ALIGN_CENTER, 0, 150 - CY);
    }
    lv_obj_set_style_text_color(s_unit_lbl, pal->ink_secondary, 0);
    lv_obj_set_style_text_opa(s_unit_lbl, z->on ? LV_OPA_COVER : NUM_STANDBY_OPA, 0);
    // Relative mode has no unit and shows no label: the signed numeral
    // ("+15") is the whole reading, and the "LEVEL" suffix it used to carry
    // ran onto the ring for |level| >= 10 (A1b). The measured-water caption
    // above keeps its degree, so an absolute reference stays on the face in
    // every mode. Hidden under minimal too (night face, §3).
    lv_label_set_text(s_unit_lbl, st->units_c ? "\xC2\xB0" "C" : "\xC2\xB0" "F");
    if (minimal || st->rel_mode) lv_obj_add_flag(s_unit_lbl, LV_OBJ_FLAG_HIDDEN);
    else                         lv_obj_clear_flag(s_unit_lbl, LV_OBJ_FLAG_HIDDEN);

    // Neutral landmark: a tick at 12 o'clock (level 0's center) shown only in
    // relative mode — it turns the ring from a plain bar into a bipolar
    // instrument. Geometrically free: the arc's midpoint already sits at top.
    lv_obj_set_style_bg_color(s_zero_notch, pal->ink_secondary, 0);
    if (s_rel) lv_obj_clear_flag(s_zero_notch, LV_OBJ_FLAG_HIDDEN);
    else       lv_obj_add_flag(s_zero_notch, LV_OBJ_FLAG_HIDDEN);

    // Setpoint handle: themed to the live accent and parked at the setpoint.
    // Left alone while the user is dragging it — they own s_shown_dc then, and a
    // reposition from a stray commit would fight the finger.
    lv_obj_set_style_bg_color(s_handle, accent, 0);
    if (!s_dragging) position_handle(s_shown_dc);

    // State pill: surface fill, state-accent border/text/glyph — a computed
    // HEATING/COOLING/HOLDING readout, purely derived from kind (the same
    // temp_c-vs-actual_c comparison dial_zone_kind used just above; see
    // ui_screens_internal.h). Somnus's local API has no thermal-relief
    // ("boost") concept and no server-side sleep schedule to report a
    // hold/until grammar from (both were Orion get_device_state/
    // get_sleep_schedules fields) — removed along with the rest of that
    // pipeline (see components/dial_somnus) — so the pill is now just this
    // one computed status, and only shown while the zone is actually on;
    // an off zone has nothing to hold or drive toward.
    lv_obj_set_style_bg_color(s_pill, pal->surface, 0);
    lv_obj_set_style_border_color(s_pill, accent, 0);
    lv_obj_set_style_text_color(s_pill_glyph, accent, 0);
    lv_obj_set_style_text_color(s_pill_word, accent, 0);
    const char *glyph;
    const char *word;
    switch (kind) {
    case ZK_HEATING: glyph = LV_SYMBOL_UP;    word = "HEATING"; break;
    case ZK_COOLING: glyph = LV_SYMBOL_DOWN;  word = "COOLING"; break;
    default:         glyph = LV_SYMBOL_MINUS; word = "HOLDING"; break;
    }
    lv_label_set_text(s_pill_glyph, glyph);
    lv_label_set_text(s_pill_word, word);
    // Night face (§3): status pill hidden under minimal too — z->on alone no
    // longer decides visibility here.
    if (z->on && !minimal) lv_obj_clear_flag(s_pill, LV_OBJ_FLAG_HIDDEN);
    else                   lv_obj_add_flag(s_pill, LV_OBJ_FLAG_HIDDEN);

    // Chevron pulse tracks the underlying thermal kind: pulses while
    // actively heating/cooling, static once holding. Never pulses under
    // minimal — a pulse on a hidden glyph is wasted work (§3); the existing
    // `!pulsing && s_chevron_active` branch below already calls
    // chevron_stop() the moment minimal makes this false, no separate call
    // needed.
    bool pulsing = (kind == ZK_HEATING || kind == ZK_COOLING) && !minimal;
    if (pulsing && (!s_chevron_active || night != s_chevron_night)) chevron_start(night);
    else if (!pulsing && s_chevron_active) chevron_stop();
    s_chevron_active = pulsing;
    s_chevron_night = night;

    // Power button — the PRIMARY (and, since the boost controls' removal,
    // now the ONLY) control on this face — always carries a clearly visible
    // border. Off: ink_secondary (visible, but quieter than the on state's
    // accent). On: accent, unchanged.
    lv_obj_set_style_bg_color(s_power_btn, pal->surface, 0);
    lv_obj_set_style_border_color(s_power_btn, z->on ? accent : pal->ink_secondary, 0);
    lv_obj_set_style_text_color(s_power_glyph, z->on ? pal->ink_primary : pal->ink_secondary, 0);

    // Staleness dot. Night-quiet errors (design-spec.md's "silent staleness
    // at night"): shown at 40% instead of full opacity after dark, so a
    // routine offline blip doesn't glow at 3am.
    lv_obj_set_style_bg_color(s_stale_dot, pal->stale, 0);
    lv_opa_t stale_target = night ? LV_OPA_40 : LV_OPA_COVER;
    bool stale = (st->phase != PH_READY) || !st->device_online;
    if (stale != s_stale_shown) {
        s_stale_shown = stale;
        if (stale) anim_opa(s_stale_dot, LV_OPA_TRANSP, stale_target, 300);
        else       anim_opa(s_stale_dot, lv_obj_get_style_opa(s_stale_dot, 0), LV_OPA_TRANSP, 300);
    } else if (stale) {
        // Still stale, no transition this render — keep the level in sync
        // with a day/night flip (e.g. the worker's dusk palette swap) even
        // without a fresh fade.
        lv_anim_del(s_stale_dot, set_opa_cb);
        lv_obj_set_style_opa(s_stale_dot, stale_target, 0);
    }

    // Battery / plug-in badge (§10.4, fill upgrade §11.3) — one of the things
    // the night face keeps in both layouts (minimal and full), at the same
    // night opacity as the stale dot just above (LV_OPA_40, not tied to
    // `minimal`: it stays through the full-layout night face too, exactly
    // like the dot). ink_secondary always -- this face never swaps ink at
    // night the way scr_standby.c's clock ink does.
    power_glyph_apply(&s_batt_glyph, &s_batt_glyph_last, st->power_src, st->power_pct,
                       pal->ink_secondary, night ? LV_OPA_40 : LV_OPA_COVER, night, pal);

    // Page dots — one per face, in the order the chain walks them (see
    // on_gesture): Dial(B) - Dial(A) - Menu on a dual topper, and just
    // Dial - Menu on a single-zone one, re-centered so the pair sits
    // symmetric. Filled = the face this screen instance is showing; scr_dial
    // is never the menu face, so that dot always tracks.
    dial_dots_layout(st, s_dot_b, s_dot_a, s_dot_menu);
    lv_obj_set_style_bg_color(s_dot_b, s_zone == ZONE_B ? pal->ink_secondary : pal->track, 0);
    lv_obj_set_style_bg_color(s_dot_a, s_zone == ZONE_A ? pal->ink_secondary : pal->track, 0);
    lv_obj_set_style_bg_color(s_dot_menu, pal->track, 0);
    // Night face (§3): page dots hidden under minimal. Applied AFTER
    // dial_dots_layout so it overrides that call's own HIDDEN choice; when
    // minimal goes false again, the next dial_dots_layout call above already
    // restores s_dot_a/s_dot_b (whichever belongs, single- vs dual-zone) —
    // but NOT s_dot_menu: dial_dots_layout only ever repositions it, never
    // touches its HIDDEN flag (see that function), so left to itself here
    // the menu dot hidden at night would never come back at dawn (revision
    // 3 fix). s_dot_a/s_dot_b need no such else: dial_dots_layout's own
    // clear/add pair above already re-decides both every render.
    if (minimal) {
        lv_obj_add_flag(s_dot_a, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(s_dot_b, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(s_dot_menu, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_clear_flag(s_dot_menu, LV_OBJ_FLAG_HIDDEN);
    }

    // Away badge (design-spec.md §7 extension) — dormant: st->away is
    // permanently false until the pad grows an away concept (see that
    // field's comment in dial_state.h), so this never actually shows on a
    // Somnus dial today. Kept rendering so it needs no further work the day
    // that changes.
    lv_obj_set_style_text_color(s_away_lbl, pal->ink_secondary, 0);
    // Night face (§3): AWAY badge hidden under minimal too — dormant today
    // (st->away is permanently false, see the field's own comment), but
    // this keeps the rule honest against the day it isn't.
    if (st->away && !minimal) lv_obj_clear_flag(s_away_lbl, LV_OBJ_FLAG_HIDDEN);
    else                      lv_obj_add_flag(s_away_lbl, LV_OBJ_FLAG_HIDDEN);

    // OTA notice — one shared label, two mutually-exclusive states (see
    // create() for why both live in this exact slot):
    //   pending_verify (OTA rollback fix, M6) — "Finalizing update...".
    //     Mirrors dial_ota_info_t.pending_verify via main.c's mut_ota(), so
    //     it clears the moment ota_confirm_once() (first poll, or the 30s
    //     fallback timer) actually confirms the image. Not tappable —
    //     nothing to do about it but wait.
    //   OTA_AVAILABLE, not pending_verify, not night — "Update available".
    //     Passive ambient indicator (owner reassessment,
    //     docs/SPEC-update-prompt.md): unconditional on status + night, no
    //     idle window, no daily ceiling, no skip/defer interaction — those
    //     govern the SCR_UPDATE_PROMPT sheet, not this; a user who deferred
    //     the sheet still benefits from knowing. Tappable -> SCR_UPDATE.
    // pending_verify wins the shared slot on the rare tick both are true at
    // once (a fresh-boot confirm race with a newer release already
    // published — needs a manual "Check for updates" tap inside the ~30s
    // confirm window to even reach; the ~24h-uptime auto-checker in main.c
    // can't land there) — it's the more time-critical of the two.
    //
    // Third state, "Pad error" (docs/REPORT-local-api-audit.md M5): the
    // pad's /api/state reports "error": true (the spec's fatal-error flag).
    // Same small Mont 12 caption, never a takeover: the face stays fully
    // usable. warning ink (the palette's faults-only token), dropped to
    // LV_OPA_40 at night like the stale dot's night-quiet rule. It ranks
    // under "Finalizing update..." (gone within ~30 s of boot) and above
    // "Update available", which Menu > Update still shows. Not tappable:
    // the dial has nothing to offer about it. Clears when a poll reports
    // the flag false.
    lv_obj_set_style_text_color(s_ota_lbl, pal->ink_secondary, 0);
    lv_obj_set_style_text_opa(s_ota_lbl, LV_OPA_COVER, 0);
    bool ota_finalizing = st->ota.pending_verify;
    bool pad_error = !ota_finalizing && st->system_error;
    bool ota_avail_notice = !ota_finalizing && !pad_error &&
                             (dial_ota_status_t)st->ota.status == OTA_AVAILABLE && !night;
    if (ota_finalizing) {
        lv_label_set_text(s_ota_lbl, "Finalizing update...");
        lv_obj_clear_flag(s_ota_lbl, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_clear_flag(s_ota_lbl, LV_OBJ_FLAG_HIDDEN);
    } else if (pad_error) {
        lv_label_set_text(s_ota_lbl, "Pad error");
        lv_obj_set_style_text_color(s_ota_lbl, pal->warning, 0);
        lv_obj_set_style_text_opa(s_ota_lbl, night ? LV_OPA_40 : LV_OPA_COVER, 0);
        lv_obj_clear_flag(s_ota_lbl, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_clear_flag(s_ota_lbl, LV_OBJ_FLAG_HIDDEN);
    } else if (ota_avail_notice) {
        lv_label_set_text(s_ota_lbl, "Update available");
        lv_obj_add_flag(s_ota_lbl, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_clear_flag(s_ota_lbl, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_clear_flag(s_ota_lbl, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_flag(s_ota_lbl, LV_OBJ_FLAG_HIDDEN);
    }
}

static void post_temp_for(zone_idx_t zone, int temp_dc)
{
    if (zone == s_zone) s_shown_dc = temp_dc;
    dial_state_set_ui_temp(zone, temp_dc);
    app_cmd_t cmd = { .kind = CMD_SET_TEMP, .zone = zone, .temp_dc = temp_dc };
    dial_cmd_post(&cmd);
}

static void post_temp(int temp_dc) { post_temp_for(s_zone, temp_dc); }

// Setpoint handle drag. The handle is the ONLY temperature touch target: the
// arc itself is display-only (non-clickable), so a press on the ring away from
// the handle — or anywhere in the centre — falls through to the screen and can
// become a page swipe. The handle does NOT bubble gestures, so a flick that
// begins on it adjusts temperature and never navigates. Between the two,
// swiping and temperature-setting are mutually exclusive by where the touch
// starts, which is exactly the behaviour the ring's whole-widget drag broke.
//
// LVGL keeps the press bound to the handle for the whole drag even as the finger
// travels off it around the ring, so PRESSING gives us the live point to map.
// The zone rides in user_data, bound at create() (see the note on power_event_cb).
static void handle_event_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    zone_idx_t zone = (zone_idx_t)(uintptr_t)lv_event_get_user_data(e);

    if (code == LV_EVENT_PRESSED) {
        // Inert while the zone is off, for the same reason the knob is.
        // Leaving s_dragging false makes PRESSING/RELEASED fall out at the
        // guard below, so the wedge never moves and nothing is posted. Visual
        // only here: the finger is already on the glass looking at the screen,
        // so the power button's breathe is the whole message.
        if (zone_is_off()) {
            power_hint_pulse();
            return;
        }
        s_dragging = true;
        s_press_dc = s_shown_dc;
        // "The knob wins" (§3a, revision 3 fix): a drag that starts during
        // a water phase must not render the live drag value in the water's
        // accent color until the alternation timer's next tick catches up
        // -- snap right here, same event, the way on_knob already does.
        // s_last_interact_ms is NOT set here: RELEASED already records it
        // (this file's own §3a header comment), and PRESSED starting a
        // fresh 3s lock window before the drag has even moved would just
        // let the lock lapse mid-drag on a long press-and-hold.
        if (s_alt_water) alt_show_setpoint();
        dial_state_stamp_input();
        return;
    }
    if (!s_dragging) return;              // a press that didn't start a drag

    if (code == LV_EVENT_PRESSING) {
        lv_indev_t *indev = lv_indev_get_act();
        if (!indev) return;
        lv_point_t p;
        lv_indev_get_point(indev, &p);
        int dc = value_from_point(p);
        // Live feedback: the fill, numeral (nearest level in relative), water
        // step and handle all follow the finger; nothing is committed until
        // release (matches the old arc-drag behaviour).
        s_shown_dc = dc;
        lv_arc_set_value(s_arc, dc);
        render_numeral(dc);
        level_render(dc);
        position_handle(dc);
        dial_state_stamp_input();
        return;
    }

    // LV_EVENT_RELEASED / LV_EVENT_PRESS_LOST — end of the drag. "The knob
    // wins" (§3a): starts the post-release lock window here; s_dragging
    // itself already covered the drag proper.
    //
    // Commit exactly on the grid in BOTH scales: the relative-level grid
    // when s_rel, else the nearest whole degree (round-half-up; dc >=
    // s_arc_min >= 120, never negative). value_from_point() maps the finger
    // to any tenth, and until 2026-09-05 absolute mode posted that raw tenth
    // — the bench log showed 42.3 from a drag, then 41.3, 40.3 … by knob.
    // The pad must never be asked for a tenth from this dial; the snap
    // happens before the render and the post so the numeral, the fill, the
    // handle and the bed all land on the same whole degree.
    s_dragging = false;
    s_last_interact_ms = lv_tick_get();
    int dc = s_shown_dc;
    if (s_rel) dc = dial_rel_to_dc(dial_rel_from_dc(dc));
    else       dc = ((dc + 5) / 10) * 10;
    if (dc < s_arc_min) dc = s_arc_min;   // 42.0 rounds to itself; the clamp only
    if (dc > s_arc_max) dc = s_arc_max;   // matters if a rail ever sits off-grid
    if (dc != s_shown_dc) {
        s_shown_dc = dc;
        lv_arc_set_value(s_arc, dc);
        render_numeral(dc);
        level_render(dc);
        position_handle(dc);
    }
    if (dc != s_press_dc) post_temp_for(zone, dc);   // a tap that didn't move commits nothing
}

// Tap the ambient "Update available" notice (only clickable while it's
// showing that text — see apply_palette_and_state) — a light hand-off to
// SCR_UPDATE, same weight/haptic as scr_update_prompt.c's own "Update
// options" row. Never armed while it reads "Finalizing update...".
static void ota_notice_cb(lv_event_t *e)
{
    (void)e;
    dial_haptics_play(HAPTIC_TICK);
    ui_router_go(SCR_UPDATE, NULL, LV_SCR_LOAD_ANIM_NONE);
}

static void power_event_cb(lv_event_t *e)
{
    dial_state_stamp_input();
    dial_haptics_play(HAPTIC_CONFIRM);
    zone_idx_t zone = (zone_idx_t)(uintptr_t)lv_event_get_user_data(e);

    // Flip it in the store NOW, and tell the worker what we want rather than
    // asking it to toggle: the worker commits only after the write to the pad
    // returns, so deriving the new value there meant the face didn't move until
    // an HTTP round trip had completed — a button that visibly did nothing for
    // a second. The next poll reconciles, and reverts this if the write failed.
    app_state_t st;
    dial_state_get(&st);
    bool want_on = !st.zones[zone].on;
    dial_state_set_zone_on(zone, want_on);

    app_cmd_t cmd = { .kind = CMD_TOGGLE_ON, .zone = zone, .a = want_on ? 1 : 0 };
    dial_cmd_post(&cmd);
}

// Long-press the POWER DISC (§2 — quick-actions' screen-wide long-press is
// gone; this replaces what it carried) opens the Schedule/Hold picker
// (SCR_ADJUST_MODE). This is that screen's arg-1+zone entry point — its
// OTHER entry point, scr_settings.c's "Adjustment mode" row, is hidden
// (2026-09-02; see that file's header comment and
// docs/SPEC-dial-side-scheduling.md): the choice this screen makes,
// app_state_t.sched_follow, is currently read by nothing outside the UI,
// main.c's temp_write_phase()/sleep_phase_now() having not survived the
// Somnus port's worker_task rewrite. This long-press entry point is
// untouched and needed no changes.
//
// A short tap on this same object still just toggles power (power_event_cb,
// LV_EVENT_CLICKED) — LVGL 8.4 fires CLICKED on release regardless of
// whether a LONG_PRESSED already fired for that press (verified by reading
// lv_indev.c's indev_proc_release: it sends CLICKED unconditionally whenever
// the touch didn't scroll, long-press or not), so without a guard a long
// press here would open the picker AND toggle the bed on release.
// lv_indev_wait_release() is this file's existing fix for exactly that
// shape — screen_long_press_cb used it the same way before quick-actions
// moved here: it makes LVGL swallow the rest of this touch (a harmless
// PRESS_LOST, no CLICKED) until the finger actually lifts.
//
// Packs `1 + s_zone` as SCR_ADJUST_MODE's origin arg (see that file's
// header comment for the full encoding) so its Back/swipe-right returns to
// THIS face/zone instead of hardcoding SCR_SETTINGS — this is one of that
// screen's three entry points.
static void power_long_press_cb(lv_event_t *e)
{
    (void)e;
    dial_state_stamp_input();
    dial_haptics_play(HAPTIC_TICK);
    lv_indev_wait_release(lv_indev_get_act());
    ui_router_go(SCR_ADJUST_MODE, (void *)(uintptr_t)(1 + s_zone), LV_SCR_LOAD_ANIM_NONE);
}

static void create(lv_obj_t *scr, void *arg)
{
    s_zone = (zone_idx_t)(uintptr_t)arg;
    s_shown_dc = -1;
    s_chevron_active = false;
    s_stale_shown = false;
    s_batt_glyph_last = PWR_UNKNOWN;
    s_units_c = false;   // on_state (called right after create) sets the real value
    s_rel = false;
    s_dragging = false;
    s_arc_min = s_arc_max = -1;   // force configure_arc_range() on this arc
    s_alt_timer = NULL;           // (re)created by apply_palette_and_state, §3a
    s_alt_water = false;
    s_last_interact_ms = 0;       // lv_tick_elaps() of this is huge -> unlocked
    const dial_palette_t *pal = PAL();
    lv_obj_set_style_bg_color(scr, pal->bg, 0);

    // #2-3 Chassis ring / arc (r=165, w=16, 90deg gap at 6 o'clock).
    s_arc = lv_arc_create(scr);
    lv_obj_set_size(s_arc, 2 * ARC_R, 2 * ARC_R);
    lv_obj_center(s_arc);
    lv_arc_set_rotation(s_arc, 135);
    lv_arc_set_bg_angles(s_arc, 0, 270);
    lv_arc_set_range(s_arc, DIAL_TEMP_MIN_DC, DIAL_TEMP_MAX_DC);
    lv_arc_set_value(s_arc, (DIAL_TEMP_MIN_DC + DIAL_TEMP_MAX_DC) / 2);
    lv_obj_set_style_arc_width(s_arc, 16, LV_PART_MAIN);
    lv_obj_set_style_arc_width(s_arc, 16, LV_PART_INDICATOR);
    lv_obj_set_style_arc_rounded(s_arc, true, LV_PART_INDICATOR);
    lv_obj_set_style_bg_opa(s_arc, LV_OPA_TRANSP, LV_PART_KNOB);   // no built-in knob dot
    // The arc is DISPLAY-ONLY. An lv_arc grabs its whole bounding box (or, with
    // ADV_HITTEST, the entire ring) and turns any drag across it into a value
    // change — which is why a page-to-page swipe was also moving the setpoint.
    // Clearing CLICKABLE lets presses on the ring (and the centre) fall through
    // to the screen so they can be swipes/long-presses; the discrete handle
    // below is the only thing that sets temperature.
    lv_obj_clear_flag(s_arc, LV_OBJ_FLAG_CLICKABLE);

    // #4 Water level: a value-step overlay sharing the arc's exact geometry,
    // created after it so it lands on top of the fill. Rounded caps to match
    // every other arc on the face — a square end read as a different material
    // sitting on the ring rather than as part of it.
    s_level = lv_arc_create(scr);
    lv_obj_set_size(s_level, 2 * ARC_R, 2 * ARC_R);
    lv_obj_center(s_level);
    lv_arc_set_rotation(s_level, 135);
    lv_arc_set_bg_angles(s_level, 0, 270);
    lv_arc_set_angles(s_level, 0, 0);
    lv_obj_set_style_arc_opa(s_level, LV_OPA_TRANSP, LV_PART_MAIN);   // no second track
    lv_obj_set_style_arc_width(s_level, 16, LV_PART_INDICATOR);
    lv_obj_set_style_arc_rounded(s_level, true, LV_PART_INDICATOR);
    lv_obj_remove_style(s_level, NULL, LV_PART_KNOB);
    lv_obj_clear_flag(s_level, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(s_level, LV_OBJ_FLAG_HIDDEN);   // until the first measurement

    // Neutral (level 0) landmark — a short tick at 12 o'clock over the arc
    // band, created after the arc so it sits above the fill. Shown only in
    // relative mode (apply_palette_and_state); the arc's own midpoint is
    // already at top, so this marks the center of the bipolar scale.
    s_zero_notch = lv_obj_create(scr);
    lv_obj_set_size(s_zero_notch, 3, 16);
    lv_obj_set_style_radius(s_zero_notch, 0, 0);
    lv_obj_set_style_border_width(s_zero_notch, 0, 0);
    lv_obj_set_style_bg_opa(s_zero_notch, LV_OPA_60, 0);
    lv_obj_clear_flag(s_zero_notch, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_align(s_zero_notch, LV_ALIGN_CENTER, 0, -ARC_R);
    lv_obj_add_flag(s_zero_notch, LV_OBJ_FLAG_HIDDEN);

    // #3b Setpoint handle — the sole touch target for temperature. A thumb on
    // the ring at the current setpoint (created after the arc/fill so it sits on
    // top, at the fill's leading edge): press and drag it around the ring to set
    // the temperature. Its ext_click_area gives a generous ~56px grab without a
    // bulky visual. Deliberately NOT EVENT_BUBBLE-ing (the lv_obj default), so a
    // gesture that starts on it dies here instead of navigating — that, plus the
    // now display-only arc, is what makes swipe and temperature-set mutually
    // exclusive. Positioned/colored per render in apply_palette_and_state.
    s_handle = lv_obj_create(scr);
    lv_obj_set_size(s_handle, 28, 28);
    lv_obj_set_style_radius(s_handle, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_border_width(s_handle, 3, 0);
    lv_obj_set_style_border_color(s_handle, pal->bg, 0);   // bg ring -> reads as a thumb ON the track
    lv_obj_clear_flag(s_handle, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(s_handle, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_ext_click_area(s_handle, 14);   // ~56px effective touch target
    lv_obj_align(s_handle, LV_ALIGN_CENTER, 0, -ARC_R);
    lv_obj_add_event_cb(s_handle, handle_event_cb, LV_EVENT_PRESSED,    (void *)(uintptr_t)s_zone);
    lv_obj_add_event_cb(s_handle, handle_event_cb, LV_EVENT_PRESSING,   (void *)(uintptr_t)s_zone);
    lv_obj_add_event_cb(s_handle, handle_event_cb, LV_EVENT_RELEASED,   (void *)(uintptr_t)s_zone);
    lv_obj_add_event_cb(s_handle, handle_event_cb, LV_EVENT_PRESS_LOST, (void *)(uintptr_t)s_zone);
    lv_obj_move_foreground(s_handle);   // stays topmost so it always wins the drag over the arc/level beneath it

    // #5 Side name.
    s_name_lbl = lv_label_create(scr);
    lv_obj_set_style_text_font(s_name_lbl, &lv_font_montserrat_16, 0);
    // Placeholder only — apply_palette_and_state() sets the real text on the
    // first state commit. Single-zone is the right thing to assume before the
    // device has said anything, matching dial_state_is_dual()'s own default
    // (see its comment: false until the device says otherwise, so a booting
    // dial never flashes a partner face that may not exist).
    lv_label_set_text(s_name_lbl, "BOTH SIDES");
    lv_obj_align(s_name_lbl, LV_ALIGN_CENTER, 0, 64 - CY);

    // #6 Identity underline (solid bar + dashed line variant, one shown).
    s_underline_solid = lv_obj_create(scr);
    lv_obj_set_size(s_underline_solid, 60, 3);
    lv_obj_set_style_radius(s_underline_solid, 0, 0);
    lv_obj_set_style_border_width(s_underline_solid, 0, 0);
    lv_obj_clear_flag(s_underline_solid, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_align(s_underline_solid, LV_ALIGN_CENTER, 0, 82 - CY);

    s_dash_pts[0] = (lv_point_t){ 0, 0 };
    s_dash_pts[1] = (lv_point_t){ 60, 0 };
    s_underline_dash = lv_line_create(scr);
    lv_line_set_points(s_underline_dash, s_dash_pts, 2);
    lv_obj_set_style_line_width(s_underline_dash, 3, 0);
    lv_obj_set_style_line_dash_width(s_underline_dash, 6, 0);
    lv_obj_set_style_line_dash_gap(s_underline_dash, 4, 0);
    lv_obj_set_style_line_rounded(s_underline_dash, false, 0);
    lv_obj_clear_flag(s_underline_dash, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_align(s_underline_dash, LV_ALIGN_CENTER, 0, 82 - CY);
    lv_obj_add_flag(s_underline_dash, LV_OBJ_FLAG_HIDDEN);

    // #7 Water caption.
    s_water_lbl = lv_label_create(scr);
    lv_obj_set_style_text_font(s_water_lbl, &lv_font_montserrat_16, 0);
    lv_label_set_text(s_water_lbl, "WATER --");
    lv_obj_align(s_water_lbl, LV_ALIGN_CENTER, 0, 98 - CY);

    // #8 Setpoint numeral — fixed anchor box so digits never reflow.
    s_num_box = lv_obj_create(scr);
    lv_obj_set_size(s_num_box, 210, 92);
    lv_obj_set_style_bg_opa(s_num_box, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(s_num_box, 0, 0);
    lv_obj_clear_flag(s_num_box, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_align(s_num_box, LV_ALIGN_CENTER, 0, 150 - CY);

    s_temp_lbl = lv_label_create(s_num_box);
    lv_obj_set_style_text_font(s_temp_lbl, &dial_font_num_88, 0);
    lv_label_set_text(s_temp_lbl, "--");
    lv_obj_set_style_transform_pivot_x(s_temp_lbl, LV_PCT(50), 0);
    lv_obj_set_style_transform_pivot_y(s_temp_lbl, LV_PCT(50), 0);
    lv_obj_center(s_temp_lbl);

    // Water alternation's "WATER" caption (docs/SPEC-night-face.md §3a,
    // revision 3) — ABOVE the numeral, in the day face's own WATER-caption
    // slot (y=98, same as s_water_lbl below): free at night since s_name_lbl
    // and s_water_lbl are both hidden under minimal. Revision 3 correction:
    // the first build put it BELOW the box, where it landed on the power
    // button (72px square centered at y=280; the 160px box already ends at
    // y=260). 92-CY, not 98-CY: montserrat_28's line_height (30) centered at
    // 98 puts the label's box 13px into the numeral box's own top (y=100);
    // at 92 the overlap that survives is within the font's own descender
    // (base_line 5px) and "WATER" has none in play (no descending glyphs),
    // so nothing actually visible collides with the numeral itself (whose
    // own ink doesn't start until ~y=129 -- see REPORT-night-face.md's key
    // values). A fixed slot, not tracked off s_num_box like the reverted
    // revision-2 placement was — plain lv_obj_align, set once here; no
    // per-render re-align needed. Hidden until the first water phase.
    s_water_word = lv_label_create(scr);
    lv_obj_set_style_text_font(s_water_word, &lv_font_montserrat_28, 0);
    lv_label_set_text(s_water_word, "WATER");
    lv_obj_clear_flag(s_water_word, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_align(s_water_word, LV_ALIGN_CENTER, 0, 92 - CY);
    lv_obj_add_flag(s_water_word, LV_OBJ_FLAG_HIDDEN);

    // #9 Unit. No fixed position: place_unit() (see render_numeral) anchors
    // it to the numeral's right edge on every render, so it follows the
    // digits' width instead of being overprinted by them.
    s_unit_lbl = lv_label_create(scr);
    lv_obj_set_style_text_font(s_unit_lbl, &lv_font_montserrat_20, 0);
    lv_label_set_text(s_unit_lbl, "\xC2\xB0" "F");

    // #10 State pill.
    s_pill = lv_obj_create(scr);
    lv_obj_set_height(s_pill, 26);
    lv_obj_set_width(s_pill, LV_SIZE_CONTENT);
    lv_obj_set_style_max_width(s_pill, 160, 0);
    lv_obj_set_style_radius(s_pill, 13, 0);
    lv_obj_set_style_border_width(s_pill, 1, 0);
    lv_obj_set_style_pad_left(s_pill, 12, 0);
    lv_obj_set_style_pad_right(s_pill, 12, 0);
    lv_obj_set_style_pad_column(s_pill, 6, 0);
    lv_obj_set_flex_flow(s_pill, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(s_pill, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_clear_flag(s_pill, LV_OBJ_FLAG_SCROLLABLE);
    // Purely informational now (no thermal-relief cancel action left to tap
    // — see apply_palette_and_state): CLICKABLE stays cleared for good
    // (lv_obj_create's own default is ON — this undoes that) so a tap on the
    // pill falls through to whatever's underneath.
    lv_obj_clear_flag(s_pill, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_align(s_pill, LV_ALIGN_CENTER, 0, 214 - CY);

    s_pill_glyph = lv_label_create(s_pill);
    lv_obj_set_style_text_font(s_pill_glyph, &lv_font_montserrat_16, 0);
    lv_label_set_text(s_pill_glyph, LV_SYMBOL_MINUS);

    s_pill_word = lv_label_create(s_pill);
    lv_obj_set_style_text_font(s_pill_word, &lv_font_montserrat_16, 0);
    lv_label_set_text(s_pill_word, "--");

    // #11 Power disc — the ONLY control on this row. Short tap toggles power
    // (CLICKED); long-press opens the Schedule/Hold picker (LONG_PRESSED,
    // §2) — see power_long_press_cb for how the two are kept from BOTH
    // firing on one long press. 72px is this project's own >=72px
    // round-screen touch floor; left unpadded (no ext_click_area) so it
    // doesn't eat into the "Update available" label's own clearance just
    // below it (the tighter budget in this row — see that label's own
    // comment).
    s_power_btn = dial_btn_create(scr);
    lv_obj_set_size(s_power_btn, 72, 72);
    lv_obj_set_style_radius(s_power_btn, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_border_width(s_power_btn, 2, 0);
    lv_obj_align(s_power_btn, LV_ALIGN_CENTER, 0, 280 - CY);
    lv_obj_add_event_cb(s_power_btn, power_event_cb, LV_EVENT_CLICKED, (void *)(uintptr_t)s_zone);
    lv_obj_add_event_cb(s_power_btn, power_long_press_cb, LV_EVENT_LONG_PRESSED, NULL);
    s_power_glyph = lv_label_create(s_power_btn);
    lv_obj_set_style_text_font(s_power_glyph, &lv_font_montserrat_28, 0);
    lv_label_set_text(s_power_glyph, LV_SYMBOL_POWER);
    lv_obj_center(s_power_glyph);

    // #12 Staleness dot.
    s_stale_dot = lv_obj_create(scr);
    lv_obj_set_size(s_stale_dot, 10, 10);
    lv_obj_set_style_radius(s_stale_dot, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_border_width(s_stale_dot, 0, 0);
    lv_obj_clear_flag(s_stale_dot, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_align(s_stale_dot, LV_ALIGN_CENTER, 0, 26 - CY);
    // Never LV_OBJ_FLAG_HIDDEN: lv_obj_fade_in/out (used from apply_palette_
    // and_state) only animate opacity, so visibility must be opacity-driven
    // the whole time or fade_in would animate an object LVGL still skips.
    lv_obj_set_style_opa(s_stale_dot, LV_OPA_TRANSP, 0);

    // #12b Battery / plug-in glyph (docs/SPEC-power-sensing.md §10.4) --
    // same slot the stale dot sits just above, one of the things the night
    // face keeps at either layout (see apply_palette_and_state's opacity).
    power_glyph_create(&s_batt_glyph, scr, 46 - CY, pal);

    // #13 Page dots — 3 (Dial(A) - Dial(B) - Menu), evenly spaced
    // 16px apart around the same centered slot the original 2-dot pair used.
    s_dot_a = lv_obj_create(scr);
    lv_obj_set_size(s_dot_a, 6, 6);
    lv_obj_set_style_radius(s_dot_a, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_border_width(s_dot_a, 0, 0);
    lv_obj_clear_flag(s_dot_a, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_align(s_dot_a, LV_ALIGN_CENTER, 164 - CX, 340 - CY);

    s_dot_b = lv_obj_create(scr);
    lv_obj_set_size(s_dot_b, 6, 6);
    lv_obj_set_style_radius(s_dot_b, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_border_width(s_dot_b, 0, 0);
    lv_obj_clear_flag(s_dot_b, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_align(s_dot_b, LV_ALIGN_CENTER, 180 - CX, 340 - CY);

    s_dot_menu = lv_obj_create(scr);
    lv_obj_set_size(s_dot_menu, 6, 6);
    lv_obj_set_style_radius(s_dot_menu, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_border_width(s_dot_menu, 0, 0);
    lv_obj_clear_flag(s_dot_menu, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_align(s_dot_menu, LV_ALIGN_CENTER, 196 - CX, 340 - CY);

    // Away badge — tiny, dormant (see app_state_t.away's comment; this never
    // actually shows on a Somnus dial today, but costs nothing to keep
    // rendering against the day it does).
    s_away_lbl = lv_label_create(scr);
    lv_obj_set_style_text_font(s_away_lbl, &lv_font_montserrat_12, 0);
    lv_label_set_text(s_away_lbl, "AWAY");
    lv_obj_clear_flag(s_away_lbl, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_align(s_away_lbl, LV_ALIGN_CENTER, 180 - CX, 44 - CY);
    lv_obj_add_flag(s_away_lbl, LV_OBJ_FLAG_HIDDEN);

    // OTA notice — dual-purpose (see apply_palette_and_state): the M6
    // pending-verify "Finalizing update..." caption, and (owner
    // reassessment) the ambient "Update available" indicator. Both tiny,
    // both hidden unless their own condition holds. Parked in the one
    // genuinely dead patch of this carefully-laid-out face rather than a new
    // region: the 21px gap between the power disc's bottom edge (#11, now
    // 280+36=316 since the owner-pass-3 shrink) and the page dots' ink top
    // (#13, 337 — the dots are centred at 340) sits squarely inside the
    // arc's own 90deg gap at 6 o'clock (#2), the same void the disc and
    // dots already share. A 15px Mont 12 line centred in that 316→337
    // budget is y=326: ink 321–332, 5px under the disc and 2px above the
    // dots (at the old 330 the "p" descender of "Update available" overran
    // the dots by 2px — 2026-09-04 layout audit §1b). Neither state this
    // label carries claims the slot
    // permanently (pending_verify is gone within ~30s of boot; the update
    // notice disappears the moment the update is installed, skipped, or
    // night falls).
    s_ota_lbl = lv_label_create(scr);
    lv_obj_set_style_text_font(s_ota_lbl, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_align(s_ota_lbl, LV_TEXT_ALIGN_CENTER, 0);
    lv_label_set_text(s_ota_lbl, "Finalizing update...");
    lv_obj_clear_flag(s_ota_lbl, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_align(s_ota_lbl, LV_ALIGN_CENTER, 0, 326 - CY);
    lv_obj_add_flag(s_ota_lbl, LV_OBJ_FLAG_HIDDEN);
    // Touch target for the "Update available" state only (CLICKABLE is
    // added/removed per-render, same idiom as s_pill above). ext_click_area
    // mirrors the exact value the setpoint handle uses (#3b above) — this
    // project's established trick for reaching a legal target off a small
    // visual element — but capped there rather than pushed toward this
    // project's >=72px floor: this slot sits immediately below the power
    // disc's own un-padded hit box (bottom edge now y=316, since the
    // owner-pass-3 shrink — more clearance to this label's own top edge
    // than the original 88px disc had), so any more padding here starts
    // stealing power-toggle taps off the disc's bottom rim. Effective target
    // ends up
    // well over 72px wide (the text alone) by ~43px tall — short of 72px
    // tall for that reason, the same kind of documented shortfall this file
    // already accepts for the handle itself (~56px there, see #3b).
    lv_obj_set_ext_click_area(s_ota_lbl, 14);
    lv_obj_add_event_cb(s_ota_lbl, ota_notice_cb, LV_EVENT_CLICKED, NULL);
}

static void destroy(void)
{
    // Kill anims targeting our objects before the router frees them.
    if (s_temp_lbl)   lv_anim_del(s_temp_lbl, NULL);
    if (s_num_box)    lv_anim_del(s_num_box, NULL);
    if (s_arc)        lv_anim_del(s_arc, NULL);
    if (s_pill_glyph) lv_anim_del(s_pill_glyph, NULL);
    if (s_power_btn)  lv_anim_del(s_power_btn, NULL);
    if (s_stale_dot)  lv_anim_del(s_stale_dot, NULL);

    // Water alternation (§3a): delete the timer directly, not via
    // apply_palette_and_state's own idempotent path — the router is tearing
    // down this screen's widgets, so there's no s_temp_lbl/s_water_word left
    // to render into by the time anything would next call that function.
    if (s_alt_timer) { lv_timer_del(s_alt_timer); s_alt_timer = NULL; }
    s_alt_water = false;

    // Battery / plug-in glyph (§10.4): deletes the CHARGE-flash timer if one
    // was running, same reasoning as the water-alternation timer just above.
    power_glyph_destroy(&s_batt_glyph);
    s_batt_glyph_last = PWR_UNKNOWN;

    s_actual_dc = -1;

    s_level = NULL;
    s_zero_notch = NULL;
    s_handle = NULL;
    s_dragging = false;
    s_arc = s_stale_dot = s_name_lbl = NULL;
    s_underline_solid = s_underline_dash = s_water_lbl = NULL;
    s_num_box = s_temp_lbl = s_unit_lbl = s_water_word = NULL;
    s_pill = s_pill_glyph = s_pill_word = NULL;
    s_power_btn = s_power_glyph = NULL;
    s_dot_a = s_dot_b = s_dot_menu = NULL;
    s_away_lbl = NULL;
    s_ota_lbl = NULL;
    s_chevron_active = false;
    s_stale_shown = false;
}

static void on_state(const app_state_t *st)
{
    if (!s_arc || !st->have_state) return;
    const zone_state_t *z = &st->zones[s_zone];

    // Optimistic intent wins while set; otherwise follow the device. Resolved
    // BEFORE apply_palette_and_state, which lays the water stripes out against
    // s_shown_dc — reading a stale target there would leave them a poll behind.
    // Skipped entirely while the handle is being dragged: the finger owns
    // s_shown_dc then, and a commit landing mid-drag must not yank it away.
    //
    // z->temp_dc is ALREADY the canonical tenths-of-°C value (quantized once,
    // from the pad's own wire float, at the main.c boundary — see
    // zone_state_t.temp_dc's comment) — taken straight, with no conversion of
    // any kind here. This is the Q1 units fix's core: the old version of this
    // line read dial_c_to_f(z->temp_c), rounding the pad's real Celsius value
    // to the nearest whole °F to seed the knob's baseline — the first half of
    // the C->F->C round-trip that made every subsequent knob turn miss the
    // pad's own 1.0°C grid. There is nothing left to round here.
    if (!s_dragging) {
        int dc = (st->ui_temp_dc[s_zone] >= 0) ? st->ui_temp_dc[s_zone] : z->temp_dc;
        s_shown_dc = dc;
    }

    // Sets s_units_c (among other things) before render_numeral below reads it
    // — otherwise a units toggle would render one call stale. (Also repositions
    // the handle, unless a drag is in progress.)
    apply_palette_and_state(st);

    if (!s_dragging) {
        lv_arc_set_value(s_arc, s_shown_dc);
        // Skip while a legitimate (unlocked) water phase (§3a) is actually
        // on screen — apply_palette_and_state above already forced the
        // setpoint back up if this render invalidated that phase, so
        // s_alt_water reaching here true means it's still genuinely showing
        // water and this call would otherwise stomp it with the setpoint
        // text until the alternation timer's next tick undid it again.
        if (!s_alt_water) render_numeral(s_shown_dc);
    }
    // Side name is refreshed in apply_palette_and_state() above, since it
    // depends on zone mode and that is user-settable at runtime. Somnus's
    // local API carries no per-side name to upgrade it with, unlike Orion's
    // list_devices zones[].user.first_name — which is why design-spec.md
    // section 8's "actual first name, never LEFT/RIGHT" cannot be honored
    // here and the generic side labels stand in for it.
}

static bool on_knob(int detents)
{
    if (!s_arc || s_shown_dc < 0) return false;

    // "The knob wins" (§3a): every detent restarts the lock window and, if
    // a water phase happened to be on screen, snaps it back to the setpoint
    // on THIS event — not the timer's next tick, and not waiting for
    // apply_palette_and_state to run again. Recorded before the zone-off/
    // range-stop branches below so it applies even when neither posts a new
    // setpoint (a turn against a range stop, or against an off zone, still
    // counts as "the user is acting on this control right now").
    s_last_interact_ms = lv_tick_get();
    if (s_alt_water) alt_show_setpoint();

    // Powered off: the temperature is not adjustable, so nothing here moves
    // the wedge or posts a setpoint. Turning used to do both against a zone
    // that isn't running -- in the dark that reads as a working control that
    // quietly does nothing, and on a Somnus pad it is a real write to a side
    // the user just switched off. Consume the detent with the same soft stop
    // pulse a range stop gives (same "that input went nowhere" family) and
    // breathe the power button so the eye lands on what unblocks it.
    //
    // Upstream 8615c3b also cleared a pending rail-push Boost arm here; this
    // port has no Boost, so there is nothing to clear.
    if (zone_is_off()) {
        power_hint_pulse();
        dial_haptics_play_soft(HAPTIC_STOP);
        return true;
    }

    // Relative: one detent = exactly one level in the turned direction, from
    // whatever level is displayed (dial_rel_step snaps an off-grid value onto
    // the grid as it moves, so the numeral and the bed always move together).
    // Absolute: one detent = 10 tenths = exactly 1.0°C (the Q1 units fix's
    // design decision — matches the Somnus app's own whole-degree scale, so
    // the dial and the app never disagree about the setpoint, even though
    // the pad itself accepts finer values), stepped from the DISPLAYED value
    // snapped to its nearest whole degree first — the same rule
    // dial_rel_step applies to levels. Without the snap an off-grid start
    // (a 42.3 posted by an older build's rail, or a 33.5 set from the app)
    // carried its tenth through every later detent until a rail reset it.
    // Round-half-up: s_shown_dc >= s_arc_min >= 120 here, never negative,
    // so plain integer division is a true floor. Then clamped to
    // s_arc_min/s_arc_max — the rails configure_arc_range() just set (120/420
    // from main.c, or the fallback), read back here rather than re-derived,
    // since this branch only runs when s_rel is false (so s_arc_min/max
    // already hold the absolute range, not the relative one). The range-stop
    // test below (nf == s_shown_dc) still fires at both rails from an
    // on-grid value; from an off-grid value it deliberately does NOT
    // (423 + up -> base 420 -> 430 -> clamp 420 != 423): that detent snaps
    // the display and the bed onto the grid instead of nudging.
    int nf;
    if (s_rel) {
        nf = dial_rel_step(s_shown_dc, detents);
    } else {
        int base = ((s_shown_dc + 5) / 10) * 10;   // nearest whole degree
        nf = base + detents * 10;
        if (nf < s_arc_min) nf = s_arc_min;
        if (nf > s_arc_max) nf = s_arc_max;
    }
    if (nf == s_shown_dc) {                         // pinned at the range stop
        dial_haptics_play_soft(HAPTIC_STOP);
        int dir = detents > 0 ? 1 : -1;
        anim_nudge(s_num_box, dir);
        anim_nudge(s_arc, dir);
        return true;
    }

    lv_arc_set_value(s_arc, nf);
    s_shown_dc = nf;
    render_numeral(nf);
    level_render(nf);
    position_handle(nf);
    anim_zoom_bump(s_temp_lbl);
    post_temp(nf);
    return true;
}

// Face order: Dial(B) <-left- Dial(A) <-left- Menu. zone_b is the LEFT side of
// the bed and zone_a the RIGHT, so the chain now reads left-to-right the way
// the bed does. A single-zone topper has no partner face: its one dial sits
// where the pair would, and a left swipe goes straight to the menu.
//
// The Schedule/Hold picker opens via long-press on the power disc, not a
// swipe on the dial itself (see power_long_press_cb) — up/down are simply
// unhandled here now that the router forwards all four directions.
static bool on_gesture(lv_dir_t dir)
{
    if (dir != LV_DIR_LEFT && dir != LV_DIR_RIGHT) return false;
    // Never navigate while the setpoint handle is being dragged. The handle
    // doesn't bubble gestures so this shouldn't fire mid-drag, but a swipe that
    // grazes it must not both move the temperature and change pages.
    if (s_dragging) return false;

    app_state_t st;
    dial_state_get(&st);
    bool dual = dial_state_is_dual(&st);

    if (dir == LV_DIR_LEFT) {
        if (dual && s_zone == ZONE_B) {
            // Commit the side choice BEFORE navigating: the nav policy follows
            // ui_zone, so an uncommitted swipe would be undone by the next
            // state commit (the poll would yank the view back).
            dial_state_set_ui_zone(ZONE_A);
            ui_router_go(SCR_DIAL, (void *)(uintptr_t)ZONE_A, LV_SCR_LOAD_ANIM_MOVE_LEFT);
        } else {
            // End of the dial chain (or the only dial there is) — the menu face
            // is a step further left.
            ui_router_go(SCR_MENU, NULL, LV_SCR_LOAD_ANIM_MOVE_LEFT);
        }
        return true;
    }

    // RIGHT walks back toward Dial(B). From the leftmost face there's nothing
    // further right, so leave the gesture unconsumed rather than fake a move.
    if (dual && s_zone == ZONE_A) {
        dial_state_set_ui_zone(ZONE_B);
        ui_router_go(SCR_DIAL, (void *)(uintptr_t)ZONE_B, LV_SCR_LOAD_ANIM_MOVE_RIGHT);
        return true;
    }
    return false;
}

const ui_screen_t scr_dial = {
    .create = create, .destroy = destroy, .on_state = on_state,
    .on_knob = on_knob, .on_gesture = on_gesture,
};
