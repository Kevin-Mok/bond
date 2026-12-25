# Handoff: Bondly, a Blood port of Fondly

## Launch this session
- Agent/harness: OpenCode CLI, glm-5.4 (zai-coding-plan), orchestrator only
- Session id: ses_d54d32c76ffeV7j7Af10NMU8zY (from `$OPENCODE_SESSION_ID`)
- Working directory: /home/kevin/coding/bondly
- Resume: `cd /home/kevin/coding/bondly && opencode -s ses_d54d32c76ffeV7j7Af10NMU8zY`
- Earlier planning session: Claude Code CLI, Opus 5.6, `claude --resume 3e701366-c4ab-4f69-9507-82977b7585b7`

## Goal and Done Criteria
Goal: port all of Fondly to Blood, with zoom that never waits for a thumbnail and videos playing inside the viewer.
- DC1: plan and worker prompt are tracked in Git.
- DC2: Kevin approves the plan.
- DC3: `bc7-spike`, `glide-spike` and `video-spike` each have a recorded go or fallback.
- DC4: every worker card's `scripts/check` passes on `main`.
- DC5: the zoom bench reports 0 blank tiles, p99 ≤ 16.7 ms, max ≤ 33 ms.
- DC6: a video plays inside the viewer, or the fallback opens bvid.
- DC7: photo folders are unchanged after a full session, and only `.bl` copies are ever evicted.

## Constraints
- Nothing starts before approval: no code, downloads, workers or messages to other sessions.
- Even after approval, ask before: any `sudo`; installing or changing default apps and the file picker; building sharp copies for the whole library; posting upstream at anomalyco/blood.
- Never write in photo folders. Real names, paths and frames never enter Git, logs or worker prompts. Workers never read `/home/kevin/coding/fondly/.local`.
- Do not edit `/home/kevin/coding/vid-backend-blood` or `/home/kevin/coding/ranger-blood`; other sessions own them.
- Workers use `opendesign/deepseek-v4.1-flash-eco` only.
- One eco worker at a time, in plan order. The orchestrator implements no step itself (Kevin, about 22:15).
- Another session also writes in this checkout on purpose (Kevin, 23:14). The orchestrator lists `git status --short` and any new commit before each launch, and records a foreign commit instead of fighting it.

## Decisions
- Kevin: sharp copies in `/mnt/usb-8tb/thumbnails`, 100 GB cap. Videos play inside the viewer.
- Small and medium copies stay in `~/.cache/bondly`, because the USB drive spins.
- BC7 copies replace PNG thumbnails: no decoding on zoom.
- bvid is used for video only. Its decoder lost to the CPU on JPEG and tied on HEIC.
- Fondly stays installed and default.
- Kevin approved the plan as written and chose eco workers for steps 1-4 too (about 22:15, OpenCode).
- Step 1 is two eco runs: `bootstrap` (scaffold), then `bootstrap-contract` (stubs and fixtures). Briefs: `prompts/bondly-bootstrap.md`, `prompts/bondly-contract.md`.
- Kevin confirmed the `origin` remote is his and chose push-every-commit: fetch, rebase, rerun the gate, push, never force (23:14).
- Kevin: product name `bond`, with the blood/bond edge (2026-12-25). Code, directory and repo identifiers keep `bondly` until a rename card; renaming the GitHub repo or the directory needs Kevin's go.
- Skill admission gate for `.agents/skills/blood-tui` and `AGENTS.md`: PASS. `vetted-skills.md` has no `blood-tui` entry; ranger-blood and bvid carry the same project skill. Value 4, uniqueness 2, score about 6.6 (cost about 152), description opens with its trigger. Not recorded in linux-config: `docs/skill-admissions.md` there is machine-generated and that checkout holds other sessions' uncommitted work.

