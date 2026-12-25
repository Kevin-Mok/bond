# bondly

![A bondly BC7 spike window: a grid of 600 tiles, each holding a BC7 copy with its whole mip chain](assets/spike-bc7.png)

**A photo viewer and folder browser written in [Blood](https://github.com/anomalyco/blood), ported from Fondly — built so zooming never waits for a thumbnail.**

A large photo library feels slow for one reason: every zoom step asks for a new thumbnail size, so the viewer decodes the same picture again, uploads another texture, and leaves the screen blank until the copy arrives. Folders with thousands of files turn one scroll into a queue of decodes.

Bondly stores each picture once as BC7, a format the GPU reads directly, at every size a zoom step needs. Zooming then swaps a texture the driver already holds, and never waits for a decode. This repository is the working scaffold for that rewrite: the design and measurements, a typed contract ported from Fondly, a test-first worker pipeline, and the first proofs already committed.

> **Status: spikes, no viewer.** `bc7-spike` passed on 2026-12-25: the encoder reaches 36-37 MP/s on one thread, and 600 tiles drawn from 600 distinct BC7 copies sweep 96 → 1024 pt at a 6.5-7.8 ms p99. `glide-spike` moves tiles between columns next. The viewer itself is built card by card: 22 card stubs wait for their ported Rust tests. Design, measurements and cards are in [plans/bondly.md](plans/bondly.md).

## Tech Stack And Why Chosen

| Layer | Evidence in this repo | Why |
|---|---|---|
| [Blood](https://github.com/anomalyco/blood) 0.0.22 | `workspace.blood` pins the toolchain; `scripts/vendor` copies the packages into the ignored `pkg/` | A native compiled language whose functions declare file and process effects. The compiler shows which code can touch your disk. |
| Fondly's Rust source | `core/types.blood` ports `src/types.rs`; every worker card ports the named Rust tests first | A tested behaviour spec already exists. The rewrite keeps Fondly's edge cases instead of inventing a new viewer. |
| Blood `ui` package | Vendored by `scripts/vendor`; `patches/ui/bc7.patch` carries the one host change BC7 needs | Retained window toolkit over wgpu/Vulkan, with no second runtime to install. Pre-alpha, so the pin and the patch stay small and separate. |
| BC7 copies on disk | `native/shim.c` encodes with vendored [bc7enc16](native/third_party/bc7enc16) (MIT or public domain); the page layers live in the `pkg/ui` patch | The GPU reads BC7 directly. One upload serves every zoom step, at a quarter of the memory of plain pixels. |
| C image runs | `native/package.blood` and `scripts/cc` link `libturbojpeg`, `libheif` and `libmpv` | libturbojpeg and libheif beat a video decoder on pictures; mpv owns video playback. |
| Test-first worker cards | `scripts/card`, `scripts/check`, `scripts/merge-card`, [prompts/bondly-card.md](prompts/bondly-card.md) | Each card ports named Rust tests, sees them fail, then writes the least code that passes. Merging reruns the done-check and the full suite. |

## The BC7 Spike, In Numbers

`scripts/spike-bc7` builds one binary, runs it headless for the timing and live for the screenshot, and prints a single gate line. Four runs on 2026-12-25 (GTX 1070, 60 Hz, Vulkan):

| What | Measured | Budget |
|---|---|---|
| BC7 encode, bc7enc16, one thread, 2.8 MP pictures | 36.3-37.5 MP/s | ≥ 8 MP/s |
| 600 tiles, 600 distinct copies, tile size sweeping 96 → 1024 pt | p99 6.47-7.83 ms, max 7.2-25.2 ms | p99 ≤ 16.7 ms, max ≤ 33 ms |
| Edge bleeding between neighbouring tiles | 6 px of pure background, no blended pixel | none |

The same BC7 copy drawn at a larger tile size — the GPU picks a coarser mip, so no second upload happens:

![The same BC7 copy drawn at a larger tile size, sharp stripes and clean gaps](assets/spike-bc7-larger.png)

The screenshots come from `scripts/readme-capture`, which opens the spike window on a private Xvfb with software Vulkan, so no desktop window or private data can appear in the shot.

## What Exists Today

- `workspace.blood` with the `bondcore`, `bondnative` and `bondly` packages.
- `core/types.blood`: `Kind`, `Entry`, `Sort`, `SortKey`, `Screen`, `Prefs`, `Pick`, `Naming`, `Pane`, `Geo`, `Ask`, `Action`, `State`, and the new `Key`, `KeyPress`, `Effect`, `Class`, `Need`, `Look`.
- `core/state.blood`: the `apply` stub the join step replaces.
- `native/shim.c`: six C runs; `bond_bc7` is real, the rest are stubs that return an error.
- `patches/ui/bc7.patch`: BC7 page arrays with a mip chain per layer, 4096 image ids, a half-texel clamp in the shader, and mailbox present with a Fifo fallback.
- `app/spike_bc7.blood` and `scripts/spike-bc7`; `scripts/fixtures` for synthetic test media.
- `scripts/vendor`, `cc`, `card`, `check`, `merge-card`, `readme-capture`; the `blood-tui` skill.
- 22 card stubs under `core/` and `app/`, each with an empty `_tests.blood`.

## Build And Check

Blood 0.0.22 lives in `~/.blood/bin` and is not on `PATH`. Clone its source once, then copy the packages and type-check the workspace:

```sh
git clone --depth 1 -b v0.0.22 https://github.com/anomalyco/blood.git .ref/blood
scripts/vendor
PATH="$HOME/.blood/bin:$PATH" BLOOD_CC="$PWD/scripts/cc" blood check core native app
```

`scripts/vendor` takes no options and is safe to rerun: it copies the pinned packages and applies every `patches/ui/*.patch`. `scripts/check FILE MIN` runs `blood check`, lints the file, runs its sibling `_tests.blood`, and prints exactly `PASS FILE N tests`; it exits 0 only when N ≥ MIN:

```sh
scripts/check core/types.blood 1
```

`scripts/fixtures [DIR] [--plain]` writes deterministic synthetic media — 312 JPEG, 40 HEIC and 10 short videos — into `DIR` (default `.local/fixtures`), and refuses any path outside this repo. Here the HEIC files carry AV1 in a HEIF container because libheif has no HEVC encoder on this machine; it decodes them, and a machine with the plugin writes real HEVC.

## Run The Spike

```sh
scripts/spike-bc7
```

It takes no options. It prints `frames=600 p99_ms=X max_ms=Y mp_per_s=Z`, writes `build/spike-bc7/frames.txt`, and opens the spike window on `DISPLAY` (falling back to Xvfb when `:1` cannot open one).

## Worker Cards

One card runs in its own worktree and branch, `.worktrees/bondly-CARD` on `bondly-CARD`:

```sh
scripts/card CARD
```

`--retry-note TEXT` appends a failure note to the card prompt; `--tree-only` makes the worktree and prints its path without starting a worker. The worker is one fresh `opencode run` process with `prompts/bondly-card.md`, and its log lands under `~/.local/state/handoff-sa/`. Merging reruns the scope, done-check and full suite:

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
