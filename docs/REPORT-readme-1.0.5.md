# Report: README sync to somnus-v1.0.5

**Verdict: PASS** — all three gates pass. README line 5, the only current-release claim, now reads `somnus-v1.0.5`. The other five version hits are history, an API spec version or the licence name, and are unchanged. Docs only. Nothing committed.

Date: 2026-12-09. Repo: `~/Projects/somnus-waveshare-rotary-dial`, branch `main`.

## Gate check

### 1a. `git rev-parse somnus-v1.0.5` resolves to a commit — PASS

```
$ git rev-parse somnus-v1.0.5
5352f011b97c0b1b3404c6c9600e7b340913d5f0
$ git rev-parse 'somnus-v1.0.5^{commit}'
a31acdba0aad43b94dec8cf233536a308c3a6402
$ git cat-file -t somnus-v1.0.5
tag
```

The tag is annotated. Plain `rev-parse` returns the tag object, and `^{commit}` peels it to `a31acdb` ("release: somnus-v1.0.5 — Local API audit fixes go stable"), which is HEAD.

### 1b. `set(PROJECT_VER "1.0.5")` in firmware/dial-idf/CMakeLists.txt — PASS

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

## README grep: before

```
$ grep -n -E '[0-9]+\.[0-9]+\.[0-9]+' README.md
5:> `somnus-v1.0.4`.
113:  mode arrived in 0.1.5-beta.1 and shipped on the stable channel in 0.1.5.)*
226:**1.0.0 shipped 2026-09-09** — the `0.1.6` build renumbered, once a
245:  (v0.2.0), the only contract the firmware relies on.
270:[PolyForm Noncommercial 1.0.0](LICENSE), inherited from Orion Dial and
290:Contributions are accepted under PolyForm Noncommercial 1.0.0, the same
```

### Sort

| Line | Hit | Group | Action |
|---|---|---|---|
| 5 | `somnus-v1.0.4` ("Current release") | Current-release claim | Changed to `somnus-v1.0.5` |
| 113 | `0.1.5-beta.1`, `0.1.5` (when Night mode arrived) | History | Unchanged |
| 226 | `1.0.0 shipped 2026-09-09`, `0.1.6` | History | Unchanged |
| 245 | `v0.2.0`: Somnus local API spec version (`docs/local_api.yml` line 4: `version: 0.2.0`) | Other: external spec version, not a Bedknob release | Unchanged |
| 270 | `PolyForm Noncommercial 1.0.0` | Licence name | Unchanged |
| 290 | `PolyForm Noncommercial 1.0.0` | Licence name | Unchanged |

## README grep: after

```
$ grep -n -E '[0-9]+\.[0-9]+\.[0-9]+' README.md
5:> `somnus-v1.0.5`.
113:  mode arrived in 0.1.5-beta.1 and shipped on the stable channel in 0.1.5.)*
226:**1.0.0 shipped 2026-09-09** — the `0.1.6` build renumbered, once a
245:  (v0.2.0), the only contract the firmware relies on.
270:[PolyForm Noncommercial 1.0.0](LICENSE), inherited from Orion Dial and
290:Contributions are accepted under PolyForm Noncommercial 1.0.0, the same
```

The sort is the same as before. Only line 5 changed.

## web-flasher/index.html grep (read-only, not edited)

```
$ grep -n -E '[0-9]+\.[0-9]+\.[0-9]+' web-flasher/index.html
295:      <a href="https://polyformproject.org/licenses/noncommercial/1.0.0">PolyForm
296:      Noncommercial 1.0.0</a> — free for personal, noncommercial use; see
```

Both hits are the licence name or its URL. The page makes no current-release claim.

## git diff --stat

```
$ git diff --stat
 README.md       | 2 +-
 docs/REPORTS.md | 1 +
 2 files changed, 2 insertions(+), 1 deletion(-)
```

This report (`docs/REPORT-readme-1.0.5.md`) is new and untracked, so `git diff --stat` does not list it. `git --no-optional-locks status --short` shows `M README.md` and `M docs/REPORTS.md`. There is no commit SHA because nothing was committed.

## Deviations

None.

## Follow-ups

- web-flasher/index.html: none. It holds no current-release claim.

## Not verifiable without hardware

Nothing. The change is docs-only: one README line and one REPORTS.md index line. No firmware, CMake, CHANGELOG, simulator or web-flasher file was touched.
