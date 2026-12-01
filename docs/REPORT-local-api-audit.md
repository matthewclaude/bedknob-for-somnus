# Local API audit: Bedknob firmware and Bedknob Mini against Somnus Local API v0.1.0 Beta

Date: 2026-12-01. Read-only audit. Spec: Somnus Pad Local HTTP API v0.1.0 Beta (OpenAPI 3.0.3),
https://somnuslab.com/docs/local-api, as restated in the task block (read 2026-12-01). The page
itself was not fetched for this audit.

## Verdict

**MISMATCHES FOUND.** One will break: the Mac app cannot decode `current_t: null`. One is
conditional: the firmware sends side1-only POSTs if Bed Mode is set to Dual Sides on a
single-zone pad, and the bench has already seen this happen. The rest are cosmetic or unused
spec features.

## Gate check

| Rule | Status |
|---|---|
| Read-only; no file edited, created or deleted except this report | Confirmed. One temporary grep capture was written to the session scratchpad, outside both repos. |
| No git write commands; git state via `git --no-optional-locks` only | Confirmed. Only `status`, `diff --stat` and `rev-parse HEAD` were run. |
| No contact with the pad or any network device; no curl to 192.168.x.x | Confirmed. No network command was run. Evidence of real-pad behaviour comes from existing `bench-logs/` and `docs/` files. |
| No build, no flash | Confirmed. |
| Grep both repos for every endpoint string, port and JSON key | Done. See "Raw grep output". |

## Inventory of pad calls

The firmware makes all its pad calls through `dial_somnus.c`, plus one GET probe in the
subnet-discovery scanner. The Mac app makes one call. `tools/dial_display_audit.py` is a
GET-only bench tool, so it is outside the shipped clients, but it is listed for completeness.

| # | Client | Call | Code |
|---|---|---|---|
| F1 | Firmware | GET /api/state (poll and connect probe) | `firmware/dial-idf/components/dial_somnus/dial_somnus.c:178-205`, called from `main/main.c:699` (poll) and `dial_somnus.c:141-148` (connect probe) |
| F2 | Firmware | POST /api/power | `dial_somnus.c:255-258` via `post_side_field` `:207-248`, called from `main/main.c:1161` |
| F3 | Firmware | POST /api/target_t | `dial_somnus.c:250-253` via `post_side_field`, called from `main/main.c:1172` |
| F4 | Firmware | GET /api/state (subnet discovery probe) | `firmware/dial-idf/components/dial_pad_discovery/dial_pad_discovery.c:285-312` (probe_one), validation `:242-258` |
| M1 | Mac app | GET /api/state (45 s poll) | `Sources/BedknobMini/PadStatusFetcher.swift:94-112`, model `Sources/BedknobMini/PadState.swift:4-48` |
| T1 | Bench tool | GET /api/state (1 Hz) | `tools/dial_display_audit.py:52,111-115` |

The Mac app never POSTs. Neither client calls any endpoint other than these three.

## Comparison per call

### 1. Path, method, port

| Item | Code | What the code does | Spec | Status |
|---|---|---|---|---|
| F1–F3 base URL | `dial_somnus.c:91`, `dial_somnus.h:53`, `dial_state.h:372`, `scr_pad_address.c:9-22,110` | Full base URL `http://host[:port]` set by the user in Settings › Pad Address and stored in NVS. The compiled fallback is `http://192.168.1.100:8080`. Any port the user types is used as given. | Default 8080, configurable | match |
| F1 | `dial_somnus.c:181` | `GET /api/state` | same | match |
| F2 | `dial_somnus.c:257` | `POST /api/power`, `Content-Type: application/json` (`:108`) | same | match |
| F3 | `dial_somnus.c:252` | `POST /api/target_t`, same header | same | match |
| F2/F3 headers | `dial_somnus.c:107-110` | Only Content-Type on POSTs, nothing on GET. No auth. | Same | match |
| F4 port | `dial_pad_discovery.c:21,229-232,288-290` | Probes only `:8080` (`PROBE_PORT`). A hit is persisted as `http://<ip>:8080`, and the user's configured port is ignored. | Port is configurable. The spec documents no discovery. | **mismatch** (low; see M3) |
| M1 | `PadStatusFetcher.swift:49-60` | `padAddress` user default. A bare host gets `:8080`; `host:port` is used as given. The fallback is `http://192.168.1.100:8080/api/state`. | Default 8080, configurable | match |
| M1 method | `PadStatusFetcher.swift:95` | `GET`, 8 s timeout | same | match |
| Timeouts | `dial_somnus.c:13` (5 s), discovery 300/600 ms (`dial_pad_discovery.c:26-28`), Mac 8 s | — | Not in spec | not in spec |

### 2. Request bodies

