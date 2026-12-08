# Changelog

Somnus firmware changelog: what changed in each release, in the terms you'd
notice using it. Versions match the `somnus-vX.Y.Z` tags and the number the
dial shows under Menu → About.

This project forked from `chris023/orion-waveshare-rotary-dial`. That
project's own changelog (versions 1.0.0–1.4.2, tags `dial-v*`) is real
lineage, kept in full at `CHANGELOG-orion.md` — but nothing has ever shipped
under the Somnus name, so Somnus versioning starts fresh here at 0.1.0,
unrelated to those numbers. **1.0.0 (2026-09-09) marks v1 scope complete** — a new user can buy a
board, flash it from a URL, and add their pad without typing an IP.
Everything before it was 0.x. Orion's own 1.x numbers never collide with
ours: their tags are `dial-v*`, ours are `somnus-v*`, and the dial only
ever compares against `somnus-v*` tags.

This file is the source of the release notes on GitHub: the release
workflow extracts the section matching the tag and publishes it as that
release's description, and refuses to publish a tag with no section here.
Add the new section in the same commit that bumps `PROJECT_VER`.

Releases marked **(beta)** are prereleases, visible only to dials with
"Beta builds" turned on.

## 1.0.5 — 2026-12-08

This release brings everything from the 1.0.5 beta to dials on stable
updates.

Switching Settings › Bed Mode to Dual Sides now asks you to confirm first.
Dual Sides must match the pad's setting in the Somnus app: on a pad set to
one zone, changing side 2 can switch both sides. Confirm saves it, and
Cancel keeps One Bed. Switching back to One Bed saves at once, as before.

When the pad reports an error, the dial face now shows a small "Pad error"
note under the power button. It goes away when the pad clears the error.
The rest of the face keeps working as normal.

If you set your pad up on a port other than 8080, the dial now looks for
it on that port when it has to find the pad again, and keeps that port.

## 1.0.4 — 2026-10-10

This release brings everything from the 1.0.3 and 1.0.4 betas to dials
on stable updates.

The dial can now find your pad by itself on routers that use larger
networks, such as eero mesh systems. Before, on those networks the dial
gave up looking and you had to type the pad's address in by hand.

When the dial cannot reach your pad, the "Pad unreachable" screen now
asks "Is the pad's Local API enabled?" and says Somnus support can turn
it on, instead of showing a technical error code. The Local API has to
be on for the dial to work, and today it is turned on by asking Somnus
support.

A new dial in Dual Sides mode no longer stops to ask "Which side of the
bed?" after it first reaches the pad. It opens on the right side, and
one swipe shows the left. The dial still remembers the last side you
looked at.

Also fixed: switching an existing dial from One Bed to Dual Sides and
then swiping to the other side could change Scale from Relative to
Absolute on the next restart, even though you never changed it. Scale
now stays where you left it.

## 1.0.4-beta.2 — 2026-10-04 (beta)

The dial can now find your pad by itself on routers that use larger
networks, such as eero mesh systems. Before, on those networks the dial
gave up looking and you had to type the pad's address in by hand.

## 1.0.4-beta.1 — 2026-09-30 (beta)

When the dial cannot reach your pad, the "Pad unreachable" screen now asks
"Is the pad's Local API enabled?" and says Somnus support can turn it on,
instead of showing a technical error code. The Local API has to be on for
the dial to work, and today it is turned on by asking Somnus support.
Nothing else about connecting, retrying or controlling the pad changes.

Internal: the raw network error still goes to the serial log.

## 1.0.3-beta.1 — 2026-09-30 (beta)

A new dial in Dual Sides mode no longer stops to ask "Which side of the
bed?" after it first reaches the pad. It opens on the right side, as it
already did for anyone who never saw that question, and one swipe shows
the left. The dial still remembers the last side you looked at.

Also fixed: switching an existing dial from One Bed to Dual Sides and then
swiping to the other side could change Scale from Relative to Absolute on
the next restart, even though you never changed it. Scale now stays where
you left it.

Internal: SCR_SIDEPICK and the side_picked flag are removed; the "relmode"
key is now seeded alongside the first "zone" write in
dial_state_set_ui_zone instead of by the side picker.

## 1.0.2 — 2026-09-17

While the screen is off and the dial has gone to standby, it now asks the
pad for its state once every five minutes instead of every ten seconds.
Touching the knob still reads the pad immediately, so the face is current
the moment you look at it. Nothing about the screens or pad control
changes. This is `1.0.2-beta.1` graduated to a stable release after a
full night in use and an over-the-air install of its own.

