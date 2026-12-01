# Report: Local API audit fixes (firmware 1.0.5-beta.1 and Bedknob Mini)

Date: 2026-12-01. Fixes for `docs/REPORT-local-api-audit.md` findings M1, M2, M3, M5 (error flag
only), M6, M7 and M9. Build only: nothing committed, pushed or flashed.

## Verdict

**PASS.** Both repos build. The decode check, the `test_dial_rel` host test and a port-parse check all pass, and the simulator renders the two new screens. Every other reference screenshot is unchanged in the repo. Nothing is committed.

## Gate check

| Gate item / rule | Status |
|---|---|
| Firmware `git --no-optional-locks status --short` shows only `?? docs/REPORT-local-api-audit.md` | Confirmed before any edit: output was exactly `?? docs/REPORT-local-api-audit.md`. |
| SomnusWidget `git --no-optional-locks status --short` empty | Confirmed before any edit: empty. |
| HEADs `edf89a2b` (firmware) and `5147bb00` (SomnusWidget) | Confirmed: `edf89a2b714935408c8d3c26d0f9a990aa38479a` and `5147bb007c628532e8b93a8c54fe07e06fae95b6`. |
| No git write commands; status via `git --no-optional-locks` | Confirmed. Only these were run: `status`, `diff`, `diff --stat`, `rev-parse HEAD`, `log`, `show`. One `git show HEAD:Sources/BedknobMini/PadState.swift` wrote the old file to the scratchpad for the control run, outside both repos. |
| Never force-overwrite or recreate a file wholesale; edit in place | Confirmed for every existing source and doc file: each was edited in place with exact-match replacements. New files: `scr_bed_mode_confirm.c` and the two new PNGs. One caveat: `dial_sim` has no output-path option and always writes all of its PNGs into `docs/screens/`. All 48 reference PNGs were backed up to the scratchpad first. The six that the run changed (version text only, see B7) were copied back from that backup, and `cmp` confirms all 48 are byte-identical to the backup. |
| No contact with the pad or any network device; no flashing | Confirmed. `swift build` has no package dependencies. `idf.py build` resolved its 5 dependencies from the existing `managed_components/` (no download lines in the log). No serial port was opened. |
| UI text in sentence case, "&" not "and" | Confirmed for all new UI text: "Dual sides?", "Must match the pad's setting in the Somnus app. On a one-zone pad, a side 2 change can switch both sides.", "Confirm", "Cancel", "Pad error", "--°F". None contains "and". (CHANGELOG prose is not UI text.) See Deviations for the existing "One Bed"/"Dual Sides" row labels. |
| A warning never takes over the dial face | Confirmed. "Pad error" is a 12 px caption in the face's existing small-notice slot (see B2 and `docs/screens/dial-pad-error.png`). The face stays fully usable. |
| Minimal changes, scoped to the finding | Confirmed. M4, M8 and the low-water badge were not touched. |

## Per item

### A1 (M1): `current_t` optional in Bedknob Mini
- `Sources/BedknobMini/PadState.swift:10`: `let current_t: Double?`, with a doc comment citing the spec's `number | null`. Why: `JSONDecoder` threw on `null`, so the whole poll failed and on/off and target were lost too.
- `Sources/BedknobMini/PadStatusFetcher.swift:83-84`: `formattedTemp(_ celsius: Double?)` returns `"--°F"` for nil. Both formatting sites go through this one function: the menu-bar `displayText` (`PadStatusFetcher.swift:78`) and the dropdown "On — …" line (`BedknobMiniApp.swift:37`). The dropdown therefore shows "On — --°F" and the target line still shows. `BedknobMiniApp.swift` needed no edit.

### A2 (M7): `error` doc comment
- `Sources/BedknobMini/PadState.swift:13-16`: the comment now says the official spec (v0.1.0 Beta) types `error` as a bool fatal-error flag, and that the string branch is defensive only. The decoder itself is unchanged.

### A3: Mac build
- Built with the repo's `./build.sh` (`swift build -c release`, bundle, ad-hoc codesign). The version is unchanged and the app was not launched. Address check: `strings "Bedknob Mini.app/Contents/MacOS/BedknobMini" | grep -c 192.168` → `1` (the owner's rule).

### A4: decode check
- The repo has no test target (one `executableTarget`, no `Tests/`), so no target was added. A throwaway `main.swift` in the scratchpad is compiled together with the real `Sources/BedknobMini/PadState.swift` and decodes two `/api/state` bodies: `current_t: null` and `current_t: 24.5`. Both pass. As a control, the same check against `PadState.swift` at HEAD fails on the null body with `DecodingError.valueNotFound`, which proves the check exercises M1. Source and output are under RAW output.

### B1 (M2): Dual Sides confirmation
- **Pattern reused:** `scr_update_prompt.c` (SCR_UPDATE_PROMPT), the dial's existing confirmation sheet. It has a full-screen sheet, a title, a short wrapped body, a ≥88 px primary button, a ≥72 px secondary button and a 400 ms input guard. Settings' own confirm pattern is the tap-twice row (`confirm_tap`, `scr_settings.c:172`, used by Factory reset). It was not used because it has no room for the explanation and no Cancel.
- New `firmware/dial-idf/components/dial_ui/scr_bed_mode_confirm.c`: title "Dual sides?", the body text, and two buttons. Confirm calls `dial_state_set_zone_mode(false)` and posts `CMD_PAD_SETTINGS_CHANGED`, which is the same save the row used before. Cancel saves nothing, and so does a swipe right. Both return to Settings. The knob does nothing on this screen. The 400 ms guard stops the second tap of a quick double-tap on the row from landing on Confirm.
- `scr_settings.c:391-405`: `row_bed_mode_cb` opens SCR_BED_MODE_CONFIRM when the next mode would be Dual Sides, and returns without saving. One Bed still saves immediately, unchanged.
- Wiring: `ui_router.h:43` (new `SCR_BED_MODE_CONFIRM` before `SCR_COUNT`), `ui_screens_internal.h:35`, `ui_screens.c:30`, `dial_ui/CMakeLists.txt:6`, `simulator/CMakeLists.txt:86`.
- `main/main.c:422,447`: SCR_BED_MODE_CONFIRM is added to both of nav_policy's "keep the current Settings sub-screen" lists. Without this, a routine poll would move the user to the dial face mid-decision. That would be the same class of gap the 2026-09-01 and 2026-09-05 audits closed for Timezone, Adjust mode and the night pickers. If the user leaves by any other route (for example, standby), nothing is saved and the mode stays One Bed.

### B2 (M5, error flag only): "Pad error" on the face
- `scr_dial.c:810-834`: the face's existing small-notice label (`s_ota_lbl`, Mont 12, y=326, between the power button and the page dots) gains a third state, "Pad error", shown while `st->system_error` is true. It uses the palette's `warning` token ("faults only") and is not tappable. At night it drops to 40 % opacity, the same rule as the stale dot. Priority in the shared slot: "Finalizing update..." (gone within about 30 s of boot), then "Pad error", then "Update available". While the pad reports an error, "Update available" is hidden on the face but still shown under Menu › Update. The label clears on the first poll that reports `error: false`. Nothing else on the face changes (see `docs/screens/dial-pad-error.png`; `dial.png` is byte-identical).
- `main/main.c:724-733`: `somnus_refresh_state` logs only when the flag changes: `W … pad reports error: true (fatal error flag set)` when it turns on and `I … pad error flag cleared` when it turns off. A static is safe because the worker task is the only caller.
- No low-water badge.

### B3 (M3): discovery uses the configured port
- `dial_pad_discovery.c:237-253`: new `probe_port_from_url()` returns the port of the user's last configured URL (`failed_url`, IPv4 or hostname). It returns 8080 when the URL has no port or the port is malformed or out of range.
- `:462`: the port is chosen once per scan into `s_probe_port` (`:41`), before any probe task starts.
- `:315`: each probe uses that port. `:257`: `format_url` writes `http://<ip>:<port>`, and main.c persists that URL as before (`main.c:1067-1070`, unchanged), so the matched port is stored.
- `:503`: the scan log line now names the port.
- `dial_pad_discovery.h:49-53`: contract comment updated.
- Port-parse check (throwaway, the real function extracted from the source): 10/10 pass. Output is under RAW output.

### B4 (M6, M9): comments only
- `dial_somnus.c:124-128`: the error-body comment now says "the error body format is not specified".
- `dial_somnus.h:7-10`: now cites `https://somnuslab.com/docs/local-api` v0.1.0 Beta (read 2026-12-01) in place of `local_api-2.yml` v0.2.0.
- `dial_somnus.h:16-21`: example bodies are single-side, and a note says the firmware sends exactly one side per POST and never sends side1 in One Bed.

### B5: version 1.0.5-beta.1
- The 1.0.4 bump (`14e9900`) and the 1.0.4-beta.1 bump (`1d01f3b`) each touched exactly `CHANGELOG.md` and `firmware/dial-idf/CMakeLists.txt`. This bump matches that: `firmware/dial-idf/CMakeLists.txt:21` → `set(PROJECT_VER "1.0.5-beta.1")`, and a new `## 1.0.5-beta.1 — 2026-12-01 (beta)` section at `CHANGELOG.md:25`, written in user terms in the house style.

### B6: REPORTS.md
- `docs/REPORTS.md:111-112`: lines for `REPORT-local-api-audit.md` and this report, in the house format (filename, date, H1, verdict sentence). They sit before the closing "Regenerate this index…" line.

### B7: build, tests, simulator
- ESP-IDF set up the way `get-idf` does (`alias get-idf=". $HOME/esp/esp-idf/export.sh"` in `~/.zshrc`): `. $HOME/esp/esp-idf/export.sh`, then `idf.py --version` → `ESP-IDF v6.0`, then `idf.py build` → success. The log has no compiler warnings, only the usual CMake deprecation and Kconfig NOTE lines.
- Host tests: `test/test_dial_rel.c` is the only one. It was built with the README's command (`cc -I components/dial_state -Wall …`) → `all relative-scale table assertions passed`, exit 0.
- Simulator: two new scenarios in `simulator/main.c`. `scenario_dial_pad_error` writes `docs/screens/dial-pad-error.png`, and `scenario_bed_mode_confirm` writes `docs/screens/bed-mode-confirm.png`. Both were viewed: everything sits inside the round mask and nothing overlaps. 50 screens were rendered. Compared with the backup, exactly six existing PNGs changed: `about`, `about-wifi-real`, `about-wifi-worst`, `update`, `update-failed` and `update-prompt`. These are the six version-bearing screens. Their only change is the version text from the PROJECT_VER bump (the simulator reads PROJECT_VER at configure time), and none of their layouts changed. They were restored to the committed bytes. Every other PNG, including `dial.png`, `dial-update.png`, `settings.png` and `settings-pad.png`, came out byte-identical.

## RAW output

### Mac build (`./build.sh` in ~/Projects/SomnusWidget)
```
Building for production...
[Planning deferred tasks]
[16 / 21]
[17 / 22] BedknobMini-product
[28 / 131]
[32 / 131]
[40 / 131]
[42 / 131]
[43 / 131]
[48 / 131]
[51 / 131]
[54 / 131]
[60 / 131]
[63 / 131]
[65 / 131]
[66 / 131]
[76 / 131]
[78 / 131]
[79 / 131]
[82 / 131]
[84 / 131]
[85 / 131]
[91 / 131]
[92 / 131]
[93 / 131]
[98 / 131]
[99 / 131]
[100 / 131]
[103 / 131]
[105 / 131]
[114 / 131]
[115 / 131]
[119 / 131]
[124 / 131]
[125 / 131]
[126 / 131]
[127 / 131] BedknobMini-product
/Users/matthew/Projects/SomnusWidget/Package.swift: BedknobMini-product: ld: warning: search path '/Library/Developer/CommandLineTools/Developer/usr/lib' not found
/Users/matthew/Projects/SomnusWidget/Package.swift: BedknobMini-product: ld: warning: search path '/Library/Developer/CommandLineTools/Developer/Library/Frameworks' not found
[129 / 131] BedknobMini-product
[130 / 131] BedknobMini-product
Build complete! (33.47 sec)
Bedknob Mini.app: replacing existing signature
Built Bedknob Mini.app
Run with: open "Bedknob Mini.app"
```
(The trailing `exit=` in the capture is empty because zsh has no `PIPESTATUS`. `build.sh` runs under `set -euo pipefail` and printed `Built Bedknob Mini.app`, so it succeeded.)

Address check: `strings "Bedknob Mini.app/Contents/MacOS/BedknobMini" | grep -c 192.168` → `1`.