| Item | Code | What the code does | Spec | Status |
|---|---|---|---|---|
| Body shape | `dial_somnus.c:227-232` | Always exactly one side per POST: `{"sideN":{"<field>":<value>}}`. A burst that touches both zones sends two separate POSTs (`main.c:1159-1176`). Firmware never sends a combined side0+side1 body. | At least one side; is_on/target_t required within a side | match |
| /api/power field | `dial_somnus.c:257` | `is_on` as a JSON bool (`cJSON_CreateBool`). Bench: `{"side0":{"is_on":true}}`. | `is_on: bool` | match |
| /api/target_t field | `dial_somnus.c:252`, `main.c:1171` | `target_t` from `cJSON_CreateNumber(int_dc / 10.0)`. cJSON prints whole values as integers: the bench logs show `{"side0":{"target_t":19}}` and `{"side0":{"target_t":20.3}}` (`bench-logs/1.0.2-standby-cadence.log:40`). | `target_t: float` | match in practice. JSON has no int/float split, and the pad has accepted integer-formatted bodies on the bench for months. Whether a strict parser would 400 on `19` is noted under Not verifiable. |
| Side1 in single-zone | `dial_somnus.c:217-225` | With the zone mode set to single (One Bed, the default `dial_somnus.h:57`), every side1 write is dropped before a body is built and returns true. No side1 key is ever sent to `/api/power` or `/api/target_t`. | Single-zone: send ONLY side0 | match while the setting is correct |
| How the mode is known | `dial_somnus.h:22-39`, `scr_settings.c:391-402`, `main.c:958,1081` | Not detected; the API has no field for it. The user sets Settings › Bed Mode ("One Bed"/"Dual Sides"). The setting is stored in NVS and applied live via `CMD_PAD_SETTINGS_CHANGED`. In Dual Sides the dial offers a side1 face and posts side1-only bodies. | The spec gives no mode field and no detection | **risk** (see M2). Bench evidence: `bench-logs/2026-09-30-sidepick-attach5.log:96-114` shows Dual Sides set against a single-zone pad. `POST /api/power {"side1":{"is_on":true}}` was followed by side A on=1 as well, so the pad mirrored the side1 write to both sides (`docs/REPORT-sidepick-bench.md:33`). |
| Mac app | — | No POSTs | — | n/a |

### 3. Response parsing

| Field | Firmware (F1, `dial_somnus.c:150-205`) | Mac app (M1, `PadState.swift`) | Spec | Status |
|---|---|---|---|---|
| `side0`, `side1` | Both required. A non-object fails the whole poll ("malformed /api/state body", `:200`). In single-zone mode side1 is read but not offered as a face (`main.c:707-709`). | Both required, non-optional (`PadState.swift:45-46`). Only side0 is displayed. | Always present | match |
| `is_on` | `cJSON_IsTrue`, so a missing or non-bool value reads as off without failing (`:161`) | `Bool`, required | bool, required | match (firmware lenient on a malformed body: cosmetic, M8) |
| `target_t` | Number required to update. Missing keeps the last-known value (`:162`). Rounded to 0.1 °C into `temp_dc` (`main.c:719`). | `Double`, required. Shown as °F in the dropdown (`BedknobMiniApp.swift:38`). | number | match |
| `current_t` | Non-number (null, missing) gives `has_current=false` (`:165-174`), then `actual_c=-1` (`main.c:720`). The UI shows "WATER --" (`scr_dial.c:618`) and the zone kind shows holding (`ui_screens_internal.h:52`). | **`let current_t: Double` (non-optional, `PadState.swift:7`).** A `null` makes `JSONDecoder` throw, the whole poll fails, and the app shows "…" and then stale. It never shows on/off or target until the pad has a reading. | `number \| null` ("null before first sensor reading") | firmware match. **Mac mismatch (M1)** |
| `is_wl_low` | Parsed into `water_low` (`:159,163`), copied into app state (`main.c:721`), logged as " LOW-WATER" (`main.c:729`). **Not rendered anywhere in `dial_ui`.** | Not decoded (ignored) | bool | parsed but unused (firmware); unused (Mac) (M5) |
| `error` | `cJSON_IsTrue` into `system_error` (`:195-196`), copied into `app_state_t.system_error` (`main.c:497,723`). **Not rendered anywhere in `dial_ui`.** | Decoded as bool *or* string (`PadState.swift:12-41`). `true` shows "!" in the menu bar and the dropdown shows "Unknown error". | bool (fatal error flag) | firmware: parsed, unused (M5). Mac: match; the string branch is an extra tolerance not in the spec (cosmetic, M7). |
| HTTP 400/500 | Any non-2xx sets "pad returned HTTP %d" and returns false (`dial_somnus.c:123-132`). The body is discarded. For a POST the zone state is not committed (`main.c:1161,1172`), so the next poll reconciles. For a poll, PH_DEGRADED after 3 consecutive failures (`main.c:1413-1418`). | Non-2xx calls `markStale()`, which goes stale after 120 s without success (`PadStatusFetcher.swift:100-103,114-120`) | 400 missing/wrong field, 500 internal | match. The spec as restated gives no error-body schema; the firmware comment at `dial_somnus.c:124-125` assumes `{"error":"..."}` (not in spec, M6). |
| Transport error | "Is the pad's Local API enabled?" hint (`:116-122`) | stale | — | not in spec |