Internal: the `1.0.2-beta.1` build renumbered; no code change beyond the
version string.

## 1.0.2-beta.1 — 2026-09-13 (beta)

While the screen is off and the dial has gone to standby, it now asks the
pad for its state once every five minutes instead of every ten seconds.
Touching the knob still reads the pad immediately, so the face is current
the moment you look at it. Nothing about the screens or pad control
changes.

Internal: `POLL_STANDBY_US` at 300 s in the worker loop's due computation;
the cadence is logged when crossing into or out of standby; a pad outage
in standby now shows as stale after about fifteen minutes instead of three.

## 1.0.1 — 2026-09-11

The dial now checks for firmware updates at the project's own repository,
`matthewclaude/bedknob-for-somnus`, where the source code also lives.
Nothing else changes — same screens, same behaviour, same pad control.
This is `1.0.1-beta.1` graduated to a stable release.

A dial on 1.0.0 is offered this update as usual; once it is installed,
updates come from the new location automatically. Flashing a dial from
the browser flasher continues to work exactly as before.

Releases are being published to both the old and the new locations during
this changeover, and a dial that never installs 1.0.1 will keep looking at
the old location — so update it while both are still being published.

Internal: the `1.0.1-beta.1` build renumbered; no code change beyond the
version string.

## 1.0.1-beta.1 — 2026-09-10 (beta)

The dial now checks for firmware updates at the project's own repository,
`matthewclaude/bedknob-for-somnus`, where the source code also lives.
Nothing else changes — same screens, same behaviour, same pad control.

A dial already on 1.0.0 with Beta builds turned on will be offered this
update as usual; after installing it, updates come from the new location
automatically. If you flash a dial from the browser flasher, it continues
to work exactly as before.

Internal: the three GitHub API URLs in `dial_ota.c` and the repository name
on the certificate-error screen updated; releases are published to both
repositories during the migration.

## 1.0.0 — 2026-09-09

Bedknob for Somnus 1.0. This is the `0.1.6` build renumbered — no code
changes — after it soaked in nightly use. `1.0.0` marks the point where a
new user can buy a Waveshare ESP32-S3-Knob-Touch-LCD-1.8, flash it from
the browser at https://matthewclaude.github.io/somnus-dial-releases/, join
it to Wi-Fi from a phone, and have it find the Somnus Pad on its own —
without typing an IP address — and then receive fixes over the air.

If your dial is on `0.1.6`, it will offer `1.0.0` as an update (or install
it automatically in the morning window if automatic updates are on).
Nothing about how the dial behaves changes with this update.

### What 1.0 includes

- Pad discovery on the local network, with the address re-persisted when
  the pad moves.
- Setup from a phone: Wi-Fi captive portal, timezone captured from the
  browser or picked on the dial.
- The Somnus relative scale (−15 to +15, matching the Somnus app) or
  absolute °C / °F.
- Night mode, Night face, Standby face, and separate day / night / standby
  brightness.
- Over-the-air updates with bootloader rollback, an optional beta channel,
  and optional automatic installs in a window after night ends.
- Change network, Check for updates and Factory reset that work even when
  the dial cannot reach the pad.
- A power indicator that knows whether the dial is on USB or battery.

## 0.1.6 — 2026-09-07

The first stable release since `0.1.5`. Everything below shipped incrementally
on the beta channel (`0.1.6-beta.1` through `-beta.3`); this collects it for
anyone upgrading straight from stable.

### Added

- **Settings → Standby face.** Choose what the dial shows after the screen
  timeout: **Temperature** (the default) keeps the dial face on screen,
  dimmed — at night with Night face set to Number only that's the big
  setpoint alternating with the water temperature; by day it's the dial
  itself. **Clock** is the previous behaviour. Everything else about standby
  is unchanged: the timeout, night dimming, automatic overnight updates and
  the update prompt all work the same whichever face you pick.
- The Brightness row for the night standby level is now called
  **Night (standby)** instead of "Night (clock)", since it applies to
  whichever standby face you choose. Same setting, same value; 0 % still
  means the standby face is off at night.

### Fixed

- **In °C, turning past 42 no longer lands on 42.3** and drags every later
  value off by a tenth; the dial stops at 42, the same top as the Somnus
  app. A setpoint set to a half degree from the app snaps to a whole degree
  on the first knob click or drag.