### Decode check
Source (`scratchpad/decode/main.swift`, compiled with the real `PadState.swift`):
```swift
import Foundation
let nullBody = #"{"side0":{"is_on":true,"is_wl_low":false,"target_t":27.0,"current_t":null},"side1":{"is_on":true,"is_wl_low":false,"target_t":27.0,"current_t":null},"error":false}"#
let numBody  = #"{"side0":{"is_on":false,"is_wl_low":false,"target_t":20.3,"current_t":24.5},"side1":{"is_on":false,"is_wl_low":false,"target_t":20.3,"current_t":24.5},"error":true}"#
func fmt(_ c: Double?) -> String { guard let c else { return "--°F" }; return "\(Int((c*9/5+32).rounded()))°F" } // mirrors PadStatusFetcher.formattedTemp
var failed = false
for (name, body) in [("current_t null", nullBody), ("current_t number", numBody)] {
    do {
        let r = try JSONDecoder().decode(PadStateResponse.self, from: Data(body.utf8))
        print("PASS \(name): is_on=\(r.side0.is_on) target_t=\(r.side0.target_t) current_t=\(String(describing: r.side0.current_t)) shown=\(fmt(r.side0.current_t)) target_shown=\(fmt(r.side0.target_t)) error=\(String(describing: r.error.text))")
    } catch { print("FAIL \(name): \(error)"); failed = true }
}
exit(failed ? 1 : 0)
```
Output:
```
$ swiftc -o decodecheck ~/Projects/SomnusWidget/Sources/BedknobMini/PadState.swift main.swift && ./decodecheck
PASS current_t null: is_on=true target_t=27.0 current_t=nil shown=--°F target_shown=81°F error=nil
PASS current_t number: is_on=false target_t=20.3 current_t=Optional(24.5) shown=76°F target_shown=69°F error=Optional("Unknown error")
exit=0

# control: same check against PadState.swift at HEAD 5147bb0 (before the fix)
$ swiftc -o decodeold ../PadState_old.swift main.swift && ./decodeold
FAIL current_t null: DecodingError.valueNotFound: Expected value of type Double. Path: side0.current_t. Debug description: Cannot get value of type Double -- found null value instead
PASS current_t number: is_on=false target_t=20.3 current_t=24.5 shown=- target_shown=69°F error=Optional("Unknown error")
exit=1
```