### 4. Re-poll after POST

| Client | Code | What the code does | Spec | Status |
|---|---|---|---|---|
| Firmware | `dial_somnus.c:243-247`, `main.c:1185-1187`, `main.c:61,70-71,1399-1401` | The POST response body is freed unread. After a write burst the worker sets `last_poll_us=0` and `poll_confirms=3`. Then it waits for the knob to settle (`KNOB_SETTLE_US`), GETs once, and GETs 3 more times at 2 s spacing, before returning to the 10 s idle (5 min in STANDBY) cadence. | Both POSTs return 200 with the full updated state | **unused** (M4). The first confirming GET duplicates what the POST response already said. The 2 s follow-ups still have a reason: they catch the pad acting on the change, and `current_t` evolving. |
| Mac app | — | No POSTs; plain 45 s poll | — | n/a |

### 5. Temperature

| Item | Code | What the code does | Spec | Status |
|---|---|---|---|---|
| Units | `dial_state.h:52-71` | Canonical unit is tenths of °C. °F is display only. The wire value is always °C. | °C | match |
| Mac units | `PadStatusFetcher.swift:82-85` | Reads °C and displays whole °F | °C | match |
| Absolute rails | `main.c:1088-1097`, `dial_state.h:428-440` | `temp_range = {120, 420}`, so the knob and drag clamp to 12.0–42.0 °C in whole-degree detents. 42.3 is deliberately never sent. The pad's 42.3 seed was removed after a hardware finding (2026-09-05). | min 12, max 42.3, device clamps | match (a strict subset of the device range; the firmware never relies on device clamping) |
| Client-side clamp | `dial_somnus.h:114-117` | `dial_somnus_set_temp` does not re-clamp. The callers' rails keep values in range. | Device clamps | match |
| Off-grid reads | `main.c:719` | The pad value is rounded to 0.1 °C. Bench bodies like `20.3` and `42.3` (from `docs/`/`bench-logs/` sessions with off-grid pad values) show the dial steps relative to whatever the pad holds. | — | match |
| Relative scale | `dial_state.h:125-170` (`DIAL_REL_MIN/MAX` ±15, `DIAL_REL_ZERO_DC 270`, `dial_rel_to_dc` = `270 + 10*level`), `docs/SPEC-somnus-relative-scale.md` | Levels −15…+15, 1.0 °C per level, level 0 = 27.0 °C. Rails 12.0/42.0 °C. This is purely a client-side mapping; the wire carries absolute °C. | **Not in the official docs.** The spec has only absolute `target_t`. The scale was derived from three Somnus-app measurements on 2026-09-01. | not in spec |

### 6. Spec features the code does not use

| Spec feature | Used? | Could it remove a workaround? |
|---|---|---|
| POST responses carry full updated state | No (firmware discards it) | Yes, partly. The first confirming GET after each burst could be replaced by committing the POST response, which saves one round trip per write and shows confirmed state sooner. See M4. |
| Combined `{"side0":…,"side1":…}` body in dual-zone mode | No (two POSTs) | Minor. In Dual Sides a two-zone burst could be one request. It is not worth it: it adds a body-builder path, and the spec warns against side1 in single-zone mode anyway. |
| Single-zone: device mirrors side0 to side1 | Relied on implicitly (read side1, never write it) | No. The firmware's guard is the right shape. |
| `is_wl_low`, `error` | Parsed (firmware) / partly (Mac) but not shown on the dial | They don't remove a workaround, but they are free user-visible value. See M5. |
| Configurable port | Firmware and Mac honour a typed port. Discovery ignores it. | — |
| Discovery | Not in spec; the firmware sweeps the subnet itself | No spec feature replaces the scanner |

## Mismatches ranked by risk

### Could break or misbehave

**M1: Mac app fails every poll while `current_t` is null.** `PadState.swift:7` declares
`current_t: Double`. The spec says `current_t` is `null` before the first sensor reading (e.g.
fresh power-up). `JSONDecoder` then throws, `fetchOnce` goes to `markStale()`
(`PadStatusFetcher.swift:109-111`), and the menu bar shows "…" or stale. On/off and target are
also lost even though they are valid in the same response.
*Suggested fix (not applied):* make it `let current_t: Double?`. In `displayText` and the
dropdown, show "On" or "—°F" when it is nil instead of passing it to `formattedTemp`.

