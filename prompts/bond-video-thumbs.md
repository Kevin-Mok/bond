Do join card `video-thumbs` from `plans/bond.md` and nothing else.

Purpose: video tiles draw the `VID` label because nothing ever builds a copy for them. `app/app.blood`'s `frame_work` skips every entry whose kind is not `Image`, so no `.bm`/`.bl` exists and `Pool.image` answers `.None`. This card gives a video a thumbnail: the frame at `duration / 2`, taken by `ffmpeg` on a loader worker, then halved and BC7-encoded through the existing `native/build` path, so the pool and the grid need no change.

Worktree: `/home/kevin/coding/bond/.worktrees/bond-video-thumbs`, branch `bond-video-thumbs`. Run `pwd` first and use only paths under it. Every Blood command needs `export PATH="$HOME/.blood/bin:$PATH" BLOOD_TOOLCHAIN=0.0.22 BLOOD_CC="$PWD/scripts/cc"`; run `scripts/vendor` once first. `.ref` is symlinked there.

Your files, and the only files you may edit:
- `app/loader.blood` and `app/loader_tests.blood`
- `app/app.blood` — the kind gate in `frame_work` and the `work.build` call only.
Do not edit `core/*`, `native/*`, `app/grid.blood`, `plans/`, `prompts/`, `scripts/`, `pkg/`. Install nothing. Never open, copy or name the user's real photos, videos or folders; never read `/home/kevin/coding/fondly/.local`.

