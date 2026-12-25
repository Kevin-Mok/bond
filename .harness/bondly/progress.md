# Handoff: Bondly, a Blood port of Fondly

## Launch this session
- Agent/harness: Claude Code CLI, Opus 5.6, fish login shell
- Session id: 3e701366-c4ab-4f69-9507-82977b7585b7 (from `CLAUDE_CODE_SESSION_ID`)
- Working directory: /home/kevin/coding/bondly
- Resume: `cd /home/kevin/coding/bondly && claude --resume 3e701366-c4ab-4f69-9507-82977b7585b7`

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

## Decisions
- Kevin: sharp copies in `/mnt/usb-8tb/thumbnails`, 100 GB cap. Videos play inside the viewer.
- Small and medium copies stay in `~/.cache/bondly`, because the USB drive spins.
- BC7 copies replace PNG thumbnails: no decoding on zoom.
- bvid is used for video only. Its decoder lost to the CPU on JPEG and tied on HEIC.
- Fondly stays installed and default.

## Current State
- `/home/kevin/coding/bondly`, branch `main`, no remote. It holds the plan, prompt, this file and `checks.md`. No code.
- Kevin declined the approval prompt at about 21:30 on 2026-12-24 without giving a reason, then asked for this handoff.
- `/mnt/usb-8tb/thumbnails` exists and is empty.

## Evidence and Failed Attempts
- DC1 — met — `git ls-files --error-unmatch plans/bondly.md prompts/bondly-card.md` → both listed — this commit
- DC2 — open — approval prompt → declined, no reason — next action 1
- DC3 — open — not run — plan, "Orchestrator steps" 3
- DC4 — open — no cards launched — plan, "Worker cards"
- DC5 — open — no code — plan, "Verification" 4
- DC6 — open — bvid's player quit by itself in 3 of about 8 full-screen runs — `/home/kevin/coding/vid-backend-blood/.harness/bvid/progress.md`
- DC7 — open — no code — plan, "Verification" 6
- Failed attempts: None — no implementation step has run

## Artifacts
- [Plan](../../plans/bondly.md): design, measurements, contract, cards, checks
- [Worker prompt](../../prompts/bondly-card.md): used by every card
- [Checks](checks.md): which plan claims were verified

## Blockers
- Kevin's approval, or the changes Kevin wants.
- For DC6 only: bvid's quit bug, owned by session `bvid-video-player-terminal`.

## Ordered Next Actions
1. Owner: Kevin — Action: `nvim /home/kevin/coding/bondly/plans/bondly.md` — Expected: "approved", or what to change — Stop if: anything in Decisions is wrong
2. Owner: Claude — Action: `git clone --depth 1 -b v0.0.22 file:///home/kevin/coding/ranger-blood/.ref/blood /home/kevin/coding/bondly/.ref/blood`, then the rest of plan step 1 — Expected: `blood check` exits 0 — Stop if: DC2 is not met
3. Owner: Claude — Action: run `bc7-spike` from plan step 3 — Expected: 99% of frames within 16.7 ms — Stop if: neither BC7 nor its fallback meets that; revise the plan