**M2: Firmware posts side1-only bodies whenever Bed Mode = Dual Sides, with no check that the pad
is dual-zone.** `dial_somnus.c:217` guards side1 only on the user's setting. If the setting is
wrong (Dual Sides on a One Bed pad), the dial sends exactly what the spec calls undefined:
`{"side1":{"is_on":…}}` to `/api/power` and `{"side1":{"target_t":…}}` to `/api/target_t`. This
has been observed: `bench-logs/2026-09-30-sidepick-attach5.log:102-114`. A side1 power-on on a
single-zone pad turned both sides on through mirroring. The default (One Bed) is the safe
direction, and the "BOTH SIDES" vs "LEFT/RIGHT SIDE" label (`scr_dial.c:588-596`) exists to make a
wrong setting visible. But nothing prevents or warns about the write.
*Suggested fix (not applied), cheapest first:* (a) a confirmation when switching Bed Mode to Dual
Sides that says it must match the Somnus app's setting; (b) a heuristic warning, e.g. after any
side1 write, if the next poll shows side0 changed identically, flag the dual-mode setting as
suspect; (c) ask Somnus for a zone-mode field in `/api/state`.

### Unknown / low

**M3: Discovery scans only port 8080 and persists `:8080`.**
`dial_pad_discovery.c:21,229-232,487`. The spec makes the port configurable. A pad on a
non-default port can never be found by the scan: the result is a wasted scan every 5 minutes
while disconnected, not wrong behaviour. If such a pad changes IP, the user must re-enter the
address by hand.
*Suggested fix (not applied):* probe the port parsed from `failed_url` (the user's last
configured URL), falling back to 8080 only when that has no port. Persist the port that matched.

### Cosmetic / efficiency

**M4: POST response bodies are discarded and an extra GET follows.** `dial_somnus.c:244-246`,
`main.c:1185-1187`. This is not incorrect; it only spends one extra request per write.
*Suggested fix (not applied):* parse the POST 200 body with the same `parse_side` path and commit
it as a snapshot. Keep the confirm GETs at 2 s for the pad acting on the change, but drop the
immediate one.

**M5: `error` and `is_wl_low` are parsed but never shown on the dial; the Mac app ignores
`is_wl_low`.** Firmware: `main.c:497,721,723` store them, but `dial_ui` has no reader. Mac:
`PadSideState` has no `is_wl_low`.
*Suggested fix (not applied):* a low-water badge on the dial face and in the Mac dropdown. On the
dial, a fatal-error state (e.g. reuse the degraded screen with "Pad reports an error").

**M6: The firmware comment assumes an `ErrorResponse` body schema not in the published spec.**
`dial_somnus.c:124-125` says 400/500 carry `{"error":"..."}`. The v0.1.0 docs as restated define
only the status codes. The code doesn't depend on it (the body is discarded), so this is
comment-only.
*Suggested fix:* reword the comment to "body format not specified".

**M7: The Mac app accepts `error` as a string.** `PadState.swift:10-27`. The spec says bool. This
is a harmless superset, but the doc comment ("dynamically typed: false … or a message string")
contradicts the published spec.
*Suggested fix:* keep the tolerant decoder and correct the comment to cite the spec's bool, with
the string branch noted as defensive.

**M8: The firmware treats a missing `is_on` as off and a missing `target_t` as unchanged, rather
than malformed.** `dial_somnus.c:161-162`. The spec makes both always present, so this only
matters for a non-conforming body. Discovery (`dial_pad_discovery.c:242-247`) is stricter than
the live parser.
*Suggested fix:* fail `parse_side` when `is_on` is not a bool or `target_t` is not a number, to
match discovery's validation.

**M9: The spec citation in the firmware header is out of date.** `dial_somnus.h:7` cites
"local_api-2.yml spec, v0.2.0". The published docs read on 2026-12-01 are v0.1.0 Beta.
`dial_somnus.h:15-16` also illustrates bodies with both sides, which the firmware never sends.
*Suggested fix:* cite https://somnuslab.com/docs/local-api v0.1.0 Beta. Show single-side example
bodies and note that side1 is never sent in One Bed.

**Not a mismatch, noted:** the relative scale (−15…+15, 1.0 °C/level, 0 = 27.0 °C) is not in the
official docs. It is a client-side convention derived from Somnus-app measurements
(`docs/SPEC-somnus-relative-scale.md`) and could drift if Somnus changes the app's scale.

## Raw grep output used to find pad calls

