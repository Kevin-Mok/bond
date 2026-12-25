Do join stage 2 from plans/bondly.md and nothing else: fill `native/build.blood` and add `native/build_tests.blood`.

1. Read `plans/bondly.md` (Contract, "native/build.blood", the copy-file table, Risks), `core/copyfile.blood`, `native/shim.blood`, `native/build.blood`, `native/shim.c` (the four decode/halve/BC7 runs) and `.agents/skills/blood-tui/SKILL.md` plus `references/traps.md`. Do not read `/home/kevin/coding/fondly/.local`.
2. Work only under your current folder; run `pwd` first. Edit only `native/build.blood` and `native/build_tests.blood`. Signatures are fixed; add the `needs`/`fails` the compiler asks for.
3. Blood is newer than your training. Do not guess syntax or APIs: use `blood guide TOPIC`, `blood map --sig 'NAME.*'`, or grep in `.ref/blood/pkg`. Export `PATH="$HOME/.blood/bin:$PATH" BLOOD_CC="$PWD/scripts/cc"`, run `scripts/vendor` once first.

`build_copies(src: str, m_file: str, l_file: Option<str>)`:
- Read `src` once with `std.fs`. Probe size: JPEG with `bondnative.jpeg_info`, else HEIC with `bondnative.heif_info(src, 0u32)`. Neither readable: return without writing anything.
- Decode the whole picture into an RGBA buffer `w * h * 4`: `jpeg_rgba(src, 1u32, mut buf)` or `heif_rgba(src, 0u32, 1u32, mut buf)`. A failed decode: return, no file.
- Medium chain `bondcore.copyfile.levels(w, h, 512u32)`, smallest first, down to 1x1. Sharp chain `levels(w, h, 2048u32)` keeping only levels whose long edge is at least 1024 — so `l_file` gets exactly the 1024 and 2048 levels, per the plan's `.bl` row (`0.7 + 2.8 MB`).
- Build the chain by halving down from the full RGBA: the dims of each step must equal the next element of `levels`, `(std.num.max(1u32, w / 2u32), std.num.max(1u32, h / 2u32))`. A dim mismatch is a bug: stop and report.
- Encode each level with `bondnative.bc7(rgba, w, h, mut out)` where `out` is `copyfile.level_bytes(w, h)` long. Reuse one level buffer per level.
- Write `m_file` = `copyfile.write_header(h)` then every encoded level in smallest-first order. Header: `date` = the file's modified time in nanoseconds, `size` = its byte count, `width`/`height` = the largest level's dims, `first_edge` = the long edge of the smallest level, `last_edge` = that of the largest, `provisional = false`. Use `fit`/`levels`, never hand-rolled arithmetic.
- Write `l_file` only when its chain is non-empty; when the source's long edge is at most 512, skip it and leave no file behind. Create any missing parent folder of each path.
- Never write anywhere except the two paths given. Overwriting an existing copy file is fine.

`first_picture(src: str, cache: str, m_file: str) -> bool`:
- If `m_file` exists and its first 64 bytes pass `read_header`, return true without touching `src`.
- Otherwise call `build_copies(src, m_file, .None)` and return whether `read_header` then succeeds.
- `cache` stays unused this stage; leave a `//` note saying the shared-thumbnail lookup lands with the loader. If lint rejects an unused parameter, report the rule instead of renaming the fixed signature.

Tests in `native/build_tests.blood`, all writing only in `std.r#test.TempDir`, generating their JPEG with `ffmpeg` (check it is on `PATH` first; skip-with-fail is not allowed, report instead). At least 8, these among them:
- `builds_medium_and_sharp`: a 3000x2000 JPEG gives a `.bm` at 512x341 and a `.bl` holding 1024x682 and 2048x1365; both headers read back with the right `width`, `height`, `first_edge`, `last_edge`, `size` and `date`.
- `file_bytes_match_the_level_chain`: each file's length is 64 plus the sum of `level_bytes` for its levels.
- `levels_are_smallest_first`: the first level in the file is the 1x1 one for `.bm`.
- `no_sharp_file_for_a_small_source`: a 640x480 JPEG writes `m_file` and leaves `l_file` absent.
- `first_picture_uses_an_existing_copy`: a second call with a valid `m_file` returns true and leaves the file byte-identical.
- `first_picture_builds_from_source`: with no `.bm` it returns true and the file reads back.
- `first_picture_is_false_for_a_missing_source`.
- `a_second_build_overwrites`: building twice leaves the same file length and a readable header.

Done-check: `scripts/check native/build.blood 8` prints `PASS native/build.blood N tests` with N ≥ 8 and exits 0. Never weaken or delete a test to pass. After three failed attempts at one step, stop and report.

Commit only those two files, subject `feat(native): build copy files`. Do not push, fetch, rebase or merge. Install nothing.

Report: status, files changed, each command with its exit code, the PASS line, and risks — especially HEIC (libheif has no HEVC encoder here, so no test covers it) and odd source dims.
