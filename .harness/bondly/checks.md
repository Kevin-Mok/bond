# Checks on plans/bondly.md (2026-12-24)

Checked by the plan's author against source. **No independent reviewer ran.** On 2026-12-25 the orchestrator reran each spike gate itself and read the screenshots.

| Claim | Verdict | Evidence |
|---|---|---|
| Every ported card's MIN is at most the number of Rust tests | correct after a fix | Counted `#[test]` in `fondly/src`. `mosaic` was 8, is 10 |
| The 72 tests in `state.rs` split into 28 + 24 + 11 + 9 | correct | Listed by name; sum is 72 |
| `bvid` cannot resize or hide a video window yet | correct | `native/screen.blood` has open, cover, child, move_to, flush, close |
| Blood's window package lacks right/middle buttons, desktop scale, mipmaps and more than 256 images | correct | `pkg/ui/linux/{x11_linux,wgpu_linux}.c` at the lines in the plan |
| `std.fs_ops.write_atomic` can be used | incorrect, fixed | It needs `std.os.Libc`. The plan now names `std.sys.Fs.write_atomic` |
| Dialogs come from `ui/mod.rs` | incorrect, fixed | They are in `ui/naming.rs`, `ui/grid.rs` and `main.rs` |
| Blood v0.0.22 can be cloned from ranger-blood's local copy | correct | Test clone reported `v0.0.22`; removed afterwards |
| The video decoder does not speed up pictures | correct | Timings in the plan's facts table, run in the planning session |
| BC7 encoder reaches 8 MP/s per thread | correct | 36.3 to 37.5 MP/s on one thread over four runs, 2.8 MP 2048x1365, 2026-12-25 |
| 600 BC7 tiles sweep 96 to 1024 pt inside 16.7 ms | correct | 600 frames with 600 distinct bind groups: p99 6.47-7.83 ms, max 7.2-25.2 ms over four runs |
| BC7 copies show no edge bleed | correct where visible | screenshot pixel scan: 6 px of pure background between tiles, no blended pixel; orchestrator read the image |
| Tiles can glide between columns with `View.shared` | incorrect, fallback taken | `View.shared` hands a rect over only when a node id changes; a same-node reflow need `Style.animate`, and sizes never animate in 0.0.22 |
| A FLIP glide keeps motion continuous at the biggest reflow | incorrect, fallback taken | 0.85 s spring: 85 px/frame against a 61 px limit; about 2 s per reflow would be needed |
| The snap fallback stays inside 33 ms | correct | 480 frames, p99 2.1-3.7 ms, max ≤ 6.3 ms, `scripts/spike-glide --snap`, 2026-12-25 |
| An mpv window can sit inside a Blood window without flicker | correct | 4 runs of 30 s: 27-28 samples each, no blank frame, keys reached Bondly, the 44 pt bar hid 2 s into full screen, GPU 6.3/6.9/6.3 GiB, `dropped=0` |
| The video bar, keys and GPU budget hold for 30 s | correct | `scripts/spike-video` exit 0, `seconds=30 shots=27 blank=0 keys=4 bars=ok`; bvid's quit bug did not reproduce |
| Right and middle mouse buttons reach Blood | correct | `scripts/check-host buttons` under `xvfb-run`: XTest buttons 2 and 3 down/up are logged with no stray left press |
| The desktop scale follows `Xft.dpi` | correct | `Xft.dpi: 135` gives `scale_100k=140625` (1.40625); unset gives 1.0 |
| Files can be dragged out to another app | correct | a registered XDND target receives the `file:///...` URI and `finished=1`; with no target `drag_files` returns false |
| `Event.Restart` marks the first frame | incorrect | it arrives with `Loaded`, 4.5-4.9 s before the first frame; the `time-pos ≥ 250 ms` guard stays as the reveal signal |
| A dropped full-screen toggle is retried | correct | `--drop-full 1`: `full-drop` → `full-retry` at +1 s → `full-apply` +174-234 ms; three green runs |
| Zoom, launch and memory targets | unresolved | No code exists |

Counts: 16 correct (1 after a fix), 5 incorrect, 1 unresolved.

`bc7-spike` verdict: go. `upload_bc7` takes a square page chain, smallest level first, with mips stopping at 4 px, so the join step must shape pages. The patch also makes mailbox the default present mode, with a Fifo fallback.

`glide-spike` verdict: fallback. Fades and scaling stay; tiles snap to their new place and size. The whole 500-tile grid glided, offscreen tiles included (up to 29k px across the viewport), so any later glide must touch only visible tiles or virtualise. 0.0.22 animates position, not size. Note that `--snap` passes the jump gate trivially, so `jumps=0` alone never proves a glide works.

`video-spike` verdict: pass. Findings for the join step: mpv replaces its own X window when it reconfigures the video output, so re-query `x11_child` every frame; `Loaded` arrives at 0.4-0.8 s but the first frame only about 4.4 s later (the real signal is `MPV_EVENT_PLAYBACK_RESTART`, currently `.Other` in bvid); `sh.pixel_size()` returns 0 on a live window, so take the size from X11; a player that does not exit needs `quit` before close. The window id arrives with `video-spike`, so step 4 has three patches left.

`host-patches` verdict: pass. Three patches, three checks in `xvfb-run`, `PASS host buttons`, `PASS host scale`, `PASS host drag`. Open for later: the drag uses the last key-release server time because no pointer timestamps are recorded; `drag_files` pumps its own X events while it runs, so call it as the pointer leaves; scale is read once at open; Wayland gets none of the three; `pkg/ui/ui_host_abi_gen.h`'s byte-count test was already stale before these patches.
