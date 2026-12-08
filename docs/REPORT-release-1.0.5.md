# Report: somnus-v1.0.5 release prep (beta.1 to stable)

Date: 2026-12-08

**Verdict: READY TO TAG.** All four gates pass. `PROJECT_VER` and the CHANGELOG section now say 1.0.5. The build reports `App version: 1.0.5`, and the host test passes. Nothing is committed, tagged or pushed.

## Gate check

| # | Check | Result |
|---|---|---|
| 1 | `git --no-optional-locks status` | **PASS**: on branch `main`, up to date with `somnus/main`, "nothing to commit, working tree clean" |
| 2 | `git tag --list "somnus-v*" --sort=-v:refname` | **PASS**: the newest tag is `somnus-v1.0.5-beta.1`. There is no `somnus-v1.0.5` tag and no beta.2 or later. (In this sort, `1.0.4-beta.2` comes above `1.0.4`. That is how `v:refname` orders tags and does not affect this check.) |
| 3 | HEAD vs `somnus-v1.0.5-beta.1` | **PASS**: both are `c5af959043ee07e74d393d2256233656deadd185`, and `git log --oneline somnus-v1.0.5-beta.1..HEAD` is empty. The tag is on the docs commit `c5af959`, one commit after the release commit `91c9ef1`. |
| 4 | Release workflow for `somnus-v1.0.5-beta.1` | **PASS**: gh is available. The `release` run `46754437066` (push, headBranch `somnus-v1.0.5-beta.1`, headSha `c5af959`) concluded **success**: https://github.com/matthewclaude/bedknob-for-somnus/actions/runs/46754437066 |

## Key values

### Version string at each location

| File:line | Old | New |
|---|---|---|
| `firmware/dial-idf/CMakeLists.txt:21` | `set(PROJECT_VER "1.0.5-beta.1")` | `set(PROJECT_VER "1.0.5")` |
| `CHANGELOG.md:25` | `## 1.0.5-beta.1 — 2026-12-01 (beta)` | `## 1.0.5 — 2026-12-08` |

I searched the whole tree (`git grep "1\.0\.5-beta\.1"`, leaving out the report files). These two lines are the only places the version is set. The other places I checked had nothing to change:

- `web-flasher/manifest.json` and `web-flasher/manifest-beta.json` use the channel words `"version": "latest"` and `"version": "beta"`. They contain no number.
- `web-flasher/index.html` reads the latest version at run time (`#latest-version`). It has no fixed version string.
- `README.md:5` says ``Current release `somnus-v1.0.4`.`` It never said 1.0.5-beta.1, so the task's rule (change 1.0.5-beta.1 to 1.0.5) does not cover it, and I left it. Last time the README was updated in a docs commit after the tag (`511066f`, after `somnus-v1.0.4`). See "Follow-ups" below.

### CHANGELOG section

I renamed the heading and dropped "(beta)". I added the same opening line that the 1.0.4 stable section has ("This release brings everything from the 1.0.5 beta to dials on stable updates."). The three entries are word-for-word the same. I ran the release workflow's `awk` extraction locally on the edited file with `VER=1.0.5`. It returns this body:

```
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
```

### App size against the 4 MB partition

`somnus-dial.bin` is 0x189f90 bytes (1,613,712). The smallest app partition (`ota_0` / `ota_1`, 4M in `partitions.csv`) is 0x400000 bytes. That leaves 0x276070 bytes free (62%). The merged image `somnus-dial-merged.bin` is 0x1a9f90 bytes (1,744,784).

### Built app version

- `esptool image-info build/somnus-dial.bin`: `App version: 1.0.5`, ESP-IDF v6.0 (the same IDF version that CI pins)
- `build/project_description.json`: `"project_version": "1.0.5"`
- `strings build/somnus-dial.bin`: the version string is `1.0.5`, and `1.0.5-beta` appears 0 times

### OTA ordering (read from the code; not tested on a device)

