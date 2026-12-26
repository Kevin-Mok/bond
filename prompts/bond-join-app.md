Do join stage 3 card `app-shell` from `plans/bond.md` and nothing else.

Purpose: the first real Bond window. It opens a folder, lists it, draws tiles from the GPU pool, answers keys through `bondcore.on_key` and `bondcore.apply`, and runs the effects. Grid chrome, the full viewer, video, scenes and bench come in later cards and must not be built here.

Worktree: `/home/kevin/coding/bond/.worktrees/bond-app-shell`, branch `bond-app-shell`. Run `pwd` first and use only paths under it. `export PATH="$HOME/.blood/bin:$PATH"` and `export BLOOD_CC="$PWD/scripts/cc"` before every Blood command; run `scripts/vendor` once first.

Your files, and the only files you may edit or create:
- `app/main.blood` (the 13-line stub is yours to replace)
- `app/app.blood` and `app/app_tests.blood` (new)
- `app/grid.blood` and `app/grid_tests.blood` (new)
- `app/viewer.blood` and `app/viewer_tests.blood` (new)
Do not edit `app/pool.blood`, `app/sidebar.blood`, `app/list.blood`, `app/dialogs.blood`, `app/pickbar.blood`, `core/*`, `native/*`, existing tests, `plans/`, `prompts/`, `scripts/`, `pkg/`. Install nothing. Never open, copy or name the user's real photos, videos or folders; never read `/home/kevin/coding/fondly/.local`.

Read, in this order: `plans/bond.md` (Design, Targets, Contract, the join stage 3 section, Verification 1-4), `core/types.blood`, `core/state.blood`, `core/keys.blood`, `core/nav.blood`, `core/marks.blood`, `core/listing.blood`, `core/fsmodel.blood`, `core/viewing.blood`, `core/tiers.blood`, `core/pick.blood`, `core/pick_state.blood`, `app/pool.blood`, `app/loader.blood`, `app/sidebar.blood`, `app/list.blood`, `app/dialogs.blood`, `app/pickbar.blood`, `patches/ui/bc7.patch`. Prior art, read only: `app/spike_video.blood` for the window, `ui.Scene`/HostEvent/present loop and `EV_KEY`/`EV_TEXT` decoding; `app/spike_bc7.blood` for `upload_bc7` pages; `/home/kevin/coding/ranger-blood/app/gui/main.blood` and `app.blood` for the `ui.app.Runner` shape, fork/join tasks and the loader cycle; `/home/kevin/coding/fondly/src/main.rs`, `src/loader.rs` and `src/ui/grid.rs` for the behaviour spec. Blood is newer than your training: look up every API with `blood guide`, `blood map --sig`, or a grep in `.ref/blood/pkg`. Do not guess.

Fixed seams, so later cards do not drift:
```blood
// app/app.blood
pub fn app_view(s: bondcore.State, p: Pool, mut v: ui.View<bondcore.Action>)
// app/grid.blood
pub fn grid_view(s: bondcore.State, p: Pool, mut v: ui.View<bondcore.Action>)
pub fn lay_out_grid(mut s: bondcore.State, width: f32) -> bondcore.Geo
// app/viewer.blood
pub fn viewer_view(s: bondcore.State, p: Pool, mut v: ui.View<bondcore.Action>)
```

`app/main.blood`: `pub fn main() -> u8`, `provide` the host packages `blood-tui`'s traps file names, then run the app. It must print usage on `--help` and exit 0, and exit 2 with `bond: <message>` on a bad path or a bad `--pick` flag.