- **Dragging the temperature handle** now lands on whole degrees too, so
  the pad is never asked for a tenth.
- **The °C setpoint reads "34", not "34.0"** (every Somnus setpoint is a
  whole degree). The unit no longer sits on the ring or under the handle in
  °C, and relative mode shows just the level ("+15") with no suffix.
- **The unit follows the number** instead of a fixed spot, so nothing
  overlaps at any value.
- **Settings:** the Night mode and Timezone rows stack their value on a
  second line instead of running into the label.
- **Lists:** the rows farthest from the selection shrink a bit more so
  their text stays fully inside the round display.
- **The "Update available" line** on the dial face sits clear of the page
  dots.
- The Night mode, Night face and brightness pickers no longer get kicked
  back to the dial face by a routine background refresh while you're on
  them.
- **Screen layout audit, Tier B.** The Update row's "tap to install" text no
  longer overflows the row with a long version number; network picker rows
  are sized to the row width and ellipsize long network names instead of
  running off both ends; the wrong-password message is shortened so it
  fits on one line whole; the Adjust mode, Night mode and Wi-Fi confirm
  screens have their vertical spacing corrected (the Back pill no longer
  touches the bezel, the Night mode note clears the row under it, the
  Wi-Fi confirm text clears the Continue button); and the standby clock
  block is recentred on the screen.
- **Screen layout audit, Tier C.** The Update row is rebuilt as a flex block
  (the same approach the About screen rows use) so its lines centre in the
  row in every state. The Connecting/error screen's offsets are fixed so
  multi-line degraded text no longer overlaps the headline, and its colours
  now come from the palette — the background matches the chassis colour
  instead of pure black, so booting no longer flashes from black into the
  dial face, and the text follows the night palette.
- Pad discovery no longer floods the serial log with per-host connection
  errors during a subnet scan.
- Stale comments corrected (screen timeout choices, auto-update window,
  simulator update scenario). No behaviour change.

### Internal

- Simulator scenarios for every screen state the layout audit measured,
  including knob- and drag-driven ones; 47 reference screenshots
  regenerated.

## 0.1.6-beta.3 — 2026-09-06 (beta)

### Fixed

- **Screen layout audit, Tier B.** The Update row's "tap to install" text no
  longer overflows the row with a long version number; network picker rows
  are sized to the row width and ellipsize long network names instead of
  running off both ends; the wrong-password message is shortened so it
  fits on one line whole; the Adjust mode, Night mode and Wi-Fi confirm
  screens have their vertical spacing corrected (the Back pill no longer
  touches the bezel, the Night mode note clears the row under it, the
  Wi-Fi confirm text clears the Continue button); and the standby clock
  block is recentred on the screen.
- **Screen layout audit, Tier C.** The Update row is rebuilt as a flex block
  (the same approach the About screen rows use) so its lines centre in the
  row in every state. The Connecting/error screen's offsets are fixed so
  multi-line degraded text no longer overlaps the headline, and its colours
  now come from the palette — the background matches the chassis colour
  instead of pure black, so booting no longer flashes from black into the
  dial face, and the text follows the night palette.
- Pad discovery no longer floods the serial log with per-host connection
  errors during a subnet scan.
- Stale comments corrected (screen timeout choices, auto-update window,
  simulator update scenario). No behaviour change.

## 0.1.6-beta.2 — 2026-09-06 (beta)

### Added

- **Settings → Standby face.** Choose what the dial shows after the screen
  timeout: **Temperature** (the default) keeps the dial face on screen,
  dimmed — at night with Night face set to Number only that's the big
  setpoint alternating with the water temperature; by day it's the dial
  itself. **Clock** is the previous behaviour. Everything else about standby
  is unchanged: the timeout, night dimming, automatic overnight updates and
  the update prompt all work the same whichever face you pick.
- The Brightness row for the night standby level is now called
  **Night (standby)** instead of "Night (clock)", since it applies to
  whichever standby face you choose. Same setting, same value; 0 % still
  means the standby face is off at night.

### Fixed

- The Night mode, Night face and brightness pickers no longer get kicked
  back to the dial face by a routine background refresh while you're on
  them.

## 0.1.6-beta.1 — 2026-09-05 (beta)

### Fixed

