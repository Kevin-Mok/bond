# Bond: a Blood port of Fondly where zooming never waits

**Status (2026-12-24): approved by Kevin at about 22:15. Steps run in the order below. No worker card starts before steps 1-4 have passed.**

**Name:** `bond` is the product name (Kevin, 2026-12-25). The directory, package namespace, this plan file, worktree prefixes and the GitHub repository keep `bond` until a rename card runs.

## Context

Fondly (Rust + Rune, `/home/kevin/coding/fondly`, `3058858`) lags when you zoom. Each zoom step asks for a different thumbnail size, so every visible tile is decoded from PNG again and uploaded as a new texture. Off-screen pictures may use only 32 MB, and above 1024 px the original is decoded again every time.

Kevin wants a full port to Blood in `/home/kevin/coding/bond` (empty today) that:
- never waits for a thumbnail while zooming, and spends disk space to get there
- plays videos inside the viewer with bvid's player (`/home/kevin/coding/vid-backend-blood`)
- decodes and scales pictures faster, with bvid's backend if that helps

**The last point was measured, and bvid's backend does not help pictures.** The speed comes from ready-made GPU-format copies on disk instead. bvid is used for video only.

The worker prompt is `prompts/bond-card.md`. The handoff is `.harness/bond/progress.md`.

## Decisions

| Question | Answer |
|---|---|
| Disk for sharp copies | Kevin: **100 GB cap in `/mnt/usb-8tb/thumbnails`** |
| Where videos play | Kevin: **inside the viewer**, falling back to bvid's own window |
| Small and medium copies | `~/.cache/bond` on the NVMe drive, about 6 GB, always kept |
| Name | `bond`, installed beside `fondly`. Fondly stays the default until Kevin switches |
| Git | `origin` is `git@github.com:Kevin-Mok/bond.git`. Push every commit after a fetch, a rebase and the gate; never force (Kevin, 23:14) |

**Approving this plan allows:** commits in `bond`, pushed to `origin`; downloading `bc7enc16.c/.h`; writing to `~/.cache/bond` and `/mnt/usb-8tb/thumbnails`; one message to the bvid session; launching the eco workers below.

**Ask Kevin again before:** any `sudo`; installing, changing default apps or the file picker; building sharp copies for the whole library (hours of USB disk use); opening anything upstream at anomalyco/blood.

## Facts measured on this machine (2026-12-24)

| Fact | Number | Effect on the design |
|---|---|---|
| PNG thumbnail decode, 256 / 512 / 1024 px | 1.8 / 5.9 / 27 ms | Too slow for hundreds of tiles per zoom step |
| 12.5 MP JPEG, libturbojpeg full / half / quarter / eighth | 53 / 42 / 33 / 29 ms | Decode once at half size and build every copy from it |
| Same JPEG on the video decoder | 187 ms + 1.2 s start | Loses to the CPU |
| 12.6 MP HEIC: video decoder / ffmpeg 4 threads | 127 / 125 ms | No gain |
| HEIC with libheif, 1 / 6 threads; stored thumbnail | 581 / 205 ms; 5 ms | Use libheif in-process. The stored thumbnail is an instant first picture |
| Video halfway frame, CPU / CUDA | 443-589 / 482-822 ms | Keep ffmpeg on the CPU |
| USB drive (`ST8000DM004`, **spinning**, ext4, automount), cold read of 700 KB / 3.7 MB | 22 / 65 ms median, 56 / 81 ms p95 | Sharp copies must be read ahead, two reads at a time |
| Files with a 512 px thumbnail already cached | 24,039 | These become medium copies without opening the originals |
| Free: `/home`, USB drive | 109 GB, 4.3 TB | |
| GPU | GTX 1070 8 GiB, about 5.2 GiB in use | Bond needs a fixed GPU budget |
| One bvid player | 1.45-1.98 GiB | Free pictures before a video opens |
| bvid's handoff, 21:30 (`88dd19d`) | GPU memory reached 7.6 of 8 GB; window took 0.8-3.7 s to appear; full screen dropped 15-22% at load 11-15 and 0 at load 5; the player quit by itself in 3 of about 8 full-screen runs, cause unknown | Embedding waits for the quit bug. Video is the last part to join |
| Screens | 3840x2160, 2048x1152, 1920x1080, all 60 Hz; `Xft.dpi` 135 | One frame is 16.7 ms. Scale is 1.41 |

Blood 0.0.22's window package (`pkg/ui/linux`) lacks things a full port needs:

| Missing | Where |
|---|---|
| More than 256 images or 1,024 drawn images per frame; mipmaps; compressed textures | `wgpu_linux.c:52-54`, `draw_images` at 998, `image_fs` in `shaders.wgsl.inc:776` |
| Right and middle mouse buttons (Blood already decodes them in `window/core.blood:61`) | `x11_linux.c` near 1218 |
| Desktop scale: fixed at 1.0 | `x11_linux.c:1054` |
| The X11 window id, needed to place a video inside the window | `shell_linux.h:203` |
| Dragging files out to other apps | absent |

## Prior art

| Source | Licence | Use |
|---|---|---|
| Fondly `src/*.rs` | MIT, Kevin's | Behaviour spec and about 385 tests to port |
| `ranger-blood` (`79385c7`) | MIT, Kevin's | Copy `core/thumbs.blood` (`md5_hex`, `thumb_path`, `thumb_ready`, `exif_orientation`) and `core/places.blood`; follow `app/gui/{main,app,decode,images}.blood` for the window loop and loader; adapt `scripts/{vendor,cc,card,check,merge-card}` and `.agents/skills/blood-tui` |
| bvid `native/` | Kevin's | `Player`, `Screen`, `Lock` |
| `richgel999/bc7enc16` | MIT or public domain | BC7 encoder in C, two files |
| Blood `pkg/ui` | MIT | Vendored, plus small patches |
| Photo viewers in Blood on GitHub | none found | |

## Design

### Copies on disk

Every picture gets BC7 copies. BC7 is a format the GPU reads directly: no decoding, and a quarter of the memory of plain pixels.