`dial_ota.c:154 is_newer()` compares major.minor.patch first. When those are equal, a non-beta version counts as newer than a beta (`if (a_beta != b_beta) return !a_beta;`). So a dial on 1.0.5-beta.1 treats 1.0.5 as an update. A dial on 1.0.4 stable compares 1.0.5 with 1.0.4 on the patch number and also sees it as an update.

## Build and test commands

The release workflow (`.github/workflows/release.yml`) runs `idf.py build && cd build && python -m esptool --chip esp32s3 merge-bin -o somnus-dial-merged.bin @flash_args` on ESP-IDF v6.0, target esp32s3. I ran the same two steps locally after `source ~/esp/esp-idf/export.sh`. `ci.yml` only runs the build. Neither workflow runs a unit test. The repo's one host test is `firmware/dial-idf/test/test_dial_rel.c`. I ran it with the command in `test/README.md`, with the output path moved to the session scratchpad.

## Raw build output (`idf.py --version; idf.py build`, unfiltered)

```
ESP-IDF v6.0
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
-- App "somnus-dial" version: 1.0.5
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
-- Configuring done (8.9s)
-- Generating done (1.4s)
-- Build files have been written to: /Users/matthew/Projects/somnus-waveshare-rotary-dial/firmware/dial-idf/build
[  0%] Built target memory_ld_in_preprocess
[  0%] Built target partition_table_bin
[  0%] Built target blank_ota_data
[  0%] Built target _project_elf_src
[  0%] Built target sections_ld_in_preprocess
[  0%] Performing build step for 'bootloader'
[  1%] Built target __idf_esp_https_ota
[  1%] Built target __idf_esp_http_server
[  2%] Built target bootloader_ld_in_preprocess
[  2%] Built target _project_elf_src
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
[ 18%] Built target __idf_esp_psram
[100%] Built target bootloader_check_size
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
[ 55%] Built target __idf_esp_hal_cam
[ 56%] Built target __idf_esp_driver_gptimer
[ 56%] Built target __idf_esp_hal_ledc
[ 56%] Built target __idf_esp_hal_mcpwm
[ 56%] Built target __idf_esp_hal_pcnt
[ 56%] Built target __idf_esp_hal_rmt
[ 56%] Built target __idf_esp_hal_twai
[ 56%] Built target __idf_esp_driver_i2c
[ 56%] Built target __idf_esp_driver_spi
[ 57%] Built target __idf_unity
[ 58%] Built target __idf_sdmmc
[ 59%] Built target __idf_console
[ 59%] Built target __idf_esp_driver_touch_sens
[ 59%] Built target __idf_protobuf-c
[ 59%] Built target __idf_esp_driver_sdm
[ 60%] Built target __idf_esp_hid
[ 60%] Built target __idf_esp_driver_tsens
[ 60%] Built target __idf_esp_hal_lcd
[ 60%] Built target __idf_esp_https_server
[ 61%] Built target __idf_wear_levelling
[ 61%] Built target __idf_perfmon
[ 61%] Built target __idf_rt
[ 62%] Built target __idf_spiffs
[ 63%] Built target __idf_espressif__cjson
[ 63%] Built target __idf_dial_state
[ 63%] Built target __idf_dial_knob
[ 63%] Built target __idf_cmock
[ 63%] Built target __idf_dial_time
[ 63%] Built target __idf_driver
[ 64%] Built target __idf_esp_driver_cam
[ 64%] Built target __idf_esp_driver_ledc
[ 64%] Built target __idf_esp_driver_pcnt
[ 65%] Built target __idf_esp_driver_mcpwm
[ 66%] Built target __idf_esp_driver_rmt
[ 66%] Built target __idf_esp_driver_sd_intf
[ 66%] Built target __idf_esp_driver_twai
[ 67%] Built target __idf_esp_eth
[ 67%] Built target __idf_esp_driver_sdspi
[ 68%] Built target __idf_esp_lcd
[ 68%] Built target __idf_dial_somnus
[ 68%] Built target __idf_dial_net
[ 68%] Built target __idf_dial_ota
[ 69%] Built target __idf_protocomm
[ 69%] Built target __idf_esp_driver_sdmmc
[ 69%] Built target __idf_espressif__esp_lcd_sh8601
[ 70%] Built target __idf_dial_pad_discovery
[ 71%] Built target __idf_esp_local_ctrl
[ 71%] Built target __idf_fatfs
[ 96%] Built target __idf_lvgl__lvgl
[ 96%] Built target __idf_dial_display
[ 96%] Built target __idf_lcd_bl_pwm_bsp
[ 96%] Built target __idf_lcd_touch_bsp
[ 96%] Built target __idf_i2c_bsp
[ 96%] Built target __idf_dial_haptics
[ 96%] Built target __idf_dial_power
[100%] Built target __idf_dial_ui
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
exit=0
```

