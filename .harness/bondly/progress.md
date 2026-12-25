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
- `/home/kevin/coding/bondly`, branch `main`, no remote. It holds the scaffold from run 1 (`843e297`: workspace, scripts, `core/types.blood`), the plan, the prompts, this file and `checks.md`. No stubs, fixtures or app yet.
- Kevin declined the approval prompt at about 21:30 on 2026-12-24, asked for a handoff, then approved the plan here at about 22:15.
- `/mnt/usb-8tb/thumbnails` exists and is empty.
- Environment checked at 22:12: `blood 0.0.22` in `~/.blood/bin` (not on PATH), ranger-blood `.ref/blood` at v0.0.22, Fondly `3058858`, `opendesign/deepseek-v4.1-flash-eco` in `opencode models`, `handoff-sa` on PATH.
- Incident, 22:15 to 22:22: another session wrote the scaffold, `core/types.blood` and all 22 stubs in this checkout, uncommitted. Its process was not identified. Kevin stopped it and chose eco for every step. By 22:40 every file was gone, `.ref` included, and the checkout held only the two briefs. Eco starts step 1 from scratch. Lesson: `tasks/lessons.md`.

## Evidence and Failed Attempts
- DC1 — met — `git ls-files --error-unmatch plans/bondly.md prompts/bondly-card.md` → both listed — commit `30051ff`
- DC2 — met — Kevin chose "Approved, start now" and "Eco worker, one at a time" in the approval question, about 22:15 — commit that adds `prompts/bondly-bootstrap.md`
- Step 1 run 1 `bootstrap` — PASS — one attempt. The orchestrator reran the gate at 22:52: `scripts/vendor` exit 0; `PATH="$HOME/.blood/bin:$PATH" BLOOD_CC="$PWD/scripts/cc" blood check` exit 0, `ok: check`; `scripts/check core/types.blood 1` exit 0, `PASS core/types.blood 1 tests`; `scripts/card nosuchcard` exit 2. `git show --stat HEAD`: 28 files, 974 insertions, nothing outside the brief plus three files the gate needs (`core/types_tests.blood`, `native/shim.blood`, `app/main.blood`). Contract types checked against `types.rs`: `Kind`, `Screen`, `SortKey`, `Sort`, `Action`, `NewKind` and the four `Sort` functions match — commit `843e297`; log `~/.local/state/handoff-sa/bondly-bootstrap-20261224T224225.log`
- DC3 — open — not run — plan, "Orchestrator steps" 3
- DC4 — open — no cards launched — plan, "Worker cards"
- DC5 — open — no code — plan, "Verification" 4
- DC6 — open — bvid's player quit by itself in 3 of about 8 full-screen runs — `/home/kevin/coding/vid-backend-blood/.harness/bvid/progress.md`
- DC7 — open — no code — plan, "Verification" 6
- Failed attempts: none. No implementation step has run. The 22:15 incident above was stopped before any launch.

## Artifacts
- [Plan](../../plans/bondly.md): design, measurements, contract, cards, checks
- [Worker prompt](../../prompts/bondly-card.md): used by every card
- [Checks](checks.md): which plan claims were verified

## Blockers
- Kevin's approval, or the changes Kevin wants.
- For DC6 only: bvid's quit bug, owned by session `bvid-video-player-terminal`.

## Ordered Next Actions
1. Owner: Claude — Action: `cd /home/kevin/coding/bondly && handoff-sa plans/bondly.md bootstrap-contract` — Expected: worker exits 0 with one commit `feat(core,native): add contract stubs and fixtures`; rerun of the `prompts/bondly-contract.md` step 8 gate passes on `main` — Stop if: the worker fails twice, or its diff touches files outside its list
2. Owner: Claude — Action: tick Progress item 1 in `plans/bondly.md` and commit it with `.harness/bondly/progress.md` — Expected: one commit, then a clean `git status --short` — Stop if: action 1's gate is not green on `main`
3. Owner: Claude — Action: write the briefs for the three spikes of plan step 3 under `prompts/` — Expected: each spike has owned files, a measured gate and a commit subject — Stop if: a gate cannot be measured by a script