### idf.py build (full log)
```
CMake Warning (deprecated) at CMakeLists.txt:5 (cmake_minimum_required):
  Compatibility with CMake < 3.10 will be removed from a future version of
  CMake.

  Update the VERSION argument <min> value.  Or, use the <min>...<max> syntax
  to tell CMake that the project requires at least <min> but has been updated
  to work with policies introduced by <max> or earlier.
This warning is for project developers.  Use -Wno-author or -Wno-deprecated
to suppress it.

Executing action: all (aliases: build)
Running make in directory /Users/matthew/Projects/somnus-waveshare-rotary-dial/firmware/dial-idf/build
Executing "make -j 12 all"...
-- Component directory /Users/matthew/esp/esp-idf/components/mqtt does not contain a CMakeLists.txt file. No component will be added
-- Minimal build - OFF
-- Building ESP-IDF components for target esp32s3
NOTICE: Processing 5 dependencies:
NOTICE: [1/5] espressif/cjson (1.7.19)
NOTICE: [2/5] espressif/cmake_utilities (0.5.3)
NOTICE: [3/5] espressif/esp_lcd_sh8601 (2.0.1)
NOTICE: [4/5] lvgl/lvgl (8.4.0)
NOTICE: [5/5] idf (6.0.0)
-- ESP-TEE is currently supported only on the esp32c6;esp32h2;esp32c5;esp32c61 SoCs
-- KCONFIG_REPORT_VERBOSITY not set, using default
-- Project sdkconfig file /Users/matthew/Projects/somnus-waveshare-rotary-dial/firmware/dial-idf/sdkconfig
NOTE: /Users/matthew/esp/esp-idf/components/bt/host/nimble/Kconfig.in:1420: BT_NIMBLE_MESH_PROVISIONER: 'default 0' is not a valid bool value (only 'y' and 'n' are allowed). Value is treated as 'n'.
NOTE: /Users/matthew/esp/esp-idf/components/fatfs/Kconfig:230: FATFS_PRINT_LLI: 'default 0' is not a valid bool value (only 'y' and 'n' are allowed). Value is treated as 'n'.
NOTE: /Users/matthew/esp/esp-idf/components/fatfs/Kconfig:235: FATFS_PRINT_FLOAT: 'default 0' is not a valid bool value (only 'y' and 'n' are allowed). Value is treated as 'n'.
NOTE: /Users/matthew/esp/esp-idf/components/bt/sdkconfig.rename.esp32s3:4: duplicate rename mapping for CONFIG_BT_NIMBLE_COEX_PHY_CODED_TX_RX_TLIM_EN: previous target CONFIG_BT_LE_COEX_PHY_CODED_TX_RX_TLIM_EN, new target CONFIG_BT_CTRL_COEX_PHY_CODED_TX_RX_TLIM_EN - last mapping is used
NOTE: /Users/matthew/esp/esp-idf/components/bt/sdkconfig.rename.esp32s3:5: duplicate rename mapping for CONFIG_BT_NIMBLE_COEX_PHY_CODED_TX_RX_TLIM_DIS: previous target CONFIG_BT_LE_COEX_PHY_CODED_TX_RX_TLIM_DIS, new target CONFIG_BT_CTRL_COEX_PHY_CODED_TX_RX_TLIM_DIS - last mapping is used
Loading defaults file /Users/matthew/Projects/somnus-waveshare-rotary-dial/firmware/dial-idf/sdkconfig.defaults...
NOTE: Kconfig parser version: 1
NOTE: Kconfig defaults policy: use sdkconfig
NOTE: Status: Finished successfully
-- Compiler supported targets: xtensa-esp-elf
-- Detecting C compiler ABI info
-- Detecting C compiler ABI info - done
-- Detecting CXX compiler ABI info
-- Detecting CXX compiler ABI info - done
-- Detecting C compiler ABI info
-- Detecting C compiler ABI info - done
-- Detecting CXX compiler ABI info
-- Detecting CXX compiler ABI info - done
-- App "somnus-dial" version: 1.0.5-beta.1
-- Setting up mbedtls configuration
-- Linkage type is INTERFACE
-- Adding linker script /Users/matthew/esp/esp-idf/components/esp_hal_wdt/esp32s3/rom.wdt.ld
-- Adding linker script /Users/matthew/esp/esp-idf/components/esp_system/ld/esp32s3/memory.ld.in
--   -> Preprocessing .in script: /Users/matthew/esp/esp-idf/components/esp_system/ld/esp32s3/memory.ld.in
-- Adding linker script /Users/matthew/esp/esp-idf/components/esp_system/ld/esp32s3/sections.ld.in
--   -> Preprocessing .in script: /Users/matthew/esp/esp-idf/components/esp_system/ld/esp32s3/sections.ld.in
--   -> Applying ldgen processing: /Users/matthew/Projects/somnus-waveshare-rotary-dial/firmware/dial-idf/build/esp-idf/esp_system/ld/sections.ld.in
-- Adding linker script /Users/matthew/esp/esp-idf/components/esp_rom/esp32s3/ld/esp32s3.rom.ld
-- Adding linker script /Users/matthew/esp/esp-idf/components/esp_rom/esp32s3/ld/esp32s3.rom.api.ld
-- Adding linker script /Users/matthew/esp/esp-idf/components/esp_rom/esp32s3/ld/esp32s3.rom.bt_funcs.ld
-- Adding linker script /Users/matthew/esp/esp-idf/components/esp_rom/esp32s3/ld/esp32s3.rom.libgcc.ld
-- Adding linker script /Users/matthew/esp/esp-idf/components/esp_rom/esp32s3/ld/esp32s3.rom.version.ld
-- Adding linker script /Users/matthew/esp/esp-idf/components/esp_rom/esp32s3/ld/esp32s3.rom.ble_master.ld
-- Adding linker script /Users/matthew/esp/esp-idf/components/esp_rom/esp32s3/ld/esp32s3.rom.ble_50.ld
-- Adding linker script /Users/matthew/esp/esp-idf/components/esp_rom/esp32s3/ld/esp32s3.rom.ble_smp.ld
-- Adding linker script /Users/matthew/esp/esp-idf/components/esp_rom/esp32s3/ld/esp32s3.rom.ble_dtm.ld
-- Adding linker script /Users/matthew/esp/esp-idf/components/esp_rom/esp32s3/ld/esp32s3.rom.ble_test.ld
-- Adding linker script /Users/matthew/esp/esp-idf/components/esp_rom/esp32s3/ld/esp32s3.rom.ble_scan.ld
-- Adding linker script /Users/matthew/esp/esp-idf/components/esp_rom/esp32s3/ld/esp32s3.rom.libc.ld
-- Adding linker script /Users/matthew/esp/esp-idf/components/soc/esp32s3/ld/esp32s3.peripherals.ld
-- ESP_LCD_SH8601: 2.0.1
-- Component idf::esp_trace will be linked with -Wl,--whole-archive
-- Components: app_trace app_update bootloader bootloader_support bt cmock console cxx dial_display dial_haptics dial_knob dial_net dial_ota dial_pad_discovery dial_power dial_somnus dial_state dial_time dial_ui driver efuse esp-tls esp_adc esp_app_format esp_blockdev esp_bootloader_format esp_coex esp_common esp_driver_ana_cmpr esp_driver_bitscrambler esp_driver_cam esp_driver_dac esp_driver_dma esp_driver_gpio esp_driver_gptimer esp_driver_i2c esp_driver_i2s esp_driver_i3c esp_driver_isp esp_driver_jpeg esp_driver_ledc esp_driver_mcpwm esp_driver_parlio esp_driver_pcnt esp_driver_ppa esp_driver_rmt esp_driver_sd_intf esp_driver_sdio esp_driver_sdm esp_driver_sdmmc esp_driver_sdspi esp_driver_spi esp_driver_touch_sens esp_driver_tsens esp_driver_twai esp_driver_uart esp_driver_usb_serial_jtag esp_eth esp_event esp_gdbstub esp_hal_ana_cmpr esp_hal_ana_conv esp_hal_cam esp_hal_clock esp_hal_dma esp_hal_gpio esp_hal_gpspi esp_hal_i2c esp_hal_i2s esp_hal_ieee802154 esp_hal_jpeg esp_hal_lcd esp_hal_ledc esp_hal_mcpwm esp_hal_mspi esp_hal_parlio esp_hal_pcnt esp_hal_pmu esp_hal_ppa esp_hal_rmt esp_hal_rtc_timer esp_hal_security esp_hal_timg esp_hal_touch_sens esp_hal_twai esp_hal_uart esp_hal_usb esp_hal_wdt esp_hid esp_http_client esp_http_server esp_https_ota esp_https_server esp_hw_support esp_lcd esp_libc esp_local_ctrl esp_mm esp_netif esp_netif_stack esp_partition esp_phy esp_pm esp_psram esp_ringbuf esp_rom esp_security esp_stdio esp_system esp_timer esp_trace esp_usb_cdc_rom_console esp_wifi espcoredump espressif__cjson espressif__cmake_utilities espressif__esp_lcd_sh8601 esptool_py fatfs freertos hal heap http_parser i2c_bsp idf_test ieee802154 lcd_bl_pwm_bsp lcd_touch_bsp log lvgl__lvgl lwip main mbedtls nvs_flash nvs_sec_provider openthread partition_table perfmon protobuf-c protocomm pthread rt sdmmc soc spi_flash spiffs tcp_transport ulp unity vfs wear_levelling wpa_supplicant xtensa
-- Component paths: /Users/matthew/esp/esp-idf/components/app_trace /Users/matthew/esp/esp-idf/components/app_update /Users/matthew/esp/esp-idf/components/bootloader /Users/matthew/esp/esp-idf/components/bootloader_support /Users/matthew/esp/esp-idf/components/bt /Users/matthew/esp/esp-idf/components/cmock /Users/matthew/esp/esp-idf/components/console /Users/matthew/esp/esp-idf/components/cxx /Users/matthew/Projects/somnus-waveshare-rotary-dial/firmware/dial-idf/components/dial_display /Users/matthew/Projects/somnus-waveshare-rotary-dial/firmware/dial-idf/components/dial_haptics /Users/matthew/Projects/somnus-waveshare-rotary-dial/firmware/dial-idf/components/dial_knob /Users/matthew/Projects/somnus-waveshare-rotary-dial/firmware/dial-idf/components/dial_net /Users/matthew/Projects/somnus-waveshare-rotary-dial/firmware/dial-idf/components/dial_ota /Users/matthew/Projects/somnus-waveshare-rotary-dial/firmware/dial-idf/components/dial_pad_discovery /Users/matthew/Projects/somnus-waveshare-rotary-dial/firmware/dial-idf/components/dial_power /Users/matthew/Projects/somnus-waveshare-rotary-dial/firmware/dial-idf/components/dial_somnus /Users/matthew/Projects/somnus-waveshare-rotary-dial/firmware/dial-idf/components/dial_state /Users/matthew/Projects/somnus-waveshare-rotary-dial/firmware/dial-idf/components/dial_time /Users/matthew/Projects/somnus-waveshare-rotary-dial/firmware/dial-idf/components/dial_ui /Users/matthew/esp/esp-idf/components/driver /Users/matthew/esp/esp-idf/components/efuse /Users/matthew/esp/esp-idf/components/esp-tls /Users/matthew/esp/esp-idf/components/esp_adc /Users/matthew/esp/esp-idf/components/esp_app_format /Users/matthew/esp/esp-idf/components/esp_blockdev /Users/matthew/esp/esp-idf/components/esp_bootloader_format /Users/matthew/esp/esp-idf/components/esp_coex /Users/matthew/esp/esp-idf/components/esp_common /Users/matthew/esp/esp-idf/components/esp_driver_ana_cmpr /Users/matthew/esp/esp-idf/components/esp_driver_bitscrambler /Users/matthew/esp/esp-idf/components/esp_driver_cam /Users/matthew/esp/esp-idf/components/esp_driver_dac /Users/matthew/esp/esp-idf/components/esp_driver_dma /Users/matthew/esp/esp-idf/components/esp_driver_gpio /Users/matthew/esp/esp-idf/components/esp_driver_gptimer /Users/matthew/esp/esp-idf/components/esp_driver_i2c /Users/matthew/esp/esp-idf/components/esp_driver_i2s /Users/matthew/esp/esp-idf/components/esp_driver_i3c /Users/matthew/esp/esp-idf/components/esp_driver_isp /Users/matthew/esp/esp-idf/components/esp_driver_jpeg /Users/matthew/esp/esp-idf/components/esp_driver_ledc /Users/matthew/esp/esp-idf/components/esp_driver_mcpwm /Users/matthew/esp/esp-idf/components/esp_driver_parlio /Users/matthew/esp/esp-idf/components/esp_driver_pcnt /Users/matthew/esp/esp-idf/components/esp_driver_ppa /Users/matthew/esp/esp-idf/components/esp_driver_rmt /Users/matthew/esp/esp-idf/components/esp_driver_sd_intf /Users/matthew/esp/esp-idf/components/esp_driver_sdio /Users/matthew/esp/esp-idf/components/esp_driver_sdm /Users/matthew/esp/esp-idf/components/esp_driver_sdmmc /Users/matthew/esp/esp-idf/components/esp_driver_sdspi /Users/matthew/esp/esp-idf/components/esp_driver_spi /Users/matthew/esp/esp-idf/components/esp_driver_touch_sens /Users/matthew/esp/esp-idf/components/esp_driver_tsens /Users/matthew/esp/esp-idf/components/esp_driver_twai /Users/matthew/esp/esp-idf/components/esp_driver_uart /Users/matthew/esp/esp-idf/components/esp_driver_usb_serial_jtag /Users/matthew/esp/esp-idf/components/esp_eth /Users/matthew/esp/esp-idf/components/esp_event /Users/matthew/esp/esp-idf/components/esp_gdbstub /Users/matthew/esp/esp-idf/components/esp_hal_ana_cmpr /Users/matthew/esp/esp-idf/components/esp_hal_ana_conv /Users/matthew/esp/esp-idf/components/esp_hal_cam /Users/matthew/esp/esp-idf/components/esp_hal_clock /Users/matthew/esp/esp-idf/components/esp_hal_dma /Users/matthew/esp/esp-idf/components/esp_hal_gpio /Users/matthew/esp/esp-idf/components/esp_hal_gpspi /Users/matthew/esp/esp-idf/components/esp_hal_i2c /Users/matthew/esp/esp-idf/components/esp_hal_i2s /Users/matthew/esp/esp-idf/components/esp_hal_ieee802154 /Users/matthew/esp/esp-idf/components/esp_hal_jpeg /Users/matthew/esp/esp-idf/components/esp_hal_lcd /Users/matthew/esp/esp-idf/components/esp_hal_ledc /Users/matthew/esp/esp-idf/components/esp_hal_mcpwm /Users/matthew/esp/esp-idf/components/esp_hal_mspi /Users/matthew/esp/esp-idf/components/esp_hal_parlio /Users/matthew/esp/esp-idf/components/esp_hal_pcnt /Users/matthew/esp/esp-idf/components/esp_hal_pmu /Users/matthew/esp/esp-idf/components/esp_hal_ppa /Users/matthew/esp/esp-idf/components/esp_hal_rmt /Users/matthew/esp/esp-idf/components/esp_hal_rtc_timer /Users/matthew/esp/esp-idf/components/esp_hal_security /Users/matthew/esp/esp-idf/components/esp_hal_timg /Users/matthew/esp/esp-idf/components/esp_hal_touch_sens /Users/matthew/esp/esp-idf/components/esp_hal_twai /Users/matthew/esp/esp-idf/components/esp_hal_uart /Users/matthew/esp/esp-idf/components/esp_hal_usb /Users/matthew/esp/esp-idf/components/esp_hal_wdt /Users/matthew/esp/esp-idf/components/esp_hid /Users/matthew/esp/esp-idf/components/esp_http_client /Users/matthew/esp/esp-idf/components/esp_http_server /Users/matthew/esp/esp-idf/components/esp_https_ota /Users/matthew/esp/esp-idf/components/esp_https_server /Users/matthew/esp/esp-idf/components/esp_hw_support /Users/matthew/esp/esp-idf/components/esp_lcd /Users/matthew/esp/esp-idf/components/esp_libc /Users/matthew/esp/esp-idf/components/esp_local_ctrl /Users/matthew/esp/esp-idf/components/esp_mm /Users/matthew/esp/esp-idf/components/esp_netif /Users/matthew/esp/esp-idf/components/esp_netif_stack /Users/matthew/esp/esp-idf/components/esp_partition /Users/matthew/esp/esp-idf/components/esp_phy /Users/matthew/esp/esp-idf/components/esp_pm /Users/matthew/esp/esp-idf/components/esp_psram /Users/matthew/esp/esp-idf/components/esp_ringbuf /Users/matthew/esp/esp-idf/components/esp_rom /Users/matthew/esp/esp-idf/components/esp_security /Users/matthew/esp/esp-idf/components/esp_stdio /Users/matthew/esp/esp-idf/components/esp_system /Users/matthew/esp/esp-idf/components/esp_timer /Users/matthew/esp/esp-idf/components/esp_trace /Users/matthew/esp/esp-idf/components/esp_usb_cdc_rom_console /Users/matthew/esp/esp-idf/components/esp_wifi /Users/matthew/esp/esp-idf/components/espcoredump /Users/matthew/Projects/somnus-waveshare-rotary-dial/firmware/dial-idf/managed_components/espressif__cjson /Users/matthew/Projects/somnus-waveshare-rotary-dial/firmware/dial-idf/managed_components/espressif__cmake_utilities /Users/matthew/Projects/somnus-waveshare-rotary-dial/firmware/dial-idf/managed_components/espressif__esp_lcd_sh8601 /Users/matthew/esp/esp-idf/components/esptool_py /Users/matthew/esp/esp-idf/components/fatfs /Users/matthew/esp/esp-idf/components/freertos /Users/matthew/esp/esp-idf/components/hal /Users/matthew/esp/esp-idf/components/heap /Users/matthew/esp/esp-idf/components/http_parser /Users/matthew/Projects/somnus-waveshare-rotary-dial/firmware/dial-idf/components/i2c_bsp /Users/matthew/esp/esp-idf/components/idf_test /Users/matthew/esp/esp-idf/components/ieee802154 /Users/matthew/Projects/somnus-waveshare-rotary-dial/firmware/dial-idf/components/lcd_bl_pwm_bsp /Users/matthew/Projects/somnus-waveshare-rotary-dial/firmware/dial-idf/components/lcd_touch_bsp /Users/matthew/esp/esp-idf/components/log /Users/matthew/Projects/somnus-waveshare-rotary-dial/firmware/dial-idf/managed_components/lvgl__lvgl /Users/matthew/esp/esp-idf/components/lwip /Users/matthew/Projects/somnus-waveshare-rotary-dial/firmware/dial-idf/main /Users/matthew/esp/esp-idf/components/mbedtls /Users/matthew/esp/esp-idf/components/nvs_flash /Users/matthew/esp/esp-idf/components/nvs_sec_provider /Users/matthew/esp/esp-idf/components/openthread /Users/matthew/esp/esp-idf/components/partition_table /Users/matthew/esp/esp-idf/components/perfmon /Users/matthew/esp/esp-idf/components/protobuf-c /Users/matthew/esp/esp-idf/components/protocomm /Users/matthew/esp/esp-idf/components/pthread /Users/matthew/esp/esp-idf/components/rt /Users/matthew/esp/esp-idf/components/sdmmc /Users/matthew/esp/esp-idf/components/soc /Users/matthew/esp/esp-idf/components/spi_flash /Users/matthew/esp/esp-idf/components/spiffs /Users/matthew/esp/esp-idf/components/tcp_transport /Users/matthew/esp/esp-idf/components/ulp /Users/matthew/esp/esp-idf/components/unity /Users/matthew/esp/esp-idf/components/vfs /Users/matthew/esp/esp-idf/components/wear_levelling /Users/matthew/esp/esp-idf/components/wpa_supplicant /Users/matthew/esp/esp-idf/components/xtensa
-- Configuring done (9.0s)
-- Generating done (1.4s)
-- Build files have been written to: /Users/matthew/Projects/somnus-waveshare-rotary-dial/firmware/dial-idf/build
[  0%] Built target _project_elf_src
[  0%] Built target partition_table_bin
[  0%] Built target blank_ota_data
[  0%] Built target memory_ld_in_preprocess
[  0%] Built target sections_ld_in_preprocess
[  0%] Performing build step for 'bootloader'
[  1%] Built target __idf_esp_https_ota
[  1%] Built target __idf_esp_http_server
[  1%] Built target _project_elf_src
[  2%] Built target bootloader_ld_in_preprocess
[  8%] Built target __idf_log
[  1%] Built target __idf_esp_http_client
[ 16%] Built target __idf_esp_rom
[  1%] Built target __idf_tcp_transport
[ 18%] Built target __idf_esp_common
[  1%] Built target __idf_esp_driver_i2s
[ 25%] Built target __idf_esp_hw_support
[ 26%] Built target __idf_esp_system
[  2%] Built target __idf_esp_adc
[ 32%] Built target __idf_efuse
[  2%] Built target __idf_esp-tls
[  2%] Built target __idf_http_parser
[ 47%] Built target __idf_bootloader_support
[  2%] Built target __idf_esp_hal_i2c
[ 50%] Built target __idf_esp_security
[ 52%] Built target __idf_esp_hal_security
[  2%] Built target __idf_esp_gdbstub
[ 56%] Built target __idf_esp_hal_ana_conv
[  2%] Built target __idf_esp_wifi
[ 59%] Built target __idf_esp_hal_uart
[  2%] Built target __idf_esp_coex
[ 62%] Built target __idf_esp_hal_wdt
[ 64%] Built target __idf_esp_hal_timg
[ 65%] Built target __idf_esp_bootloader_format
[ 66%] Built target __idf_spi_flash
[  7%] Built target __idf_wpa_supplicant
[ 67%] Built target __idf_esp_hal_clock
[  8%] Built target __idf_esp_netif
[ 71%] Built target __idf_esp_hal_gpspi
[ 74%] Built target __idf_esp_hal_dma
[ 75%] Built target __idf_micro-ecc
[ 76%] Built target __idf_esp_hal_pmu
[ 79%] Built target __idf_esp_hal_usb
[ 14%] Built target __idf_lwip
[ 84%] Built target __idf_esp_hal_gpio
[ 14%] Built target __idf_vfs
[ 88%] Built target __idf_hal
[ 14%] Built target __idf_esp_driver_usb_serial_jtag
[ 93%] Built target __idf_soc
[ 14%] Built target __idf_esp_phy
[ 95%] Built target __idf_xtensa
[ 97%] Built target __idf_main
[ 15%] Built target __idf_nvs_flash
[ 98%] Built target bootloader.elf
[ 16%] Built target __idf_nvs_sec_provider
[100%] Built target gen_bootloader_binary
[ 17%] Built target __idf_esp_event
[100%] Built target gen_project_binary
[ 18%] Built target __idf_esp_driver_uart
Bootloader binary size 0x5830 bytes. 0x27d0 bytes (31%) free.
[100%] Built target bootloader_check_size
[ 18%] Built target __idf_esp_psram
[100%] Built target app
[ 18%] Built target __idf_esp_ringbuf
[ 18%] No install step for 'bootloader'
[ 19%] Built target __idf_esp_timer
[ 19%] Completed 'bootloader'
[ 20%] Built target bootloader
[ 21%] Built target __idf_cxx
[ 21%] Built target __idf_pthread
[ 22%] Built target __idf_esp_libc
[ 24%] Built target __idf_freertos
[ 27%] Built target __idf_esp_hw_support
[ 28%] Built target __idf_esp_hal_i2s
[ 28%] Built target __idf_esp_hal_touch_sens
[ 28%] Built target __idf_esp_hal_pmu
[ 28%] Built target __idf_esp_hal_usb
[ 29%] Built target __idf_esp_hal_gpio
[ 30%] Built target __idf_soc
[ 31%] Built target __idf_heap
[ 32%] Built target __idf_log
[ 32%] Built target __idf_hal
[ 33%] Built target __idf_esp_rom
[ 33%] Built target __idf_esp_common
[ 35%] Built target __idf_esp_system
[ 36%] Built target __idf_spi_flash
[ 37%] Built target __idf_bootloader_support
[ 38%] Built target __idf_esp_hal_ana_conv
[ 38%] Built target __idf_esp_hal_wdt
[ 38%] Built target __idf_esp_hal_timg
[ 41%] Built target tfpsacrypto
[ 42%] Built target mbedtls
[ 43%] Built target mbedx509
[ 47%] Built target builtin
[ 47%] Built target p256m
[ 48%] Built target everest
[ 48%] Built target __idf_esp_driver_dma
[ 48%] Built target __idf_esp_mm
[ 49%] Built target __idf_esp_pm
[ 50%] Built target __idf_esp_hal_uart
[ 50%] Built target __idf_esp_driver_gpio
[ 50%] Built target __idf_esp_security
[ 51%] Built target __idf_efuse
[ 51%] Built target __idf_esp_partition
[ 51%] Built target __idf_app_update
[ 51%] Built target __idf_esp_bootloader_format
[ 51%] Building C object esp-idf/esp_app_format/CMakeFiles/__idf_esp_app_format.dir/esp_app_desc.c.obj
[ 51%] Linking C static library libesp_app_format.a
[ 51%] Built target __idf_esp_app_format
[ 52%] Built target __idf_esp_hal_security
[ 53%] Built target __idf_esp_hal_mspi
[ 53%] Built target __idf_esp_hal_clock
[ 53%] Built target __idf_esp_hal_gpspi
[ 53%] Built target __idf_esp_hal_dma
[ 54%] Built target __idf_esp_stdio
[ 55%] Built target __idf_xtensa
[ 55%] Built target __idf_esp_hal_lcd
[ 55%] Built target __idf_esp_hal_twai
[ 55%] Built target __idf_dial_state
[ 55%] Built target __idf_dial_knob
[ 56%] Built target __idf_espressif__cjson
[ 56%] Built target __idf_esp_hal_ledc
[ 56%] Built target __idf_esp_driver_spi
[ 56%] Built target __idf_dial_time
[ 57%] Built target __idf_esp_driver_gptimer
[ 57%] Built target __idf_esp_driver_i2c
[ 58%] Built target __idf_unity
[ 58%] Built target __idf_esp_hal_mcpwm
[ 58%] Built target __idf_esp_hal_pcnt
[ 58%] Built target __idf_esp_driver_sdm
[ 58%] Built target __idf_esp_hal_rmt
[ 58%] Built target __idf_esp_hal_cam
[ 58%] Built target __idf_esp_driver_touch_sens
[ 58%] Built target __idf_esp_driver_tsens
[ 58%] Built target __idf_esp_driver_twai
[ 59%] Built target __idf_console
[ 60%] Built target __idf_sdmmc
[ 60%] Built target __idf_esp_eth
[ 61%] Built target __idf_esp_hid
[ 61%] Built target __idf_esp_https_server
[ 61%] Built target __idf_protobuf-c
[ 61%] Built target __idf_perfmon
[ 62%] Built target __idf_wear_levelling
[ 62%] Built target __idf_rt
[ 62%] Built target __idf_driver
[ 63%] Built target __idf_spiffs
[ 63%] Built target __idf_esp_driver_ledc
[ 63%] Built target __idf_dial_ota
[ 64%] Built target __idf_esp_lcd
[ 64%] Built target __idf_dial_net
[ 64%] Built target __idf_cmock
[ 64%] Building C object esp-idf/dial_somnus/CMakeFiles/__idf_dial_somnus.dir/dial_somnus.c.obj
[ 65%] Built target __idf_esp_driver_pcnt
[ 65%] Built target __idf_esp_driver_cam
[ 66%] Built target __idf_esp_driver_mcpwm
[ 66%] Built target __idf_esp_driver_sd_intf
[ 67%] Built target __idf_esp_driver_sdspi
[ 68%] Built target __idf_esp_driver_rmt
[ 68%] Built target __idf_espressif__esp_lcd_sh8601
[ 69%] Built target __idf_protocomm
[ 70%] Building C object esp-idf/dial_pad_discovery/CMakeFiles/__idf_dial_pad_discovery.dir/dial_pad_discovery.c.obj
[ 70%] Built target __idf_esp_driver_sdmmc
[ 71%] Built target __idf_esp_local_ctrl
[ 71%] Built target __idf_fatfs
[ 71%] Linking C static library libdial_somnus.a
[ 71%] Built target __idf_dial_somnus
[ 71%] Linking C static library libdial_pad_discovery.a
[ 71%] Built target __idf_dial_pad_discovery
[ 96%] Built target __idf_lvgl__lvgl
[ 96%] Built target __idf_dial_display
[ 96%] Built target __idf_lcd_bl_pwm_bsp
[ 96%] Built target __idf_lcd_touch_bsp
[ 96%] Built target __idf_i2c_bsp
[ 96%] Built target __idf_dial_haptics
[ 96%] Built target __idf_dial_power
[ 96%] Building C object esp-idf/dial_ui/CMakeFiles/__idf_dial_ui.dir/ui_router.c.obj
[ 96%] Building C object esp-idf/dial_ui/CMakeFiles/__idf_dial_ui.dir/scr_connecting.c.obj
[ 97%] Building C object esp-idf/dial_ui/CMakeFiles/__idf_dial_ui.dir/scr_passkey.c.obj
[ 97%] Building C object esp-idf/dial_ui/CMakeFiles/__idf_dial_ui.dir/scr_pad_discovery.c.obj
[ 97%] Building C object esp-idf/dial_ui/CMakeFiles/__idf_dial_ui.dir/scr_dial.c.obj
[ 97%] Building C object esp-idf/dial_ui/CMakeFiles/__idf_dial_ui.dir/scr_update.c.obj
[ 97%] Building C object esp-idf/dial_ui/CMakeFiles/__idf_dial_ui.dir/ui_screens.c.obj
[ 97%] Building C object esp-idf/dial_ui/CMakeFiles/__idf_dial_ui.dir/scr_menu.c.obj
[ 97%] Building C object esp-idf/dial_ui/CMakeFiles/__idf_dial_ui.dir/scr_about.c.obj
[ 97%] Building C object esp-idf/dial_ui/CMakeFiles/__idf_dial_ui.dir/scr_setup.c.obj
[ 97%] Building C object esp-idf/dial_ui/CMakeFiles/__idf_dial_ui.dir/scr_wifi.c.obj
[ 97%] Building C object esp-idf/dial_ui/CMakeFiles/__idf_dial_ui.dir/scr_netpick.c.obj
[ 97%] Building C object esp-idf/dial_ui/CMakeFiles/__idf_dial_ui.dir/scr_updating.c.obj
[ 97%] Building C object esp-idf/dial_ui/CMakeFiles/__idf_dial_ui.dir/scr_update_prompt.c.obj
[ 97%] Building C object esp-idf/dial_ui/CMakeFiles/__idf_dial_ui.dir/scr_standby.c.obj
[ 97%] Building C object esp-idf/dial_ui/CMakeFiles/__idf_dial_ui.dir/scr_welcome.c.obj
[ 97%] Building C object esp-idf/dial_ui/CMakeFiles/__idf_dial_ui.dir/scr_bed_mode_confirm.c.obj
[ 97%] Building C object esp-idf/dial_ui/CMakeFiles/__idf_dial_ui.dir/scr_settings.c.obj
[ 98%] Building C object esp-idf/dial_ui/CMakeFiles/__idf_dial_ui.dir/scr_pad_address.c.obj
[ 98%] Building C object esp-idf/dial_ui/CMakeFiles/__idf_dial_ui.dir/scr_brightness_menu.c.obj
[ 98%] Building C object esp-idf/dial_ui/CMakeFiles/__idf_dial_ui.dir/scr_adjust_mode.c.obj
[ 98%] Building C object esp-idf/dial_ui/CMakeFiles/__idf_dial_ui.dir/scr_brightness.c.obj
[ 98%] Building C object esp-idf/dial_ui/CMakeFiles/__idf_dial_ui.dir/scr_night_mode.c.obj
[ 98%] Building C object esp-idf/dial_ui/CMakeFiles/__idf_dial_ui.dir/scr_night_face.c.obj
[ 98%] Building C object esp-idf/dial_ui/CMakeFiles/__idf_dial_ui.dir/scr_standby_face.c.obj
[ 98%] Building C object esp-idf/dial_ui/CMakeFiles/__idf_dial_ui.dir/scr_timezone.c.obj
[100%] Linking C static library libdial_ui.a
[100%] Built target __idf_dial_ui
[100%] Building C object esp-idf/main/CMakeFiles/__idf_main.dir/main.c.obj
[100%] Linking C static library libmain.a
[100%] Built target __idf_main
[100%] Generating esp-idf/esp_system/ld/sections.ld
NOTE: /Users/matthew/esp/esp-idf/components/bt/host/nimble/Kconfig.in:1420: 
BT_NIMBLE_MESH_PROVISIONER: 'default 0' is not a valid bool value (only 'y' and 
'n' are allowed). Value is treated as 'n'.
NOTE: /Users/matthew/esp/esp-idf/components/fatfs/Kconfig:230: FATFS_PRINT_LLI: 
'default 0' is not a valid bool value (only 'y' and 'n' are allowed). Value is 
treated as 'n'.
NOTE: /Users/matthew/esp/esp-idf/components/fatfs/Kconfig:235: 
FATFS_PRINT_FLOAT: 'default 0' is not a valid bool value (only 'y' and 'n' are 
allowed). Value is treated as 'n'.
[100%] Built target __ldgen_output_sections.ld
[100%] Linking CXX executable somnus-dial.elf
[100%] Built target somnus-dial.elf
[100%] Generating binary image from built executable
esptool v5.3.1
Creating ESP32-S3 image...
Merged 2 ELF sections.
Successfully created ESP32-S3 image.
Generated /Users/matthew/Projects/somnus-waveshare-rotary-dial/firmware/dial-idf/build/somnus-dial.bin
[100%] Built target gen_somnus-dial_binary
[100%] Built target gen_project_binary
somnus-dial.bin binary size 0x189f90 bytes. Smallest app partition is 0x400000 bytes. 0x276070 bytes (62%) free.
[100%] Built target app_check_size
[100%] Built target app

Project build complete. To flash, run:
 idf.py flash
or
 idf.py -p PORT flash
or
 python -m esptool --chip esp32s3 -b 460800 --before default-reset --after hard-reset write-flash --flash-mode dio --flash-size 16MB --flash-freq 80m 0x0 build/bootloader/bootloader.bin 0x8000 build/partition_table/partition-table.bin 0x19000 build/ota_data_initial.bin 0x20000 build/somnus-dial.bin
or from the "/Users/matthew/Projects/somnus-waveshare-rotary-dial/firmware/dial-idf/build" directory
 python -m esptool --chip esp32s3 -b 460800 --before default-reset --after hard-reset write-flash "@flash_args"
```