## Current State
- `/home/kevin/coding/bondly`, branch `main`. History: `30051ff` plan, `562f306` approval and briefs, `843e297` scaffold, `1e16efc` run-1 evidence, `85ab33d` README (another session), `7e80b82` contract stubs and fixtures, `2d5b640` contract evidence, this commit. `origin` is `git@github.com:Kevin-Mok/bondly.git`; push every commit.
- Step 1 is complete: workspace, scripts, `core/types.blood`, `core/state.blood` stub, 22 card stubs with empty `_tests.blood`, `native/shim.c` with six C stubs, `scripts/fixtures`. No app, no card yet.
- `bc7-spike` is merged into `main` (`10409c7`, `aba378a`; 8 files, +2723-12) and its worktree is gone. GO: encoder 36.3-37.5 MP/s on one thread; 600 tiles with 600 distinct bind groups at p99 6.47-7.83 ms and max 7.2-25.2 ms; screenshot read twice, tile edges clean where visible, with a foreign window over the right third. `upload_bc7` takes a square page chain smallest level first with mips stopping at 4 px, so the join step shapes pages; the patch also makes mailbox the default present mode with a Fifo fallback.
- `video-spike` is merged (`d79169e`, `e520351`; 10 files, +981-7) and its worktree is gone. PASS: 4 runs of 30 s, 27-28 samples, blank=0, keys=4, bar hides 2 s into full screen, GPU 6.3/6.9/6.3 GiB, dropped=0. It added `patches/ui/x11-id.patch`, pinned bvid `88dd19d` as `pkg/bvnative`, and drafted the one bvid message at `prompts/bvid-contract-message.md`. Join findings: mpv replaces its child window on reconfigure; `Loaded` is not the first frame (about 4.4 s later); `pixel_size()` is 0 on a live window.
- `/mnt/usb-8tb/thumbnails` exists and is empty.
- Environment checked at 22:12: `blood 0.0.22` in `~/.blood/bin` (not on PATH), ranger-blood `.ref/blood` at v0.0.22, Fondly `3058858`, `opendesign/deepseek-v4.1-flash-eco` in `opencode models`, `handoff-sa` on PATH.
- Incident 1, 22:15 to 22:22: another session wrote the scaffold, `core/types.blood` and all 22 stubs in this checkout, uncommitted. Kevin stopped it and chose eco for every step. By 22:40 every file was gone, `.ref` included. Lesson: `tasks/lessons.md`.
- Incident 2, 22:55 and 23:04: another session added a README commit `85ab33d` and the `origin` remote, then pushed `85ab33d`. Kevin confirmed both his, writing here on purpose. The eco runners never pushed.

- README rewritten on 2026-12-25 with two real spike screenshots; `scripts/readme-capture` reproduces them on a private Xvfb.

- `glide-spike` is merged (`bde23cf`; 2 files, +409) and its worktree is gone. Fallback taken: `View.shared` does not animate a same-node reflow (it needs `Style.animate`), sizes never animate in 0.0.22, a 0.85 s FLIP spring moves visible tiles up to 85 px in one frame against a 61 px limit, and the whole grid glided, offscreen tiles included (up to 29k px). Fades and scaling stay; tiles snap. Frame budget was never the problem: p99 2.1-3.7 ms, max ≤ 6.3 ms.