## Raw merge-bin output (same step as release.yml, unfiltered)

```
esptool --chip esp32s3 merge-bin -o somnus-dial-merged.bin --flash-mode dio --flash-freq 80m --flash-size 16MB 0x0 bootloader/bootloader.bin 0x8000 partition_table/partition-table.bin 0x19000 ota_data_initial.bin 0x20000 somnus-dial.bin
esptool v5.3.1
SHA digest in image updated.
Wrote 0x1a9f90 bytes to file 'somnus-dial-merged.bin', ready to flash to offset 0x0.
exit=0
```

## Raw host test output (`cc -I components/dial_state -Wall -o <scratch>/test_dial_rel test/test_dial_rel.c -lm && <scratch>/test_dial_rel`)

```
all relative-scale table assertions passed
exit=0
```

## Raw version check output

```
1:1.0.5
--
0
--
4:    "project_version":    "1.0.5",
Image version: 1
Project name: somnus-dial
App version: 1.0.5
Compile time: Dec  8 2026 10:55:21
ESP-IDF: v6.0
Secure version: 0
```

## git diff --stat

There is no new commit yet. HEAD is still `c5af959043ee07e74d393d2256233656deadd185`, the commit `somnus-v1.0.5-beta.1` points to. The diff below is uncommitted working-tree changes. This report file is untracked, so it does not appear in it.

```
 CHANGELOG.md                     | 5 ++++-
 docs/REPORTS.md                  | 1 +
 firmware/dial-idf/CMakeLists.txt | 2 +-
 3 files changed, 6 insertions(+), 2 deletions(-)
```

## Deviations from this task

1. **`docs/REPORTS.md` gained one line**, for this report. The project's standing rule is that every new REPORT file gets an index line in the same change. It is documentation only and is the third file in the diff stat above. Remove it before committing if you want the release commit to touch only `CHANGELOG.md` and `CMakeLists.txt`, as `14e9900` (1.0.4) did.

Beyond that, none.

## Follow-ups (outside this task)

- **The `## 1.0.5-beta.1` heading no longer exists.** The task said to turn that section into the stable one, and I did. The 1.0.4 release did it differently: it added a new stable section and kept the beta sections below it (`REPORT-changelog-1.0.4.md`). This does not affect what has already been published. The beta.1 GitHub Release body was set when it was published. If you want to keep the beta history the way 1.0.4 did, re-add the beta heading and its entries under the 1.0.5 section before committing.
- **Docs sync after the tag**, following `511066f` for 1.0.4: README line 5 (`somnus-v1.0.4`), spec Status lines that name 1.0.5-beta.1, and the version PNGs in `docs/screens` that the simulator builds from `PROJECT_VER`. None of these are version settings, and changing the screens falls outside a version-strings-and-changelog change.

## Not verifiable without hardware

- A real dial picking up the update over the air: a stable-channel dial on 1.0.4, and a beta-channel dial on 1.0.5-beta.1, both moving to 1.0.5 once the release is published.
- Installing from the web flasher (`firmware/latest/somnus-dial-merged.bin` on gh-pages, which the stable deploy-pages job writes) onto a board.