### Unit tests (`test_dial_rel`)
```
$ cc -I components/dial_state -Wall -o $SCRATCH/test_dial_rel test/test_dial_rel.c -lm && $SCRATCH/test_dial_rel
all relative-scale table assertions passed
exit=0
```

### Port-parse check (throwaway; `probe_port_from_url` extracted verbatim from `dial_pad_discovery.c`)
```
PASS http://192.168.1.100:8080    -> 8080 (want 8080)
PASS http://10.0.0.5:9000         -> 9000 (want 9000)
PASS http://10.0.0.5              -> 8080 (want 8080)
PASS http://10.0.0.5/             -> 8080 (want 8080)
PASS http://pad.local:8123/x      -> 8123 (want 8123)
PASS http://10.0.0.5:             -> 8080 (want 8080)
PASS http://10.0.0.5:99999        -> 8080 (want 8080)
PASS http://10.0.0.5:80a          -> 8080 (want 8080)
PASS https://10.0.0.5:9000        -> 8080 (want 8080)
PASS (null)                       -> 8080 (want 8080)
```

### Simulator run (`cmake -B build -S simulator && cmake --build build && ./build/dial_sim`, full log)
```
-- dial_sim: firmware version 1.0.5-beta.1, OTA scenarios advertise 1.0.6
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
[  0%] Building C object lvgl/CMakeFiles/lvgl.dir/src/core/lv_disp.c.o
[  1%] Building C object lvgl/CMakeFiles/lvgl.dir/src/core/lv_event.c.o
[  1%] Building C object lvgl/CMakeFiles/lvgl.dir/src/core/lv_group.c.o
[  1%] Building C object lvgl/CMakeFiles/lvgl.dir/src/core/lv_indev.c.o
[  1%] Building C object lvgl/CMakeFiles/lvgl.dir/src/core/lv_indev_scroll.c.o
[  2%] Building C object lvgl/CMakeFiles/lvgl.dir/src/core/lv_obj.c.o
[  2%] Building C object lvgl/CMakeFiles/lvgl.dir/src/core/lv_obj_class.c.o
[  2%] Building C object lvgl/CMakeFiles/lvgl.dir/src/core/lv_obj_draw.c.o
[  2%] Building C object lvgl/CMakeFiles/lvgl.dir/src/core/lv_obj_pos.c.o
[  2%] Building C object lvgl/CMakeFiles/lvgl.dir/src/core/lv_obj_scroll.c.o
[  3%] Building C object lvgl/CMakeFiles/lvgl.dir/src/core/lv_obj_style.c.o
[  3%] Building C object lvgl/CMakeFiles/lvgl.dir/src/core/lv_obj_style_gen.c.o
[  3%] Building C object lvgl/CMakeFiles/lvgl.dir/src/core/lv_obj_tree.c.o
[  3%] Building C object lvgl/CMakeFiles/lvgl.dir/src/core/lv_refr.c.o
[  3%] Building C object lvgl/CMakeFiles/lvgl.dir/src/core/lv_theme.c.o
[  4%] Building C object lvgl/CMakeFiles/lvgl.dir/src/draw/arm2d/lv_gpu_arm2d.c.o
[  4%] Building C object lvgl/CMakeFiles/lvgl.dir/src/draw/lv_draw.c.o
[  4%] Building C object lvgl/CMakeFiles/lvgl.dir/src/draw/lv_draw_arc.c.o
[  4%] Building C object lvgl/CMakeFiles/lvgl.dir/src/draw/lv_draw_img.c.o
[  5%] Building C object lvgl/CMakeFiles/lvgl.dir/src/draw/lv_draw_label.c.o
[  5%] Building C object lvgl/CMakeFiles/lvgl.dir/src/draw/lv_draw_layer.c.o
[  5%] Building C object lvgl/CMakeFiles/lvgl.dir/src/draw/lv_draw_line.c.o
[  5%] Building C object lvgl/CMakeFiles/lvgl.dir/src/draw/lv_draw_mask.c.o
[  5%] Building C object lvgl/CMakeFiles/lvgl.dir/src/draw/lv_draw_rect.c.o
[  6%] Building C object lvgl/CMakeFiles/lvgl.dir/src/draw/lv_draw_transform.c.o
[  6%] Building C object lvgl/CMakeFiles/lvgl.dir/src/draw/lv_draw_triangle.c.o
[  6%] Building C object lvgl/CMakeFiles/lvgl.dir/src/draw/lv_img_buf.c.o
[  6%] Building C object lvgl/CMakeFiles/lvgl.dir/src/draw/lv_img_cache.c.o
[  6%] Building C object lvgl/CMakeFiles/lvgl.dir/src/draw/lv_img_decoder.c.o
[  7%] Building C object lvgl/CMakeFiles/lvgl.dir/src/draw/nxp/pxp/lv_draw_pxp.c.o
[  7%] Building C object lvgl/CMakeFiles/lvgl.dir/src/draw/nxp/pxp/lv_draw_pxp_blend.c.o
[  7%] Building C object lvgl/CMakeFiles/lvgl.dir/src/draw/nxp/pxp/lv_gpu_nxp_pxp.c.o
[  7%] Building C object lvgl/CMakeFiles/lvgl.dir/src/draw/nxp/pxp/lv_gpu_nxp_pxp_osa.c.o
[  8%] Building C object lvgl/CMakeFiles/lvgl.dir/src/draw/nxp/vglite/lv_draw_vglite.c.o
[  8%] Building C object lvgl/CMakeFiles/lvgl.dir/src/draw/nxp/vglite/lv_draw_vglite_arc.c.o
[  8%] Building C object lvgl/CMakeFiles/lvgl.dir/src/draw/nxp/vglite/lv_draw_vglite_blend.c.o
[  8%] Building C object lvgl/CMakeFiles/lvgl.dir/src/draw/nxp/vglite/lv_draw_vglite_line.c.o
[  8%] Building C object lvgl/CMakeFiles/lvgl.dir/src/draw/nxp/vglite/lv_draw_vglite_rect.c.o
[  9%] Building C object lvgl/CMakeFiles/lvgl.dir/src/draw/nxp/vglite/lv_vglite_buf.c.o
[  9%] Building C object lvgl/CMakeFiles/lvgl.dir/src/draw/nxp/vglite/lv_vglite_utils.c.o
[  9%] Building C object lvgl/CMakeFiles/lvgl.dir/src/draw/renesas/lv_gpu_d2_draw_label.c.o
[  9%] Building C object lvgl/CMakeFiles/lvgl.dir/src/draw/renesas/lv_gpu_d2_ra6m3.c.o
[  9%] Building C object lvgl/CMakeFiles/lvgl.dir/src/draw/sdl/lv_draw_sdl.c.o
[ 10%] Building C object lvgl/CMakeFiles/lvgl.dir/src/draw/sdl/lv_draw_sdl_arc.c.o
[ 10%] Building C object lvgl/CMakeFiles/lvgl.dir/src/draw/sdl/lv_draw_sdl_bg.c.o
[ 10%] Building C object lvgl/CMakeFiles/lvgl.dir/src/draw/sdl/lv_draw_sdl_composite.c.o
[ 10%] Building C object lvgl/CMakeFiles/lvgl.dir/src/draw/sdl/lv_draw_sdl_img.c.o
[ 11%] Building C object lvgl/CMakeFiles/lvgl.dir/src/draw/sdl/lv_draw_sdl_label.c.o
[ 11%] Building C object lvgl/CMakeFiles/lvgl.dir/src/draw/sdl/lv_draw_sdl_layer.c.o
[ 11%] Building C object lvgl/CMakeFiles/lvgl.dir/src/draw/sdl/lv_draw_sdl_line.c.o
[ 11%] Building C object lvgl/CMakeFiles/lvgl.dir/src/draw/sdl/lv_draw_sdl_mask.c.o
[ 11%] Building C object lvgl/CMakeFiles/lvgl.dir/src/draw/sdl/lv_draw_sdl_polygon.c.o
[ 12%] Building C object lvgl/CMakeFiles/lvgl.dir/src/draw/sdl/lv_draw_sdl_rect.c.o
[ 12%] Building C object lvgl/CMakeFiles/lvgl.dir/src/draw/sdl/lv_draw_sdl_stack_blur.c.o
[ 12%] Building C object lvgl/CMakeFiles/lvgl.dir/src/draw/sdl/lv_draw_sdl_texture_cache.c.o
[ 12%] Building C object lvgl/CMakeFiles/lvgl.dir/src/draw/sdl/lv_draw_sdl_utils.c.o
[ 13%] Building C object lvgl/CMakeFiles/lvgl.dir/src/draw/stm32_dma2d/lv_gpu_stm32_dma2d.c.o
[ 13%] Building C object lvgl/CMakeFiles/lvgl.dir/src/draw/sw/lv_draw_sw.c.o
[ 13%] Building C object lvgl/CMakeFiles/lvgl.dir/src/draw/sw/lv_draw_sw_arc.c.o
[ 13%] Building C object lvgl/CMakeFiles/lvgl.dir/src/draw/sw/lv_draw_sw_blend.c.o
[ 13%] Building C object lvgl/CMakeFiles/lvgl.dir/src/draw/sw/lv_draw_sw_dither.c.o
[ 14%] Building C object lvgl/CMakeFiles/lvgl.dir/src/draw/sw/lv_draw_sw_gradient.c.o
[ 14%] Building C object lvgl/CMakeFiles/lvgl.dir/src/draw/sw/lv_draw_sw_img.c.o
[ 14%] Building C object lvgl/CMakeFiles/lvgl.dir/src/draw/sw/lv_draw_sw_layer.c.o
[ 14%] Building C object lvgl/CMakeFiles/lvgl.dir/src/draw/sw/lv_draw_sw_letter.c.o
[ 14%] Building C object lvgl/CMakeFiles/lvgl.dir/src/draw/sw/lv_draw_sw_line.c.o
[ 15%] Building C object lvgl/CMakeFiles/lvgl.dir/src/draw/sw/lv_draw_sw_polygon.c.o
[ 15%] Building C object lvgl/CMakeFiles/lvgl.dir/src/draw/sw/lv_draw_sw_rect.c.o
[ 15%] Building C object lvgl/CMakeFiles/lvgl.dir/src/draw/sw/lv_draw_sw_transform.c.o
[ 15%] Building C object lvgl/CMakeFiles/lvgl.dir/src/draw/swm341_dma2d/lv_gpu_swm341_dma2d.c.o
[ 16%] Building C object lvgl/CMakeFiles/lvgl.dir/src/extra/layouts/flex/lv_flex.c.o
[ 16%] Building C object lvgl/CMakeFiles/lvgl.dir/src/extra/layouts/grid/lv_grid.c.o
[ 16%] Building C object lvgl/CMakeFiles/lvgl.dir/src/extra/libs/bmp/lv_bmp.c.o
[ 16%] Building C object lvgl/CMakeFiles/lvgl.dir/src/extra/libs/ffmpeg/lv_ffmpeg.c.o
[ 16%] Building C object lvgl/CMakeFiles/lvgl.dir/src/extra/libs/freetype/lv_freetype.c.o
[ 17%] Building C object lvgl/CMakeFiles/lvgl.dir/src/extra/libs/fsdrv/lv_fs_fatfs.c.o
[ 17%] Building C object lvgl/CMakeFiles/lvgl.dir/src/extra/libs/fsdrv/lv_fs_littlefs.c.o
[ 17%] Building C object lvgl/CMakeFiles/lvgl.dir/src/extra/libs/fsdrv/lv_fs_posix.c.o
[ 17%] Building C object lvgl/CMakeFiles/lvgl.dir/src/extra/libs/fsdrv/lv_fs_stdio.c.o
[ 17%] Building C object lvgl/CMakeFiles/lvgl.dir/src/extra/libs/fsdrv/lv_fs_win32.c.o
[ 18%] Building C object lvgl/CMakeFiles/lvgl.dir/src/extra/libs/gif/gifdec.c.o
[ 18%] Building C object lvgl/CMakeFiles/lvgl.dir/src/extra/libs/gif/lv_gif.c.o
[ 18%] Building C object lvgl/CMakeFiles/lvgl.dir/src/extra/libs/png/lodepng.c.o
[ 18%] Building C object lvgl/CMakeFiles/lvgl.dir/src/extra/libs/png/lv_png.c.o
[ 19%] Building C object lvgl/CMakeFiles/lvgl.dir/src/extra/libs/qrcode/lv_qrcode.c.o
[ 19%] Building C object lvgl/CMakeFiles/lvgl.dir/src/extra/libs/qrcode/qrcodegen.c.o
[ 19%] Building C object lvgl/CMakeFiles/lvgl.dir/src/extra/libs/rlottie/lv_rlottie.c.o
[ 19%] Building C object lvgl/CMakeFiles/lvgl.dir/src/extra/libs/sjpg/lv_sjpg.c.o
[ 19%] Building C object lvgl/CMakeFiles/lvgl.dir/src/extra/libs/sjpg/tjpgd.c.o
[ 20%] Building C object lvgl/CMakeFiles/lvgl.dir/src/extra/libs/tiny_ttf/lv_tiny_ttf.c.o
[ 20%] Building C object lvgl/CMakeFiles/lvgl.dir/src/extra/lv_extra.c.o
[ 20%] Building C object lvgl/CMakeFiles/lvgl.dir/src/extra/others/fragment/lv_fragment.c.o
[ 20%] Building C object lvgl/CMakeFiles/lvgl.dir/src/extra/others/fragment/lv_fragment_manager.c.o
[ 20%] Building C object lvgl/CMakeFiles/lvgl.dir/src/extra/others/gridnav/lv_gridnav.c.o
[ 21%] Building C object lvgl/CMakeFiles/lvgl.dir/src/extra/others/ime/lv_ime_pinyin.c.o
[ 21%] Building C object lvgl/CMakeFiles/lvgl.dir/src/extra/others/imgfont/lv_imgfont.c.o
[ 21%] Building C object lvgl/CMakeFiles/lvgl.dir/src/extra/others/monkey/lv_monkey.c.o
[ 21%] Building C object lvgl/CMakeFiles/lvgl.dir/src/extra/others/msg/lv_msg.c.o
[ 22%] Building C object lvgl/CMakeFiles/lvgl.dir/src/extra/others/snapshot/lv_snapshot.c.o
[ 22%] Building C object lvgl/CMakeFiles/lvgl.dir/src/extra/themes/basic/lv_theme_basic.c.o
[ 22%] Building C object lvgl/CMakeFiles/lvgl.dir/src/extra/themes/default/lv_theme_default.c.o
[ 22%] Building C object lvgl/CMakeFiles/lvgl.dir/src/extra/themes/mono/lv_theme_mono.c.o
[ 22%] Building C object lvgl/CMakeFiles/lvgl.dir/src/extra/widgets/animimg/lv_animimg.c.o
[ 23%] Building C object lvgl/CMakeFiles/lvgl.dir/src/extra/widgets/calendar/lv_calendar.c.o
[ 23%] Building C object lvgl/CMakeFiles/lvgl.dir/src/extra/widgets/calendar/lv_calendar_header_arrow.c.o
[ 23%] Building C object lvgl/CMakeFiles/lvgl.dir/src/extra/widgets/calendar/lv_calendar_header_dropdown.c.o
[ 23%] Building C object lvgl/CMakeFiles/lvgl.dir/src/extra/widgets/chart/lv_chart.c.o
[ 23%] Building C object lvgl/CMakeFiles/lvgl.dir/src/extra/widgets/colorwheel/lv_colorwheel.c.o
[ 24%] Building C object lvgl/CMakeFiles/lvgl.dir/src/extra/widgets/imgbtn/lv_imgbtn.c.o
[ 24%] Building C object lvgl/CMakeFiles/lvgl.dir/src/extra/widgets/keyboard/lv_keyboard.c.o
[ 24%] Building C object lvgl/CMakeFiles/lvgl.dir/src/extra/widgets/led/lv_led.c.o
[ 24%] Building C object lvgl/CMakeFiles/lvgl.dir/src/extra/widgets/list/lv_list.c.o
[ 25%] Building C object lvgl/CMakeFiles/lvgl.dir/src/extra/widgets/menu/lv_menu.c.o
[ 25%] Building C object lvgl/CMakeFiles/lvgl.dir/src/extra/widgets/meter/lv_meter.c.o
[ 25%] Building C object lvgl/CMakeFiles/lvgl.dir/src/extra/widgets/msgbox/lv_msgbox.c.o
[ 25%] Building C object lvgl/CMakeFiles/lvgl.dir/src/extra/widgets/span/lv_span.c.o
[ 25%] Building C object lvgl/CMakeFiles/lvgl.dir/src/extra/widgets/spinbox/lv_spinbox.c.o
[ 26%] Building C object lvgl/CMakeFiles/lvgl.dir/src/extra/widgets/spinner/lv_spinner.c.o
[ 26%] Building C object lvgl/CMakeFiles/lvgl.dir/src/extra/widgets/tabview/lv_tabview.c.o
[ 26%] Building C object lvgl/CMakeFiles/lvgl.dir/src/extra/widgets/tileview/lv_tileview.c.o
[ 26%] Building C object lvgl/CMakeFiles/lvgl.dir/src/extra/widgets/win/lv_win.c.o
[ 26%] Building C object lvgl/CMakeFiles/lvgl.dir/src/font/lv_font.c.o
[ 27%] Building C object lvgl/CMakeFiles/lvgl.dir/src/font/lv_font_dejavu_16_persian_hebrew.c.o
[ 27%] Building C object lvgl/CMakeFiles/lvgl.dir/src/font/lv_font_fmt_txt.c.o
[ 27%] Building C object lvgl/CMakeFiles/lvgl.dir/src/font/lv_font_loader.c.o
[ 27%] Building C object lvgl/CMakeFiles/lvgl.dir/src/font/lv_font_montserrat_10.c.o
[ 28%] Building C object lvgl/CMakeFiles/lvgl.dir/src/font/lv_font_montserrat_12.c.o
[ 28%] Building C object lvgl/CMakeFiles/lvgl.dir/src/font/lv_font_montserrat_12_subpx.c.o
[ 28%] Building C object lvgl/CMakeFiles/lvgl.dir/src/font/lv_font_montserrat_14.c.o
[ 28%] Building C object lvgl/CMakeFiles/lvgl.dir/src/font/lv_font_montserrat_16.c.o
[ 28%] Building C object lvgl/CMakeFiles/lvgl.dir/src/font/lv_font_montserrat_18.c.o
[ 29%] Building C object lvgl/CMakeFiles/lvgl.dir/src/font/lv_font_montserrat_20.c.o
[ 29%] Building C object lvgl/CMakeFiles/lvgl.dir/src/font/lv_font_montserrat_22.c.o
[ 29%] Building C object lvgl/CMakeFiles/lvgl.dir/src/font/lv_font_montserrat_24.c.o
[ 29%] Building C object lvgl/CMakeFiles/lvgl.dir/src/font/lv_font_montserrat_26.c.o
[ 29%] Building C object lvgl/CMakeFiles/lvgl.dir/src/font/lv_font_montserrat_28.c.o
[ 30%] Building C object lvgl/CMakeFiles/lvgl.dir/src/font/lv_font_montserrat_28_compressed.c.o
[ 30%] Building C object lvgl/CMakeFiles/lvgl.dir/src/font/lv_font_montserrat_30.c.o
[ 30%] Building C object lvgl/CMakeFiles/lvgl.dir/src/font/lv_font_montserrat_32.c.o
[ 30%] Building C object lvgl/CMakeFiles/lvgl.dir/src/font/lv_font_montserrat_34.c.o
[ 31%] Building C object lvgl/CMakeFiles/lvgl.dir/src/font/lv_font_montserrat_36.c.o
[ 31%] Building C object lvgl/CMakeFiles/lvgl.dir/src/font/lv_font_montserrat_38.c.o
[ 31%] Building C object lvgl/CMakeFiles/lvgl.dir/src/font/lv_font_montserrat_40.c.o
[ 31%] Building C object lvgl/CMakeFiles/lvgl.dir/src/font/lv_font_montserrat_42.c.o
[ 31%] Building C object lvgl/CMakeFiles/lvgl.dir/src/font/lv_font_montserrat_44.c.o
[ 32%] Building C object lvgl/CMakeFiles/lvgl.dir/src/font/lv_font_montserrat_46.c.o
[ 32%] Building C object lvgl/CMakeFiles/lvgl.dir/src/font/lv_font_montserrat_48.c.o
[ 32%] Building C object lvgl/CMakeFiles/lvgl.dir/src/font/lv_font_montserrat_8.c.o
[ 32%] Building C object lvgl/CMakeFiles/lvgl.dir/src/font/lv_font_simsun_16_cjk.c.o
[ 33%] Building C object lvgl/CMakeFiles/lvgl.dir/src/font/lv_font_unscii_16.c.o
[ 33%] Building C object lvgl/CMakeFiles/lvgl.dir/src/font/lv_font_unscii_8.c.o
[ 33%] Building C object lvgl/CMakeFiles/lvgl.dir/src/hal/lv_hal_disp.c.o
[ 33%] Building C object lvgl/CMakeFiles/lvgl.dir/src/hal/lv_hal_indev.c.o
[ 33%] Building C object lvgl/CMakeFiles/lvgl.dir/src/hal/lv_hal_tick.c.o
[ 34%] Building C object lvgl/CMakeFiles/lvgl.dir/src/misc/lv_anim.c.o
[ 34%] Building C object lvgl/CMakeFiles/lvgl.dir/src/misc/lv_anim_timeline.c.o
[ 34%] Building C object lvgl/CMakeFiles/lvgl.dir/src/misc/lv_area.c.o
[ 34%] Building C object lvgl/CMakeFiles/lvgl.dir/src/misc/lv_async.c.o
[ 34%] Building C object lvgl/CMakeFiles/lvgl.dir/src/misc/lv_bidi.c.o
[ 35%] Building C object lvgl/CMakeFiles/lvgl.dir/src/misc/lv_color.c.o
[ 35%] Building C object lvgl/CMakeFiles/lvgl.dir/src/misc/lv_fs.c.o
[ 35%] Building C object lvgl/CMakeFiles/lvgl.dir/src/misc/lv_gc.c.o
[ 35%] Building C object lvgl/CMakeFiles/lvgl.dir/src/misc/lv_ll.c.o
[ 36%] Building C object lvgl/CMakeFiles/lvgl.dir/src/misc/lv_log.c.o
[ 36%] Building C object lvgl/CMakeFiles/lvgl.dir/src/misc/lv_lru.c.o
[ 36%] Building C object lvgl/CMakeFiles/lvgl.dir/src/misc/lv_math.c.o
[ 36%] Building C object lvgl/CMakeFiles/lvgl.dir/src/misc/lv_mem.c.o
[ 36%] Building C object lvgl/CMakeFiles/lvgl.dir/src/misc/lv_printf.c.o
[ 37%] Building C object lvgl/CMakeFiles/lvgl.dir/src/misc/lv_style.c.o
[ 37%] Building C object lvgl/CMakeFiles/lvgl.dir/src/misc/lv_style_gen.c.o
[ 37%] Building C object lvgl/CMakeFiles/lvgl.dir/src/misc/lv_templ.c.o
[ 37%] Building C object lvgl/CMakeFiles/lvgl.dir/src/misc/lv_timer.c.o
[ 37%] Building C object lvgl/CMakeFiles/lvgl.dir/src/misc/lv_tlsf.c.o
[ 38%] Building C object lvgl/CMakeFiles/lvgl.dir/src/misc/lv_txt.c.o
[ 38%] Building C object lvgl/CMakeFiles/lvgl.dir/src/misc/lv_txt_ap.c.o
[ 38%] Building C object lvgl/CMakeFiles/lvgl.dir/src/misc/lv_utils.c.o
[ 38%] Building C object lvgl/CMakeFiles/lvgl.dir/src/widgets/lv_arc.c.o
[ 39%] Building C object lvgl/CMakeFiles/lvgl.dir/src/widgets/lv_bar.c.o
[ 39%] Building C object lvgl/CMakeFiles/lvgl.dir/src/widgets/lv_btn.c.o
[ 39%] Building C object lvgl/CMakeFiles/lvgl.dir/src/widgets/lv_btnmatrix.c.o
[ 39%] Building C object lvgl/CMakeFiles/lvgl.dir/src/widgets/lv_canvas.c.o
[ 39%] Building C object lvgl/CMakeFiles/lvgl.dir/src/widgets/lv_checkbox.c.o
[ 40%] Building C object lvgl/CMakeFiles/lvgl.dir/src/widgets/lv_dropdown.c.o
[ 40%] Building C object lvgl/CMakeFiles/lvgl.dir/src/widgets/lv_img.c.o
[ 40%] Building C object lvgl/CMakeFiles/lvgl.dir/src/widgets/lv_label.c.o
[ 40%] Building C object lvgl/CMakeFiles/lvgl.dir/src/widgets/lv_line.c.o
[ 40%] Building C object lvgl/CMakeFiles/lvgl.dir/src/widgets/lv_objx_templ.c.o
[ 41%] Building C object lvgl/CMakeFiles/lvgl.dir/src/widgets/lv_roller.c.o
[ 41%] Building C object lvgl/CMakeFiles/lvgl.dir/src/widgets/lv_slider.c.o
[ 41%] Building C object lvgl/CMakeFiles/lvgl.dir/src/widgets/lv_switch.c.o
[ 41%] Building C object lvgl/CMakeFiles/lvgl.dir/src/widgets/lv_table.c.o
[ 42%] Building C object lvgl/CMakeFiles/lvgl.dir/src/widgets/lv_textarea.c.o
[ 42%] Linking C static library ../lib/liblvgl.a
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
[ 49%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/anim/lv_example_anim_1.c.o
[ 49%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/anim/lv_example_anim_2.c.o
[ 49%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/anim/lv_example_anim_3.c.o
[ 49%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/anim/lv_example_anim_timeline_1.c.o
[ 50%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/assets/animimg001.c.o
[ 50%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/assets/animimg002.c.o
[ 50%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/assets/animimg003.c.o
[ 50%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/assets/emoji/img_emoji_F617.c.o
[ 50%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/assets/img_caret_down.c.o
[ 51%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/assets/img_cogwheel_alpha16.c.o
[ 51%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/assets/img_cogwheel_argb.c.o
[ 51%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/assets/img_cogwheel_chroma_keyed.c.o
[ 51%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/assets/img_cogwheel_indexed16.c.o
[ 52%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/assets/img_cogwheel_rgb.c.o
[ 52%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/assets/img_hand.c.o
[ 52%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/assets/img_skew_strip.c.o
[ 52%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/assets/img_star.c.o
[ 52%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/assets/imgbtn_left.c.o
[ 53%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/assets/imgbtn_mid.c.o
[ 53%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/assets/imgbtn_right.c.o
[ 53%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/event/lv_example_event_1.c.o
[ 53%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/event/lv_example_event_2.c.o
[ 53%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/event/lv_example_event_3.c.o
[ 54%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/event/lv_example_event_4.c.o
[ 54%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/get_started/lv_example_get_started_1.c.o
[ 54%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/get_started/lv_example_get_started_2.c.o
[ 54%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/get_started/lv_example_get_started_3.c.o
[ 55%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/layouts/flex/lv_example_flex_1.c.o
[ 55%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/layouts/flex/lv_example_flex_2.c.o
[ 55%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/layouts/flex/lv_example_flex_3.c.o
[ 55%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/layouts/flex/lv_example_flex_4.c.o
[ 55%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/layouts/flex/lv_example_flex_5.c.o
[ 56%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/layouts/flex/lv_example_flex_6.c.o
[ 56%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/layouts/grid/lv_example_grid_1.c.o
[ 56%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/layouts/grid/lv_example_grid_2.c.o
[ 56%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/layouts/grid/lv_example_grid_3.c.o
[ 56%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/layouts/grid/lv_example_grid_4.c.o
[ 57%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/layouts/grid/lv_example_grid_5.c.o
[ 57%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/layouts/grid/lv_example_grid_6.c.o
[ 57%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/libs/bmp/lv_example_bmp_1.c.o
[ 57%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/libs/ffmpeg/lv_example_ffmpeg_1.c.o
[ 58%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/libs/ffmpeg/lv_example_ffmpeg_2.c.o
[ 58%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/libs/freetype/lv_example_freetype_1.c.o
[ 58%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/libs/gif/img_bulb_gif.c.o
[ 58%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/libs/gif/lv_example_gif_1.c.o
[ 58%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/libs/png/img_wink_png.c.o
[ 59%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/libs/png/lv_example_png_1.c.o
[ 59%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/libs/qrcode/lv_example_qrcode_1.c.o
[ 59%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/libs/rlottie/lv_example_rlottie_1.c.o
[ 59%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/libs/rlottie/lv_example_rlottie_2.c.o
[ 59%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/libs/rlottie/lv_example_rlottie_approve.c.o
[ 60%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/libs/sjpg/lv_example_sjpg_1.c.o
[ 60%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/others/fragment/lv_example_fragment_1.c.o
[ 60%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/others/fragment/lv_example_fragment_2.c.o
[ 60%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/others/gridnav/lv_example_gridnav_1.c.o
[ 61%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/others/gridnav/lv_example_gridnav_2.c.o
[ 61%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/others/gridnav/lv_example_gridnav_3.c.o
[ 61%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/others/gridnav/lv_example_gridnav_4.c.o
[ 61%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/others/ime/lv_example_ime_pinyin_1.c.o
[ 61%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/others/ime/lv_example_ime_pinyin_2.c.o
[ 62%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/others/imgfont/lv_example_imgfont_1.c.o
[ 62%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/others/monkey/lv_example_monkey_1.c.o
[ 62%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/others/monkey/lv_example_monkey_2.c.o
[ 62%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/others/monkey/lv_example_monkey_3.c.o
[ 62%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/others/msg/lv_example_msg_1.c.o
[ 63%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/others/msg/lv_example_msg_2.c.o
[ 63%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/others/msg/lv_example_msg_3.c.o
[ 63%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/others/snapshot/lv_example_snapshot_1.c.o
[ 63%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/porting/lv_port_disp_template.c.o
[ 64%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/porting/lv_port_fs_template.c.o
[ 64%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/porting/lv_port_indev_template.c.o
[ 64%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/scroll/lv_example_scroll_1.c.o
[ 64%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/scroll/lv_example_scroll_2.c.o
[ 64%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/scroll/lv_example_scroll_3.c.o
[ 65%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/scroll/lv_example_scroll_4.c.o
[ 65%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/scroll/lv_example_scroll_5.c.o
[ 65%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/scroll/lv_example_scroll_6.c.o
[ 65%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/styles/lv_example_style_1.c.o
[ 66%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/styles/lv_example_style_10.c.o
[ 66%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/styles/lv_example_style_11.c.o
[ 66%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/styles/lv_example_style_12.c.o
[ 66%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/styles/lv_example_style_13.c.o
[ 66%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/styles/lv_example_style_14.c.o
[ 67%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/styles/lv_example_style_15.c.o
[ 67%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/styles/lv_example_style_2.c.o
[ 67%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/styles/lv_example_style_3.c.o
[ 67%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/styles/lv_example_style_4.c.o
[ 67%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/styles/lv_example_style_5.c.o
[ 68%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/styles/lv_example_style_6.c.o
[ 68%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/styles/lv_example_style_7.c.o
[ 68%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/styles/lv_example_style_8.c.o
[ 68%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/styles/lv_example_style_9.c.o
[ 69%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/widgets/animimg/lv_example_animimg_1.c.o
[ 69%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/widgets/arc/lv_example_arc_1.c.o
[ 69%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/widgets/arc/lv_example_arc_2.c.o
[ 69%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/widgets/bar/lv_example_bar_1.c.o
[ 69%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/widgets/bar/lv_example_bar_2.c.o
[ 70%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/widgets/bar/lv_example_bar_3.c.o
[ 70%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/widgets/bar/lv_example_bar_4.c.o
[ 70%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/widgets/bar/lv_example_bar_5.c.o
[ 70%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/widgets/bar/lv_example_bar_6.c.o
[ 70%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/widgets/btn/lv_example_btn_1.c.o
[ 71%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/widgets/btn/lv_example_btn_2.c.o
[ 71%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/widgets/btn/lv_example_btn_3.c.o
[ 71%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/widgets/btnmatrix/lv_example_btnmatrix_1.c.o
[ 71%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/widgets/btnmatrix/lv_example_btnmatrix_2.c.o
[ 72%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/widgets/btnmatrix/lv_example_btnmatrix_3.c.o
[ 72%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/widgets/calendar/lv_example_calendar_1.c.o
[ 72%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/widgets/canvas/lv_example_canvas_1.c.o
[ 72%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/widgets/canvas/lv_example_canvas_2.c.o
[ 72%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/widgets/chart/lv_example_chart_1.c.o
[ 73%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/widgets/chart/lv_example_chart_2.c.o
[ 73%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/widgets/chart/lv_example_chart_3.c.o
[ 73%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/widgets/chart/lv_example_chart_4.c.o
[ 73%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/widgets/chart/lv_example_chart_5.c.o
[ 73%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/widgets/chart/lv_example_chart_6.c.o
[ 74%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/widgets/chart/lv_example_chart_7.c.o
[ 74%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/widgets/chart/lv_example_chart_8.c.o
[ 74%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/widgets/chart/lv_example_chart_9.c.o
[ 74%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/widgets/checkbox/lv_example_checkbox_1.c.o
[ 75%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/widgets/checkbox/lv_example_checkbox_2.c.o
[ 75%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/widgets/colorwheel/lv_example_colorwheel_1.c.o
[ 75%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/widgets/dropdown/lv_example_dropdown_1.c.o
[ 75%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/widgets/dropdown/lv_example_dropdown_2.c.o
[ 75%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/widgets/dropdown/lv_example_dropdown_3.c.o
[ 76%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/widgets/img/lv_example_img_1.c.o
[ 76%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/widgets/img/lv_example_img_2.c.o
[ 76%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/widgets/img/lv_example_img_3.c.o
[ 76%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/widgets/img/lv_example_img_4.c.o
[ 76%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/widgets/imgbtn/lv_example_imgbtn_1.c.o
[ 77%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/widgets/keyboard/lv_example_keyboard_1.c.o
[ 77%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/widgets/label/lv_example_label_1.c.o
[ 77%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/widgets/label/lv_example_label_2.c.o
[ 77%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/widgets/label/lv_example_label_3.c.o
[ 78%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/widgets/label/lv_example_label_4.c.o
[ 78%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/widgets/label/lv_example_label_5.c.o
[ 78%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/widgets/led/lv_example_led_1.c.o
[ 78%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/widgets/line/lv_example_line_1.c.o
[ 78%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/widgets/list/lv_example_list_1.c.o
[ 79%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/widgets/list/lv_example_list_2.c.o
[ 79%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/widgets/menu/lv_example_menu_1.c.o
[ 79%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/widgets/menu/lv_example_menu_2.c.o
[ 79%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/widgets/menu/lv_example_menu_3.c.o
[ 79%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/widgets/menu/lv_example_menu_4.c.o
[ 80%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/widgets/menu/lv_example_menu_5.c.o
[ 80%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/widgets/meter/lv_example_meter_1.c.o
[ 80%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/widgets/meter/lv_example_meter_2.c.o
[ 80%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/widgets/meter/lv_example_meter_3.c.o
[ 81%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/widgets/meter/lv_example_meter_4.c.o
[ 81%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/widgets/msgbox/lv_example_msgbox_1.c.o
[ 81%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/widgets/obj/lv_example_obj_1.c.o
[ 81%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/widgets/obj/lv_example_obj_2.c.o
[ 81%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/widgets/roller/lv_example_roller_1.c.o
[ 82%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/widgets/roller/lv_example_roller_2.c.o
[ 82%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/widgets/roller/lv_example_roller_3.c.o
[ 82%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/widgets/slider/lv_example_slider_1.c.o
[ 82%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/widgets/slider/lv_example_slider_2.c.o
[ 82%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/widgets/slider/lv_example_slider_3.c.o
[ 83%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/widgets/span/lv_example_span_1.c.o
[ 83%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/widgets/spinbox/lv_example_spinbox_1.c.o
[ 83%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/widgets/spinner/lv_example_spinner_1.c.o
[ 83%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/widgets/switch/lv_example_switch_1.c.o
[ 84%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/widgets/table/lv_example_table_1.c.o
[ 84%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/widgets/table/lv_example_table_2.c.o
[ 84%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/widgets/tabview/lv_example_tabview_1.c.o
[ 84%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/widgets/tabview/lv_example_tabview_2.c.o
[ 84%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/widgets/textarea/lv_example_textarea_1.c.o
[ 85%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/widgets/textarea/lv_example_textarea_2.c.o
[ 85%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/widgets/textarea/lv_example_textarea_3.c.o
[ 85%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/widgets/tileview/lv_example_tileview_1.c.o
[ 85%] Building C object lvgl/CMakeFiles/lvgl_examples.dir/examples/widgets/win/lv_example_win_1.c.o
[ 86%] Linking C static library liblvgl_examples.a
[ 86%] Built target lvgl_examples
[ 86%] Building C object lvgl/CMakeFiles/lvgl_demos.dir/demos/benchmark/assets/img_benchmark_cogwheel_alpha16.c.o
[ 86%] Building C object lvgl/CMakeFiles/lvgl_demos.dir/demos/benchmark/assets/img_benchmark_cogwheel_argb.c.o
[ 86%] Building C object lvgl/CMakeFiles/lvgl_demos.dir/demos/benchmark/assets/img_benchmark_cogwheel_chroma_keyed.c.o
[ 87%] Building C object lvgl/CMakeFiles/lvgl_demos.dir/demos/benchmark/assets/img_benchmark_cogwheel_indexed16.c.o
[ 87%] Building C object lvgl/CMakeFiles/lvgl_demos.dir/demos/benchmark/assets/img_benchmark_cogwheel_rgb.c.o
[ 87%] Building C object lvgl/CMakeFiles/lvgl_demos.dir/demos/benchmark/assets/img_benchmark_cogwheel_rgb565a8.c.o
[ 87%] Building C object lvgl/CMakeFiles/lvgl_demos.dir/demos/benchmark/assets/lv_font_bechmark_montserrat_12_compr_az.c.c.o
[ 87%] Building C object lvgl/CMakeFiles/lvgl_demos.dir/demos/benchmark/assets/lv_font_bechmark_montserrat_16_compr_az.c.c.o
[ 88%] Building C object lvgl/CMakeFiles/lvgl_demos.dir/demos/benchmark/assets/lv_font_bechmark_montserrat_28_compr_az.c.c.o
[ 88%] Building C object lvgl/CMakeFiles/lvgl_demos.dir/demos/benchmark/lv_demo_benchmark.c.o
[ 88%] Building C object lvgl/CMakeFiles/lvgl_demos.dir/demos/keypad_encoder/lv_demo_keypad_encoder.c.o
[ 88%] Building C object lvgl/CMakeFiles/lvgl_demos.dir/demos/music/assets/img_lv_demo_music_btn_corner_large.c.o
[ 89%] Building C object lvgl/CMakeFiles/lvgl_demos.dir/demos/music/assets/img_lv_demo_music_btn_list_pause.c.o
[ 89%] Building C object lvgl/CMakeFiles/lvgl_demos.dir/demos/music/assets/img_lv_demo_music_btn_list_pause_large.c.o
[ 89%] Building C object lvgl/CMakeFiles/lvgl_demos.dir/demos/music/assets/img_lv_demo_music_btn_list_play.c.o
[ 89%] Building C object lvgl/CMakeFiles/lvgl_demos.dir/demos/music/assets/img_lv_demo_music_btn_list_play_large.c.o
[ 89%] Building C object lvgl/CMakeFiles/lvgl_demos.dir/demos/music/assets/img_lv_demo_music_btn_loop.c.o
[ 90%] Building C object lvgl/CMakeFiles/lvgl_demos.dir/demos/music/assets/img_lv_demo_music_btn_loop_large.c.o
[ 90%] Building C object lvgl/CMakeFiles/lvgl_demos.dir/demos/music/assets/img_lv_demo_music_btn_next.c.o
[ 90%] Building C object lvgl/CMakeFiles/lvgl_demos.dir/demos/music/assets/img_lv_demo_music_btn_next_large.c.o
[ 90%] Building C object lvgl/CMakeFiles/lvgl_demos.dir/demos/music/assets/img_lv_demo_music_btn_pause.c.o
[ 90%] Building C object lvgl/CMakeFiles/lvgl_demos.dir/demos/music/assets/img_lv_demo_music_btn_pause_large.c.o
[ 91%] Building C object lvgl/CMakeFiles/lvgl_demos.dir/demos/music/assets/img_lv_demo_music_btn_play.c.o
[ 91%] Building C object lvgl/CMakeFiles/lvgl_demos.dir/demos/music/assets/img_lv_demo_music_btn_play_large.c.o
[ 91%] Building C object lvgl/CMakeFiles/lvgl_demos.dir/demos/music/assets/img_lv_demo_music_btn_prev.c.o
[ 91%] Building C object lvgl/CMakeFiles/lvgl_demos.dir/demos/music/assets/img_lv_demo_music_btn_prev_large.c.o
[ 92%] Building C object lvgl/CMakeFiles/lvgl_demos.dir/demos/music/assets/img_lv_demo_music_btn_rnd.c.o
[ 92%] Building C object lvgl/CMakeFiles/lvgl_demos.dir/demos/music/assets/img_lv_demo_music_btn_rnd_large.c.o
[ 92%] Building C object lvgl/CMakeFiles/lvgl_demos.dir/demos/music/assets/img_lv_demo_music_corner_left.c.o
[ 92%] Building C object lvgl/CMakeFiles/lvgl_demos.dir/demos/music/assets/img_lv_demo_music_corner_left_large.c.o
[ 92%] Building C object lvgl/CMakeFiles/lvgl_demos.dir/demos/music/assets/img_lv_demo_music_corner_right.c.o
[ 93%] Building C object lvgl/CMakeFiles/lvgl_demos.dir/demos/music/assets/img_lv_demo_music_corner_right_large.c.o
[ 93%] Building C object lvgl/CMakeFiles/lvgl_demos.dir/demos/music/assets/img_lv_demo_music_cover_1.c.o
[ 93%] Building C object lvgl/CMakeFiles/lvgl_demos.dir/demos/music/assets/img_lv_demo_music_cover_1_large.c.o
[ 93%] Building C object lvgl/CMakeFiles/lvgl_demos.dir/demos/music/assets/img_lv_demo_music_cover_2.c.o
[ 93%] Building C object lvgl/CMakeFiles/lvgl_demos.dir/demos/music/assets/img_lv_demo_music_cover_2_large.c.o
[ 94%] Building C object lvgl/CMakeFiles/lvgl_demos.dir/demos/music/assets/img_lv_demo_music_cover_3.c.o
[ 94%] Building C object lvgl/CMakeFiles/lvgl_demos.dir/demos/music/assets/img_lv_demo_music_cover_3_large.c.o
[ 94%] Building C object lvgl/CMakeFiles/lvgl_demos.dir/demos/music/assets/img_lv_demo_music_icon_1.c.o
[ 94%] Building C object lvgl/CMakeFiles/lvgl_demos.dir/demos/music/assets/img_lv_demo_music_icon_1_large.c.o
[ 95%] Building C object lvgl/CMakeFiles/lvgl_demos.dir/demos/music/assets/img_lv_demo_music_icon_2.c.o
[ 95%] Building C object lvgl/CMakeFiles/lvgl_demos.dir/demos/music/assets/img_lv_demo_music_icon_2_large.c.o
[ 95%] Building C object lvgl/CMakeFiles/lvgl_demos.dir/demos/music/assets/img_lv_demo_music_icon_3.c.o
[ 95%] Building C object lvgl/CMakeFiles/lvgl_demos.dir/demos/music/assets/img_lv_demo_music_icon_3_large.c.o
[ 95%] Building C object lvgl/CMakeFiles/lvgl_demos.dir/demos/music/assets/img_lv_demo_music_icon_4.c.o
[ 96%] Building C object lvgl/CMakeFiles/lvgl_demos.dir/demos/music/assets/img_lv_demo_music_icon_4_large.c.o
[ 96%] Building C object lvgl/CMakeFiles/lvgl_demos.dir/demos/music/assets/img_lv_demo_music_list_border.c.o
[ 96%] Building C object lvgl/CMakeFiles/lvgl_demos.dir/demos/music/assets/img_lv_demo_music_list_border_large.c.o
[ 96%] Building C object lvgl/CMakeFiles/lvgl_demos.dir/demos/music/assets/img_lv_demo_music_logo.c.o
[ 97%] Building C object lvgl/CMakeFiles/lvgl_demos.dir/demos/music/assets/img_lv_demo_music_slider_knob.c.o
[ 97%] Building C object lvgl/CMakeFiles/lvgl_demos.dir/demos/music/assets/img_lv_demo_music_slider_knob_large.c.o
[ 97%] Building C object lvgl/CMakeFiles/lvgl_demos.dir/demos/music/assets/img_lv_demo_music_wave_bottom.c.o
[ 97%] Building C object lvgl/CMakeFiles/lvgl_demos.dir/demos/music/assets/img_lv_demo_music_wave_bottom_large.c.o
[ 97%] Building C object lvgl/CMakeFiles/lvgl_demos.dir/demos/music/assets/img_lv_demo_music_wave_top.c.o
[ 98%] Building C object lvgl/CMakeFiles/lvgl_demos.dir/demos/music/assets/img_lv_demo_music_wave_top_large.c.o
[ 98%] Building C object lvgl/CMakeFiles/lvgl_demos.dir/demos/music/lv_demo_music.c.o
[ 98%] Building C object lvgl/CMakeFiles/lvgl_demos.dir/demos/music/lv_demo_music_list.c.o
[ 98%] Building C object lvgl/CMakeFiles/lvgl_demos.dir/demos/music/lv_demo_music_main.c.o
[ 98%] Building C object lvgl/CMakeFiles/lvgl_demos.dir/demos/stress/lv_demo_stress.c.o
[ 99%] Building C object lvgl/CMakeFiles/lvgl_demos.dir/demos/widgets/assets/img_clothes.c.o
[ 99%] Building C object lvgl/CMakeFiles/lvgl_demos.dir/demos/widgets/assets/img_demo_widgets_avatar.c.o
[ 99%] Building C object lvgl/CMakeFiles/lvgl_demos.dir/demos/widgets/assets/img_lvgl_logo.c.o
[ 99%] Building C object lvgl/CMakeFiles/lvgl_demos.dir/demos/widgets/lv_demo_widgets.c.o
[100%] Linking C static library liblvgl_demos.a
[100%] Built target lvgl_demos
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
wrote update           /Users/matthew/Projects/somnus-waveshare-rotary-dial/docs/screens/update.png (7 distinct colors sampled)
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

PNG comparison against the pre-run backup (before restoring):
```
CHANGED about-wifi-real.png
CHANGED about-wifi-worst.png
CHANGED about.png
CHANGED update-failed.png
CHANGED update-prompt.png
CHANGED update.png
```

## git diff --stat and HEAD

Firmware (~/Projects/somnus-waveshare-rotary-dial), HEAD `edf89a2b714935408c8d3c26d0f9a990aa38479a` (unchanged, no commits):
```
 CHANGELOG.md                                       | 14 +++++++++
 docs/REPORTS.md                                    |  2 ++
 firmware/dial-idf/CMakeLists.txt                   |  2 +-
 .../dial_pad_discovery/dial_pad_discovery.c        | 35 +++++++++++++++++++---
 .../dial_pad_discovery/dial_pad_discovery.h        |  7 +++--
 .../dial-idf/components/dial_somnus/dial_somnus.c  | 10 +++----
 .../dial-idf/components/dial_somnus/dial_somnus.h  | 11 +++++--
 .../dial-idf/components/dial_ui/CMakeLists.txt     |  2 +-
 firmware/dial-idf/components/dial_ui/scr_dial.c    | 20 ++++++++++++-
 .../dial-idf/components/dial_ui/scr_settings.c     | 10 +++++++
 firmware/dial-idf/components/dial_ui/ui_router.h   |  1 +
 firmware/dial-idf/components/dial_ui/ui_screens.c  |  1 +
 .../components/dial_ui/ui_screens_internal.h       |  1 +
 firmware/dial-idf/main/main.c                      | 12 +++++++-
 simulator/CMakeLists.txt                           |  1 +
 simulator/main.c                                   | 33 ++++++++++++++++++++
 16 files changed, 143 insertions(+), 19 deletions(-)
