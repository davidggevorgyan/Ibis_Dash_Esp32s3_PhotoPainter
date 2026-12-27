# Code Quality and Maintainability Long-Term Plan

> **For agentic workers:** Before implementing a milestone, turn it into a focused implementation plan using the writing-plans skill. Use executing-plans or, when explicitly requested, subagent-driven-development to execute that plan. Checkboxes below track delivered outcomes, not work merely started.

**Goal:** Make Stravaframe safer to change and easier to maintain without rewriting the project or changing its hardware, dashboard, or setup experience.

**Architecture:** Strengthen correctness and regression protection before extracting code. Keep hardware and Arduino integration at the boundary, move independently testable behavior into focused units.

**Tech Stack:** Arduino-ESP32 2.0.17, C++, ArduinoJson, GxEPD2, Preferences/NVS, Python, Bash, and GitHub Actions.

**Desktop app removed:** The web settings page covers setup, so `app/` and its tests were deleted and Milestone 3 is dropped. Mentions of the app below are historical. The serial commands only it used are gone too.

**Source:** Repository code-quality assessment on 2026-12-27, based on the current source and tooling. The assessment is not a hardware acceptance report.

**Status:** In progress. Correctness batches 1 and 2 (token validation, explicit save results, shared configuration, reported firmware version, unchanged-credential saves, erase failures) are implemented. So is the Strava client and aggregation split (`firmware/strava_client.*`, `firmware/activity_logic.h`). All are checked with host tests and a firmware compile; the frame and web page were also spot-checked on a device. Detailed interfaces and behavioral changes require review when each further milestone is planned.

## Global constraints

- Improve incrementally; do not replace the framework or rewrite the application.
- Preserve NVS namespaces, keys, and stored-value compatibility unless a separately reviewed migration is necessary.
- Preserve secret write-only behavior, TLS certificate verification, authentication checks, request limits, and OTA power/trial/rollback rules.
- Preserve dashboard layout, sport filtering, tracking periods, USB identity, button behavior, and battery sleep behavior during structural refactors.
- Keep the diagnostic serial commands (`PING`, `OTA_STATUS`, `OTA_CHECK`, `RESTART`, `GO_SLEEP`) working. The setup commands were removed with the desktop app.
- Do not log credentials, tokens, pairing codes, or private activity payloads in tests or diagnostics.
- Use existing test/build tooling first. Add dependencies only when an identified requirement justifies them.
- Use small, independently reviewable changes. Separate intentional behavior fixes from code movement.
- Run hardware checks only with an available frame and explicit permission to flash it. Do not mark hardware-dependent outcomes complete from host tests alone.
- Commit, push, publish releases, or create pull requests only when explicitly requested.

## Baseline and evidence

The initial review found a useful foundation: clear setup documentation, pinned build tools, focused OTA/auth/settings/Wi-Fi modules, and host-testable settings/version helpers.

| Area | Evidence at assessment time | Maintenance risk |
|---|---|---|
| Main firmware | `firmware/Stravaframe.ino`: 3,040 lines; global configuration, RTC state, networking, drawing, power handling, and serial commands | Wide change impact and difficult isolation |
| Desktop app | `app/stravaframe.py`: 1,404 lines; UI, serial transport, configuration construction, and OAuth together | Repeated logic, blocking/reentrant UI operations, difficult automated testing |
| Regression protection | `tests/test_settings_logic.cpp`, `tests/test_version_logic.cpp` | Core integration and state-transition behavior lacks automated protection |
| Token response handling | `refreshAccessToken()` ignores the result of `deserializeJson()` before caching/reporting success | Malformed successful HTTP responses can become success-shaped failures |
| Pagination | `fetchStravaData()` marks reaching `MAX_ACTIVITY_PAGES` as complete | Partial totals can be presented as final |
| Serial communication | `send_command()` uses substring matching; `save_strava()` accepts some ambiguous replies | Unclear command completion and false-positive success |
| Configuration duplication | `save_wifi()`, `save_strava()`, and `finish_setup()` repeat configuration construction | Fields/defaults can drift between flows |
| Version/documentation drift | `sendCurrentConfig()` reports `"5.1"` rather than `FIRMWARE_VERSION`; historical comments/plans use old names and instructions | Misleading diagnostics and contributor guidance |

