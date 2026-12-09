# Report: simulator screens regenerated at somnus-v1.0.5

**Verdict: PASS.** All four gate checks pass. dial_sim rendered 50 screens. Exactly the six version-bearing screens changed, and the other 44 are byte-identical to the backup. `v1.0.5` and `1.0.6` fit on every changed screen, with no clipping or overlap. No source file was touched. Docs only. Nothing committed.

Date: 2026-12-09. Repo: `~/Projects/somnus-waveshare-rotary-dial`, branch `main`.

## Gate check

### 1a. HEAD is 5e9a049 or later; somnus-v1.0.5 resolves — PASS

```
$ git rev-parse HEAD
5e9a04933d3b342a8bc23d4a82b8d52c16d5e3de
$ git rev-parse --verify 'somnus-v1.0.5^{commit}'
a31acdba0aad43b94dec8cf233536a308c3a6402
$ git merge-base --is-ancestor 5e9a049 HEAD && echo "5e9a049 is ancestor-or-equal of HEAD"
5e9a049 is ancestor-or-equal of HEAD
```

### 1b. PROJECT_VER is 1.0.5 — PASS

```
$ grep -n 'PROJECT_VER' firmware/dial-idf/CMakeLists.txt
20:# Somnus versioning: tag somnus-vX.Y.Z must equal PROJECT_VER exactly (release.yml verifies). 1.0.0 shipped 2026-09-09; see CHANGELOG.md.
21:set(PROJECT_VER "1.0.5")
```

### 1c. No modified tracked files — PASS

```
$ git --no-optional-locks status
On branch main
Your branch is up to date with 'somnus/main'.

nothing to commit, working tree clean
```

### 1d. build is ignored — PASS

```
$ git check-ignore build
build
exit=0
```

The in-repo `build/` folder was used. It already existed from earlier runs, so CMake reconfigured it in place.

## Backup

`docs/screens/*.png` was copied (`cp -p`) to `/private/tmp/claude-501/s/856834707053/scratchpad/screens-backup/`: 50 files.

## Configure and build output (raw)

`$ cmake -B build -S simulator && cmake --build build` (exit 0)