- **In °C, turning past 42 no longer lands on 42.3** and drags every later
  value off by a tenth; the dial stops at 42, the same top as the Somnus
  app. A setpoint set to a half degree from the app snaps to a whole degree
  on the first knob click or drag.
- **Dragging the temperature handle** now lands on whole degrees too, so
  the pad is never asked for a tenth.
- **The °C setpoint reads "34", not "34.0"** (every Somnus setpoint is a
  whole degree). The unit no longer sits on the ring or under the handle in
  °C, and relative mode shows just the level ("+15") with no suffix.
- **The unit follows the number** instead of a fixed spot, so nothing
  overlaps at any value.
- **Settings:** the Night mode and Timezone rows stack their value on a
  second line instead of running into the label.
- **Lists:** the rows farthest from the selection shrink a bit more so
  their text stays fully inside the round display.
- **The "Update available" line** on the dial face sits clear of the page
  dots.

### Internal

- Simulator scenarios for every screen state the layout audit measured,
  including knob- and drag-driven ones; 47 reference screenshots
  regenerated.

## 0.1.5 — 2026-09-05

The first stable release since `0.1.4`. Everything below shipped incrementally
on the beta channel (`0.1.5-beta.1` through `-beta.5`); this collects it for
anyone upgrading straight from stable.

### Added

- **Settings → Night mode.** Pick when the dial switches to its dim, warm
  night look: Off, 9 pm – 7 am, or 10 pm – 6 am. Off runs day brightness and
  haptics around the clock, and the update-available prompt can now appear
  at night too. Defaults to 9 pm – 7 am, the fixed window this firmware has
  always used. The auto-update window now follows Night mode's end time
  (two hours after, two hours wide) instead of a fixed 9–11 am, and the
  Update screen shows that window directly. The Night mode row explains
  itself when it can't do anything yet ("— set timezone" / "— no clock").
- **Night face.** While Night mode is active, the dial shows just the
  temperature, much larger, with the unit, water line, status pill and side
  label out of the way. While the bed is heating or cooling it alternates
  between your setting and the water temperature every two seconds.
  Settings → Night face picks Number only (default) or Full.
- **Battery indicator and percentage.** On battery, a small mark at the top
  of the face and clock tracks charge level continuously and breathes red
  below 15%. Plugging in shows a lightning mark for three seconds, then
  goes quiet. Menu → About → Battery now shows percent and voltage.
