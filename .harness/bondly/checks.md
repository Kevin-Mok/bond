# Checks on plans/bondly.md (2026-12-24)

Checked by the plan's author against source. **No independent reviewer ran.**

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
| BC7 encoder reaches 8 MP/s per thread | unresolved | `bc7-spike` |
| Tiles can glide between columns with `View.shared` | unresolved | `glide-spike` |
| An mpv window can sit inside a Blood window without flicker | unresolved | `video-spike` |
| Zoom, launch and memory targets | unresolved | No code exists |

Counts: 6 correct (1 after a fix), 2 incorrect and fixed, 4 unresolved.