```
`git --no-optional-locks status --short`:
```
 M CHANGELOG.md
 M docs/REPORTS.md
 M firmware/dial-idf/CMakeLists.txt
 M firmware/dial-idf/components/dial_pad_discovery/dial_pad_discovery.c
 M firmware/dial-idf/components/dial_pad_discovery/dial_pad_discovery.h
 M firmware/dial-idf/components/dial_somnus/dial_somnus.c
 M firmware/dial-idf/components/dial_somnus/dial_somnus.h
 M firmware/dial-idf/components/dial_ui/CMakeLists.txt
 M firmware/dial-idf/components/dial_ui/scr_dial.c
 M firmware/dial-idf/components/dial_ui/scr_settings.c
 M firmware/dial-idf/components/dial_ui/ui_router.h
 M firmware/dial-idf/components/dial_ui/ui_screens.c
 M firmware/dial-idf/components/dial_ui/ui_screens_internal.h
 M firmware/dial-idf/main/main.c
 M simulator/CMakeLists.txt
 M simulator/main.c
?? docs/REPORT-local-api-audit.md
?? docs/screens/bed-mode-confirm.png
?? docs/screens/dial-pad-error.png
?? firmware/dial-idf/components/dial_ui/scr_bed_mode_confirm.c
```

SomnusWidget (~/Projects/SomnusWidget), HEAD `5147bb007c628532e8b93a8c54fe07e06fae95b6` (unchanged, no commits):
```
 Sources/BedknobMini/PadState.swift         | 11 ++++++++---
 Sources/BedknobMini/PadStatusFetcher.swift |  6 ++++--
 2 files changed, 12 insertions(+), 5 deletions(-)