- Step 2 `bvid-contract` is done. bvid replied in `/home/kevin/coding/bvid/docs/handoffs/bvid-bondly.md`: `Screen.resize`, `Screen.hide` and `Screen.show` exist (fire-and-forget, applied at `Screen.flush`; sizes ≥ 1; stale window ids trap), and `Event.Restart` maps event 21. The quit bug is still unnamed; bvid added observable exit codes 0-6, `BVID_EXIT_REASON=1` and `scripts/diagnose-quit`. The pinned `88dd19d` predates all of it: `/home/kevin/coding/bvid` is a fresh 14-commit repo at `711b45f`, no remote.
- `host-patches` is merged (`f993a3a` → `0d39162`; 9 files, +1053) and its worktree is gone. PASS on `main`: `rm -rf pkg && scripts/vendor` 0, `blood check core native app` 0, `scripts/check-host` 0 with `PASS host buttons`, `PASS host scale`, `PASS host drag`. Patches: `buttons.patch` (right/middle down and up as `EV_DOWN`/`EV_UP` with the button in `mods`), `scale.patch` (`Xft.dpi` 135 → 1.40625, unset → 1.0), `dragout.patch` (XDND source over `text/uri-list`). Open: drag timestamps come from the last key release; `drag_files` pumps its own events; scale is read once at open; Wayland untouched; `ui_host_abi_gen.h`'s byte test was already stale.
- **Wave 1 is complete: all 12 cards PASSed on their first attempt**, so the worker prompt is unchanged. `sorting` (`791d9f6`), `zoom-math` (`4067a7c`), `mosaic` (`16ed9db`), `prefs-labels` (`38aacb2`), `fs-list` (`b660a2e`), `marquee` (`3c3b518`), `details` (`c634807`), `pick-args` (`fd6e04e`), `keys` (`6b42bb4`), `tiers` (`d13d0d0`), `copy-format` (`7ced974`), `sharp-cap` (`73db08f`). Full suite 179 passed.
- Wave 2 so far: `state-nav` (`0ecf824`, done early with the eval set) and `state-marks` (`3c90e70`; +255-3; `PASS core/marks.blood 33 tests` against MIN 24; full suite 212 passed). `state-viewer` runs now.
- Oracle judgement on `tiers`: the worker moved its own test counts (`v.len()` 32→38, K1 7→6). Fondly's `request_asks_visible_then_ahead_then_behind` uses `visible = 8..11`, so `Look.last` is exclusive and the 7-item K1 list was the wrong side of the off-by-one. The new count is pinned by a full `pairs(v) == ...` string, not loosened.
- Oracle judgement on `keys`: the worker changed two Escape expectations to `[Action.CloseMenu]` with a menu open and nothing with a drag open, which is exactly Fondly's order in `src/keys.rs` that I read myself.
- `state-marks` deviations: four Rust tests are `apply`-level gating that belongs to `core/state.blood` (`arrows_clear_the_marked_files`, `any_other_action_closes_the_menu`, `close_menu_closes_it`, `the_dialog_ignores_everything_but_confirm_cancel_and_rescan`), and `rescan_drops_slots_of_files_whose_mtime_changed` names the dropped `Slot` type. Cross-card calls: `nav.select`, marquee's private `sync_marks` and `pick.pick_shows`. `rescan` cannot set an error because `list_with` swallows it. The worker's whole-workspace `blood test` run has 57 failures inside vendored `pkg/` suites (ABI hash and `verify` seeds); `blood test core` is 200/200 and `merge-card`'s `blood test core native app` is green, so those are upstream, not ours.
- Carry to the join: `Look.last` is exclusive; `needs` models the two-screen look-ahead and the 8,192 S cap, not Fondly's byte budget; `date_label` needs `std.sys.Clock` and fails `std.sys.IoError`; `save_prefs`/`write_pick` swallow write errors; `nav` duplicates a private `neighbour_of` (public `viewing.neighbour` is still a stub); `set_sort`/`toggle_*` are void and cannot emit `SavePrefs`; `relist` does not call marks' sync; `load` lists a folder twice; `trash_result` must settle the viewer at the join; `missing_directory_is_an_error` sees an empty listing because `list_with` has no error channel; `created_date_is_read` needs a birth time Linux does not expose; `copy-format` halves to 1x1 with `first_edge`/`last_edge` as the smallest/largest long edge and `small_prefix` excluding levels below `first_edge`; `sorting.blood`'s local `ext_of` can go now that `listing.ext_text` is real.

