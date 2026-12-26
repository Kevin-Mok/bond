# bond

![A bond BC7 spike window: 600 tiles, each a BC7 copy with its whole mip chain](assets/spike-bc7.png)

**A photo viewer written in [Blood](https://github.com/anomalyco/blood). Your files are the closest thing to a life you can browse, and bond keeps that bloodline on screen.**

Every photo you keep is a piece of your life parked on a disk you will open twice at most: once to save it, once to look. Fondly got it there. bond is the version that stops making you wait for the look — same family, sharper teeth. It keeps each picture as BC7, a format the GPU reads like blood in a vein: no decode, no re-upload, no blank tile while the machine thinks.

The name is the relation. Blood is the language; the bond is what you have with the files.

> **Status: the viewer is being joined.** 2026-12-25: all 22 worker cards are merged and every one passes its `scripts/check` (last full run 329 tests); the three spikes are decided — `bc7-spike` go, `glide-spike` fallback (tiles snap, fades and scaling stay), `video-spike` pass (mpv inside bond's window for 30 s, no blank sample); host patches pass. Join stage 1 is in: `core/state.blood` dispatches every action (`PASS core/state.blood 10 tests`). Stage 2 is in: `native/shim.c` decodes JPEG and HEIF and halves, and `native/build.blood` writes both copy files (`PASS native/shim.blood 8 tests`, `PASS native/build.blood 14 tests`); the decode gap the plan never assigned is recorded in [the postmortem](docs/postmortem/2026-12-25-join-build-shim-stub.md). `app/main.blood` is still a 4-line stub, so there is no viewer window yet. Design and cards: [plans/bond.md](plans/bond.md).
>
> The rename to `bond` is done in the GitHub repository, this directory, the package and the namespace.

## Tech Stack And Why Chosen

| Layer | Evidence in this repo | Why |
|---|---|---|
| [Blood](https://github.com/anomalyco/blood) 0.0.22 | `workspace.blood` pins the toolchain; `scripts/vendor` copies the packages into the ignored `pkg/` | A native compiled language whose functions declare file and process effects. The compiler shows which code can touch your disk. |
| Fondly's Rust source | `core/types.blood` ports `src/types.rs`; every worker card ports the named Rust tests first | The tested behaviour spec this port inherits, so the rewrite keeps the edge cases instead of inventing a new viewer. |
| Blood `ui` package | Vendored by `scripts/vendor`; `patches/ui/` holds one patch per host change | Retained window toolkit over wgpu/Vulkan, with no second runtime to install. Pre-alpha, so the pin and the patches stay small and separate. |
| BC7 copies on disk | `native/shim.c` encodes with vendored [bc7enc16](native/third_party/bc7enc16) (MIT or public domain); BC7 page layers live in `patches/ui/bc7.patch` | The GPU reads BC7 directly. One upload serves every zoom step, at a quarter of the memory of plain pixels. |
| C image runs | `native/package.blood` and `scripts/cc` link `libturbojpeg`, `libheif`, `libmpv` and `X11` | libturbojpeg and libheif beat a video decoder on pictures; mpv owns video playback; X11 owns the child window. |
| Test-first worker cards | `scripts/card`, `scripts/check`, `scripts/merge-card`, [prompts/bond-card.md](prompts/bond-card.md) | Each card ports named Rust tests, sees them fail, then writes the least code that passes. Merging reruns the done-check and the full suite. |

## The BC7 Spike, In Numbers

`scripts/spike-bc7` builds one binary, runs it headless for the timing and live for the screenshot, and prints a single gate line. Nine runs on 2026-12-25 (GTX 1070, 60 Hz, Vulkan), the last five through `scripts/spike-bc7-runs`:

| What | Measured | Budget |
|---|---|---|
| BC7 encode, bc7enc16, one thread, 2.8 MP pictures | 25.8-37.5 MP/s | ≥ 8 MP/s |
| 600 tiles, 600 distinct copies, tile size sweeping 96 → 1024 pt | p99 3.50-7.83 ms, max 4.92-25.2 ms | p99 ≤ 16.7 ms, max ≤ 33 ms |
| Edge bleeding between neighbouring tiles | 6 px of pure background, no blended pixel | none |

One three-run batch on a box with the desktop GPU in use reached p99 10.30 ms and max 21.25 ms, still inside the gate: the tail moves with what else is drawing, not with the tile work. Quote a sample range from `scripts/spike-bc7-runs`, never a single run.

The same BC7 copy drawn at a larger tile size — the GPU picks a coarser mip, so no second upload happens:

![The same BC7 copy drawn at a larger tile size, sharp stripes and clean gaps](assets/spike-bc7-larger.png)

Also proven and recorded in [checks.md](.harness/bond/checks.md): an mpv child window plays inside bond's window for 30 s with no blank sample, 4 keys reaching the app, the controls bar hiding 2 s into full screen, and GPU 6.3 → 6.8 → 6.3 GiB; right and middle buttons reach the app; `Xft.dpi` 135 reads as 1.40625; an XDND target accepts bond's drag out.

The screenshots come from `scripts/readme-capture`, which opens the spike window on a private Xvfb with software Vulkan, so no desktop window or private data can appear in the shot.

## What The Merged Cards Already Do

Each capability below is a merged card with its ported Rust tests, not a mock-up; the app that wires them together is the join, still in progress.

- `fs-list` lists real folders, bookmarks and mounted drives; `sorting` orders them by name, date, size or kind.
- `state-nav` and `keys` handle keyboard movement, history, typing and full screen; `marquee` and `state-marks` select and mark ranges.
- `tiers` picks the smallest copy that covers the pixels on screen and `pool` keeps those pages on the GPU, so a zoom swaps a mip instead of decoding a file.
- `copy-format` fixes the on-disk pages — a 64-byte header, levels smallest first, each `ceil(w/4) * ceil(h/4) * 16` bytes — and `sharp-cap` keeps sharp copies under the configured cap (`sharp_cap_gb`) by evicting the oldest first, and refuses to delete any name that is not 32 hex digits plus `.bl` in a two-hex-digit folder.
- `pick-state` and `view-pickbar` give the Trash flow its confirmation and bar. The viewer window itself is the join's remaining work.
- Folder tiles show a live mosaic of the folder's own photos and clips (`folder-mosaic`): the loader lists the folder off the UI thread, and each pane is a pool copy clipped to cover its pane.

## What Exists Today

- `workspace.blood` with the `bondcore`, `bondnative` and `bond` packages.
- `core/types.blood`: `Kind`, `Entry`, `Sort`, `SortKey`, `Screen`, `Prefs`, `Pick`, `Naming`, `Pane`, `Geo`, `Ask`, `Action`, `State`, and the new `Key`, `KeyPress`, `Effect`, `Class`, `Need`, `Look`.
- `core/state.blood`: `apply` sends every action to its card and owns the rules no card owns (`PASS core/state.blood 10 tests`).
- `native/shim.c`: JPEG and HEIF decode, box halving, BC7, plus the X11 child-window helpers the video spike needs. It declares the slices of `turbojpeg.h` and `heif.h` it calls, because this machine has their runtime libraries but not the development headers.
- `native/build.blood`: `build_copies` writes a `.bm` chain down to 1x1 and a `.bl` holding the 1024 and 2048 levels; `first_picture` reuses a readable copy or builds one.
- `patches/ui/{bc7,x11-id,buttons,scale,dragout}.patch`: BC7 page layers with mips, the X11 window id, right/middle buttons, `Xft.dpi` scale, XDND drag out.
- Spikes: `app/spike_{bc7,glide,video,host}.blood` with `scripts/{spike-bc7,spike-bc7-runs,spike-glide,spike-video,check-host}`.
- `scripts/vendor`, `cc`, `card`, `check`, `merge-card`, `fixtures`, `readme-capture`; the `blood-tui` skill.
- All 22 cards merged under `core/` and `app/`, each with the Rust tests it ported; `scripts/check` is green on every file, and the last full run was 329 tests.
- `app/main.blood` is the 4-line stub the join replaces: no window, no grid, no viewer yet.

## Build And Check

Blood 0.0.22 lives in `~/.blood/bin` and is not on `PATH`. Clone its source once, then copy the packages and type-check the workspace:

```sh
git clone --depth 1 -b v0.0.22 https://github.com/anomalyco/blood.git .ref/blood
scripts/vendor
PATH="$HOME/.blood/bin:$PATH" BLOOD_CC="$PWD/scripts/cc" blood check core native app
```

`scripts/vendor` takes no options and is safe to rerun: it copies the pinned Blood packages, bvid's player at its pinned commit, and applies every `patches/ui/*.patch`. `scripts/check FILE MIN` runs `blood check`, lints the file, runs its sibling `_tests.blood`, and prints exactly `PASS FILE N tests`; it exits 0 only when N ≥ MIN:

```sh
scripts/check core/types.blood 1
```

`scripts/fixtures [DIR] [--plain]` writes deterministic synthetic media — 312 JPEG, 40 HEIC and 10 short videos — into `DIR` (default `.local/fixtures`), and refuses any path outside this repo. Here the HEIC files carry AV1 in a HEIF container because libheif has no HEVC encoder on this machine; it decodes them, and a machine with the plugin writes real HEVC.

## Run The Proofs

```sh
scripts/spike-bc7
```

No options. It prints `frames=600 p99_ms=X max_ms=Y mp_per_s=Z`, writes `build/spike-bc7/frames.txt`, and opens the spike window on `DISPLAY` (falling back to Xvfb when `:1` cannot open one).

```sh
scripts/spike-bc7-runs
```

`-n N` (default 3, max 20) repeats `scripts/spike-bc7` and prints one line per run plus the min/mean/max of `p99_ms`, `max_ms` and `mp_per_s`; `--json` emits one object instead. About 20 s per run. It exits 3 when a run fails its gate or prints no summary line, so one lucky run is never quoted as the number.

```sh
scripts/spike-video
```

No options. It needs a real X server with a window manager (`:1`), runs 30 s of embedded mpv, sends four keys, toggles full screen, and prints `seconds=30 shots=N blank=0 keys=K bars=ok gpu_mb=A/B/C`. It can use about 2 GiB of GPU memory while it runs.

```sh
scripts/check-host
```

With no arguments it runs all three host checks on their own `xvfb-run` servers and prints `PASS host buttons`, `PASS host scale`, `PASS host drag`. Pass `buttons`, `scale` or `drag` to run one.

## Worker Cards

One card runs in its own worktree and branch, `.worktrees/bond-CARD` on `bond-CARD`:

```sh
scripts/card CARD
```

`--retry-note TEXT` appends a failure note to the card prompt; `--tree-only` makes the worktree and prints its path without starting a worker. The worker is one fresh `opencode run` process with `prompts/bond-card.md`, and its log lands under `~/.local/state/handoff-sa/`. Merging reruns the scope, done-check and full suite:

```sh
scripts/merge-card CARD FILE.blood MIN_TESTS
```

`--check-only` stops before the merge; extra positional files are the only other paths a card may change. Neither script pushes; the orchestrator reviews every card and pushes.

## Safety

- Never write in photo folders. The only change to a photo is `gio trash` after a confirmation in the app.
- Real names, paths and frames never enter Git, logs or worker prompts. `.local/` is ignored.
- Tests write only in `std.r#test.TempDir`, and never open the user's real photos.
- Sharp copies live in the folder named by `sharp_dir` in the config; only names of 32 hex digits plus `.bl` inside two-hex-digit folders may be deleted.
- Fondly stays installed. Installation and an uninstall path are planned, not implemented.

## License

MIT. See [LICENSE](LICENSE). bc7enc16 is vendored under [native/third_party/bc7enc16](native/third_party/bc7enc16/LICENSE).