Pattern (extended regex): `/api/|8080|is_on|is_wl_low|target_t|current_t|"side0"|"side1"|side0|side1|"error"`.
Firmware repo excludes `.git build .cache managed_components docs bench-logs *.md *.png`. Mac repo
excludes `.git .build "Bedknob Mini.app" docs *.md`. Function-name greps for call sites
(`dial_somnus_*`, `dial_pad_discovery_*`, `system_error`, `water_low`) were run separately; their
hits are cited inline above.

```
### firmware repo (excluding docs/, build/, .cache/, managed_components/, *.md, *.png)
firmware/dial-idf/components/dial_state/dial_state.h:55: * wire unit IS Celsius (target_t/current_t, local_api spec) and the
firmware/dial-idf/components/dial_state/dial_state.h:65: * target_t with no snapping, so there was no floor catching that drift.
firmware/dial-idf/components/dial_state/dial_state.h:311: * in place of the Orion zone_state_t above/before it — the pad's /api/state
firmware/dial-idf/components/dial_state/dial_state.h:335:    bool  water_low;    // somnus_side_state_t.water_low (spec field is_wl_low)
firmware/dial-idf/components/dial_state/dial_state.h:372:#define DIAL_PAD_DEFAULT_BASE_URL "http://192.168.1.100:8080"
firmware/dial-idf/components/dial_state/dial_state.h:1021:// above/before it: the pad's whole write surface is POST /api/power and
firmware/dial-idf/components/dial_state/dial_state.h:1022:// POST /api/target_t (dial_somnus_set_power/dial_somnus_set_temp), so
firmware/dial-idf/components/dial_ui/scr_dial.c:590:    // setting visible. Single-zone silently skips every side1 write, so a
firmware/dial-idf/components/dial_pad_discovery/dial_pad_discovery.c:21:#define PROBE_PORT           8080
firmware/dial-idf/components/dial_pad_discovery/dial_pad_discovery.c:34:#define PROBE_RESP_BUF       1024   // the pad's /api/state body is small
firmware/dial-idf/components/dial_pad_discovery/dial_pad_discovery.c:41: * 254 hosts have nothing on :8080), and every failed esp_http_client_perform
firmware/dial-idf/components/dial_pad_discovery/dial_pad_discovery.c:237: * hold GET /api/state to: side0 and side1 present, each with is_on (bool)
firmware/dial-idf/components/dial_pad_discovery/dial_pad_discovery.c:238: * and target_t (number). Not calling that function directly -- it reads/
firmware/dial-idf/components/dial_pad_discovery/dial_pad_discovery.c:245:    const cJSON *is_on  = cJSON_GetObjectItemCaseSensitive(obj, "is_on");
firmware/dial-idf/components/dial_pad_discovery/dial_pad_discovery.c:246:    const cJSON *target = cJSON_GetObjectItemCaseSensitive(obj, "target_t");
firmware/dial-idf/components/dial_pad_discovery/dial_pad_discovery.c:247:    return is_on && (cJSON_IsTrue(is_on) || cJSON_IsFalse(is_on)) && cJSON_IsNumber(target);
firmware/dial-idf/components/dial_pad_discovery/dial_pad_discovery.c:254:    bool ok = validate_side(cJSON_GetObjectItemCaseSensitive(root, "side0")) &&
firmware/dial-idf/components/dial_pad_discovery/dial_pad_discovery.c:255:              validate_side(cJSON_GetObjectItemCaseSensitive(root, "side1"));
firmware/dial-idf/components/dial_pad_discovery/dial_pad_discovery.c:288:    snprintf(url, sizeof(url), "http://%u.%u.%u.%u:%d/api/state",
firmware/dial-idf/components/dial_somnus/dial_somnus.h:12: * JSON REST API on the local network (default 192.168.1.100:8080):
firmware/dial-idf/components/dial_somnus/dial_somnus.h:14: *   GET  /api/state      -> current state for both sides
firmware/dial-idf/components/dial_somnus/dial_somnus.h:15: *   POST /api/power      -> {"side0": {"is_on": true}, "side1": {...}}
firmware/dial-idf/components/dial_somnus/dial_somnus.h:16: *   POST /api/target_t   -> {"side0": {"target_t": 20.0}, "side1": {...}}
firmware/dial-idf/components/dial_somnus/dial_somnus.h:25: * Per the official spec: in single-zone ("One Bed") mode, writes to side1
firmware/dial-idf/components/dial_somnus/dial_somnus.h:27: * sides... values set on side0 are automatically mirrored to side1"). This
firmware/dial-idf/components/dial_somnus/dial_somnus.h:53:#define SOMNUS_DEFAULT_BASE_URL "http://192.168.1.100:8080"
firmware/dial-idf/components/dial_somnus/dial_somnus.h:62:    bool  is_on;
firmware/dial-idf/components/dial_somnus/dial_somnus.h:64:                            // spec: current_t is nullable, "Null before first
firmware/dial-idf/components/dial_somnus/dial_somnus.h:68:                            // fractional target_t (20.5 against a pad sitting at
firmware/dial-idf/components/dial_somnus/dial_somnus.h:78:    bool  water_low;       // spec field name: is_wl_low
firmware/dial-idf/components/dial_somnus/dial_somnus.h:87:// Point the client at the pad. base_url like "http://192.168.1.100:8080",
firmware/dial-idf/components/dial_somnus/dial_somnus.h:95:// every side1 write is silently skipped, per the spec's undefined-behavior
firmware/dial-idf/components/dial_somnus/dial_somnus.h:106:// GET /api/state, parsed into out. Returns false on transport/parse error
firmware/dial-idf/components/dial_somnus/dial_somnus.h:109:// BOTH side0 and side1 regardless of SOMNUS_SINGLE_ZONE_MODE — in single-
firmware/dial-idf/components/dial_somnus/dial_somnus.h:110:// zone mode side1 will simply mirror side0's values (per spec), which is
firmware/dial-idf/components/dial_somnus/dial_somnus.h:114:// POST /api/target_t for one side. temp_c is clamped to the pad's own
firmware/dial-idf/components/dial_somnus/dial_somnus.h:129:// spec, side1 writes are undefined in this mode, so we simply never send
firmware/dial-idf/components/dial_somnus/dial_somnus.h:133:// POST /api/power for one side. Same SOMNUS_SINGLE_ZONE_MODE guard as
firmware/dial-idf/components/dial_somnus/dial_somnus.h:134:// dial_somnus_set_temp — side1 writes are silently skipped, not sent.
firmware/dial-idf/components/dial_somnus/dial_somnus.h:142:// screens. NULL if the last call succeeded. A skipped side1 write in
firmware/dial-idf/components/dial_pad_discovery/dial_pad_discovery.h:46:// decoding the response into the pad's known /api/state JSON shape, never
firmware/dial-idf/components/dial_pad_discovery/dial_pad_discovery.h:52:// by this call. On a match, writes "http://<ip>:8080" into `out_url`
firmware/dial-idf/components/dial_somnus/dial_somnus.c:14:#define SOMNUS_RESP_BUF_MAX    4096   // the pad's /api/state body is small; generous headroom
firmware/dial-idf/components/dial_somnus/dial_somnus.c:125:        // carry an ErrorResponse body ({"error": "..."}) we could surface
firmware/dial-idf/components/dial_somnus/dial_somnus.c:155:    // is_on, is_wl_low, target_t, current_t (nullable).
firmware/dial-idf/components/dial_somnus/dial_somnus.c:156:    const cJSON *is_on   = cJSON_GetObjectItemCaseSensitive(side_obj, "is_on");
firmware/dial-idf/components/dial_somnus/dial_somnus.c:157:    const cJSON *target  = cJSON_GetObjectItemCaseSensitive(side_obj, "target_t");
firmware/dial-idf/components/dial_somnus/dial_somnus.c:158:    const cJSON *current = cJSON_GetObjectItemCaseSensitive(side_obj, "current_t");
firmware/dial-idf/components/dial_somnus/dial_somnus.c:159:    const cJSON *wl      = cJSON_GetObjectItemCaseSensitive(side_obj, "is_wl_low");
firmware/dial-idf/components/dial_somnus/dial_somnus.c:161:    out->is_on     = cJSON_IsTrue(is_on);
firmware/dial-idf/components/dial_somnus/dial_somnus.c:165:    // current_t: spec says "Null before first sensor reading" -- treat
firmware/dial-idf/components/dial_somnus/dial_somnus.c:181:    if (!do_request("/api/state", HTTP_METHOD_GET, NULL, &resp)) return false;
firmware/dial-idf/components/dial_somnus/dial_somnus.c:185:    if (!root) { set_error("bad JSON from /api/state"); return false; }
firmware/dial-idf/components/dial_somnus/dial_somnus.c:190:    ok &= parse_side(cJSON_GetObjectItemCaseSensitive(root, "side0"), &parsed.side[SOMNUS_SIDE_0]);
firmware/dial-idf/components/dial_somnus/dial_somnus.c:191:    ok &= parse_side(cJSON_GetObjectItemCaseSensitive(root, "side1"), &parsed.side[SOMNUS_SIDE_1]);
firmware/dial-idf/components/dial_somnus/dial_somnus.c:193:    // Spec field name is "error", a plain bool at the top level of
firmware/dial-idf/components/dial_somnus/dial_somnus.c:195:    const cJSON *error = cJSON_GetObjectItemCaseSensitive(root, "error");
firmware/dial-idf/components/dial_somnus/dial_somnus.c:200:    if (!ok) { set_error("malformed /api/state body"); return false; }
firmware/dial-idf/components/dial_somnus/dial_somnus.c:211:    // mode, you should only operate side0... Providing side1 can produce
firmware/dial-idf/components/dial_somnus/dial_somnus.c:215:    // simply never send a side1 write while it's set, rather than sending
firmware/dial-idf/components/dial_somnus/dial_somnus.c:222:        ESP_LOGD(TAG, "single-zone mode: skipping side1 write to %s", path);
firmware/dial-idf/components/dial_somnus/dial_somnus.c:230:    cJSON_AddItemToObject(root, side == SOMNUS_SIDE_0 ? "side0" : "side1", side_obj);
firmware/dial-idf/components/dial_somnus/dial_somnus.c:252:    return post_side_field("/api/target_t", side, "target_t", cJSON_CreateNumber(temp_c));
firmware/dial-idf/components/dial_somnus/dial_somnus.c:257:    return post_side_field("/api/power", side, "is_on", cJSON_CreateBool(on));
firmware/dial-idf/main/main.c:466:    int64_t poll_started_us;   // when the /api/state round-trip began
firmware/dial-idf/main/main.c:693:// Poll: GET /api/state (dial_somnus_get_state), copied into a device_snapshot_t
firmware/dial-idf/main/main.c:704:    // side1 mirrors side0's readings but can never be written to, so it must
firmware/dial-idf/main/main.c:712:        d.zones[z].on        = side->is_on;
simulator/main.c:236:    // "unreachable.invalid:8080"/PH_DEGRADED into an unrelated screen's
simulator/main.c:815:    dial_state_set_pad_url("http://unreachable.invalid:8080");
simulator/main.c:851:    dial_state_set_pad_url("http://unreachable.invalid:8080");
tools/dial_display_audit.py:6:Polls GET http://<host>:8080/api/state at 1 Hz and prints a line whenever
tools/dial_display_audit.py:7:side0's target_t changes, plus a 30s heartbeat. NEVER writes to the pad:
tools/dial_display_audit.py:8:this script issues GET requests only, nothing else. No POST /api/power,
tools/dial_display_audit.py:9:no POST /api/target_t, anywhere in this file.
tools/dial_display_audit.py:19:distinct side0 target_t values observed, in the order first seen.
tools/dial_display_audit.py:32:PORT = 8080
tools/dial_display_audit.py:46:    # case anyway since target_t is on a 0.1C grid, not exactly *.x5 after
tools/dial_display_audit.py:52:    url = f"http://{host}:{PORT}/api/state"
tools/dial_display_audit.py:66:def format_sample(target_t, current_t, on):
tools/dial_display_audit.py:67:    level = target_t - 27.0
tools/dial_display_audit.py:68:    f = app_should_show_f(target_t)
tools/dial_display_audit.py:69:    return (f"{now_hms()}  target_t={target_t:g}C  level={level:g}  "
tools/dial_display_audit.py:70:            f"app_should_show={f}F  current_t={current_t if current_t is not None else 'null'}C  "
tools/dial_display_audit.py:111:            side0 = state["side0"]
tools/dial_display_audit.py:112:            target_t = float(side0["target_t"])
tools/dial_display_audit.py:113:            current_t = side0.get("current_t")
tools/dial_display_audit.py:114:            current_t = float(current_t) if current_t is not None else None
tools/dial_display_audit.py:115:            on = bool(side0["is_on"])
tools/dial_display_audit.py:117:            log_line(f"{now_hms()}  FAIL  unexpected /api/state shape: {e}")
tools/dial_display_audit.py:121:        if prev_target is None or target_t != prev_target:
tools/dial_display_audit.py:122:            log_line(format_sample(target_t, current_t, on))
tools/dial_display_audit.py:123:            if target_t not in observed_order:
tools/dial_display_audit.py:124:                observed_order.append(target_t)
tools/dial_display_audit.py:125:            prev_target = target_t
tools/dial_display_audit.py:128:            log_line("(heartbeat) " + format_sample(target_t, current_t, on))
tools/dial_display_audit.py:135:    print(f"Polling GET http://{host}:{PORT}/api/state at 1 Hz. "
tools/dial_display_audit.py:145:        print(f"Stopped. {len(observed_order)} distinct side0 target_t value(s) observed, "
### SomnusWidget repo (excluding .app bundle, .build, *.md)
Sources/BedknobMini/PadStatusFetcher.swift:4:/// Polls the pad's local API and exposes the display state for side0.
Sources/BedknobMini/PadStatusFetcher.swift:6:/// Only side0 is shown, per the fixed-side design decision — this app does
Sources/BedknobMini/PadStatusFetcher.swift:12:    /// once at launch. A bare IP or hostname gets the local_api port 8080;
Sources/BedknobMini/PadStatusFetcher.swift:17:    static let defaultEndpoint = "http://192.168.1.100:8080/api/state"
Sources/BedknobMini/PadStatusFetcher.swift:27:    @Published private(set) var side0: PadSideState?
Sources/BedknobMini/PadStatusFetcher.swift:45:    /// a value containing a colon is taken as host:port, otherwise :8080 is
Sources/BedknobMini/PadStatusFetcher.swift:48:    /// colons and is not handled — give it as `[addr]:8080`.)
Sources/BedknobMini/PadStatusFetcher.swift:54:        let hostPort = raw.contains(":") ? raw : "\(raw):8080"
Sources/BedknobMini/PadStatusFetcher.swift:55:        guard let url = URL(string: "http://\(hostPort)/api/state"), url.host != nil else {
Sources/BedknobMini/PadStatusFetcher.swift:76:        guard let side0 else { return "…" }
Sources/BedknobMini/PadStatusFetcher.swift:77:        guard side0.is_on else { return "Off" }
Sources/BedknobMini/PadStatusFetcher.swift:78:        return Self.formattedTemp(side0.current_t)
Sources/BedknobMini/PadStatusFetcher.swift:105:            side0 = decoded.side0
Sources/BedknobMini/BedknobMiniApp.swift:36:        if let side = fetcher.side0 {
Sources/BedknobMini/BedknobMiniApp.swift:37:            Text(side.is_on ? "On — \(PadStatusFetcher.formattedTemp(side.current_t))" : "Off")
Sources/BedknobMini/BedknobMiniApp.swift:38:            Text("Target: \(PadStatusFetcher.formattedTemp(side.target_t))")
Sources/BedknobMini/PadState.swift:3:/// One side of the pad, as returned by GET /api/state.
Sources/BedknobMini/PadState.swift:5:    let is_on: Bool
Sources/BedknobMini/PadState.swift:6:    let target_t: Double
Sources/BedknobMini/PadState.swift:7:    let current_t: Double
Sources/BedknobMini/PadState.swift:43:/// Top-level response from GET /api/state.
Sources/BedknobMini/PadState.swift:45:    let side0: PadSideState
Sources/BedknobMini/PadState.swift:46:    let side1: PadSideState
```