Line counts are a baseline, not a target or proof of quality. Recheck locations and behavior before implementation.

### Review after correctness batch 1

The table above records the initial assessment. Since then:

- The sketch is about 2,680 lines and the app about 1,350.
- Pull-request and push checks exist in `.github/workflows/checks.yml`.
- Host tests cover paging, settings storage, dashboard and stat logic, layouts, and desktop save handling.
- Dashboard drawing lives in `dashboard.*` and `layout_*.cpp`.
- Token validation, save-success handling, configuration duplication, and the reported firmware version are fixed.
- Re-saving unchanged credentials over serial no longer clears the token cache and saved totals.
- A failed erase is no longer reported as `WIPED`, and a failed secret removal is no longer signalled as success.
- Stopping at the page safety limit (10,000 activities) stays "complete", as `tests/test_strava_paging.cpp` specifies.

Still open from code reading, not reproduced:

- Serial commands still match substrings and poll with `root.update()`.

`settingsLoad()` falling back to defaults when storage will not open is intentional: a frame with nothing saved yet can't be opened read-only.

## Delivery strategy

Prefer milestone-based delivery over calendar promises. Each milestone should leave the project usable and can contain several focused changes.

| Milestone | Priority | Prerequisites |
|---|---|---|
| 1. Correctness and failure semantics | First | None |
| 2. Regression protection and continuous checks | First, alongside milestone 1 | None; add tests with each fix |
| 3. Desktop configuration and serial separation | Dropped | Desktop app removed |
| 4. Strava client and aggregation separation | Next | Milestones 1 and 2 |
| 5. Dashboard rendering separation | Later | Milestone 4's explicit dashboard data boundary |
| 6. Refresh/power orchestration and OTA lifecycle coverage | Later | Milestones 2, 4, and 5 |
| 7. Documentation and ongoing maintenance | Throughout | None; update documentation with the relevant change |

Milestones 3 and 4 are independent once their prerequisites exist. Documentation/version corrections need not wait for structural work.

## Milestone 1: Correctness and explicit failure semantics

**Primary files:** `firmware/Stravaframe.ino`, `firmware/settings_store.cpp`, and `firmware/web_server.cpp`.

- [x] Add regression protection for HTTP 200 token responses containing invalid JSON, a missing token, or an empty token. Accept/cache a response only after its required fields are validated; report a specific failure without exposing secrets.
- [x] Define the pagination-limit behavior explicitly. Decided: a safety-limit stop counts as complete.
- [ ] Cover preservation of previous totals for the same period/sport after a failed fetch, and clearing obsolete totals when the period/sport changes. (Failed pages and the safety limit are already covered.)
- [x] Remove the desktop save-success fallback based on generic words such as `saved` or `OK`. Require an explicit command completion result and surface timeout/error outcomes.
- [ ] Inventory storage error paths in `settingsLoad()`, `settingsSave()`, `settingsSaveWifi()`, and secret removal. Distinguish unavailable storage from intentionally absent values, and propagate write/delete failures to callers.
- [ ] Define recovery for partial multi-key NVS writes before changing persistence design. Do not promise atomic saves without implementing and testing that guarantee.

**Completion criteria:** Each implemented fix has a regression case that fails against the previous behavior; incomplete operations are never reported as successful. Storage guarantees and unresolved limitations are documented.

## Milestone 2: Regression protection and continuous checks

**Primary files:** `tests/run.sh`, existing C++ tests, new focused C++/Python test files under `tests/`, `.github/workflows/release.yml`, and a proposed `.github/workflows/checks.yml`.

