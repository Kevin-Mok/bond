Do join stage 3 card `app-copies` from `plans/bond.md` and nothing else.

Purpose: the GPU pool asks for copies by key and class (`app/pool.blood`); nothing today can turn a key into BC7 bytes on disk, or build those files. This card adds the missing half: `bondcore` copy naming and the map from a `PoolJob` to a `PoolReady`, plus background builds.

Worktree: `/home/kevin/coding/bond/.worktrees/bond-app-copies`, branch `bond-app-copies`. Run `pwd` first and use only paths under it. `export PATH="$HOME/.blood/bin:$PATH"` and `export BLOOD_CC="$PWD/scripts/cc"` before every Blood command. Run `scripts/vendor` once after the first checkout command.

Your files, and the only files you may edit or create:
- `core/thumbs.blood` and `core/thumbs_tests.blood` (new)
- `app/loader.blood` and `app/loader_tests.blood` (new)
Do not edit `core/types.blood`, `core/copyfile.blood`, `core/state.blood`, `core/tiers.blood`, `native/*`, `app/pool.blood`, any existing test, `plans/`, `prompts/`, `scripts/`, `pkg/`. Install nothing. Never read or name the user's real photos, videos or folders; never read `/home/kevin/coding/fondly/.local`.

Read, in this order: `plans/bond.md` (Design "Copies on disk", "GPU memory", "Reading"; Contract; the join stage 3 section), then `core/copyfile.blood`, `core/tiers.blood`, `app/pool.blood`, `native/build.blood`, `native/shim.blood`, `core/sharpcap.blood`, `.agents/skills/blood-tui/SKILL.md` and `.agents/skills/blood-tui/references/traps.md`. Prior art you may copy and adapt (MIT, Kevin's, read only): `/home/kevin/coding/ranger-blood/core/thumbs.blood` for `md5_hex`, `thumb_path`, `thumb_ready`; `/home/kevin/coding/ranger-blood/app/gui/images.blood` and `decode.blood` for the Blood thread and mutex idiom; `/home/kevin/coding/fondly/src/loader.rs` and `src/thumbs.rs` for copy naming and level choice. Blood is newer than your training: look up every API with `blood guide TOPIC`, `blood map --sig 'NAME.*'` or a grep in `.ref/blood/pkg`. Do not guess.

`core/thumbs.blood` (`namespace bondcore`) — fixed signatures:
```blood
pub fn md5_hex(bytes: [u8]) -> str
pub fn copy_key(abs: str) -> str
pub fn copy_path(root: str, key: str, ext: str) -> str
pub fn thumb_path(cache: str, abs: str, edge: u32) -> str
pub fn thumb_ready(cache: str, abs: str, edge: u32) -> Option<str> needs { std.sys.Fs }
```
- `md5_hex` is RFC 1321 MD5 of the bytes as 32 lowercase hex digits. Port it from ranger-blood under the same name; the standard vectors (`""` → `d41d8cd98f00b204e9800998ecf8427e`, `"abc"` → `900150983cd24fb0d6963f7d28e17f72`) must pass.
- `copy_key(abs)` is `md5_hex` of `abs`'s UTF-8 bytes.
- `copy_path(root, key, ext)` is `<root>/<key[0..2]>/<key>.<ext>` with a single separator, no doubled slash, and the first two key digits as the folder. It never reads the disk.
- `thumb_path(cache, abs, edge)` is the freedesktop thumbnail cache path for the file URI of `abs`: `<cache>/<size>/<md5 of "file://" + abs>.<.png>`. Size names follow `edge`: 128 `normal`, 256 `large`, 512 `x-large`, 1024 `xx-large`; any other edge uses the smallest size name that is at or above it, and above 1024 `xx-large`. Verify against ranger-blood's function rather than memory, and test one known path.
- `thumb_ready` returns the path when that thumbnail file exists and is non-empty, else `.None`.

`app/loader.blood` (`namespace bond`) — fixed signatures, then the rules:
```blood
pub struct Store { m_root: str, sharp_root: Option<str> }
pub fn Store.new(cache: str, sharp_root: Option<str>) -> Store
pub fn Store.m_file(s: Store, key: str) -> str
pub fn Store.l_file(s: Store, key: str) -> Option<str>
pub fn Store.read(s: Store, key: str, c: bondcore.Class) -> PoolReady
pub fn Store.build(s: Store, src: str) -> bool
pub struct Loader
pub fn Loader.new(store: Store) -> Loader
pub fn Loader.want(mut l: Loader, job: PoolJob)
pub fn Loader.build(mut l: Loader, src: str, now_ms: u64)
pub fn Loader.pump(mut l: Loader) -> Vec<PoolReady>
pub fn Loader.close(mut l: Loader)
```
- Roots: `m_root` is `<cache>/m`, `sharp_root` is the configured sharp folder. `Store.m_file` is `copy_path(m_root, key, "bm")`; `Store.l_file` is `copy_path(sharp_root, key, "bl")`, `.None` with no sharp root.
- `Store.read` never blocks a frame longer than one level read. It opens the file that class `c` uses: S and M read `.bm`, K1 and K2 read `.bl`; with `.None` for the `.bl` path, K1 and K2 return an empty `PoolReady`. A missing or unreadable file, a wrong magic, a zero size, or a level that does not fit the file gives `PoolReady { key, class: c, w: 0u32, h: 0u32, data: Vec.new() }` — the pool treats empty data as a failed copy.
- Level choice: the largest level whose long edge is at or under the class edge (S 128, M 512, K1 1024, K2 2048), else the smallest level. The header is 64 bytes; the level's offset is 64 plus the bytes of every smaller level in the file, and its bytes are `bondcore.level_bytes(w, h)`. Read the header with `open` and `read_at` at offset 0, never `read_regular_bounded` (it refuses any file longer than its bound, which is what blocked stage 2).
- `PoolReady.w` and `.h` are the level's `w` and `h` from the level chain (`bondcore.levels(header.width, header.height, header.last_edge)`), never the header's largest size.
- `Store.build(src)` builds both files with `bondnative.build_copies(src, m_file, l_file)`: `.bm` always, `.bl` only when a sharp root is set. Skip the work when both existing files already match the source's size and nanosecond date; otherwise rebuild. Returns true when a `.bm` exists afterwards. Never write outside the two roots and never in a photo's own folder.
- `Loader` runs the reads on threads so the window loop never waits: 4 worker threads for `.bm` reads, and `.bl` reads share 2 slots with each other. `Loader.want` enqueues one job; `Loader.pump` drains finished `PoolReady` values in completion order; `Loader.close` stops and joins every thread. `Loader.build` enqueues a background copy build only when at least 500 ms have passed since the last `want`, as the Design says; with no sharp root it still builds `.bm`.
- If a thread idiom in 0.0.22 cannot express the two-slot rule, say so in the report and take the closest documented shape; do not silently serialise the whole loader.

Tests, in the two `_tests.blood` files, writing only in `std.r#test.TempDir`. Generate pictures with `ffmpeg -f lavfi -i testsrc=size=WxH -frames:v 1 -q:v 2` via `std.sys.Process`, or build a copy file directly through `bondnative.build_copies`. At least 5 in `core/thumbs_tests.blood` and 6 in `app/loader_tests.blood`, including:
- `md5_matches_the_rfc_vectors`
- `copy_key_is_the_paths_md5`
- `copy_paths_use_the_first_two_key_digits`
- `thumb_path_is_the_freedesktop_name`
- `thumb_ready_needs_a_non_empty_file`
- `read_gives_the_level_for_the_class` — a built 320x240 copy reads S at 128-edge blocks and M at the largest level at or under 512.
- `read_of_a_missing_copy_is_empty`
- `read_refuses_a_broken_header`
- `build_writes_the_medium_copy_and_no_sharp_copy_without_a_root`
- `build_writes_both_copies_with_a_sharp_root`
- `a_stale_copy_is_rebuilt` — change the source, rebuild, and the header's size changes.
- `want_then_pump_delivers_the_read` — one real job through the threads, drained with a bounded wait, never a sleep loop longer than 5 s.

Then the gates, in order:
1. `scripts/check core/thumbs.blood 5` — must print `PASS core/thumbs.blood N tests`.
2. `scripts/check app/loader.blood 6` — must print `PASS app/loader.blood N tests`.
3. `blood test core native app` — no new failures; the stage 2 count was 351 passed, so expect at least 351 plus yours.
4. `blood check core native app` — `ok: check`.
Never weaken or delete a test to pass. After three failed attempts at one step, stop and report.

Commit only the four files, subject `feat(app): read and build the BC7 copies`. Do not push, fetch, rebase or merge; that overrides any general push instruction.

Report: status, files changed, each command with its exit code, both PASS lines and the full-suite count, the level-choice and thumb-size decisions you made, and risks — especially the thread and slot shape, whether `.bl` reads could ever block the loop, and any API 0.0.22 could not express.
