Do join stage 2b from plans/bondly.md and nothing else. Your worktree already holds uncommitted `native/build.blood` and `native/build_tests.blood` from stage 2: keep them, do not rewrite them.

Purpose: stage 2 is blocked because `native/shim.c` decode runs are stubs and the dev-mode C link drops `bond_bc7`.

1. Read `native/shim.c`, `native/shim.blood`, `native/package.blood`, `scripts/cc`, `.agents/skills/blood-tui/references/traps.md`, and the "Contract" part of `plans/bondly.md`. Do not read `/home/kevin/coding/fondly/.local`. Never read or name the user's photos.
2. Work only under your current folder. Edit only `native/shim.c`, `native/package.blood`, and the new `native/shim_tests.blood`. Do not edit `native/third_party/bc7enc16/bc7enc16.h` and do not touch `native/build.blood`, `native/shim.blood` or anything in `core/` or `app/`.

Link fix: add `-O2` to `native/package.blood`'s `c_flags` beside `-DBOND_X11=1`, because `bc7enc16_compress_block_params_init` is a C99 `inline` with no external definition and only the optimiser inlines it. Run `blood pkg lock` after changing `package.blood` (see the traps file). If `-O2` on the whole package breaks something, stop and report instead of editing vendored code.

Implement the five stubbed runs in `native/shim.c`, keeping `bond_bc7` and the X11 runs unchanged. Every run returns 0 on success and a nonzero code on failure, never dereferences a null pointer or writes past `cap`:
- `bond_jpeg_info(const uint8_t *src, size_t n, uint32_t *w, uint32_t *h)`: libturbojpeg `tjDecompressHeader3` (`src`, `n`, &jw, &jh, &jsub) into the out parameters. Reject n == 0, width 0 or height 0, or a header read failure.
- `bond_jpeg_rgba(const uint8_t *src, size_t n, uint32_t eighths, uint8_t *out, size_t cap)`: `eighths` is the scale denominator: 1 = full size, then 2, 4 or 8 = half, quarter, eighth, matching turbojpeg's scaled decode. Any other value fails with 2. Header first for the scaled width/height, then `tjDecompress2` with `TJPF_RGBA`, pitch `sw * 4`, one thread, `TJFLAG_FASTDCT`. Fail with 3 when `cap < sw * sh * 4`, freeing every handle on every path.
- `bond_heif_info(const uint8_t *src, size_t n, uint32_t stored_thumb, uint32_t *w, uint32_t *h)`: libheif `heif_context_alloc`, `heif_context_read_from_memory_without_copy`, primary handle, then `heif_image_handle_get_thumbnail` when `stored_thumb` is 1 and the handle has one, else the primary; width and height from the chosen handle. Release everything, including the handle and the context, on every path.
- `bond_heif_rgba(const uint8_t *src, size_t n, uint32_t stored_thumb, uint32_t threads, uint32_t, uint8_t *out, size_t cap)`: the same handle choice, then `heif_decode_image(handle, &img, heif_colorspace_RGBA, heif_chroma_interleaved_RGBA)` and copy each row's stride into `out` (pitch `w * 4`). `threads` may be passed to the plugin decoder when cheap, else document that it is ignored. Fail with 3 when `cap < w * h * 4`. Release the image, handle and context on every path.
- `bond_halve(const uint8_t *rgba, size_t n, uint32_t w, uint32_t h, uint8_t *out, size_t cap)`: box-average each 2x2 block of RGBA into one pixel, `dw = max(1, w / 2)`, `dh = max(1, h / 2)`; a 1-pixel side averages the single pixel it has. Fail with 3 when the input needs more than `n` bytes or `cap < dw * dh * 4`. Never read outside `n`.

Tests in `native/shim_tests.blood` through the `shim.blood` wrappers, writing only in `std.r#test.TempDir`, generating fixtures with `ffmpeg -f lavfi -i testsrc=size=WxH` (`-frames:v 1 -q:v 2`). At least 6:
- `jpeg_info_reads_the_size`: a 320x240 JPEG reports exactly `(320, 240)`.
- `jpeg_rgba_is_a_full_picture`: decoding fills `320 * 240 * 4` bytes, not all zero, through `jpeg_rgba(src, 1u32, mut buf)`.
- `halve_keeps_the_shape`: a handmade 4x4 RGBA pattern halves to 2x2 with the mean of each block, and a 5x3 one to 2x1.
- `halve_refuses_a_small_buffer`: the wrapper returns false when the buffer is a byte short.
- `a_non_jpeg_is_not_a_picture`: a text file gives `.None` from `jpeg_info` and false from `jpeg_rgba`.
- `heif_info_reads_the_size`: write a HEIF with `ffmpeg -f lavfi -i testsrc=size=320x240 -frames:v 1 -c:v libaom-av1` in a `.heif` container if ffmpeg accepts it; if this machine cannot write HEIF, report the exact command and its error instead of deleting the test.
- Optional: one more for the eighth-size decode (`eighths=8` gives an eighth-size picture) if turbojpeg accepts it.

Then the real gates, in order:
- `scripts/check native/shim.blood 6`
- `scripts/check native/build.blood 8` — must now print `PASS native/build.blood N tests`, N ≥ 8.
- `blood check core native app`
Never weaken or delete a test to pass. After three failed attempts at one step, stop and report.

Commit in two commits, only the files named above: first `feat(native): decode JPEG and HEIF in the shim` (shim.c, package.blood, shim_tests.blood, `pkg` lock file if it is tracked), then `feat(native): build copy files` for `native/build.blood` and `native/build_tests.blood`. Do not push, fetch, rebase or merge. Install nothing.

Report: status, files changed, each command with its exit code, both PASS lines, and risks — especially the `eighths` meaning, the HEIC fixture result and any libheif release path you could not test.
