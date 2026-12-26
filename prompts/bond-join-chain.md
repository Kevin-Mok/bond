Do join stage 3 card `loader-chain` from `plans/bond.md` and nothing else.

Purpose: `app-shell` had to read and reshape a whole copy file on the UI thread for every upload, because the loader hands `PoolReady` one non-square level while `Window.upload_bc7` wants a picture's whole **square** mip chain (the `bc7.patch` page). This card moves that work onto the loader's workers and adds the level size the grid and viewer need for aspect.

Worktree: `/home/kevin/coding/bond/.worktrees/bond-loader-chain`, branch `bond-loader-chain`. Run `pwd` first and use only paths under it. Every Blood command needs `export PATH="$HOME/.blood/bin:$PATH" BLOOD_TOOLCHAIN=0.0.22 BLOOD_CC="$PWD/scripts/cc"`; run `scripts/vendor` once first. The toolchain store refuses the pin without `BLOOD_TOOLCHAIN`.

Your files, and the only files you may edit:
- `app/loader.blood` and `app/loader_tests.blood`
- `app/pool.blood` and `app/pool_tests.blood`
- `app/app.blood` — removal only: the UI-thread chain build moves out of it. Change nothing else there.
Do not edit `core/*`, `native/*`, `app/grid.blood`, `app/viewer.blood`, `app/main.blood`, `plans/`, `prompts/`, `scripts/`, `pkg/`, existing tests outside the four named. Install nothing. Never open, copy or name the user's real photos, videos or folders; never read `/home/kevin/coding/fondly/.local`.

Read first: `plans/bond.md` (Design "Copies on disk", "GPU memory", the join stage 3 section), `core/copyfile.blood`, `core/tiers.blood`, `app/loader.blood`, `app/pool.blood`, `app/app.blood` (the `CopyBody`/`page_chain`/`frame_work` code), `patches/ui/bc7.patch` (the page layout and `bc7_chain_bytes`/`fill_bc7_chain`), `.agents/skills/blood-tui/references/traps.md`. Blood is newer than your training: look up every API with `blood guide`, `blood map --sig`, or a grep in `.ref/blood/pkg`. Do not guess.

Fixed new signatures:
```blood
// app/loader.blood
pub fn Store.page(s: Store, key: str, c: bondcore.Class) -> PoolReady needs { std.sys.Fs }

// app/pool.blood
pub fn Pool.size(p: Pool, key: str, px: f32) -> Option<(u32, u32)>
```
- `Store.page` returns a `PoolReady` whose `data` is the square page chain `Window.upload_bc7` takes: levels 4 px up to the class edge (`S` 128, `M` 512, `K1` 1024, `K2` 2048), smallest level first, exactly `bc7_chain_bytes(edge)` bytes. `w` and `h` are the copy level that class shows, so the shader can bound the picture inside the square page; that aspect is the whole reason this matters. Empty data, `w` 0 and `h` 0 for a missing, foreign, or short file, as `Store.read` already answers.
- Each page level is filled with the picture's BC7 blocks: take the copy level whose long edge is nearest `top_span >> (mips - 1 - i)` (the larger level on a tie, never above the top level), and lay its blocks over the square page level by whole 16-byte blocks. A level narrower than the page repeats/nearest-samples its blocks across the page, exactly as `app/app.blood`'s `page_chain` does today; keep that arithmetic and its comments. Never enlarge a copy level beyond the top class level. A top level smaller than the class edge still gives a full-length chain: the page's own `edge` decides the chain length, not the source picture.
- `Store.read` stays as it is for the pool's smaller sizes and for the tests; `Store.page` is what `Loader.want`/`Loader.work` read now. Both go through one header/level helper so the offset arithmetic exists once.
- `Pool.size` answers the level pixel size of the same slot `Pool.image` would return for `px` (smallest held class that covers `px`, else the largest held); `.None` when nothing of that key is uploaded. `Slot` already holds `rw`/`rh`; only an accessor is new.
- `app/app.blood`'s `frame_work` upload closure becomes `sh.upload_bc7(upload_edge(item.class), item.w, item.h, item.data.view_of())` with no file read; delete `CopyBody`, `copy_body`, `level_span`, `nearest_level` and `page_chain` from `app/app.blood` once nothing there calls them. The loader's `page_chain` keeps the name.
- Threading rules are unchanged: `Loader.want` queues, workers do every read, `.bm` reads up to 4 workers, `.bl` reads and builds share 2 slots, `Loader.close(move l)` + the scope's joins. A page read of a `.bl` is a sharp read and takes a slot.

Tests (TempDir only; pictures generated with `ffmpeg -f lavfi -i testsrc=...`):
- `page_chain_is_the_size_the_page_takes`: a built 320x240 `.bm` of class M gives `data.len() == sum of level_bytes over the square chain 4..512`, and `w`/`h` are the copy's level size.
- `page_chain_starts_at_four_pixels`: the smallest level's bytes are a 4x4 block (16 bytes) and the largest level is a full `edge`.
- `page_chain_of_a_missing_copy_is_empty`.
- Keep `Store.read`'s existing level-choice tests green (they must still pass unchanged).
- `Pool.size_reports_the_uploaded_level`: offer a `PoolReady` through `bondcore`'s path the existing pool tests use (fake upload is not needed for size), then ask `Pool.size(key, px)` for a covered and an uncovered `px`.
Never weaken or delete a test to pass.

Gates, in order:
1. `scripts/check app/loader.blood 10` — `PASS app/loader.blood N tests`.
2. `scripts/check app/pool.blood 22` — `PASS app/pool.blood N tests`.
3. `scripts/check app/app.blood 10` — the existing 12 must stay green after the deletions.
4. `blood check core native app` — `ok: check`.
5. `blood test core native app` — no new failures; the current count is 383 passed.
6. `blood build bond.main -o build/bond` — exit 0.
7. The smoke run on a private Xvfb with software Vulkan (`VK_ICD_FILENAMES=/usr/share/vulkan/icd.d/lvp_icd.json`), on a folder of generated fixtures under `build/`: `DISPLAY=:99 BOND_SMOKE=3000 build/bond build/chain-photos` must exit 0 and print exactly one `bond smoke dir=... entries=<fixtures>` line with `uploaded` at least 8. Copy files for a `BOND_SMOKE` run go to `build/smoke-state`; never a real cache.

Commit only the five named files, subject `feat(app): hand the GPU page chain from the loader`. Do not push, fetch, rebase or merge; that overrides any general push instruction.

Report: status, files changed, every command with its exit code, the PASS lines, the full-suite count, the smoke line, and risks — especially anything about block layout, level choice at a tie, aspect bounds, and whether any file read remains on the UI thread.
