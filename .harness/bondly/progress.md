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
- Skill admission gate for `.agents/skills/blood-tui` and `AGENTS.md`: PASS. `vetted-skills.md` has no `blood-tui` entry; ranger-blood and bvid carry the same project skill. Value 4, uniqueness 2, score about 6.6 (cost about 152), description opens with its trigger. Not recorded in linux-config: `docs/skill-admissions.md` there is machine-generated and that checkout holds other sessions' uncommitted work.

## Current State
- `/home/kevin/coding/bondly`, branch `main`. History: `30051ff` plan, `562f306` approval and briefs, `843e297` scaffold, `1e16efc` run-1 evidence, `85ab33d` README (another session), `7e80b82` contract stubs and fixtures, `2d5b640` contract evidence, this commit. `origin` is `git@github.com:Kevin-Mok/bondly.git`; push every commit.
- Step 1 is complete: workspace, scripts, `core/types.blood`, `core/state.blood` stub, 22 card stubs with empty `_tests.blood`, `native/shim.c` with six C stubs, `scripts/fixtures`. No app, no card yet.
- `bc7-spike` branch `bondly-bc7-spike` holds `710cfee` (8 files, +2707-12): a real `bond_bc7` around bc7enc16, one `patches/ui/bc7.patch` for BC7 page layers with mips and 4096 image ids, `app/spike_bc7.blood` and `scripts/spike-bc7`. A retry from about 00:29 measures 600 distinct bind groups, which the first pass did not time. The orchestrator read `build/spike-bc7/shot.png`: tile edges clean where visible, with a foreign window over the right third.
- `/mnt/usb-8tb/thumbnails` exists and is empty.
- Environment checked at 22:12: `blood 0.0.22` in `~/.blood/bin` (not on PATH), ranger-blood `.ref/blood` at v0.0.22, Fondly `3058858`, `opendesign/deepseek-v4.1-flash-eco` in `opencode models`, `handoff-sa` on PATH.
- Incident 1, 22:15 to 22:22: another session wrote the scaffold, `core/types.blood` and all 22 stubs in this checkout, uncommitted. Kevin stopped it and chose eco for every step. By 22:40 every file was gone, `.ref` included. Lesson: `tasks/lessons.md`.
- Incident 2, 22:55 and 23:04: another session added a README commit `85ab33d` and the `origin` remote, then pushed `85ab33d`. Kevin confirmed both his, writing here on purpose. The eco runners never pushed.

## Evidence and Failed Attempts
- DC1 — met — `git ls-files --error-unmatch plans/bondly.md prompts/bondly-card.md` → both listed — commit `30051ff`
- DC2 — met — Kevin chose "Approved, start now" and "Eco worker, one at a time" in the approval question, about 22:15 — commit `562f306`
- Step 1 run 1 `bootstrap` — PASS — one attempt. Orchestrator rerun at 22:52: `scripts/vendor` 0; `blood check` 0; `scripts/check core/types.blood 1` → `PASS core/types.blood 1 tests`; `scripts/card nosuchcard` 2. 28 files, 974 insertions, nothing outside the brief plus three files the gate needs (`core/types_tests.blood`, `native/shim.blood`, `app/main.blood`). Contract types checked against `types.rs`: `Kind`, `Screen`, `SortKey`, `Sort`, `Action`, `NewKind` and the four `Sort` functions match — commit `843e297`; log `~/.local/state/handoff-sa/bondly-bootstrap-20261224T224225.log`
- Step 1 run 2 `bootstrap-contract` — PASS — one attempt. Orchestrator rerun at 23:10: `scripts/vendor` 0; `blood check core native app` 0, `ok: check`; `scripts/check core/sorting.blood 4`, `core/zoom.blood 6` and `app/pickbar.blood 5` each exit 1 with `FAIL ...: blood test exit 2` (an empty test file is refused, so RED holds); `scripts/fixtures build/fixtures-rerun --plain` 0 with JPEG 312, HEIC 40, Video 10. `git diff 85ab33d HEAD`: 49 files, none under `plans/`, `prompts/`, `.harness/`, `README.md` or `workspace.blood` — commit `7e80b82`; log `~/.local/state/handoff-sa/bondly-bootstrap-contract-20261224T225347.log`
- Open choices from run 2: HEIC fixtures are AV1 in a HEIF container because this machine has no HEVC encoder; libheif decodes them and a machine with the plugin writes real HEVC. `build_copies` has no return type in the plan and stays void. `Pool.pump` takes `PoolReady -> ui.ImageId` closures because 0.0.22 rejects the plan's `|x| -> y` writing.
- `bc7-spike` first pass — numbers only — `scripts/spike-bc7` twice: `frames=600 p99_ms=2.83 max_ms=5.01 mp_per_s=37.47` (the worker) and `p99_ms=4.94 max_ms=10.34 mp_per_s=37.03` (the orchestrator at 00:31); `blood check core native app` 0 both times; `build/spike-bc7/shot.png` read, tile edges clean where visible. The gate is still open on 600 distinct bind groups, retried at 00:29 — commit `710cfee`; log `~/.local/state/handoff-sa/bondly-bc7-spike-20261224T232347.log`
- DC3 — open — not run — plan, "Orchestrator steps" 3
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
1. Owner: Claude — Action: when the retry for 600 distinct bind groups exits, rerun `scripts/vendor`, `PATH="$HOME/.blood/bin:$PATH" BLOOD_CC="$PWD/scripts/cc" blood check core native app` and `scripts/spike-bc7` in `.worktrees/bondly-bc7-spike`, read `build/spike-bc7/shot.png`, then from `main` with a clean tree `git merge --ff-only bondly-bc7-spike`, push, remove the worktree and delete the branch — Expected: `p99_ms` ≤ 16.7, `max_ms` ≤ 33, `mp_per_s` ≥ 8, clean edges, and one fast-forward commit — Stop if: the gate misses or the branch touches files outside the brief
2. Owner: Claude — Action: record the verdict in `plans/bondly.md` Progress and `checks.md` — Expected: a recorded go or fallback with the numbers — Stop if: the verdict is a fallback that changes the design; revise the plan first
3. Owner: Claude — Action: make `.worktrees/bondly-glide-spike` on branch `bondly-glide-spike` with its `.ref` symlink and vendored `pkg/`, then `handoff-sa plans/bondly.md glide-spike --dir /home/kevin/coding/bondly/.worktrees/bondly-glide-spike` — Expected: no frame above 33 ms and `jumps=0` per `prompts/bondly-glide-spike.md` — Stop if: the BC7 verdict chose a fallback that changes the design
