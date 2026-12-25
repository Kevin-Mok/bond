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
| An mpv window can sit inside a Blood window without flicker | unresolved | `video-spike` |
| Zoom, launch and memory targets | unresolved | No code exists |

Counts: 10 correct (1 after a fix), 4 incorrect, 2 unresolved.

`bc7-spike` verdict: go. `upload_bc7` takes a square page chain, smallest level first, with mips stopping at 4 px, so the join step must shape pages. The patch also makes mailbox the default present mode, with a Fifo fallback.

`glide-spike` verdict: fallback. Fades and scaling stay; tiles snap to their new place and size. The whole 500-tile grid glided, offscreen tiles included (up to 29k px across the viewport), so any later glide must touch only visible tiles or virtualise. 0.0.22 animates position, not size. Note that `--snap` passes the jump gate trivially, so `jumps=0` alone never proves a glide works.