```
`git --no-optional-locks status --short`:
```
 M Sources/BedknobMini/PadState.swift
 M Sources/BedknobMini/PadStatusFetcher.swift
```

## Key values

| Value | Figure |
|---|---|
| App binary `build/somnus-dial.bin` | 0x189f90 = 1,613,712 bytes |
| OTA app partition (`partitions.csv` ota_0/ota_1) | 4M = 0x400000 = 4,194,304 bytes |
| Used | 1,613,712 / 4,194,304 = 0.3847 → **38.47 %** (idf.py: "0x276070 bytes (62%) free") |
| Version as compiled | `1.0.5-beta.1` (`build/project_description.json` `"project_version": "1.0.5-beta.1"`; `strings build/somnus-dial.bin` → `1.0.5-beta.1`) |

## Suggested commit messages

SomnusWidget:
```
fix: show --°F when the pad's current_t is null (audit M1); correct error-field comment (M7)

current_t is number|null in the Local API (null before the first sensor
reading). It was a non-optional Double, so a null failed the whole poll and
on/off and target were lost too. It is now Double?, and formattedTemp shows
"--°F" for nil. The error decoder keeps its string branch, now documented
as defensive only (the spec says bool).
```

Firmware: the house pattern is a code commit followed by a release commit that changes only `CMakeLists.txt` and `CHANGELOG.md`, then a docs commit:
```
fix: local API audit fixes - Dual Sides confirmation, Pad error caption, discovery on the configured port