- [x] Extend the existing C++ host-test pattern for extracted activity, pagination, and refresh-decision behavior. Use synthetic records rather than real account data.
- [x] Add a Python `unittest` harness that exercises configuration construction and serial response handling without a Tk window or physical USB device.
- [x] Exercise fragmented serial replies, unrelated diagnostic lines, explicit errors, disconnects, and timeouts using an injected fake transport/clock.
- [x] Add pull-request and push checks; keep the existing release workflow as the release-producing path rather than the only automated gate.
- [x] Include host C++ tests, Python tests, and a firmware compile in the checks. Reuse `tools/setup.sh` and `tools/build.sh` rather than introducing a second toolchain definition.
- [ ] Establish a reproducible hardware acceptance checklist for setup, refresh, settings persistence, battery sleep, USB operation, and OTA trial/rollback. Record observed results separately from host-test results.
- [ ] Evaluate Python linting/static checks after transport extraction. Introduce a small justified configuration, not a broad formatting rewrite.

**Validation entry points:** `tests/run.sh`; proposed Python discovery command `python3 -m unittest discover -s tests -p 'test_*.py'`; firmware compilation through `tools/build.sh dev`.

**Completion criteria:** Contributors can run the relevant checks locally; normal code changes receive automated checks before release; hardware-dependent claims have an explicit evidence requirement.

## Milestone 3: Desktop configuration and serial separation

Dropped: the desktop app was removed in favor of the web settings page.

## Milestone 4: Strava client and aggregation separation

**Primary files:** `firmware/Stravaframe.ino`; proposed `firmware/strava_client.{h,cpp}`, `firmware/activity_logic.h`, and focused tests.

- [ ] Separate HTTPS/token/API concerns from activity filtering and aggregation. Reuse TLS setup rather than maintaining inconsistent copies across Strava paths. (Separated; the sign-in code exchange in `web_server.cpp` still sets up its own client.)
- [ ] Define explicit inputs for sport and tracking period, and explicit result data for totals/latest activity. Pure logic must not read firmware globals or perform NVS/network/display operations. (Done for sport and results; tracking period dates are still calculated in the sketch.)
- [x] Preserve the current cycling-type set, distance/time filters, latest-activity selection, page retry behavior, and cache semantics except for separately reviewed fixes.
- [x] Keep fetched results temporary until completion is confirmed; publish a coherent snapshot only on success.
- [ ] Characterize year/month/week boundaries and time-zone assumptions before moving timestamp calculations.
- [ ] Add focused cases for empty activity sets, mixed sports/cycling variants, invalid records, failed pages, period changes, and latest-activity selection.
- [ ] Make polyline decoding reject truncated or malformed encodings with bounded work before relying on it as a reusable helper.

**Completion criteria:** Aggregation is host-testable; Strava transport has a focused interface; the sketch orchestrates fetching rather than parsing/aggregating responses inline.

## Milestone 5: Dashboard rendering separation

**Primary files:** `firmware/Stravaframe.ino`, `firmware/display.h`, `firmware/qr_screen.cpp`, `firmware/dashboard.{h,cpp}`, and `firmware/layout_*.cpp`.

The extraction has largely landed. Review the items below against the current code before planning more work.

- [ ] Define a dashboard snapshot containing the values currently needed to draw totals, progress, latest activity/route, and status.
- [ ] Move dashboard drawing behind an explicit snapshot-based interface. Keep hardware initialization and refresh timing separate from presentation calculations.
- [ ] Preserve fonts, geometry, colors, labels, rotation, and paged rendering. Do not combine this extraction with a visual redesign.
- [ ] Keep network requests, NVS writes, and state-counter changes outside display page loops.
- [ ] Test pure presentation calculations and characterize redraw decisions. Decide separately whether title/route/time-only changes should invalidate the snapshot.
- [ ] Compare physical output for an empty period, each supported sport, goal exceeded, a route, and long titles. E-paper output requires on-device review, not just a compile.

**Completion criteria:** Rendering consumes explicit data rather than scattered globals; page-loop side effects are absent; existing dashboard output is preserved on the frame.

## Milestone 6: Refresh/power orchestration and OTA lifecycle coverage