```
-- dial_sim: firmware version 1.0.5, OTA scenarios advertise 1.0.6
-- dial_sim: using local LVGL checkout at /Users/matthew/Projects/somnus-waveshare-rotary-dial/simulator/../firmware/dial-idf/managed_components/lvgl__lvgl
CMake Warning (policy) at /Users/matthew/Projects/somnus-waveshare-rotary-dial/firmware/dial-idf/managed_components/lvgl__lvgl/env_support/cmake/custom.cmake:66 (install):
  Policy CMP0177 is not set: install() DESTINATION paths are normalized.  Run
  "cmake --help-policy CMP0177" for policy details.  Use the cmake_policy
  command to set the policy and suppress this warning.
Call Stack (most recent call first):
  /Users/matthew/Projects/somnus-waveshare-rotary-dial/firmware/dial-idf/managed_components/lvgl__lvgl/CMakeLists.txt:16 (include)
This warning is for project developers.  Use -Wno-author or -Wno-policy to
suppress it.

-- Configuring done (0.1s)
-- Generating done (0.1s)
-- Build files have been written to: /Users/matthew/Projects/somnus-waveshare-rotary-dial/build
[ 42%] Built target lvgl
[ 42%] Building C object CMakeFiles/dial_sim.dir/main.c.o
[ 42%] Building C object CMakeFiles/dial_sim.dir/sim_state.c.o
[ 42%] Building C object CMakeFiles/dial_sim.dir/stubs.c.o
[ 42%] Building C object CMakeFiles/dial_sim.dir/Users/matthew/Projects/somnus-waveshare-rotary-dial/firmware/dial-idf/components/dial_ui/ui_router.c.o
[ 43%] Building C object CMakeFiles/dial_sim.dir/Users/matthew/Projects/somnus-waveshare-rotary-dial/firmware/dial-idf/components/dial_ui/ui_screens.c.o
[ 43%] Building C object CMakeFiles/dial_sim.dir/Users/matthew/Projects/somnus-waveshare-rotary-dial/firmware/dial-idf/components/dial_ui/scr_connecting.c.o
[ 43%] Building C object CMakeFiles/dial_sim.dir/Users/matthew/Projects/somnus-waveshare-rotary-dial/firmware/dial-idf/components/dial_ui/scr_setup.c.o
[ 43%] Building C object CMakeFiles/dial_sim.dir/Users/matthew/Projects/somnus-waveshare-rotary-dial/firmware/dial-idf/components/dial_ui/scr_dial.c.o
[ 43%] Building C object CMakeFiles/dial_sim.dir/Users/matthew/Projects/somnus-waveshare-rotary-dial/firmware/dial-idf/components/dial_ui/scr_netpick.c.o
[ 44%] Building C object CMakeFiles/dial_sim.dir/Users/matthew/Projects/somnus-waveshare-rotary-dial/firmware/dial-idf/components/dial_ui/scr_passkey.c.o
[ 44%] Building C object CMakeFiles/dial_sim.dir/Users/matthew/Projects/somnus-waveshare-rotary-dial/firmware/dial-idf/components/dial_ui/scr_menu.c.o
[ 44%] Building C object CMakeFiles/dial_sim.dir/Users/matthew/Projects/somnus-waveshare-rotary-dial/firmware/dial-idf/components/dial_ui/scr_wifi.c.o
[ 44%] Building C object CMakeFiles/dial_sim.dir/Users/matthew/Projects/somnus-waveshare-rotary-dial/firmware/dial-idf/components/dial_ui/scr_about.c.o
[ 45%] Building C object CMakeFiles/dial_sim.dir/Users/matthew/Projects/somnus-waveshare-rotary-dial/firmware/dial-idf/components/dial_ui/scr_update.c.o
[ 45%] Building C object CMakeFiles/dial_sim.dir/Users/matthew/Projects/somnus-waveshare-rotary-dial/firmware/dial-idf/components/dial_ui/scr_updating.c.o
[ 45%] Building C object CMakeFiles/dial_sim.dir/Users/matthew/Projects/somnus-waveshare-rotary-dial/firmware/dial-idf/components/dial_ui/scr_update_prompt.c.o
[ 45%] Building C object CMakeFiles/dial_sim.dir/Users/matthew/Projects/somnus-waveshare-rotary-dial/firmware/dial-idf/components/dial_ui/scr_standby.c.o
[ 45%] Building C object CMakeFiles/dial_sim.dir/Users/matthew/Projects/somnus-waveshare-rotary-dial/firmware/dial-idf/components/dial_ui/scr_welcome.c.o
[ 46%] Building C object CMakeFiles/dial_sim.dir/Users/matthew/Projects/somnus-waveshare-rotary-dial/firmware/dial-idf/components/dial_ui/scr_settings.c.o
[ 46%] Building C object CMakeFiles/dial_sim.dir/Users/matthew/Projects/somnus-waveshare-rotary-dial/firmware/dial-idf/components/dial_ui/scr_bed_mode_confirm.c.o
[ 46%] Building C object CMakeFiles/dial_sim.dir/Users/matthew/Projects/somnus-waveshare-rotary-dial/firmware/dial-idf/components/dial_ui/scr_timezone.c.o
[ 46%] Building C object CMakeFiles/dial_sim.dir/Users/matthew/Projects/somnus-waveshare-rotary-dial/firmware/dial-idf/components/dial_ui/scr_pad_discovery.c.o
[ 46%] Building C object CMakeFiles/dial_sim.dir/Users/matthew/Projects/somnus-waveshare-rotary-dial/firmware/dial-idf/components/dial_ui/scr_pad_address.c.o
[ 47%] Building C object CMakeFiles/dial_sim.dir/Users/matthew/Projects/somnus-waveshare-rotary-dial/firmware/dial-idf/components/dial_ui/scr_adjust_mode.c.o
[ 47%] Building C object CMakeFiles/dial_sim.dir/Users/matthew/Projects/somnus-waveshare-rotary-dial/firmware/dial-idf/components/dial_ui/scr_brightness_menu.c.o
[ 47%] Building C object CMakeFiles/dial_sim.dir/Users/matthew/Projects/somnus-waveshare-rotary-dial/firmware/dial-idf/components/dial_ui/scr_brightness.c.o
[ 47%] Building C object CMakeFiles/dial_sim.dir/Users/matthew/Projects/somnus-waveshare-rotary-dial/firmware/dial-idf/components/dial_ui/scr_night_mode.c.o
[ 48%] Building C object CMakeFiles/dial_sim.dir/Users/matthew/Projects/somnus-waveshare-rotary-dial/firmware/dial-idf/components/dial_ui/scr_night_face.c.o
[ 48%] Building C object CMakeFiles/dial_sim.dir/Users/matthew/Projects/somnus-waveshare-rotary-dial/firmware/dial-idf/components/dial_ui/scr_standby_face.c.o
[ 48%] Building C object CMakeFiles/dial_sim.dir/Users/matthew/Projects/somnus-waveshare-rotary-dial/firmware/dial-idf/components/dial_ui/dial_palette.c.o
[ 48%] Building C object CMakeFiles/dial_sim.dir/Users/matthew/Projects/somnus-waveshare-rotary-dial/firmware/dial-idf/components/dial_ui/dial_list.c.o
[ 48%] Building C object CMakeFiles/dial_sim.dir/Users/matthew/Projects/somnus-waveshare-rotary-dial/firmware/dial-idf/components/dial_ui/dial_font_num_88.c.o
[ 49%] Building C object CMakeFiles/dial_sim.dir/Users/matthew/Projects/somnus-waveshare-rotary-dial/firmware/dial-idf/components/dial_ui/dial_font_icons_16.c.o
[ 49%] Building C object CMakeFiles/dial_sim.dir/Users/matthew/Projects/somnus-waveshare-rotary-dial/firmware/dial-idf/components/dial_ui/dial_font_icons_20.c.o
[ 49%] Building C object CMakeFiles/dial_sim.dir/Users/matthew/Projects/somnus-waveshare-rotary-dial/firmware/dial-idf/components/dial_ui/dial_font_num_140.c.o
[ 49%] Linking C executable dial_sim
[ 49%] Built target dial_sim
[ 86%] Built target lvgl_examples
[100%] Built target lvgl_demos
```