- Settings > Bed Mode: switching to Dual Sides opens a confirmation sheet
  (scr_bed_mode_confirm.c, the update-prompt sheet's pattern); Confirm
  saves, Cancel keeps One Bed (audit M2)
- dial face: small "Pad error" caption while /api/state reports
  error: true; the transition is logged once (M5, error flag only)
- discovery probes the configured URL's port, 8080 only if it has none,
  and persists the port that matched (M3)
- comments: error body format not specified (M6); spec citation
  v0.1.0 Beta, single-side example bodies (M9)
- simulator: dial-pad-error and bed-mode-confirm scenarios + PNGs
```
```
release: somnus-v1.0.5-beta.1 — Dual Sides confirmation, Pad error note, discovery on your pad's port
```
```
docs: local API audit and audit-fixes reports, with their REPORTS.md lines
```
Tag for the firmware beta: **`somnus-v1.0.5-beta.1`** (release.yml requires the tag to equal `somnus-v` + PROJECT_VER).

## Deviations

- **B1 used a new screen, not Settings' in-row confirm.** The row confirm ("Tap again to confirm", tap twice within 3 s) has no room for the explanation and no Cancel. The sheet copies `scr_update_prompt.c` instead, so it needed a new screen ID, a new file and the two nav_policy list entries in `main.c`.
- **Mixed capitalization on adjacent screens.** The Settings row still reads "Bed Mode" with the values "One Bed"/"Dual Sides". These are existing labels, deliberately matched to the Somnus app (`scr_settings.c` comment), and they also appear in `settings-pad.png` and the CHANGELOG. The new sheet uses sentence case per the rule, so its title is "Dual sides?". The existing labels were left alone to keep the change scoped. Changing them would change `settings-pad.png` and would no longer match the Somnus app's wording. Matthew's call.
- **"Pad error" shares the "Update available" slot and wins it.** While the pad reports an error, the face's "Update available" note is hidden. Menu › Update still shows it. This keeps the face to one small caption.
- **Version-bearing screenshots were not regenerated.** The 1.0.4 bump touched only `CMakeLists.txt` and `CHANGELOG.md`. The six version PNGs were regenerated later, in the docs-sync step (`511066f`). Doing the same here, they were restored to their committed bytes, and the next docs sync will need to regenerate them.
- **Extra check not asked for:** a throwaway port-parse check for B3, run outside the repo.
- Otherwise none.

## Not verifiable without hardware

- The "Pad error" caption against a real `"error": true` from the pad: what triggers the flag, whether the pad still accepts writes while it is set, and the once-per-transition log lines on serial.
- `current_t: null` from the real pad (e.g. right after pad power-up) reaching Bedknob Mini. The decode path is proven only with sample bodies.
- The Dual Sides confirmation on the bench dial: touch targets, whether the 400 ms guard catches a real double-tap, that Confirm applies live via `CMD_PAD_SETTINGS_CHANGED` (the face shows RIGHT SIDE/LEFT SIDE and the side swipe appears), and that standby or a poll arriving while the sheet is up leaves the mode at One Bed.
- Discovery on a pad set to a non-8080 port, including whether the persisted `http://<ip>:<port>` reconnects. The bench pad is on 8080.
- The sheet and caption on the real panel: colours, the warning tint's contrast at 40 % at night, and legibility of the 14 px body text.