**Primary files:** `firmware/Stravaframe.ino`, `firmware/ota_update.cpp`, `firmware/web_server.cpp`, and focused decision tests.

- [ ] Inventory the interaction between USB presence, settings-page lifetime, hotspot mode, scheduled/manual refresh, and OTA trial state.
- [ ] Replace overlapping state flags only where an explicit state/event model simplifies those interactions. Avoid a generic state-machine framework or a wholesale loop rewrite.
- [x] Extract pure decisions for refresh eligibility, sleep eligibility, and pending work consumption; keep PMU, Wi-Fi, and clock reads at the hardware boundary. (Wake plan, refresh interval, sleep length and USB unplug detection are in `power_logic.h`; pending web requests are still handled in the sketch.)
- [ ] Cover battery/USB transitions, settings timeout, failed refresh, pending Wi-Fi changes, and no-sleep-during-trial behavior.
- [ ] Add OTA boundary coverage for interrupted downloads/uploads, checksum mismatch, low power, attempt limits, and failed trial/rollback behavior. Use host tests for decisions and controlled device checks for flash/boot behavior.
- [ ] Measure heap use, largest free block, and operation duration before/after structural changes on the same frame/scenarios. Reject material regressions or explicitly review the tradeoff.

**Completion criteria:** State transitions are explainable and protected by targeted tests; trial updates cannot be interrupted by sleep; hardware behavior and resource use remain acceptable against the measured baseline.

## Milestone 7: Documentation and ongoing maintenance

**Primary files:** `README.md`, `docs/QUICKSTART.md`, historical files under `docs/superpowers/`, `firmware/Stravaframe.ino`, and `tools/`.

- [x] Use `FIRMWARE_VERSION` in all firmware-reported version fields; keep the desktop app's version distinct from firmware version.
- [ ] Remove or correct obsolete top-of-file instructions and historical change narratives that contradict current build/setup behavior.
- [ ] Label older Ibis plans/specs as historical where they use obsolete repository names, assets, commands, or addresses. Preserve provenance, but do not present them as current executable instructions.
- [ ] Document module responsibilities, test commands, serial completion semantics, persistence guarantees, and the hardware acceptance checklist as the corresponding milestones land.
- [ ] Keep one source of truth for tool versions, settings constraints, firmware version reporting, and serial command behavior; test consistency where it protects real compatibility.
- [ ] Review the roadmap after each delivered milestone. Close items only with evidence, and split newly discovered behavioral work into focused reviewed plans.

**Completion criteria:** A new contributor can locate the correct build/test workflow and understand the main boundaries without reading the entire sketch; current instructions do not contradict shipped behavior.

## Later: split the main sketch

Not scheduled. `firmware/Stravaframe.ino` is still about 2,200 lines with much global state.

- [ ] Move refresh, sleep and power orchestration out of the sketch (builds on Milestone 6).
- [ ] Move other self-contained areas (configuration loading, buttons, serial diagnostics) one at a time, without behavior changes.
- [ ] Verify each step on the frame: battery sleep, USB plug and unplug, buttons and refresh.

## Review gates and tracking

Before a milestone starts, its detailed plan must name the exact files/interfaces, focused regression cases, compatibility expectations, and hardware checks. Do not lock speculative APIs into this roadmap.

Before marking it complete:

1. Confirm the promised behavior with relevant tests and, where needed, device observations.
2. Review the net changes for unintended behavior/format/storage/protocol differences.
3. Update directly related documentation and this roadmap's checkboxes.
4. Record any remaining limitation plainly; a compile alone does not prove runtime correctness.

### Assessment coverage

| Original concern | Addressed by |
|---|---|
| Monolithic firmware | Milestones 4, 5, and 6 |
| Limited regression protection | Milestone 2 and tests accompanying every change |
| Inconsistent failure handling | Milestones 1 and 6 |
| Duplication and fragile serial communication | Desktop app removed |
| Version/documentation drift | Milestone 7 |

**Not goals:** Arbitrary line-count or coverage-percentage targets, a new UI, a new cloud service, a framework migration, or unrelated feature development.