- **Menu → About redesign.** Every row (Firmware, IDF, Wi-Fi, Pad, Battery)
  is now a centered stack — small title, large value, optional detail line
  — instead of label-left/value-right. Wi-Fi and Pad are new rows (network
  name/signal, and the bed's address, replacing "Serial").

### Fixed

- **The beta channel could miss a beta release once five or more stable
  releases existed**, and — since this fix had only ever shipped inside a
  beta release itself — a device on stable `0.1.4` turning on Beta builds
  hit the exact same bug and could never discover any beta. Both directions
  are fixed now: update checks no longer depend on how GitHub orders its
  release list, on either channel.

## 0.1.5-beta.5 — 2026-09-04 (beta)

### Added

- **Battery percentage.** The battery mark on the dial face and clock is
  now a small fill that tracks charge level continuously, not just an
  on/off icon. Below 15% it breathes red so a low battery is hard to miss
  at a glance, day or night.
- **Menu → About** gains two rows: **Wi-Fi** (network name, signal
  strength, dBm) and **Pad** (the bed's address, was "Serial"). **Power**
  is renamed **Battery** and now shows percent as the main line with the
  voltage under it while on battery ("78%" / "4.05 V"), or "On USB" /
  "4.61 V" while plugged in. Every About row is now a centred stack
  (small title, large value, optional detail line) instead of label-left/
  value-right, and the ABOUT heading no longer prints over row text once
  the list scrolls.
- **Steadier battery reading.** The percentage is read from a few seconds
  of samples instead of one, and never ticks upward while on battery, so
  the number and the low-battery red don't flicker. The battery mark on
  the face is slightly wider so its fill can actually show the difference
  between 5%, 15% and 25%.

## 0.1.5-beta.4 — 2026-09-04 (beta)

### Added

- **Battery indicator.** When the dial is running on its battery, a small
  battery mark appears at the top of the face and on the clock. When you
  plug it in, a lightning mark shows for three seconds and then the face
  goes back to showing nothing — plugged in is the normal state and stays
  quiet. No percentage, no warnings, no settings.
- **Menu → About → Power** shows the live reading: "USB 4.65 V" or
  "Battery 4.10 V".

## 0.1.5-beta.3 — 2026-09-04 (beta)

### Added

- **Night face.** While Night mode is active, the dial shows just the
  temperature, much larger, with the unit, water line, status pill and
  side label out of the way — readable across a dark room without
  glasses. The power button and the ring stay.
- **Water temperature, one number at a time.** While the bed is heating or
  cooling, the night face alternates between your setting and the water
  temperature every two seconds; the water reading is marked WATER above
  the number and drawn in the heating/cooling color. When the bed reaches
  your setting the number holds still. Turning the knob or touching the
  ring always shows your setting.
- **Settings → Night face.** Number only (the default) or Full, the
  previous night layout. The row appears only while Night mode is on.

## 0.1.5-beta.2 — 2026-09-03 (beta)

### Fixed

- **The beta channel could miss a beta release once the repo had five or
  more stable releases.** Update checks on the beta channel are now
  smaller and no longer depend on how GitHub orders its release list.

## 0.1.5-beta.1 — 2026-09-03 (beta)

The first release on the beta channel (see the note above about what
**(beta)** means) — proving the beta channel itself works is as much the
point of this release as the feature it carries.

### Added

- **Settings → Night mode.** Pick when the dial switches to its dim, warm
  night look: Off, 9 pm - 7 am, or 10 pm - 6 am. Off runs the dial on day
  brightness and haptics around the clock, and the update-available prompt —
  which night mode used to keep off the screen entirely — can now appear at
  night too. Defaults to 9 pm - 7 am, the fixed window this firmware has
  always used, so nothing changes for anyone until this row is actually
  opened.
- **Turning Night mode off also hides the two night brightness rows**
  (Brightness → Night (in use) / Night (clock)) — with night mode off
  there's no night look for them to set. Their values are kept and reappear
  once night mode is turned back on.
- **The auto-update window now follows Night mode's end time** —
  two hours after, two hours wide — instead of a fixed 9–11 am, so it tracks
  the same wake time set on the Night mode row. The Update screen's
  Auto-update row now shows that window directly (e.g. "9:00–11:00 am")
  instead of just "On".
- **The Night mode row says so when it can't actually do anything**: "— set
  timezone" if this dial has never had a timezone set, "— no clock" if a
  timezone is set but the clock hasn't synced yet (Wi-Fi up, internet down).
  The same line appears on the picker itself.

## 0.1.4 — 2026-09-03

This release completes v1 scope: every step on the new-user path — buy a
board, flash it from a URL, join Wi-Fi from a phone, pick a timezone, add the
pad without typing an IP, get an over-the-air update — has been verified on
hardware as of 2026-09-03.

### Fixed

- **A dial set up from an iPhone had no clock and could not see updates.**
  iPhone Wi-Fi provisioning never fills in the timezone, so the dial came up
  with no zone at all. Now a dial that has never had a zone set goes straight
  to the timezone picker the first time it reaches the pad, and stays there
  until you pick one — after which the clock is right and update checks work.
  The picker is raised only once the dial is actually connected, so the
  choice is applied right away instead of sitting unapplied and being lost on
  the next reboot.

- **Dials upgraded from the Orion-era firmware count as having a zone.** Those
  builds saved the timezone rule without the zone name. The clock on such a
  dial was already right, so it is not sent to the picker, and Settings shows
  the rule it is using instead of "Not set".

- **Change network, Factory reset and Check for updates now work while the
  dial is still trying to reach the pad.** They used to be ignored between
  connection attempts — exactly when a dial stuck on the wrong network needed
  them. Verified on hardware 2026-09-03.

- **Bed Mode is re-read after the dial connects.** A One Bed / Dual Sides choice
  made while the dial was still trying to reach the pad used to be applied
  late: the first poll after connecting still used the old mode. Changing
  Pad Address or Bed Mode during a retry now also cuts the wait short and
  reconnects straight away.

- **Flasher page: cable instruction.** It now asks for a USB-A to USB-C data
  cable and explains why a C-to-C cable will not work with this board.

- **Flasher page: it always erases.** The old copy suggested erasing was a
  choice for brand-new dials. Flashing from the page always erases everything,
  including Wi-Fi, timezone and pad address, and the page now says so; the
  flasher's own "erase first" option is gone because it never made a
  difference. Over-the-air updates from the dial's Update menu keep your
  settings and remain the normal way to update.

- **Flasher page: two colors were off the palette.** The accent tint was still
  the old orange and the button text was pure white; both now follow the brass
  palette.

- **Flasher page: the third-party notices link was broken.** It pointed at a
  file name that does not exist.

### Changed

- **The PolyForm required notice now appears in the flasher page footer and in
  every GitHub release's notes.** The footer also states that the firmware is
  provided as-is, with no warranty.

## 0.1.3 — 2026-09-02

### Fixed

- **A side you had switched off was still adjustable, and still wrote to the
  pad.** The setpoint stayed drawn while a zone was off, and both the knob and
  the drag handle still moved it — so turning the dial on a side you had just
  turned off sent a new target temperature to that side of the bed, with
  nothing on screen saying so. Both inputs now check power first. The knob
  gives the same soft-stop pulse it gives at a range limit, and the power
  button breathes twice to point at the control that unblocks things.

- **A crash during connection flapping.** Phase-driven screen changes loaded
  with an animation, leaving a load pending for about a fifth of a second; if
  the connection state changed again in that window, the dial could finalize a
  screen that had already been torn down and reset. Those loads are now
  synchronous.

### Changed

- **An off side is now quiet, not just dimmer.** The temperature numeral, its
  unit, and the WATER caption drop back while a side is off, so the power
  button is the brightest thing on the face.

- **One Bed mode says BOTH SIDES.** It previously said RIGHT SIDE, naming
  something that does not exist — in One Bed mode the dial writes one side and
  the pad mirrors it. If the label ever disagrees with your bed, the Bed Mode
  setting is wrong.

Ported from Orion Dial (chris023/orion-waveshare-rotary-dial): 8615c3b,
07c3d14, cd8acf8, 76162de.

## 0.1.2 — 2026-09-01

### Changed

- **Update checks now report what they found, in the device log.** Checking
  for an update previously logged nothing at all when the answer was "up to
  date" or "update available" — only failures showed up in the log. Now
  every outcome logs the latest version seen, the version you're running,
  and the verdict (e.g. `latest 0.1.2, running 0.1.1 -- update available`),
  so an OTA problem can actually be diagnosed from a serial log instead of
  guessing whether the check ran at all.

### Fixed

- **The monthly cert-sentinel check, which had been failing since the
  Somnus port.** It was still looking for the trust-anchor bundle at its old
  pre-port location and checking a cloud host this fork no longer contacts;
  both are corrected, and it no longer fires on release tags.

## 0.1.1 — 2026-09-01

No firmware behavior change. This release fixes wording on the flasher page
and corrects the project's third-party attribution.

### Changed

- **Flasher page copy cleaned up.** The install page and its README no
  longer say "dual-zone bed" — the pitch and after-flashing instructions
  now describe setting Bed Mode (One Bed or Dual Sides) to match your
  setup, matching what the dial actually asks you to configure.
- **`THIRD_PARTY_LICENSES.md` corrected.** Credits this fork's own
  original work (the Somnus pad client, pad auto-discovery, on-device
  timezone handling, the temperature-scale rework, and connect-flow
  navigation fixes) alongside the upstream project it's built on; notes
  that the boost-icon fonts are shipped as source but currently unused;
  and updates the CA bundle entry to its current name, location, and
  purpose (`dial_ota`'s TLS verification), reflecting that the upstream
  cloud-auth pipeline it originally also served no longer exists in this
  fork.

## 0.1.0 — 2026-09-01

First Somnus-numbered version. No behavior change — this release exists to
fix the version identity itself before anything real is cut:

### Changed

- **`PROJECT_VER` reset from the inherited `1.4.2` to `0.1.0`.** Nothing has
  ever shipped under the Somnus name; the prior value was carried over
  verbatim from the upstream fork this project started from and never
  bumped down, which would have made every device permanently reject any
  real Somnus 0.x release as a downgrade (`is_newer()` has no concept of a
  renumbering, only "older" — see `docs/SPEC-ota-readiness.md` §7).
- **Release tags move from `dial-v*` to `somnus-v*`.** The 23 releases
  inherited from the upstream project stay in git history for real lineage,
  but can no longer match this repo's release workflow trigger or be
  mistaken for a Somnus release.
- **This changelog splits accordingly.** The upstream project's history
  moves to `CHANGELOG-orion.md`, unedited; this file carries only Somnus
  releases from here on.
