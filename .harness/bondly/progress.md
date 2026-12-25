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
- Even after approval, ask before: remote or push, `sudo`, installing or changing default apps, building sharp copies for the whole library, posting upstream.
- Never write in photo folders. Real names, paths and frames never enter Git, logs or worker prompts. Workers never read `/home/kevin/coding/fondly/.local`.
- Do not edit `/home/kevin/coding/vid-backend-blood` or `/home/kevin/coding/ranger-blood`; other sessions own them.
- Workers use `opendesign/deepseek-v4.1-flash-eco` only.
- One eco worker at a time, in plan order. The orchestrator implements no step itself (Kevin, about 22:15).

## Decisions
- Kevin: sharp copies in `/mnt/usb-8tb/thumbnails`, 100 GB cap. Videos play inside the viewer.
- Small and medium copies stay in `~/.cache/bondly`, because the USB drive spins.
- BC7 copies replace PNG thumbnails: no decoding on zoom.
- bvid is used for video only. Its decoder lost to the CPU on JPEG and tied on HEIC.
- Fondly stays installed and default.
- Kevin approved the plan as written and chose eco workers for steps 1-4 too (about 22:15, OpenCode).
- Step 1 is two eco runs: `bootstrap` (scaffold), then `bootstrap-contract` (stubs and fixtures). Briefs: `prompts/bondly-bootstrap.md`, `prompts/bondly-contract.md`.
- Skill admission gate for `.agents/skills/blood-tui` and `AGENTS.md`: PASS. `vetted-skills.md` has no `blood-tui` entry; ranger-blood and bvid carry the same project skill. Value 4, uniqueness 2, score about 6.6 (cost about 152), description opens with its trigger. Not recorded in linux-config: `docs/skill-admissions.md` there is machine-generated and that checkout holds other sessions' uncommitted work.

## Current State
- `/home/kevin/coding/bondly`, branch `main`, one commit ahead of `origin/main`. History: `30051ff` plan, `562f306` approval and briefs, `843e297` scaffold, `1e16efc` run-1 evidence, `85ab33d` foreign README commit, `7e80b82` contract stubs and fixtures.
- Step 1 is complete: workspace, scripts, `core/types.blood`, `core/state.blood` stub, 22 card stubs with empty `_tests.blood`, `native/shim.c` with six C stubs, `scripts/fixtures`. No app, no spike, no card yet.
- A remote `origin` (`git@github.com:Kevin-Mok/bondly.git`) exists and `85ab33d` was pushed at 23:04:34. The plan says local commits only and asks before pushing. Kevin's answer is pending (asked at 23:13).
- `/mnt/usb-8tb/thumbnails` exists and is empty.
- Environment checked at 22:12: `blood 0.0.22` in `~/.blood/bin` (not on PATH), ranger-blood `.ref/blood` at v0.0.22, Fondly `3058858`, `opendesign/deepseek-v4.1-flash-eco` in `opencode models`, `handoff-sa` on PATH.
- Incident 1, 22:15 to 22:22: another session wrote the scaffold, `core/types.blood` and all 22 stubs in this checkout, uncommitted. Its process was not identified. Kevin stopped it and chose eco for every step. By 22:40 every file was gone, `.ref` included, and the checkout held only the two briefs. Lesson: `tasks/lessons.md`.
- Incident 2, 22:55:31 and 23:04:34: a foreign commit `85ab33d` (README only, 42+/12-) landed during run 2, then `origin` and a push of `85ab33d` appeared. The eco worker's log holds no push, remote add or `gh` command. Every commit is authored with Kevin's Git identity, so authorship tells nothing. A session titled "Bondly card bootstrap" was last active at 23:05.

