Do new join card `grid-actions` from `plans/bond.md` and nothing else.

Purpose: `grid-chrome` draws the top bar, the zoom slider, the drag box and drag-out, but every one of those needs to change state or ask the window for something, and the view gets `State` by read borrow. `Action` has no way to set the cell size, to run a drag box, or to start a drag out of the app. This card adds exactly those actions and their effects, so the next card only draws and sends.

Worktree: `/home/kevin/coding/bond/.worktrees/bond-grid-actions`, branch `bond-grid-actions`. Run `pwd` first and use only paths under it. Every Blood command needs `export PATH="$HOME/.blood/bin:$PATH" BLOOD_TOOLCHAIN=0.0.22 BLOOD_CC="$PWD/scripts/cc"`; run `scripts/vendor` once first. The toolchain store refuses the pin without `BLOOD_TOOLCHAIN`.

Your files, and the only files you may edit:
- `core/types.blood`
- `core/state.blood` and `core/state_tests.blood`
- `app/app.blood` — the effect loop only: one new match arm for `Effect.DragFiles`.
Do not edit `core/marquee.blood`, `core/marquee_tests.blood`, `app/grid.blood`, `app/grid_tests.blood`, any other `core/*`, `native/*`, `plans/`, `prompts/`, `scripts/`, `pkg/`. Install nothing. Never open, copy or name the user's real photos, videos or folders; never read `/home/kevin/coding/fondly/.local`.

Read first: `plans/bond.md` (Join stage 3, "The app seams are fixed"), `core/types.blood` (`Action`, `Effect`, `Geo`, `Marquee`), `core/state.blood` (`apply`), `core/marquee.blood` and `core/marquee_tests.blood` (`drag_begin`/`drag_to`/`drag_end` and the box's coordinate space), `core/state_tests.blood` (how apply-level tests build a `State`), `app/app.blood` (the effect loop near `.Trash`/`.Fullscreen`, and `window_loop`'s `mut sh: ui.Window`). Fondly's `src/ui/grid.rs` (`press_action`, `drag_item`, `zoom_slider`) and `src/ui/grid.rs`'s slider helpers are read-only reference. Blood is newer than your training: look up every API with `blood guide`, `blood map --sig`, or a grep in `.ref/blood/pkg`. Do not guess.

New actions, in `core/types.blood` (place them after `.CloseMenu`; add a doc line to each):
```blood
/// Set the grid's cell side and the column count the slider snapped to. Grid only.
SetCell(f32, u64)
/// Start a drag box at a grid point; `add` keeps the marks and `geo` is the laid-out grid.
DragBoxBegin((f32, f32), bool, Geo)
/// Move the open drag box to a grid point.
DragBoxTo((f32, f32))
/// Remove the drag box; `escaped` restores the marks from before the drag.
DragBoxEnd(bool)
/// Drag entry `i` to another app: the marked files when it is marked, else only it.
DragOut(u64)
```
New effect, beside the other effects:
```blood
DragFiles { paths: Vec<str> }
```

`apply` in `core/state.blood`:
- `.SetCell(cell, cols)` sets `s.cell = cell` and `s.snap_cols = .Some(cols)` and nothing else. Do not clamp: the caller clamps exactly as Fondly's `cell_for_cols` does (`SLIDER_MIN_CELL` 24, at most the grid width), and the grid's own tests pin that the slider can land on 24.
- `.DragBoxBegin(at, add, geo)` calls `drag_begin(mut s, at, add, geo)`; `.DragBoxTo(at)` calls `drag_to(mut s, at)`; `.DragBoxEnd(escaped)` calls `drag_end(mut s, escaped)`. Those three live in `core/marquee.blood` and already clear the menus, keep `picked` false, prune folders and restore marks; call them, change nothing in that file.
- `.DragOut(index)` answers `Effect.DragFiles { paths }`: when `index` is in range and `s.marked` holds that entry's path, `paths` is `s.marked.clone()` in entry order (already the order `marquee` keeps); otherwise `paths` holds only that entry's path. A folder path drags as itself, like Fondly. Out-of-range index answers an empty path list, and then no effect is pushed at all.
- These five actions must not clear the marks or close menus beyond what `marquee` already does: leave `clears_marked` alone, and do not add them to any gating list.
- `app/app.blood`'s effect loop gains, beside `.WritePick`:
```blood
.DragFiles { paths } => {
    let _ = sh.drag_files(paths.view_of())
},
```
`Window.drag_files` answers false on an empty list or a lost host; ignore the answer, do not set an error.

Tests in `core/state_tests.blood`, apply-level, no window and no TempDir (mirror how the existing `state_tests.blood` tests build a `State` with entries; read them first):
- `set_cell_takes_the_slider_columns`: `.SetCell(160.0, 4u64)` answers no effect, `cell == 160.0` and `snap_cols == .Some(4u64)`.
- `drag_box_begin_holds_a_box_and_no_marks`: `.DragBoxBegin((0.0, 0.0), false, geo)` with `geo` from the test's own layout answers an empty `marquee` before the drag, then `.Some` after, and `marked` stays empty.
- `drag_box_to_marks_the_tiles_under_it`: with the same fixtures `core/marquee_tests.blood` uses, `.DragBoxBegin` then `.DragBoxTo` marks the tiles the box covers and selects the nearest; reuse the coordinates that file proves.
- `drag_box_end_drops_the_box_and_keeps_the_marks`: `.DragBoxEnd(false)` answers `marquee == .None` and the marks from the drag.
- `an_escaped_drag_box_restores_the_marks`: mark two files, `.DragBoxBegin(at, true, geo)`, `.DragBoxTo` elsewhere, `.DragBoxEnd(true)`, and `marked` equals the two paths again, in entry order.
- `drag_out_carries_every_marked_file`: mark entries 1 and 3, `.DragOut(1)` answers one `Effect.DragFiles` whose `paths` are those two, in entry order.
- `drag_out_of_an_unmarked_file_carries_only_it`: `.DragOut(2)` with other files marked answers one `Effect.DragFiles` holding only entry 2's path.
Never weaken or delete a test to pass. No new test may need a real photo: build entries by hand, as the existing state tests do.

Gates, in order:
1. `scripts/check core/state.blood 10` — `PASS core/state.blood N tests`; the current count is 10, your new tests raise it.
2. `blood check core native app` — `ok: check`.
3. `blood test core native app` — no new failures; the current count is 388 passed, 0 failed. Failures inside vendored `pkg/` suites are not yours, but `blood test core native app` excludes them, so the run must be 0 failed.
4. `blood build bond.main -o build/bond` — exit 0.

Commit only the four named files, subject `feat(core): actions for the cell size, the drag box and drag-out`. Do not push, fetch, rebase or merge; that overrides any general push instruction.

Report: status, files changed, every command with its exit code, the PASS lines, the full-suite count, and risks — especially any state rule these actions touch by accident, and whether any other file needed an exhaustive-match arm for the new variants.