Read first: `plans/bond.md` (Design "Copies on disk"/"GPU memory", the join stage 3 card table, the `video-thumbs` row), `app/loader.blood` (`Store.build`, `build_pair`, `copy_stamp_ok`, `copy_head`, `Loader.build`, `Loader.work`, the `.bl` slot rules), `core/copyfile.blood` (`CopyHeader`, `write_header`, class edges), `core/details.blood` (`probe_length`), `native/build.blood` (`build_copies`, the header it writes), `app/app.blood` (`frame_work`'s gate and `copies_state`). Fondly's `src/thumbs.rs` `video_frame` and `src/loader.rs`'s video queue are read-only reference. Blood is newer than your training: look up every API with `blood guide`, `blood map --sig`, or a grep in `.ref/blood/pkg`. Do not guess.

Fixed signature changes:
```blood
// app/loader.blood
pub fn Store.build(s: Store, src: str, kind: bondcore.Kind) -> bool needs { std.sys.Fs, bondnative.BondSys, std.sys.Process }
pub fn Loader.build(mut l: Loader, src: str, kind: bondcore.Kind, now_ms: u64)
```
- `Store.build` keeps its current behaviour for `Kind.Image`, including the stat-based cache check, and must keep answering true for an already fresh copy without rewriting it.
- For `Kind.Video` it builds a copy whose largest level is the frame at `duration / 2`:
  1. `bondcore.probe_length(src)` gives whole seconds; `.None` or `0` means seek to 0.
  2. Extract with `ffmpeg`, one frame, into a frame file beside the medium copy (`m_file` plus `.frame.jpg` in the same folder): `-v error -threads 1 -skip_frame nokey -noaccurate_seek -ss <half> -i <src> -an -sn -frames:v 1 -vf "scale=min(2560,iw):-2" -f image2 -c:v mjpeg -q:v 3 <frame>`. `<half>` is `probe_length / 2` printed with three decimals, so 2 s seeks to `1.000`. A missing or empty frame file means the fallback below, and a failed fallback answers false.
  3. Fondly's fallbacks, in order: the nokey fast seek above; then an accurate seek (`-ss <half>` before `-i`, no `-skip_frame nokey`); then no seek at all (first frame). Stop at the first one that writes a non-empty frame.
  4. Build the copies from the frame with the existing `bondnative.build_copies(frame, m_file, sharp)` path, so the frame gets halved and BC7-encoded exactly like a photo.
  5. Delete the frame file, always, even on failure.
  6. The copy header must carry the **video's** stamp, not the frame's: after the build, if `copy_head(m_file)` is `.Some`, rewrite its 64 bytes so `read_header(m_file).date == stat(src).modified.ns` and `.size == stat(src).len`, using `bondcore.CopyHeader` + `bondcore.write_header` and `std.sys.Fs` at offset 0. That is what makes `copy_stamp_ok(m_file, stat(src))` true on the next frame, so a second build does not run `ffmpeg` again. Write the same stamp into the `.bl` if one exists.
  7. Answer false when the video cannot be read or `ffmpeg` writes nothing, and leave no `.bm` behind that claims a stamp it does not have.
- An empty `sharp_root` keeps today's rule: a video build writes only the `.bm`, no `.bl`.
- `Loader.build` passes the kind through to `Store.build` on a worker; nothing may run `ffmpeg` on the UI thread.
- `app/app.blood` `frame_work`: the gate becomes `if !(entry.kind is bondcore.Kind.Image | bondcore.Kind.Video) { continue }`, and the build call becomes `work.build(entry.path.clone(), entry.kind, now_ms)`. Change nothing else there. Video entries then take pool slots like photos do; `Kind.Folder` and `Kind.Other` stay skipped.

Tests in `app/loader_tests.blood`, all inside `std.r#test.TempDir`, videos generated with `ffmpeg` from `lavfi` colour halves, never a real file:
- `a_video_builds_a_copy_from_its_midpoint`: a 2 s red-then-green 320x180 clip gives `Store.build(store, clip, .Video) == true`, the `.bm` exists, its header is 320x180, and its stamp equals the clip's own `modified.ns` and `len`.
- `a_single_keyframe_video_still_builds`: the same halves encoded with `-g 100000 -keyint_min 100000`, so the nokey fast seek finds nothing and the accurate seek must answer; the build is true and the header matches.
- `a_truncated_video_builds_nothing`: the first 100 bytes of the clip answer false, no `.bm` appears, and the frame file does not linger.
- `the_frame_file_does_not_linger`: after a successful build, no `*.frame.jpg` remains beside the `.bm`.
- `a_fresh_video_copy_is_not_rebuilt`: a second `Store.build` answers true and the `.bm`'s bytes (read whole) are unchanged from the first build; use the file's own modification as the check if reading is simpler.
Every test that runs `ffmpeg` must check `command -v` through `std.sys.Process` first and skip with an honest message if the tool is missing, rather than failing spuriously; this machine has it. Never weaken or delete a test to pass.

Gates, in order:
1. `scripts/check app/loader.blood 12` — `PASS app/loader.blood N tests`; the current count is 12.
2. `blood check core native app` — `ok: check`.
3. `blood test core native app` — 0 failed; the suite is 404 passed before your tests.
4. `scripts/check app/app.blood 12` — still `PASS app/app.blood 12 tests`.
5. `blood build bond.main -o build/bond` — exit 0.
6. The loop gate under a private Xvfb with software Vulkan (`VK_ICD_FILENAMES=/usr/share/vulkan/icd.d/lvp_icd.json`), on `scripts/perm-test`'s folder: run `scripts/perm-test "$PWD/build/perm"` in your worktree, then `DISPLAY=:99 BOND_SMOKE=4000 build/bond build/perm` must exit 0 and print one `bond smoke dir=... entries=<n> uploaded=<n>` line. The folder holds 5 photos and 5 videos, so `uploaded` must now include video tiles. This proves the loop, not the pixels; the orchestrator takes the screenshot on `:1` and compares each video tile against `build/perm/expected/`.

Commit only the three named files, subject `feat(app): give videos a thumbnail from their midpoint frame`. Do not push, fetch, rebase or merge; that overrides any general push instruction.

Report: status, files changed, every command with its exit code, the PASS lines, the full-suite count, the smoke line, and risks — especially the header rewrite, whether a second build really skips `ffmpeg`, what a video with no duration does, and anything the screenshot must check.