## git diff --stat and HEAD

| Repo | `git --no-optional-locks diff --stat` | `status --short` | HEAD |
|---|---|---|---|
| ~/Projects/somnus-waveshare-rotary-dial | (empty) | (empty, before this report was written) | `edf89a2b714935408c8d3c26d0f9a990aa38479a` |
| ~/Projects/SomnusWidget | (empty) | (empty) | `5147bb007c628532e8b93a8c54fe07e06fae95b6` |

After this report is written, the firmware repo shows one untracked file:
`docs/REPORT-local-api-audit.md`.

## Deviations from this spec

- The official docs page was not fetched. The audit compares against the restated spec in the
  task block, as instructed. The firmware's own header cites a `local_api-2.yml` v0.2.0 that is
  not in either repo.
- The raw grep excludes `docs/`, `bench-logs/` and `*.md` to keep it to code. Bench logs were
  grepped separately and are cited where used as evidence (`bench-logs/2026-09-30-sidepick-attach5.log`,
  `bench-logs/1.0.2-standby-cadence.log`).
- `docs/REPORTS.md` was not updated with a line for this report, because the task allows only
  this one file. The house convention (one line per REPORT file) still needs it added.

## Not verifiable without hardware

- What `"error": true` looks like in practice: what triggers it, whether the pad still accepts
  writes, and whether it ever carries a string as the Mac app's decoder anticipates.
- Whether `current_t` is ever actually `null` on this pad's firmware (e.g. right after
  power-up), which is what triggers M1.
- Single-zone handling of a side1 `target_t` write (only side1 *power* has been observed
  mirroring), and of a combined side0+side1 body.
- Dual-zone pad behaviour generally: the bench pad is single-zone, so no Dual Sides write has
  been seen on a genuinely dual pad.
- Whether the pad would 400 an integer-formatted `target_t` (e.g. `19`) under a stricter parser.
  The current pad accepts it (bench logs), but the spec says float.
- Whether the POST 200 body really is the post-write state (M4's fix depends on it), and how
  soon after a POST the pad's GET reflects the change.
- Whether a POST that times out on the client (5 s, `ESP_ERR_HTTP_EAGAIN`) is still applied. The
  attach5 log suggests the timed-out side1 power-on did land, since both sides read on=1 about
  8 s later.
- Behaviour on a pad set to a non-8080 port (M3).
- `is_wl_low = true` as reported by a real pad.