`app/app.blood`:
- Args, ported from Fondly's `parse_args`, `cache_arg` and `startup`: `bond [PATH]`, `bond --help`, `bond --pick open|save|dir --out FILE ...` through `bondcore.parse_pick`, and every other flag after the first `-` is ignored this card (they are scenes/bench). `--cache` is a later card: print `bond: --cache lands in a later card` and exit 3. A `--pick` value takes the path from `--dir`, else `$HOME/Downloads` when it is a readable folder, else `$HOME`.
- Prefs: `$XDG_STATE_HOME/bond/view`, or `$HOME/.local/state/bond/view`; `picker-view` for a picker. Defaults: picker is List, `Sort.ModifiedDesc`; otherwise Grid, `Sort.DateDesc`, thumbs on, and `columns` = `menu_columns()` from `app/list.blood` (Fondly's `DEFAULT_COLUMNS` equivalent). Load with `bondcore.load_prefs`; apply with `bondcore.set_prefs`; save on `Effect.SavePrefs` through `bondcore.save_prefs(file, bondcore.prefs_of(s))`. `BOND_SMOKE` runs set `prefs_file` to `.None` so no snapshot touches a user's choices.
- Startup: `std.sys.Fs` stat/canonicalize the path; a folder opens the grid, a file opens its own folder with that file selected and, when its `Kind` is not `.Other`, the viewer; no path opens the current folder. Fill `root`, `dir`, `entries` (`fsmodel.list_with` + `shown_entries` with `show_folders`), `subdirs`, `selected`. Bookmarks come from `fsmodel.bookmarks` at `$XDG_CONFIG_HOME/gtk-3.0/bookmarks` or `$HOME/.config/...`; a missing bookmark folder must never hold up the window. A picker calls `bondcore.pick_begin` and one `bondcore.apply(..., .Rescan, now)` so the filters take effect, and keeps `root` unset.
- Window: one window titled `Bond`, or the pick title; 1200x800, min 520x380; `Xft.dpi` scale from `bondcore` if any helper exists, else from the window info. The first frame must focus the root so keys arrive. Use `ui.app.Runner` with `open`, `next`, a shell that makes the window, and a draw closure that calls `app_view`; if Runner cannot give the app raw keys, use the spike's `ui.Scene` + `poll_inputs_with` loop instead and say so in the report.
- Keys: decode `EV_KEY`/`EV_TEXT` plus mods into `bondcore.KeyPress` and call `bondcore.on_key(s, press)`; send every returned `Action` through `bondcore.apply(s, a, now_ms)`; collect every `Effect`.
- Effects: `Quit` ends the loop (a `Effect.Quit` from `pick_cancel` included); `ShowSelected` keeps the selected tile inside `State.visible` (the app owns scrolling; no smooth scroll this card); `OpenFile` starts `xdg-open PATH` with `std.sys.Process`; `Trash` runs `gio trash -- PATH...`, passes the failure text or `""` to `bondcore.applied_trash(s, paths, error)`, then rescans; `SavePrefs`; `Fullscreen { on }` toggles the window full screen through the Runner or host; `WritePick` calls `bondcore.write_pick(pick, paths)`.
- Trash failure text must carry the command's own error, never a real path from a user's machine in a test.
- Pool: every frame, build `Look` from state (`first`/`last` are `State.visible`, `last` exclusive, `anchor` from the zoom anchor rules, `viewer`/`video` false), `bondcore.needs(look, entries.len())`, keys `bondcore.copy_key(entry.path)` for every entry; call `Pool.want`, hand up to 4 `Pool.next()` jobs to `Loader.want` (it needs `std.sys.Clock`, so the app provides `Clock.Live`), offer every `Loader.pump()` result through `Pool.offer`, then `Pool.pump(8 MB, upload, release)` where `upload` is `w.upload_bc7(class_edge, ready.w, ready.h, ready.data)` (edge 128/512/1024/2048 for S/M/K1/K2) and `release` releases the image. Builds go to `Loader.build` for the visible files only, never the whole folder. `State.visible` must be set by `lay_out_grid` so a 5,000-entry folder never draws every row.
- Loader threads: 0.0.22 has no detached task, so open one lexical `scope` around the loop, fork four `Loader.work(Loader.share(loader))` tasks inside it, and call `Loader.close(move loader)` before the scope ends; then join each task. `Loader.close` takes the handle by move. Never call `Loader.want` or `Loader.pump` after close.
- `app_view` mounts, in order: the grid or viewer screen, sidebar when `s.sidebar`, the status bar (`app/sidebar.blood`'s `statusbar`) or the picker bar (`app/pickbar.blood`'s `pickbar`) when `s.pick` is set, then `app/dialogs.blood`'s `dialogs`, then the error text. Mount `pickbar` at the root so its overlay is not clipped. Dialogs, menus and the error toast come from the existing cards: do not redraw them here.
- Config: the sharp folder and its cap come from `$XDG_CONFIG_HOME/bond/config` or `$HOME/.config/bond/config`, `sharp_dir=` and `sharp_cap_gb=` lines; pass them to `Loader.new`/`Store.new`. Unset means no sharp copies. A missing config file or sharp folder is not an error.

`app/grid.blood` (first version; `grid-chrome` adds the rest):
- `lay_out_grid` computes columns from `s.cell`, the window's grid width and the plan's gap, writes `s.cols`, `s.grid_w`, `s.visible` (first and exclusive last of the rows on screen, from the grid's own scroll offset) and returns the `Geo`. When the window is wide enough for the whole folder, `visible` covers every entry.
- `grid_view` draws one tile per visible entry at the cell size: the pool image through `Pool.image(key, cell_px * s.scale)`, else the tile's flat background with its name and kind label. It marks the selected tile and draws a mark badge for `s.marked`; a folder tile shows its name, never a mosaic yet. A left press selects, a double press opens; the tile menu, marquee, drag-out, zoom slider, top bar and mosaics are later cards.
- Tests for the layout arithmetic only: `visible_span_holds_the_rows_on_screen`, `one_row_when_the_cell_is_wider_than_the_grid`, `a_short_folder_shows_every_entry`, and `last_is_exclusive`. Use `std.r#test.TempDir`, never a real folder.

`app/viewer.blood` (flat version; `viewer-full` adds pan/zoom/rotate/video):
- `viewer_view` fills the screen, draws the selected photo with `Pool.image(key, longest window edge * scale)` rotated by `s.view.quarter_turns` and fitted by `s.view.zoom`/`s.view.pan`, and shows its name when the copy is not on the GPU yet. Escape/Back leaves through core keys; no gestures and no full-size upload this card.
- One test for the fit arithmetic: `fit_keeps_the_aspect_and_never_enlarges`.

`BOND_SMOKE`: when the environment variable holds milliseconds (for example `BOND_SMOKE=3000`), the app runs that long, then prints exactly one line to stderr `bond smoke dir=<dir> entries=<n> uploaded=<u>` — dir is `State.dir`, n is `entries.len()`, u is how many pool images the window uploaded — and exits 0. It must not write prefs, must not leave a window behind, and must exit even with no input.

Gates, in order. Each of them must be run and its exit code reported:
1. `scripts/check app/grid.blood 3` — must print `PASS app/grid.blood N tests`.
2. `scripts/check app/viewer.blood 1` — must print `PASS app/viewer.blood N tests`.
3. `blood check core native app` — `ok: check`.
4. `blood test core native app` — at least the stage 2 count of 351 passed, no new failures.
5. `blood build bond.main -o build/bond` — exit 0.
6. The smoke run, on a private Xvfb with software Vulkan, as `scripts/readme-capture` does it:
   `scripts/fixtures build/smoke --plain` then `Xvfb :99 -screen 0 2048x1152x24`, `VK_ICD_FILENAMES=/usr/share/vulkan/icd.d/lvp_icd.json`, `DISPLAY=:99 BOND_SMOKE=3000 build/bond build/smoke` — exit 0 and exactly one `bond smoke dir=... entries=362 uploaded=N` line with N ≥ 8. Write the run into `build/smoke/`; never a real folder.
Never weaken or delete a test to pass. After three failed attempts at one step, stop and report.

Commit only the named files, subject `feat(app): open the window and list a folder`. Do not push, fetch, rebase or merge; that overrides any general push instruction.

Report: status, files changed, every command with its exit code, the PASS lines, the full-suite count, the smoke line, and risks — especially what 0.0.22 could not express (keys, focus, full screen, uploads), anything you stubbed for later cards, and whether the loader ever blocked the loop.