The configure line reads `dial_sim: firmware version 1.0.5, OTA scenarios advertise 1.0.6`, as expected.

## dial_sim output (raw, unfiltered)

`$ ./build/dial_sim` (exit 0)

```
I (ui_router) router up, screen 0
wrote welcome          /Users/matthew/Projects/somnus-waveshare-rotary-dial/docs/screens/welcome.png (6 distinct colors sampled)
wrote wifi-portal      /Users/matthew/Projects/somnus-waveshare-rotary-dial/docs/screens/wifi-portal.png (5 distinct colors sampled)
wrote netpick          /Users/matthew/Projects/somnus-waveshare-rotary-dial/docs/screens/netpick.png (6 distinct colors sampled)
wrote passkey          /Users/matthew/Projects/somnus-waveshare-rotary-dial/docs/screens/passkey.png (4 distinct colors sampled)
wrote connecting       /Users/matthew/Projects/somnus-waveshare-rotary-dial/docs/screens/connecting.png (1 distinct colors sampled)
wrote dial             /Users/matthew/Projects/somnus-waveshare-rotary-dial/docs/screens/dial.png (10 distinct colors sampled)
wrote dial-update      /Users/matthew/Projects/somnus-waveshare-rotary-dial/docs/screens/dial-update.png (10 distinct colors sampled)
wrote dial-pad-error   /Users/matthew/Projects/somnus-waveshare-rotary-dial/docs/screens/dial-pad-error.png (10 distinct colors sampled)
wrote dial-relative    /Users/matthew/Projects/somnus-waveshare-rotary-dial/docs/screens/dial-relative.png (8 distinct colors sampled)
wrote dial-celsius     /Users/matthew/Projects/somnus-waveshare-rotary-dial/docs/screens/dial-celsius.png (10 distinct colors sampled)
wrote dial-relative-max /Users/matthew/Projects/somnus-waveshare-rotary-dial/docs/screens/dial-relative-max.png (9 distinct colors sampled)
wrote dial-night-water /Users/matthew/Projects/somnus-waveshare-rotary-dial/docs/screens/dial-night-water.png (7 distinct colors sampled)
wrote rails-420-up     /Users/matthew/Projects/somnus-waveshare-rotary-dial/docs/screens/rails-420-up.png (10 distinct colors sampled)
[cmd] SET_TEMP zone=0 a=0 b=0 temp_dc=410
wrote rails-420-up-down /Users/matthew/Projects/somnus-waveshare-rotary-dial/docs/screens/rails-420-up-down.png (10 distinct colors sampled)
wrote rails-423        /Users/matthew/Projects/somnus-waveshare-rotary-dial/docs/screens/rails-423.png (10 distinct colors sampled)
[cmd] SET_TEMP zone=0 a=0 b=0 temp_dc=420
wrote rails-423-up     /Users/matthew/Projects/somnus-waveshare-rotary-dial/docs/screens/rails-423-up.png (10 distinct colors sampled)
wrote rails-drag-337-live /Users/matthew/Projects/somnus-waveshare-rotary-dial/docs/screens/rails-drag-337-live.png (10 distinct colors sampled)
[cmd] SET_TEMP zone=0 a=0 b=0 temp_dc=340
wrote rails-drag-337   /Users/matthew/Projects/somnus-waveshare-rotary-dial/docs/screens/rails-drag-337.png (10 distinct colors sampled)
wrote menu             /Users/matthew/Projects/somnus-waveshare-rotary-dial/docs/screens/menu.png (3 distinct colors sampled)
wrote update           /Users/matthew/Projects/somnus-waveshare-rotary-dial/docs/screens/update.png (6 distinct colors sampled)
wrote update-prompt    /Users/matthew/Projects/somnus-waveshare-rotary-dial/docs/screens/update-prompt.png (3 distinct colors sampled)
wrote update-failed    /Users/matthew/Projects/somnus-waveshare-rotary-dial/docs/screens/update-failed.png (5 distinct colors sampled)
wrote settings         /Users/matthew/Projects/somnus-waveshare-rotary-dial/docs/screens/settings.png (4 distinct colors sampled)
wrote settings-pad     /Users/matthew/Projects/somnus-waveshare-rotary-dial/docs/screens/settings-pad.png (2 distinct colors sampled)
wrote bed-mode-confirm /Users/matthew/Projects/somnus-waveshare-rotary-dial/docs/screens/bed-mode-confirm.png (5 distinct colors sampled)
wrote settings-timezone-raw /Users/matthew/Projects/somnus-waveshare-rotary-dial/docs/screens/settings-timezone-raw.png (2 distinct colors sampled)
wrote timezone         /Users/matthew/Projects/somnus-waveshare-rotary-dial/docs/screens/timezone.png (5 distinct colors sampled)
wrote night-mode       /Users/matthew/Projects/somnus-waveshare-rotary-dial/docs/screens/night-mode.png (4 distinct colors sampled)
wrote night-face       /Users/matthew/Projects/somnus-waveshare-rotary-dial/docs/screens/night-face.png (6 distinct colors sampled)
wrote standby-face     /Users/matthew/Projects/somnus-waveshare-rotary-dial/docs/screens/standby-face.png (5 distinct colors sampled)
wrote settings-standby-face /Users/matthew/Projects/somnus-waveshare-rotary-dial/docs/screens/settings-standby-face.png (9 distinct colors sampled)
wrote pad-address      /Users/matthew/Projects/somnus-waveshare-rotary-dial/docs/screens/pad-address.png (5 distinct colors sampled)
wrote pad-unreachable  /Users/matthew/Projects/somnus-waveshare-rotary-dial/docs/screens/pad-unreachable.png (4 distinct colors sampled)
wrote pad-discovery    /Users/matthew/Projects/somnus-waveshare-rotary-dial/docs/screens/pad-discovery.png (3 distinct colors sampled)
wrote pad-degraded-real /Users/matthew/Projects/somnus-waveshare-rotary-dial/docs/screens/pad-degraded-real.png (3 distinct colors sampled)
wrote adjust-mode      /Users/matthew/Projects/somnus-waveshare-rotary-dial/docs/screens/adjust-mode.png (9 distinct colors sampled)
wrote brightness-menu  /Users/matthew/Projects/somnus-waveshare-rotary-dial/docs/screens/brightness-menu.png (5 distinct colors sampled)
wrote brightness       /Users/matthew/Projects/somnus-waveshare-rotary-dial/docs/screens/brightness.png (6 distinct colors sampled)
wrote brightness-clock /Users/matthew/Projects/somnus-waveshare-rotary-dial/docs/screens/brightness-clock.png (5 distinct colors sampled)
wrote brightness-clock-off /Users/matthew/Projects/somnus-waveshare-rotary-dial/docs/screens/brightness-clock-off.png (4 distinct colors sampled)
wrote wifi-info        /Users/matthew/Projects/somnus-waveshare-rotary-dial/docs/screens/wifi-info.png (6 distinct colors sampled)
wrote wifi-confirm     /Users/matthew/Projects/somnus-waveshare-rotary-dial/docs/screens/wifi-confirm.png (6 distinct colors sampled)
wrote about            /Users/matthew/Projects/somnus-waveshare-rotary-dial/docs/screens/about.png (4 distinct colors sampled)
wrote about-wifi-worst /Users/matthew/Projects/somnus-waveshare-rotary-dial/docs/screens/about-wifi-worst.png (5 distinct colors sampled)
wrote about-wifi-real  /Users/matthew/Projects/somnus-waveshare-rotary-dial/docs/screens/about-wifi-real.png (5 distinct colors sampled)
wrote about-battery-pct /Users/matthew/Projects/somnus-waveshare-rotary-dial/docs/screens/about-battery-pct.png (2 distinct colors sampled)
wrote about-battery-usb /Users/matthew/Projects/somnus-waveshare-rotary-dial/docs/screens/about-battery-usb.png (2 distinct colors sampled)
wrote updating         /Users/matthew/Projects/somnus-waveshare-rotary-dial/docs/screens/updating.png (8 distinct colors sampled)
wrote standby          /Users/matthew/Projects/somnus-waveshare-rotary-dial/docs/screens/standby.png (4 distinct colors sampled)
wrote standby-update   /Users/matthew/Projects/somnus-waveshare-rotary-dial/docs/screens/standby-update.png (4 distinct colors sampled)
done: 50 screens rendered to /Users/matthew/Projects/somnus-waveshare-rotary-dial/docs/screens
```