| File | Holds | Size per 3:2 photo | Where |
|---|---|---|---|
| `<md5>.bm` | 4, 8 … 128, 256, 512 px, **smallest first** | 234 KB (first 24 KB is enough for 128 px) | `~/.cache/bond/m/ab/` |
| `<md5>.bl` | 1024 px, then 2048 px | 0.7 + 2.8 MB | `/mnt/usb-8tb/thumbnails/ab/` |

- The name is the MD5 of the file's URI, as in the shared thumbnail cache. The header holds the source's date and size, so an edited photo replaces its own copy.
- Writes use `std.sys.Fs.write_atomic(path, bytes)`, as `ranger-blood/core/places.blood` does. Trashing a photo in Bond removes its copies.
- One decode builds both files: JPEG at the smallest scale with a long edge of at least 1,900 px, resized to 2048, then halved down. Never enlarge.
- First picture, in this order: existing `.bm`; shared 512 px thumbnail (saved as final `.bm`); HEIC stored thumbnail, shared 256 px thumbnail or EXIF preview (saved and marked provisional).
- Cap: once a day and after `--build-cache`, list the sharp folder. Above 100,000,000,000 bytes, delete the files with the oldest date until 95% of the cap. Opening a sharp copy updates its date at most once a day. **Only names matching 32 hex digits + `.bl` inside two-hex-digit folders may ever be deleted.**
- The sharp folder and cap come from `~/.config/bond/config` (`sharp_dir=`, `sharp_cap_gb=`). Unset means no sharp copies are kept. If the drive is absent, medium copies still show and nothing blocks.

### GPU memory: 512 MB of copies

| Class | Texture page | Layers per page | Pages | Holds | MB |
|---|---|---|---|---|---|
| S, 128 px | 128², 6 mips | 256 | 32 | 8,192 | 179 |
| M, 512 px | 512², 8 mips | 64 | 9 | 576 | 201 |
| K1, 1024 px | 1024², 1 level | 32 | 2 | 64 | 67 |
| K2, 2048 px | 2048², 1 level | 4 | 3 | 12 | 50 |

- The GPU blends between mip levels, so one M copy is right at every size up to 512 px. Zooming in that range loads **nothing**.
- Originals for 100% view get another 256 MB. Total 768 MB; Fondly's limit was 300 MB.
- Opening a video frees the originals and K2 first, leaving at most 450 MB.
- Uploads are limited to 8 MB per frame. Originals go up in rows over several frames while the sharp copy stays on screen.

### What is loaded, most urgent first

1. S for visible tiles, then M for visible tiles.
2. M for two screens on each side, nearest first.
3. S for the rest of the folder, up to 8,192 nearest.
4. From 256 px per tile: K1 for visible tiles, nearest to the zoom anchor first. K1 is only needed above 512 px, about four zoom steps later.
5. K2 for the selected photo and its two neighbours. In the viewer, also their originals.

The zoom anchor is the tile under the pointer, or the selected tile for keyboard zoom.

A tile keeps its current picture until a sharper one is on the GPU, then fades over 120 ms (`Style.fade_enter`). Tiles snap to their new place and size, with fades and scaling only: `glide-spike` failed, because `View.shared` does not animate a same-node reflow, a FLIP spring needs about two seconds per reflow to stay continuous, sizes never animate in 0.0.22, and the whole grid glides, offscreen tiles included. The same tag still grows a tile into the viewer.

### Reading

- 4 threads for the NVMe drive. **2 slots for the USB drive**, shared by sharp copies and any original on the same device.
- Background building uses a USB slot only after 500 ms without a request from the screen.
- Only worker threads touch the USB drive for pictures.

### Video in the viewer

- `scripts/vendor` copies bvid's `native/` at a pinned commit into `pkg/bvnative`, as it does for Blood's packages. Bond never edits bvid's repo.
- One `Player` per window, drawing into `Screen.child(parent = Bond's window id)`. Options: bvid's (`vo=gpu-next`, `gpu-api=vulkan`, `vulkan-swap-mode=mailbox`, `hwdec=nvdec`, `hwdec-extra-frames=1`) plus `wid`, `osc=no`, `input-default-bindings=no`, `input-vo-keyboard=no`, `input-cursor-passthrough=yes`, `keep-open=yes`.
- Nothing in Blood can draw over that child window. The controls (play, seek, time, volume) sit in a 44 pt bar **below** the video. In full screen the bar hides after 2 s and the video grows into its place.
- The halfway picture shows until the player reports `Loaded`. Bond holds bvid's `Lock.shared()` while playing, so the wallpaper pauses.

### Everything else

The rest matches Fondly's README and `src/ui/theme.rs`: grid, list, mosaics, sidebar, bookmarks, history, sorting, type-ahead, marks, drag box, menus, create, trash after confirm, hidden files, drag out, viewer, `--cache`, `--pick`, scenes, bench. Two deliberate changes: mosaics are drawn live from S and M copies instead of being composed as images, and `core` returns `Effect` values instead of calling the window.

## Targets

| Check | Fondly's budget | Bond |
|---|---|---|
| Zoom from 96 pt to full width and back, 312 photos, copies built | none | **0 tiles without a picture, 99% of frames within 16.7 ms, none above 33 ms** |
| Tile sharp after zoom stops, up to 512 px / above | none | 1 frame / 400 ms |
| Launch | 200 ms | 200 ms |
| Known folder visible | 300 ms | 150 ms |
| New folder: first pictures / sharp | 3 s / 6 s | 1 s / 6 s |
| Next photo, preloaded / cold JPEG / cold HEIC | 1 frame / 200 / 600 ms | 1 frame / 200 / 400 ms |
| Video starts | external app | 1 s, picture shown until then. bvid needs 0.8-3.7 s today, so this depends on bvid |
| GPU memory, idle CPU | 300 MB, 0.5% | 768 MB (450 with video), 0.5% |

## Contract

The orchestrator commits these first, with stubs. Signatures are fixed. Namespaces: `bondcore`, `bondnative`, `bond`.