## Evidence and Failed Attempts
- DC1 — met — `git ls-files --error-unmatch plans/bondly.md prompts/bondly-card.md` → both listed — commit `30051ff`
- DC2 — met — Kevin chose "Approved, start now" and "Eco worker, one at a time" in the approval question, about 22:15 — commit `562f306`
- Step 1 run 1 `bootstrap` — PASS — one attempt. Orchestrator rerun at 22:52: `scripts/vendor` 0; `blood check` 0; `scripts/check core/types.blood 1` → `PASS core/types.blood 1 tests`; `scripts/card nosuchcard` 2. 28 files, 974 insertions, nothing outside the brief plus three files the gate needs (`core/types_tests.blood`, `native/shim.blood`, `app/main.blood`). Contract types checked against `types.rs`: `Kind`, `Screen`, `SortKey`, `Sort`, `Action`, `NewKind` and the four `Sort` functions match — commit `843e297`; log `~/.local/state/handoff-sa/bondly-bootstrap-20261224T224225.log`
- Step 1 run 2 `bootstrap-contract` — PASS — one attempt. Orchestrator rerun at 23:10: `scripts/vendor` 0; `blood check core native app` 0, `ok: check`; `scripts/check core/sorting.blood 4`, `core/zoom.blood 6` and `app/pickbar.blood 5` each exit 1 with `FAIL ...: blood test exit 2` (an empty test file is refused, so RED holds); `scripts/fixtures build/fixtures-rerun --plain` 0 with JPEG 312, HEIC 40, Video 10. `git diff 85ab33d HEAD`: 49 files, none under `plans/`, `prompts/`, `.harness/`, `README.md` or `workspace.blood` — commit `7e80b82`; log `~/.local/state/handoff-sa/bondly-bootstrap-contract-20261224T225347.log`
- Open choices from run 2: HEIC fixtures are AV1 in a HEIF container because this machine has no HEVC encoder; libheif decodes them and a machine with the plugin writes real HEVC. `build_copies` has no return type in the plan and stays void. `Pool.pump` takes `PoolReady -> ui.ImageId` closures because 0.0.22 rejects the plan's `|x| -> y` writing.
- DC3 — open — not run — plan, "Orchestrator steps" 3
- DC4 — open — no cards launched — plan, "Worker cards"
- DC5 — open — no code — plan, "Verification" 4
- DC6 — open — bvid's player quit by itself in 3 of about 8 full-screen runs — `/home/kevin/coding/vid-backend-blood/.harness/bvid/progress.md`
- DC7 — open — no code — plan, "Verification" 6
- Failed attempts: none. Two incidents (22:15, 22:55) were stopped or absorbed before damage.

## Artifacts
- [Plan](../../plans/bondly.md): design, measurements, contract, cards, checks
- [Worker prompt](../../prompts/bondly-card.md): used by every card
- [Checks](checks.md): which plan claims were verified

## Blockers
- Kevin: was the new remote and its push his doing, and should bondly push every commit from now on?
- Kevin: is another session still writing in this checkout? Incident 2 says one may be.
- For DC6 only: bvid's quit bug, owned by session `bvid-video-player-terminal`.

## Ordered Next Actions
1. Owner: Kevin — Action: answer the two questions asked in this OpenCode session at 23:13 — Expected: "push every commit" or "keep local only", and whether another writer is active — Stop if: an answer contradicts the plan's safety lines
2. Owner: Claude — Action: `cd /home/kevin/coding/bondly && git fetch origin && git rebase origin/main` and push only if Kevin allows it, then write `prompts/bondly-bc7-spike.md` — Expected: one push or none, and a brief with owned files, a measured gate and a commit subject — Stop if: `git status --short` shows a file this session did not make
3. Owner: Claude — Action: `cd /home/kevin/coding/bondly && handoff-sa plans/bondly.md bc7-spike` — Expected: the brief's gate (99% of 600 tiles within 16.7 ms, 8 MP/s per thread, no edge bleeding) — Stop if: BC7 is unavailable or the encoder stays under 8 MP/s per thread; revise the plan instead