## cmp results (raw)

Every PNG in the backup was compared with `cmp` against `docs/screens/`. Raw `cmp` output for the files that differ:

```
/private/tmp/claude-501/s/856834707053/scratchpad/screens-backup/about-wifi-real.png docs/screens/about-wifi-real.png differ: char 37, line 3
/private/tmp/claude-501/s/856834707053/scratchpad/screens-backup/about-wifi-worst.png docs/screens/about-wifi-worst.png differ: char 36, line 3
/private/tmp/claude-501/s/856834707053/scratchpad/screens-backup/about.png docs/screens/about.png differ: char 37, line 3
/private/tmp/claude-501/s/856834707053/scratchpad/screens-backup/update-failed.png docs/screens/update-failed.png differ: char 37, line 3
/private/tmp/claude-501/s/856834707053/scratchpad/screens-backup/update-prompt.png docs/screens/update-prompt.png differ: char 37, line 3
/private/tmp/claude-501/s/856834707053/scratchpad/screens-backup/update.png docs/screens/update.png differ: char 37, line 3
```

**Changed: 6**

- about-wifi-real.png
- about-wifi-worst.png
- about.png
- update-failed.png
- update-prompt.png
- update.png

**Unchanged (byte-identical): 44**

- about-battery-pct.png
- about-battery-usb.png
- adjust-mode.png
- bed-mode-confirm.png
- brightness-clock-off.png
- brightness-clock.png
- brightness-menu.png
- brightness.png
- connecting.png
- dial-celsius.png
- dial-night-water.png
- dial-pad-error.png
- dial-relative-max.png
- dial-relative.png
- dial-update.png
- dial.png
- menu.png
- netpick.png
- night-face.png
- night-mode.png
- pad-address.png
- pad-degraded-real.png
- pad-discovery.png
- pad-unreachable.png
- passkey.png
- rails-420-up-down.png
- rails-420-up.png
- rails-423-up.png
- rails-423.png
- rails-drag-337-live.png
- rails-drag-337.png
- settings-pad.png
- settings-standby-face.png
- settings-timezone-raw.png
- settings.png
- standby-face.png
- standby-update.png
- standby.png
- timezone.png
- updating.png
- welcome.png
- wifi-confirm.png
- wifi-info.png
- wifi-portal.png