## Evidence and Failed Attempts
- DC1 — met — `git ls-files --error-unmatch plans/bondly.md prompts/bondly-card.md` → both listed — commit `30051ff`
- DC2 — met — Kevin chose "Approved, start now" and "Eco worker, one at a time" in the approval question, about 22:15 — commit `562f306`
- Step 1 run 1 `bootstrap` — PASS — one attempt. Orchestrator rerun at 22:52: `scripts/vendor` 0; `blood check` 0; `scripts/check core/types.blood 1` → `PASS core/types.blood 1 tests`; `scripts/card nosuchcard` 2. 28 files, 974 insertions, nothing outside the brief plus three files the gate needs (`core/types_tests.blood`, `native/shim.blood`, `app/main.blood`). Contract types checked against `types.rs`: `Kind`, `Screen`, `SortKey`, `Sort`, `Action`, `NewKind` and the four `Sort` functions match — commit `843e297`; log `~/.local/state/handoff-sa/bondly-bootstrap-20261224T224225.log`
- Step 1 run 2 `bootstrap-contract` — PASS — one attempt. Orchestrator rerun at 23:10: `scripts/vendor` 0; `blood check core native app` 0, `ok: check`; `scripts/check core/sorting.blood 4`, `core/zoom.blood 6` and `app/pickbar.blood 5` each exit 1 with `FAIL ...: blood test exit 2` (an empty test file is refused, so RED holds); `scripts/fixtures build/fixtures-rerun --plain` 0 with JPEG 312, HEIC 40, Video 10. `git diff 85ab33d HEAD`: 49 files, none under `plans/`, `prompts/`, `.harness/`, `README.md` or `workspace.blood` — commit `7e80b82`; log `~/.local/state/handoff-sa/bondly-bootstrap-contract-20261224T225347.log`
- Open choices from run 2: HEIC fixtures are AV1 in a HEIF container because this machine has no HEVC encoder; libheif decodes them and a machine with the plugin writes real HEVC. `build_copies` has no return type in the plan and stays void. `Pool.pump` takes `PoolReady -> ui.ImageId` closures because 0.0.22 rejects the plan's `|x| -> y` writing.
- `bc7-spike` first pass — numbers only — `scripts/spike-bc7` twice: `frames=600 p99_ms=2.83 max_ms=5.01 mp_per_s=37.47` (the worker) and `p99_ms=4.94 max_ms=10.34 mp_per_s=37.03` (the orchestrator at 00:31); `blood check core native app` 0 both times; `build/spike-bc7/shot.png` read, tile edges clean where visible. The gate is still open on 600 distinct bind groups, retried at 00:29 — commit `710cfee`; log `~/.local/state/handoff-sa/bondly-bc7-spike-20261224T232347.log`
- `bc7-spike` — GO — one retry for the distinct bind groups. The retry gave `frames=600 p99_ms=6.47 max_ms=19.94 mp_per_s=36.28` with `repeated=0`; reruns in the worktree and on `main` gave `p99_ms=6.47 max_ms=7.18 mp_per_s=37.14` and `p99_ms=7.83 max_ms=25.24 mp_per_s=37.02`. `scripts/vendor` applies `patches/ui/bc7.patch` and `blood check core native app` exits 0. The screenshot was read twice: 6 px of pure background between tiles and no blended edge pixel. 8 files, +2723-12, nothing outside the brief except `native/package.blood` (bc7enc16's C source and link) — commits `10409c7`, `aba378a`; logs `~/.local/state/handoff-sa/bondly-bc7-spike-20261224T232347.log` and `...-20261225T003008.log`
- `glide-spike` — FALLBACK — one attempt. `scripts/spike-glide` exits 1: `frames=480 p99_ms=2.88-3.68 max_ms=5.57-5.77 max_step_px=1286 jumps=3232`; `--snap` exits 0: `p99_ms=2.13-2.31 max_ms=5.67-6.31 jumps=0`. The orchestrator reran both on `main` after the merge. The screenshot shows 500 flat tiles with 6 px gaps and no blended pixel. Findings: `View.shared` needs `Style.animate` for a same-node reflow; sizes never animate; a spring that keeps motion under 61 px/frame needs about 2 s; the whole grid glides, offscreen tiles up to 29k px. 2 files, +409 — commit `bde23cf`; log `~/.local/state/handoff-sa/bondly-glide-spike-20261225T003841.log`
- `video-spike` — PASS — one retry for a flaky sampler, fixed in `e520351`. Orchestrator reruns on `main`: `scripts/vendor` 0, `blood check core native app` 0, `scripts/check app/spike_video.blood 9` → `PASS app/spike_video.blood 9 tests`, `scripts/spike-video` 0 with `seconds=30 shots=26-28 blank=0 keys=4 bars=ok gpu_mb=6.3/6.8-7.0/6.3 GiB`; the orchestrator read `bar.png` (live video plus the 44 pt bar) and `shot.png` (video only, full screen). 10 files, +981-7 — commits `d79169e`, `e520351`; logs `~/.local/state/handoff-sa/bondly-video-spike-20261225T010839.log` and `...-20261225T022735.log`
- Step 2 `bvid-contract` — MET — reply read at `/home/kevin/coding/bvid/docs/handoffs/bvid-bondly.md`; bvid `711b45f` adds `Screen.resize/hide/show` and `Event.Restart`; `git -C /home/kevin/coding/bvid archive 711b45f native` lists the package; `git -C /home/kevin/coding/bvid remote -v` is empty (nothing published yet). The one message is `prompts/bvid-contract-message.md`, committed in `1b36f0c`.
- `host-patches` — PASS — one attempt. Orchestrator reruns on `main` at 03:09: `scripts/vendor` 0 (all five patch files apply from a clean `pkg/`), `blood check core native app` 0, `scripts/check-host` 0 with `PASS host buttons`, `PASS host scale` (`scale_100k=140625`) and `PASS host drag`; 9 files, +1053 — commit `f993a3a`, merged as `0d39162`; log `~/.local/state/handoff-sa/bondly-host-patches-20261225T023611.log`
- `bvid-bump` — PASS — two commits after one retry for the video gate. Orchestrator reruns on `main` at 03:46: `scripts/vendor` 0 with `pkg/bvnative/.bvid` = `711b45f`, `blood check core native app` 0, `scripts/check app/spike_video.blood 9` → `PASS app/spike_video.blood 12 tests`, `scripts/spike-video` 0 (`shots=27 blank=0 keys=4 bars=ok gpu_mb=6.2/6.7/6.2 GiB`); a forced-drop run shows `full-retry` at +1 s and `full-apply` at +174 ms; `restart` at 537-930 ms and the first frame 4.5-4.9 s later — commits `2a7f4d6`, `1d1247b`; logs `~/.local/state/handoff-sa/bondly-bvid-bump-20261225T031039.log` and `...-20261225T032310.log`
- `sorting` — PASS — `PASS core/sorting.blood 4 tests`; `scripts/card` to `merge-card` on one attempt; RED confirmed (4 failing tests against the stub). Merged as `791d9f6`; full run on `main` 17 passed — log `~/.local/state/handoff-sa/bondly-sorting-20261225T034742.log`
- `fs-list` — PASS — `PASS core/fsmodel.blood 21 tests`; RED against an empty stub was 21 run, 20 failed; merged as `b660a2e`, full run 53 passed — log `~/.local/state/handoff-sa/bondly-fs-list-20261225T040021.log`
- `copy-format` — PASS — `PASS core/copyfile.blood 15 tests`; exact 64-byte header, `3:2`, `1x1`, `5000x20` and `100x100` chains; merged as `7ced974`, full run 32 passed — log `~/.local/state/handoff-sa/bondly-copy-format-20261225T035352.log`
- `state-nav` — PASS — `PASS core/nav.blood 29 tests`; 27 failed against the empty stub; merged as `0ecf824`, full run 82 passed — log `~/.local/state/handoff-sa/bondly-state-nav-20261225T041336.log`
- `zoom-math` — PASS — `PASS core/zoom.blood 6 tests`; RED was `passed=3 failed=3` against the empty stub (the other three are identity-vacuous); the two `want_for` tests stay with `state-viewer`; merged as `4067a7c`, full run 88 passed — log `~/.local/state/handoff-sa/bondly-zoom-math-20261225T042707.log`
- `mosaic` — PASS — `PASS core/mosaic.blood 10 tests`; RED was 10 of 10 failing against the stub; FNV-1a seed pinned by a test (`0x363e289cb38ee0cc` for `/a/b`), so Rust `OsStr` bytes versus Blood's UTF-8 bytes cannot drift silently; merged as `16ed9db`, full run 98 passed — log `~/.local/state/handoff-sa/bondly-mosaic-20261225T043146.log`
- `prefs-labels` — PASS — `PASS core/listing.blood 5 tests`; `ext_text` now real and `date_label` documents `needs { std.sys.Clock }`; merged as `38aacb2`, full run 103 passed — log `~/.local/state/handoff-sa/bondly-prefs-labels-20261225T043911.log`
- `marquee` — PASS — `PASS core/marquee.blood 7 tests`; RED was 7 of 7; two Rust tests (`click_then_ctrl_click_marks_both`, `the_default_selection_is_not_added`) stay with `state-marks` because they drive `State.apply`/`toggle_mark`; two marquee-owned tests replaced them to reach MIN 7; merged as `3c3b518`, full run 110 passed — log `~/.local/state/handoff-sa/bondly-marquee-20261225T044820.log`
- `details` — PASS — `PASS core/details.blood 4 tests`; RED was 4 of 4; the video test generates a 4 s MP4 with `ffmpeg` and probes it with `ffprobe` in a `TempDir`, never a real photo; merged as `c634807`, full run 114 passed — log `~/.local/state/handoff-sa/bondly-details-20261225T045658.log`
- `pick-args` — PASS — `PASS core/pick.blood 7 tests`; RED was 7 of 7; glob and `pick_shows` follow Rust exactly; merged as `fd6e04e`, full run 121 passed — log `~/.local/state/handoff-sa/bondly-pick-args-20261225T050440.log`
- `keys` — PASS — `PASS core/keys.blood 28 tests` (MIN 20); 20 Rust names plus 8 extra for untested chords and dialog rules. Oracle check: the worker's Escape expectations (`[Action.CloseMenu]` with a menu open, nothing with a drag open) match Fondly's `src/keys.rs` order, which I read myself; the test was corrected to Rust, not bent to the code. `Key::Tab` has no Blood variant, so that dialog key is swallowed but untested; no focus means the picker name-field skip is absent. Merged as `6b42bb4`, full run 149 passed — log `~/.local/state/handoff-sa/bondly-keys-20261225T051344.log`
- `tiers` — PASS — `PASS core/tiers.blood 18 tests` (MIN 14); merged as `d13d0d0`, full run 167 passed — log `~/.local/state/handoff-sa/bondly-tiers-20261225T052118.log`
- `sharp-cap` — PASS — `PASS core/sharpcap.blood 12 tests` (MIN 8); equal `used` ties break by path ascending (the card fixes no rule, untested at a tie); `to_delete` does not validate names, so the caller must pass only `is_sharp_name` entries; merged as `73db08f`, full run 179 passed — log `~/.local/state/handoff-sa/bondly-sharp-cap-20261225T052959.log`
- Wave 1 — complete, 12 cards, every one PASS on its first attempt; full suite 17 → 179 tests.
- Eval set — 4 of 4 PASS (`sorting`, `copy-format`, `fs-list`, `state-nav`), each on its first attempt, so the worker prompt stays unchanged. (`sorting`, `copy-format`, `fs-list`, `state-nav`), each on its first attempt, so the worker prompt stays unchanged.
- DC3 — met — `bc7-spike` GO, `glide-spike` FALLBACK, `video-spike` PASS, all recorded in `checks.md` — plan, "Orchestrator steps" 3
- DC4 — open — no cards launched — plan, "Worker cards"
- DC5 — open — no code — plan, "Verification" 4
- DC6 — open — bvid's player quit by itself in 3 of about 8 full-screen runs — `/home/kevin/coding/vid-backend-blood/.harness/bvid/progress.md`
- DC7 — open — no code — plan, "Verification" 6
- Failed attempts: none. Two incidents (22:15, 22:55) were resolved with Kevin before damage.

## Artifacts
- [Plan](../../plans/bondly.md): design, measurements, contract, cards, checks
- [Worker prompt](../../prompts/bondly-card.md): used by every card
- [Checks](checks.md): which plan claims were verified

## Blockers
- For DC6 only: bvid's quit bug, owned by session `bvid-video-player-terminal`.

## Ordered Next Actions
1. Owner: Claude — Action: `cd /home/kevin/coding/bondly && scripts/card state-viewer` (running since 05:47), then `scripts/merge-card state-viewer core/viewing.blood 11` and push — Expected: `PASS core/viewing.blood N tests`, N ≥ 11; it owns the two `want_for` tests `zoom-math` left — Stop if: the card fails twice
2. Owner: Claude — Action: then `naming` (`core/naming.blood` 7) and `pool` (`app/pool.blood` 14), one at a time with `scripts/merge-card` and push — Expected: DC4 progress — Stop if: a wave-2 card needs a wave-1 file changed
3. Owner: Claude — Action: then `view-sidebar` (`app/sidebar.blood` 4), `view-list` (`app/list.blood` 12), `view-dialogs` (`app/dialogs.blood` 6), then wave 3 (`pick-state`, `view-pickbar`) — Expected: DC4 met — Stop if: `blood check` or the full run goes red twice
4. Owner: Claude — Action: after wave 3, plan steps 6 (join, orchestrator-written) and 7 (install); record the card results in `checks.md` and the plan Progress — Expected: the plan Progress complete and Verification 1-8 run — Stop if: the join needs a plan change
5. Owner: Kevin — Action: decide whether the rename card may also rename the GitHub repo `Kevin-Mok/bondly` and this directory — Expected: a yes or no; the code namespace `bond` moves in the rename card regardless