**`core/types.blood`** ports `src/types.rs`: same names, fields and variants for `Kind, Entry, Sort, SortKey, Screen, Prefs, Pick, Naming, NewKind, Pane, Geo, Ask, Action, State`. Mapping: `PathBuf`/`Arc<Path>` → `str`, `usize` → `u64`, `i32` → `i64`, `[f32; 2]` → `(f32, f32)`, `View` → `PhotoView`. Dropped: `Tier, Want, Slot, SlotKey`. New:

```blood
pub enum Key { Char { text: str }, Enter, Escape, Backspace, Delete, Left, Right, Up, Down, Home, End, PageUp, PageDown, F { n: u8 } }
pub struct KeyPress { key: Key, ctrl: bool, shift: bool, alt: bool }
pub enum Effect { Quit, ShowSelected, OpenFile { path: str }, Trash { paths: Vec<str> }, SavePrefs, Fullscreen { on: bool }, WritePick { paths: Vec<str> } }
pub enum Class { S, M, K1, K2, Full }
pub struct Need { index: u64, class: Class }
pub struct Look { cell_px: f32, cols: u64, rows: u64, first: u64, last: u64, anchor: u64, selected: u64, viewer: bool, video: bool }
```

**`core/state.blood`** (orchestrator): `pub fn apply(mut s: State, a: Action, now_ms: u64) -> Vec<Effect> needs { std.sys.Fs }` sends each action to the card functions below.

**`native/shim.c`** (0 = success; `out` buffers belong to the caller; wrapped in `native/shim.blood`):

```c
int32_t bond_jpeg_info(const uint8_t *src, size_t n, uint32_t *w, uint32_t *h);
int32_t bond_jpeg_rgba(const uint8_t *src, size_t n, uint32_t eighths, uint8_t *out, size_t cap);
int32_t bond_heif_info(const uint8_t *src, size_t n, uint32_t stored_thumb, uint32_t *w, uint32_t *h);
int32_t bond_heif_rgba(const uint8_t *src, size_t n, uint32_t stored_thumb, uint32_t threads, uint8_t *out, size_t cap);
int32_t bond_halve(const uint8_t *rgba, size_t n, uint32_t w, uint32_t h, uint8_t *out, size_t cap);
int32_t bond_bc7(const uint8_t *rgba, size_t n, uint32_t w, uint32_t h, uint8_t *out, size_t cap);
```

**`native/build.blood`**: `build_copies(src: str, m_file: str, l_file: Option<str>)` and `first_picture(src: str, cache: str, m_file: str) -> bool`.

**`patches/ui/*.patch`**, applied by `scripts/vendor` with `git apply`:

```blood
pub fn ui.Window.upload_bc7(mut w: ui.Window, edge: u32, width: u32, height: u32, data: [u8]) -> ui.ImageId  // none when no layer is free
pub fn ui.Window.begin_rows(mut w: ui.Window, width: u32, height: u32) -> ui.ImageId
pub fn ui.Window.put_rows(mut w: ui.Window, id: ui.ImageId, y: u32, rows: u32, rgba: [u8]) -> bool
pub fn ui.Window.x11_id(w: ui.Window) -> u64
pub fn ui.Window.drag_files(mut w: ui.Window, paths: [str]) -> bool
```

The C host keeps the page and layer behind each `ImageId`, so Blood's drawing code stays unchanged. The shader keeps `uv` half a texel inside the picture at the mip it samples, so neighbouring data never bleeds in.

## Orchestrator steps (Claude, in order)

Kevin's choice at about 22:15: one eco worker does each step, one at a time. The orchestrator reruns every check, reads the diff and judges every screenshot.

1. **`bootstrap`**: the repo, plan and prompt already exist. Add the workspace, licence, README, `AGENTS.md`, `.gitignore` (`pkg/ .ref/ .worktrees/ .local/ build/`), scripts, skill, generated fixtures and all contract stubs. `scripts/cc` adds `libturbojpeg.so`, `libheif.so` and `libmpv.so` links, as bvid's does. `scripts/card` must look for cards in table rows (``^| **`CARD`**``), because ranger-blood's version expects them at the start of a line. Gate: `blood check` exits 0. Two eco runs, one at a time, in the main checkout: `bootstrap` (`prompts/bond-bootstrap.md`, the scaffold), then `bootstrap-contract` (`prompts/bond-contract.md`, the stubs and fixtures).
2. **`bvid-contract`**: message session `bvid-video-player-terminal`. Bond will embed `bvnative` at a pinned commit and needs `Screen.resize(win, w, h)` and `Screen.hide(win)`, because `Screen` can only move a window today. Its `gui-app` card is not built, so Bond runs the go/no-go test once and shares the result. Ask for the state of the full-screen quit bug. If bvid cannot add them, `bondnative` declares `XResizeWindow` and `XUnmapWindow` itself.
3. **Three tests that can change the plan**, before any worker starts:

| Test | Go when | Otherwise |
|---|---|---|
| **`bc7-spike`**: shim, encoder and texture pages; draw 600 tiles while the size sweeps 96 → 1024 pt | 99% of frames within 16.7 ms; encoder at least 8 MP/s per thread; no edge bleeding in a screenshot | Slow encoder: single-partition mode only. BC7 unavailable: plain pixels in the same pages, a quarter as many layers |
| **`glide-spike`**: `View.shared` on 500 tiles while the column count changes | No frame above 33 ms; tiles do not jump while scrolling | Drop the glide, keep fades and scaling |
| **`video-spike`**: mpv child window moved, resized and full-screened for 30 s in i3 | No flicker, controls stay visible, keys reach Bond | After 3 attempts: open `bvid FILE` in its own window, tell Kevin |

