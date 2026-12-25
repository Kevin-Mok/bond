Message for the bvid session. Kevin pastes it into that Claude Code window (the plan allows one message).

Bondly is a Blood port of Fondly that plays videos inside its own window. It embeds bvid's `native/` as `pkg/bvnative` at commit `88dd19de8bbf2667d639fe83a0516b116be6ae99` (read-only archive; Bondly never edits this repository, and never posts upstream).

Bondly ran your go/no-go test four times: an mpv child window drawn with bvid's options (`vo=gpu-next`, `gpu-api=vulkan`, `vulkan-swap-mode=mailbox`, `hwdec=nvdec`, `hwdec-extra-frames=1`, `wid`, `osc=no`, `input-default-bindings=no`, `input-vo-keyboard=no`, `input-cursor-passthrough=yes`, `keep-open=yes`), moved, resized and full-screened for 30 s in i3.

Result: PASS. 28 samples per run, no blank frame, no dropped frames (`dropped=0`, `decoder_dropped=0`), 4 keys reached Bondly, the 44 pt controls bar visible and gone 2 s after full screen, GPU 6269 before / 6780 during / 6272 after (MiB). Your full-screen quit bug did not reproduce in these runs.

Three questions:

1. Can bvid add `Screen.resize(win, w, h)` and `Screen.hide(win)`? `Screen` can only move a window today. Bondly works around it with its own X11 calls (`XResizeWindow`, `XMoveWindow`, `XUnmapWindow`, `XQueryTree`), but those are bvid's child window, so a `Screen` API would be the right home.
2. What is the state of the full-screen quit bug? Bondly shows the picture again and the reason when the player ends early.
3. mpv reports `Loaded` about 0.4 s in, but the first real frame reaches the screen only at about 4.8 s: `vo-configured=yes` and `time-pos` frozen at 0.117 s until it jumps to 4.17 s. Bondly covers the gap with the halfway picture until `time-pos` passes 250 ms, but the real signal is `MPV_EVENT_PLAYBACK_RESTART` (id 21), which your `Event` currently collapses to `.Other`. Could bvid expose it as a distinct event?

One finding for you: mpv replaces its own X window when it reconfigures the video output. The child window id changed mid-run and the old id became unviewable, with the video sitting small in a corner until Bondly re-found the child. Anything that holds `Screen.child`'s window id across a reconfigure needs to re-query it.

Where the details live: `/home/kevin/coding/bondly/.harness/bondly/checks.md` (verdicts with numbers) and `plans/bondly.md` (the video design). No reply is needed for the result; the questions are about bvid's plans.