The changed set matches the expected six exactly. No screen had to be restored from the backup.

## Fit check (screens opened and inspected)

- `about.png` — the Firmware row shows `v1.0.5` centred under its label, fully inside the circle, with no clipping or overlap.
- `about-wifi-real.png` — `v1.0.5` sits in the faded scrolled-past Firmware row at the top. It is whole and does not overlap the ABOUT title.
- `about-wifi-worst.png` — `v1.0.5` sits in the same faded top row and is whole, with no overlap. The SSID ellipsis is the intended worst case, not a version problem.
- `update.png` — `v1.0.6 - tap to install` under Check for updates, `v1.0.5` right-aligned on the Installed row and `Skip 1.0.6` all fit, with no clipping or overlap.
- `update-failed.png` — `v1.0.5` is right-aligned on the dimmed Installed row, clear of the label and inside the circle.
- `update-prompt.png` — `1.0.6` is centred under Update available, clear of the body text below it.

## git diff --stat

```
$ git diff --stat
 docs/REPORTS.md                   |   1 +
 docs/screens/about-wifi-real.png  | Bin 23241 -> 23151 bytes
 docs/screens/about-wifi-worst.png | Bin 24206 -> 24116 bytes
 docs/screens/about.png            | Bin 18499 -> 18563 bytes
 docs/screens/update-failed.png    | Bin 21774 -> 21767 bytes
 docs/screens/update-prompt.png    | Bin 22094 -> 22224 bytes
 docs/screens/update.png           | Bin 23218 -> 23323 bytes
 7 files changed, 1 insertion(+)
```

This report, `docs/REPORT-screens-1.0.5.md`, is new and untracked, so it is not in the stat. There is no commit SHA, because nothing was committed.

## Deviations

none

## Not verifiable without hardware

These are simulator renders. Whether they match a real dial's screen is not checked here.