4. **`host-patches`**: mouse buttons, `Xft.dpi` scale, file drag-out (the window id came with `video-spike`). One patch file each, each with a check run in `xvfb-run`.
5. **Launch the worker cards**, then review and merge each.
6. **Join**: `core/state.blood`, `native/build.blood`, `native/shim.c` (the five decode, halve runs `bootstrap-contract` left stubbed; added 2026-12-25 after the first join card found them), `native/package.blood` (`-O2`, because bc7enc16's `params_init` is a C99 `inline` nothing else defines), `app/{main,app,loader,grid,viewer,video,scenes,bench}.blood`. These hold the speed-critical behaviour, so Claude writes them. One eco card at a time in `.worktrees/bond-join-build`; see `docs/postmortem/2026-12-25-join-build-shim-stub.md`.
7. **`install`**: `scripts/install [--uninstall] [--portal]`, `packaging/bond.desktop`. `fondly-portal` already accepts `FONDLY_BIN`, so it can run `bond --pick` unchanged.

## Worker cards

Rules for every card:
- Edit only the named file and its sibling `_tests.blood`. Everything else is forbidden.
- **RED:** port the listed Rust tests under the same names, and see them fail against the stub. **GREEN:** the least code that passes. Drop a test only when the card says so.
- **Done-check:** `scripts/check FILE MIN` prints `PASS FILE N tests` with N ≥ MIN and exits 0.
- **Report:** status, files, commands with exit codes, risks.
- Tests write only in `std.r#test.TempDir`.
- Launch: `scripts/card CARD`. It makes `.worktrees/bond-CARD` and runs `opencode run -m 'opendesign/deepseek-v4.1-flash-eco'` through `handoff-sa` with the saved prompt.

### Wave 1: no dependencies

| Card | File | From (Rust) | MIN | Commit |
|---|---|---|---|---|
| **`sorting`** | `core/sorting.blood` | `sorting.rs` | 4 | `feat(core): sort files and folders` |
| **`zoom-math`** | `core/zoom.blood` | `zoom.rs` without `want_for` | 6 | `feat(core): add zoom math` |
| **`mosaic`** | `core/mosaic.blood` | `mosaic.rs` without `cover`, `compose` | 10 | `feat(core): lay out folder mosaics` |
| **`prefs-labels`** | `core/listing.blood` | `listing.rs` | 5 | `feat(core): load and save preferences` |
| **`fs-list`** | `core/fsmodel.blood` | `fsmodel.rs` | 21 | `feat(core): list folders and bookmarks` |
| **`marquee`** | `core/marquee.blood` | `marquee.rs` | 7 | `feat(core): select with a drag box` |
| **`details`** | `core/details.blood` | `details.rs` without `request` | 4 | `feat(core): read lengths and item counts` |
| **`pick-args`** | `core/pick.blood` | `pick.rs` | 7 | `feat(core): parse file picker options` |
| **`keys`** | `core/keys.blood` | `keys.rs` | 20 | `feat(core): map keys to actions` |
| **`tiers`** | `core/tiers.blood` | new | 14 | `feat(core): choose which copies to load` |
| **`copy-format`** | `core/copyfile.blood` | new | 12 | `feat(core): define the copy file format` |
| **`sharp-cap`** | `core/sharpcap.blood` | new | 8 | `feat(core): keep sharp copies under the cap` |

Signatures:

```blood
sort_folders(mut v: Vec<Entry>, sort: Sort)            sort_files(mut v: Vec<Entry>, sort: Sort)
step(cell: f32, up: bool, max: f32) -> f32
zoom_at(v: PhotoView, factor: f32, pointer: (f32, f32), win: (f32, f32), img: (f32, f32)) -> PhotoView
actual_size(v: PhotoView, win: (f32, f32), img: (f32, f32), scale: f32) -> PhotoView
mosaic_seed(path: str) -> u64      mosaic_pick(len: u64, count: u64) -> Vec<u64>      mosaic_layout(aspects: [f32], seed: u64) -> Vec<Pane>
load_prefs(file: str, fallback: Prefs) -> Prefs        save_prefs(file: str, p: Prefs)        ext_text(e: Entry) -> str        date_label(seconds: i64) -> str
list_with(dir: str, sort: Sort, hidden: bool) -> (Vec<Entry>, Vec<Entry>)      shown_entries(show_folders: bool, folders: Vec<Entry>, files: Vec<Entry>) -> Vec<Entry>
bookmarks(file: str) -> Vec<(str, str)>
hits(from: (f32, f32), to: (f32, f32), cols: u64, size: (f32, f32), gap: f32, len: u64) -> Vec<u64>
drag_begin(mut s: State, at: (f32, f32), add: bool, geo: Geo)      drag_to(mut s: State, at: (f32, f32))      drag_end(mut s: State, escaped: bool)
probe_length(path: str) -> Option<u32>      count_items(dir: str) -> Option<u64>      length_label(seconds: u32) -> str      wanted(s: State) -> Vec<Ask>
parse_pick(args: [str]) -> Pick fails { PickError }      glob_match(glob: str, name: str) -> bool      pick_shows(p: Pick, e: Entry) -> bool      write_pick(p: Pick, paths: [str])
on_key(s: State, k: KeyPress) -> Vec<Action>
class_for(px: f32) -> Class      needs(l: Look, len: u64) -> Vec<Need>      best(have: [Class], px: f32) -> Option<Class>
fit(w: u32, h: u32, edge: u32) -> (u32, u32)      level_bytes(w: u32, h: u32) -> u64      levels(w: u32, h: u32, edge: u32) -> Vec<Level>
write_header(h: CopyHeader) -> Vec<u8>      read_header(b: [u8]) -> Option<CopyHeader>      small_prefix(h: CopyHeader) -> u64
is_sharp_name(folder: str, name: str) -> bool      to_delete(files: [SharpFile], cap: u64) -> Vec<str>
```

Exact rules for the three new cards:
- **`tiers`**: `class_for` gives S up to 128 px, M up to 512, K1 up to 1024, K2 up to 2048, otherwise Full. `needs` follows "What is loaded" exactly, with no duplicate pairs, and gives no K2 or Full when `video` is true. `best` gives the smallest class that covers `px`, else the largest present. Port these from `state.rs`: the tests named `request_*`, `second_request_*`, `grid_loading_*`, `other_files_*`, `a_plain_list_*`.
- **`copy-format`**: 64-byte little-endian header: `BNDC`, version `u32` = 1, source date in ns `i64`, source size `u64`, width `u32`, height `u32`, first edge `u32`, last edge `u32`, flags `u32` (bit 0 = provisional), 20 zero bytes. Levels follow smallest first. A level of w x h takes `ceil(w/4) * ceil(h/4) * 16` bytes; each level halves with a minimum of 1. `fit` never enlarges. `read_header` gives `.None` for a wrong magic, version, a zero size or an edge above 2048. Test 3:2, 1x1, 5000x20 and 100x100.
- **`sharp-cap`**: `SharpFile { path: str, bytes: u64, used: i64 }`. At or under the cap: nothing. Above it: oldest `used` first until the total is at most 95% of the cap. `is_sharp_name` accepts only a folder of 2 lowercase hex digits and a name of 32 lowercase hex digits + `.bl` whose first two digits match the folder.

### Wave 2: need wave 1

| Card | File | From (Rust) | Needs | MIN | Commit |
|---|---|---|---|---|---|
| **`state-nav`** | `core/nav.blood` | `state.rs`: go, history, typing, moving, sorting, folder toggles | `sorting`, `fs-list` | 28 | `feat(core): move between folders and files` |
| **`state-marks`** | `core/marks.blood` | `state.rs`: marks, menu, delete, rescan | `sorting`, `fs-list` | 24 | `feat(core): mark, delete and rescan` |
| **`state-viewer`** | `core/viewing.blood` | `state.rs`: grid and viewer zoom, 100%, rotate, leave | `zoom-math` | 11 | `feat(core): control the viewer` |
| **`naming`** | `core/naming.blood` | `naming.rs` | `fs-list` | 7 | `feat(core): create files and folders` |
| **`pool`** | `app/pool.blood` | new, after `ranger-blood/app/gui/images.blood` | `tiers`, `copy-format` | 14 | `feat(app): keep copies on the GPU` |
| **`view-sidebar`** | `app/sidebar.blood` | `ui/sidebar.rs`, `ui/statusbar.rs` | none | 4 | `feat(app): add sidebar and status bar` |
| **`view-list`** | `app/list.blood` | `ui/list.rs` | `prefs-labels`, `details` | 12 | `feat(app): add the list view` |
| **`view-dialogs`** | `app/dialogs.blood` | `ui/naming.rs`; `context_menu` in `ui/grid.rs`; `confirm_dialog` in `main.rs` | none | 6 | `feat(app): add dialogs and menus` |

```blood
go(mut s: State, dir: str)      go_back(mut s: State)      go_forward(mut s: State)      go_up(mut s: State)
open_selected(mut s: State) -> Vec<Effect>      select(mut s: State, index: u64)      move_by(mut s: State, by: i64)
type_text(mut s: State, text: str, now_ms: u64)      set_sort(mut s: State, sort: Sort)      toggle_folders(mut s: State)      toggle_hidden(mut s: State)
toggle_mark(mut s: State, index: u64)      mark_to(mut s: State, index: u64)      mark_all(mut s: State)      open_menu(mut s: State, index: u64, at: (f32, f32))
ask_delete(mut s: State)      confirm_delete(mut s: State) -> Vec<Effect>      trash_result(mut s: State, paths: [str], error: str)      rescan(mut s: State)
grid_zoom(mut s: State, up: bool, max: f32)      viewer_zoom(mut s: State, up: bool, pointer: (f32, f32))      show_actual(mut s: State)
turn(mut s: State, quarter_turns: i64)      leave_viewer(mut s: State)      note_full_size(mut s: State, index: u64, size: Option<(f32, f32)>)      neighbour(s: State, from: u64, by: i64) -> Option<u64>
check_name(name: str) -> str      ask_name(mut s: State, kind: NewKind)      confirm_name(mut s: State)      cancel_name(mut s: State)
Pool.new() -> Pool      Pool.want(mut p: Pool, needs: Vec<Need>, keys: [str])      Pool.next(mut p: Pool) -> Option<PoolJob>      Pool.offer(mut p: Pool, r: PoolReady)
Pool.pump(mut p: Pool, budget: u64, upload: |PoolReady| -> ui.ImageId, release: |ui.ImageId| -> ()) -> u64      Pool.image(p: Pool, key: str, px: f32) -> Option<ui.ImageId>
sidebar(s: State, mut v: ui.View<Action>)      statusbar(s: State, mut v: ui.View<Action>)      list_view(s: State, p: Pool, mut v: ui.View<Action>)      dialogs(s: State, mut v: ui.View<Action>)
```

- **`pool`** rules: limits per class are the "Holds" column. When full, release the least recently wanted image that is not in the current `needs`; if all are needed, skip the upload. `pump` stops before exceeding `budget` bytes but always uploads one. An unreadable copy is tried once, then marked failed until its key changes. Tests pass a fake `upload`.
- `check_name` returns an empty string when the name is fine, otherwise Fondly's message.

### Wave 3: need wave 2

| Card | File | From | Needs | MIN | Commit |
|---|---|---|---|---|---|
| **`pick-state`** | `core/pick_state.blood` | `pick_state.rs` | `pick-args`, `state-nav`, `state-marks` | 23 | `feat(core): run the file picker` |
| **`view-pickbar`** | `app/pickbar.blood` | `ui/pickbar.rs` | `pick-args` | 5 | `feat(app): add the file picker bar` |

```blood
pick_begin(mut s: State, p: Pick)      pick_choice(s: State) -> Vec<str>      pick_open(mut s: State) -> Vec<Effect>      pick_accept(mut s: State) -> Vec<Effect>
pick_cancel(mut s: State) -> Vec<Effect>      pick_overwrite(mut s: State) -> Vec<Effect>      pick_keep(mut s: State)      pick_filter(mut s: State, index: u64)      pick_preview(mut s: State)
pickbar(s: State, p: Pick, mut v: ui.View<Action>)
```

### Shards

Each card is one shard: branch `bond-CARD`, worktree `.worktrees/bond-CARD`, owning only its file and tests. No two cards share a file. At most 6 workers run at once. Claude reruns the done-check, reads the diff, and merges with `scripts/merge-card CARD FILE MIN`. One retry with the failure text, then Claude finishes the card. Workers cannot see pictures, so Claude checks every view by screenshot.

### Join stage 3 cards

Step 6's app files are new, so they ship as sequential shards, one eco worker at a time. Each worker edits only the files its brief names; the next card may edit the same file, because cards never run together.

| Card | Files | Holds | Done-check |
|---|---|---|---|
| **`app-copies`** | `core/thumbs.blood`, `app/loader.blood` | copy keys and paths, shared thumbnails, level reads from `.bm`/`.bl`, background builds, NVMe/USB slots | `scripts/check core/thumbs.blood 5` and `scripts/check app/loader.blood 6` |
| **`loader-chain`** | `app/loader.blood`, `app/pool.blood` | the square BC7 page chain a `Window.upload_bc7` page takes, and the level's own size, so no file is read on the UI thread | `scripts/check app/loader.blood 9` and `scripts/check app/pool.blood 22` |
| **`app-shell`** | `app/main.blood`, `app/app.blood`, `app/grid.blood`, `app/viewer.blood` | args, prefs, window loop, keys, `apply`, effects, trash/open, pool pump, grid tiles, flat viewer | `blood check core native app` 0 plus the `BOND_SMOKE` window run |
| **`grid-actions`** | `core/types.blood`, `core/state.blood`, `app/app.blood` | the actions a view can only send: `SetCell`, `DragBoxBegin`/`DragBoxTo`/`DragBoxEnd`, `DragOut`, and the `DragFiles` effect the app hands to `Window.drag_files` | `scripts/check core/state.blood N` |
| **`grid-chrome`** | `app/grid.blood` | top bar, zoom slider, tile menus, drag box drawing, drag-out gesture, selection chrome, tile aspect from `Pool.size` | `scripts/check app/grid.blood N` |
| **`folder-mosaic`** | `app/grid.blood`, `app/pool.blood` | folder tiles draw a live mosaic from the folder's own S/M copies, replacing the flat folder label | `scripts/check app/grid.blood N` and `scripts/check app/pool.blood N` |
| **`window-size`** | `app/app.blood` | the layout learns the real window size: `ui.Window.pixel_size` answers `0x0` for a live window, so `State.win`/`scale` stay at the 1200 pt default and the grid lays out 5 columns inside a 3830 px window | `scripts/check app/app.blood N` plus a real-window screenshot at two sizes |
| **`video-thumbs`** | `app/app.blood`, `app/loader.blood`, `native/build.blood` | video tiles get a thumbnail: the frame at `duration / 2` from `ffmpeg` on a builder thread, halved and BC7-encoded through the existing `native/build` path, because the pool pipeline skips every `Kind.Video` entry today | `scripts/check app/loader.blood N` and `scripts/video-fixtures --check` |
| **`viewer-full`** | `app/viewer.blood` | pan/zoom/rotate, 100%, full-size uploads, next/previous, video seam | `scripts/check app/viewer.blood N` |
| **`app-video`** | `app/video.blood` | bvid `Player` child window, bar, full screen, quit reasons | `scripts/check app/video.blood N` |
| **`scenes-bench`** | `app/scenes.blood`, `app/bench.blood` | `--scene`, `--snap`, `BOND_BENCH` rows | `scripts/check app/bench.blood N` |

The app seams are fixed, so later cards do not drift:

```blood
// app/app.blood
pub fn app_view(s: bondcore.State, p: Pool, mut v: ui.View<bondcore.Action>)
// app/grid.blood
pub fn grid_view(s: bondcore.State, p: Pool, mut v: ui.View<bondcore.Action>)
pub fn lay_out_grid(mut s: bondcore.State, width: f32) -> bondcore.Geo
// app/viewer.blood
pub fn viewer_view(s: bondcore.State, p: Pool, mut v: ui.View<bondcore.Action>)
// app/loader.blood
pub struct Store { m_root: str, sharp_root: Option<str> }
pub fn Store.new(cache: str, sharp_root: Option<str>) -> Store
pub fn Store.m_file(s: Store, key: str) -> str
pub fn Store.l_file(s: Store, key: str) -> Option<str>
pub fn Store.read(s: Store, key: str, c: bondcore.Class) -> PoolReady
pub fn Store.page(s: Store, key: str, c: bondcore.Class) -> PoolReady
pub fn Store.build(s: Store, src: str, kind: bondcore.Kind) -> bool
pub fn Pool.size(p: Pool, key: str, px: f32) -> Option<(u32, u32)>
pub struct Loader
pub fn Loader.new(store: Store) -> Loader
pub fn Loader.share(l: Loader) -> Loader
pub fn Loader.work(move l: Loader)
pub fn Loader.want(mut l: Loader, job: PoolJob) needs { std.sys.Clock }
pub fn Loader.build(mut l: Loader, src: str, kind: bondcore.Kind, now_ms: u64)
pub fn Loader.pump(mut l: Loader) -> Vec<PoolReady>
pub fn Loader.close(move l: Loader)
```

0.0.22 has no detached task: `fork` is refused outside a lexical `scope`, so the app opens the scope and forks four `Loader.work(Loader.share(loader))`, and `close(move l)` stops and wakes every worker before the scope joins them. `Loader.want` needs a `Clock`. With no sharp root, a K1 or K2 job answers an empty read at once, so a pool slot is marked failed rather than staying handed forever. `Store.page` is the square BC7 page chain `Window.upload_bc7` takes (levels 4 px to the class edge, smallest first); its `w`/`h` are the copy level that class shows, so drawing can keep the picture's aspect.

Class edges: S 128, M 512, K1 1024, K2 2048. S and M read `.bm`; K1 and K2 read `.bl`. A read picks the largest level whose long edge is at or under the class edge, else the smallest. Known gaps carried to later cards: EXIF orientation is read but copies are not rotated yet; `--cache` tree mode; scenes and bench. Video tiles show the frame at `duration / 2`: `Store.build` takes `ffmpeg`'s frame on a loader worker, restamps the copy header with the video's own mtime and size so the next build skips `ffmpeg`, and hands the frame to `native/build`. `scripts/video-fixtures` makes the fixtures (two solid halves each, so the midpoint colour is known) and `scripts/perm-test` lays photos and videos side by side.

## Worker prompt

**Target:** `opendesign/deepseek-v4.1-flash-eco` through `handoff-sa`, one new process per card, under 50k tokens.
- Expert gap: port the tests before the code, so old edge cases survive.
- Raw material: Fondly's Rust source and the Blood compiler, not summaries.
- Methods: test first; compile after each function; look up syntax instead of guessing.
- Outside judge: `scripts/check`, rerun by Claude, with test names taken from Fondly.

**Success criteria:** the card's done-check. **External context:** the card's files, `core/types.blood` and the Rust file it names.

**Optimized prompt**

```prompt
Do card {{CARD}} from plans/bond.md, and nothing else.

1. In the plan, read: Design, Contract, the "Worker cards" rules, and card {{CARD}} with its signatures. Then read core/types.blood and your stub file. If the card names a Rust file, read it in /home/kevin/coding/fondly/src (read only). Then read .agents/skills/blood-tui/SKILL.md and its references/traps.md.
2. Work only in your current folder, which is a Git worktree. Run `pwd` first and use only paths below it. Edit only the card's file and its sibling _tests.blood. The signatures are fixed; add the `needs` and `fails` the compiler asks for. If a signature cannot work, stop and report why.
3. Blood is newer than your training. Do not guess syntax or APIs. Look them up with `blood guide TOPIC`, `blood map --sig 'NAME.*'`, or grep in .ref/blood/pkg. Open only the parts you need.
4. Port the card's Rust tests first, with the same names. For a new module, write tests from the card's exact rules. Run them and confirm they fail because the stub is empty. Then write the least code that passes.
5. Run the card's done-check. Never weaken or delete a test to pass. After three failed attempts at one step, stop and report.
6. Commit only your two files, with the card's commit subject. Do not push, fetch, rebase or merge. This overrides any general instruction to push.

Safety: tests write only in std.r#test.TempDir. Never open, copy or name the user's real photos, videos or folders, and never read /home/kevin/coding/fondly/.local. Install nothing.

Report: status, files changed, each command with its exit code, the PASS line, and risks.
```

Saved: `prompts/bond-card.md`. `{{CARD}}` is the only variable; its value is the card's name.

**Adapter notes:** plain numbered steps. The same shape already works for the ranger-blood and bvid cards. This model cannot see images.

**Eval set** (prepared, not run): `sorting` (easy port), `copy-format` (new, exact bytes), `state-nav` (large port). Run these three first. If two fail their done-check, fix the prompt before launching the rest.

**Optimization log:** started from `ranger-blood/prompts/banger-card.md`. Added: port tests under the same names, the Rust source path, `needs`/`fails` freedom, the ban on `.local`. Removed: the ranger licence rule. Rejected as scope growth: letting workers edit the contract or take screenshots.

**Residual risks:** a worker may port Rust habits Blood refuses (the traps file covers known ones). `state-nav` may exceed 50k tokens; if so, split typing and history into their own card.

## Verification

1. `scripts/check` for every card, then `blood check` and `blood test core native app` on `main`: exit 0.
2. `bond --scene NAME --snap FILE` for each Fondly scene, compared side by side with Fondly's snapshot by Claude.
3. `scripts/bench DIR` runs `BOND_BENCH=1` on generated fixtures (312 JPEG, 40 HEIC, 10 videos) and prints one line per row of the Targets table. Claude reruns it on Kevin's folders locally; no names are recorded.
4. **The zoom test:** with copies built, sweep 96 pt → full width → 96 pt three times with Ctrl+wheel. The bench must report `zoom.blank_tiles=0`, `zoom.p99_ms` ≤ 16.7 and `zoom.max_ms` ≤ 33. Repeat with `sharp_dir` pointing at a missing folder: still 0 blank tiles.
5. Open a photo, press next through a video and back: the video plays inside the window, keys still work, and `nvidia-smi` returns to its earlier level after leaving.
6. Safety: run a full session on a fixture folder and compare checksums before and after. Fill a test sharp folder past a 1 MB cap beside unrelated files: only `.bl` copies disappear.
7. `scripts/test_portal_chain.py` from Fondly with `FONDLY_BIN=bond`.
8. Kevin tries it for a day beside Fondly before switching defaults.

No command in this plan has run yet in `bond`, because the folder is empty. The scripts they adapt work in ranger-blood.

## Safety and rollback

- Never write in photo folders. The only change to a photo is `gio trash` after confirming in the app.
- Real names, paths and frames never enter Git, logs or worker prompts. `.local/` is ignored.
- Rollback: Fondly stays installed. `scripts/install --uninstall` removes Bond; deleting `~/.cache/bond` and the two-digit folders in the sharp folder frees the disk.

## Risks

| Risk | Handling |
|---|---|
| Blood is pre-alpha and Bond patches its window package | Pinned to 0.0.22; five small patches, each separate, so a later version can drop them one at a time |
| Video cannot sit inside the window cleanly | `video-spike` runs early, with a working fallback |
| GPU nearly full with a video open (5.2 + 0.45 + 2.0 of 8 GiB; bvid already saw 7.6 GB) | Free pictures first; if the player fails to open, show the reason and offer bvid's window |
| bvid drops frames in 4K60 when the machine is busy, and can quit by itself | Bond inherits both; bvid owns the fixes. If the player ends early, Bond shows the picture and the reason |
| The USB drive sleeps or is unplugged | Medium copies are on NVMe. Opening a folder on a sleeping drive still waits, as in Fondly |
| File names that are not valid text | Skipped and counted in the status bar |

**Not in version 1:** hover previews, Wayland, sharp copies for every file before Kevin starts that build.

## Vocabulary

- **mip chain**: the same picture stored at every halved size. *"Upload the whole mip chain once, and zoom stops loading anything."*
- **latency budget**: the time one step may take. *"Zoom has a latency budget of one frame, 16.7 ms."*
- **graceful degradation**: the planned lesser result when a part is missing. *"If the USB drive is asleep, degrade to the medium copy, never to an empty tile."*

## Progress

- [x] 1 `bootstrap`, `bootstrap-contract`
- [x] 2 `bvid-contract` (bvid added `Screen.resize`/`hide`/`show` and `Event.Restart`; quit bug still unnamed, exit codes 0-6 added; pin moved to `711b45f`, 2026-12-25)
- [x] 3 `bc7-spike` go, `glide-spike` fallback, `video-spike` pass (2026-12-25)
- [x] 4 `host-patches` (buttons, `Xft.dpi` scale, XDND drag-out; the window id came with `video-spike`, 2026-12-25)
- [x] 5 Wave 1, wave 2, wave 3
  - [x] Wave 1 (12 cards, 2026-12-25): every card PASSed on its first attempt. `sorting` 4, `zoom-math` 6, `mosaic` 10, `prefs-labels` 5, `fs-list` 21, `marquee` 7, `details` 4, `pick-args` 7, `keys` 28, `tiers` 18, `copy-format` 15, `sharp-cap` 12. Merged from `791d9f6` to `73db08f`; full suite 179 passed.
  - [x] Wave 2 (8 cards, 2026-12-25): `state-nav` 29, `state-marks` 33, `state-viewer` 21, `naming` 7, `pool` 22, `view-sidebar` 4, `view-list` 15, `view-dialogs` 10. From `0ecf824` to `40070c4`; full suite 291 passed.
  - [x] Wave 3 (2 cards, 2026-12-25): `pick-state` 23, `view-pickbar` 5. From `da25117` to `08b00b3`; full suite 319 passed. DC4 met.
- [ ] 6 Join
  - [x] Stage 1 (2026-12-25): `core/state.blood` `apply` dispatches every action; `PASS core/state.blood 10 tests`, merged as `65d2e57`.
  - [x] Stage 2 (2026-12-25): `native/shim.c` decodes JPEG and HEIF, halves and encodes BC7; `native/build.blood` writes the `.bm` chain down to 1x1 and a `.bl` of the 1024 and 2048 levels. `PASS native/shim.blood 8 tests`, `PASS native/build.blood 14 tests`. Two judgement calls: `.bl` holds only the levels at or above 1024 (the plan's `0.7 + 2.8 MB` row), and `-O2` is required in `native/package.blood` because bc7enc16's `params_init` is a C99 `inline` with no external definition. The decode had no owner in step 6; recorded in `docs/postmortem/2026-12-25-join-build-shim-stub.md`.
  - [ ] Stage 3: `app/main.blood` and `app/{app,grid,viewer,loader}.blood`; cards `app-copies`, `loader-chain`, `app-shell`, `grid-actions`, `grid-chrome`, `folder-mosaic`, `viewer-full`, `app-video`, `scenes-bench`. `grid-actions` exists because a view holds `State` by read borrow: the slider, the drag box and drag-out each need an `Action`, and `State.apply` owns every mutation. `window-size` exists because the screenshot review found the grid laid out for 1200 pt inside a 3830 px window: `ui.Window.pixel_size` answers `0x0` for the app's own window.
    - [x] `app-copies` (2026-12-25): `core/thumbs.blood` 7 tests and `app/loader.blood` 8, suite 366, merged as `f9c3b5c`.
    - [x] `app-shell` (2026-12-26): `app/main.blood`, `app/app.blood` (12 tests), `app/grid.blood` (4), `app/viewer.blood` (1); suite 383; a real window on `:1` lists 362 fixture files and uploads 20 copies; merged as `7fd1789`, then `faca354` for the startup bookmark stat.
    - [x] `loader-chain` (2026-12-26): `Store.page` hands the square BC7 page chain, `Pool.size` the level size, and `app/app.blood` lost its UI-thread copy reads; loader 12 tests, pool 23, app 12, suite 388; merged as `2b0f57e`, then `92cde47` to fit the page bounds inside the class edge. A real window on `:1` still uploads 20 copies.
    - [x] `grid-actions` (2026-12-26): `Action.SetCell`, `DragBoxBegin`/`DragBoxTo`/`DragBoxEnd`, `DragOut` and `Effect.DragFiles`, with `apply` calling `core/marquee.blood` and `app/app.blood` handing the paths to `Window.drag_files`. 8 new apply-level tests, `PASS core/state.blood 18 tests`, suite 396; merged as `71f5182`. `Geo` gained `Show` because `Action` derives it.
    - [x] `video-thumbs` (2026-12-26): `Store.build(s, src, kind)` and `Loader.build(l, src, kind, now)`, `app/loader.blood` 18 tests, suite 410; `PASS app/app.blood 12 tests`, build 0, smoke `entries=12 uploaded=20`. Screenshot on `:1` over `/tmp/bond-perm-test` shows the five clips at their midpoint colours (green, yellow, black, cyan, green) between the photos, no `VID` label left. Merged as `136ab6e`.
    - [x] `grid-chrome` (2026-12-26): top bar, crumbs, sorts, zoom slider, tile aspect from `Pool.size`, play badges, soft mark rings and checkboxes, right-press menus, drag-out and the drag box. `PASS app/grid.blood 12 tests`, suite 404; merged as `bdf5fb7`, then `bae2066` to mount the bar above the list too and to gate the checkbox on `pick_multi`. Screenshot review on `:1` passed the drawing; `xdotool` could not drive the app's input, and the layout is 1200 pt wide inside a 3830 px window (`window-size` follows).
    - [x] `folder-mosaic` (2026-12-26): folder tiles draw a live mosaic of the folder's media — `core/mosaic.blood` picks the samples, `Loader.folder` lists the folder on a worker and hands each sample's copy key, `State.mosaics` holds the answers, and `app/app.blood` adds their M copies to the pool's wants and builds. `app/grid.blood` lays the panes out from each copy's aspect, insets every internal edge by half a seam, and clips a cover-scaled picture in each pane. `PASS core/mosaic.blood 13 tests`, `PASS app/loader.blood 21 tests`, `PASS app/grid.blood 14 tests`, suite 418. The card's file list predated the plumbing: `core/types.blood`, `app/loader.blood` and `app/app.blood` also changed, and `app/pool.blood` did not. Screenshot on a private Xvfb over a fixture tree shows a five-pane album, a two-frame clip folder, a nested fallback, a plain `DIR` for a folder with no media, and loose photos beside them; smoke run `entries=6 uploaded=13`. The folder moved to `/home/kevin/coding/blood/bond` during the card; the checks ran there.
- [ ] 7 `install`
- [ ] Verification 1-8, evidence recorded here
