# bondly

**A photo viewer and folder browser written in [Blood](https://github.com/anomalyco/blood), ported from Fondly.**

Bondly targets the one thing that makes a large photo library feel slow: every zoom step asks for another thumbnail and decodes the same picture again. It keeps ready-made GPU-format copies on disk instead, so zoom swaps a texture and never waits for a decode. This repository is the scaffold for that rewrite: the workspace, the typed contract, the check tooling and the worker pipeline exist. The viewer itself is being built card by card.

> **Status: scaffold only.** `blood check` passes, `core/types.blood` ports Fondly's shared contract, and `core/state.blood` is a stub. There is no `bondly` binary yet. Design, measurements, worker cards and checks are in [plans/bondly.md](plans/bondly.md).

## Tech Stack And Why Chosen

| Layer | Evidence in this repo | Why |
|---|---|---|
| [Blood](https://github.com/anomalyco/blood) 0.0.22 | `workspace.blood` pins the toolchain; `scripts/vendor` copies the packages into the ignored `pkg/` | A native compiled language whose functions declare file and process effects. The compiler shows which code can touch your disk. |
| Fondly's Rust source | `core/types.blood` ports `src/types.rs`; the worker cards port the named Rust tests first | A tested behaviour spec already exists. The rewrite keeps the edge cases instead of inventing a new viewer. |
| Blood `ui` package | Vendored into `pkg/ui` by `scripts/vendor`; `patches/ui/` holds one patch per host change | Retained window toolkit over wgpu/Vulkan, with no second runtime to install. Pre-alpha, so the pin and the patches stay small and separate. |
| BC7 copies on disk | Design in `plans/bondly.md`; `core/types.blood` defines the copy classes | The GPU reads BC7 directly. One upload serves every zoom step, and a quarter of the memory of plain pixels. |
| C image runs | `native/package.blood` plus `scripts/cc` linking `libturbojpeg`, `libheif` and `libmpv` | libturbojpeg and libheif beat a video decoder on pictures. mpv owns video playback. |
| Test-first worker cards | `scripts/card`, `scripts/check`, `scripts/merge-card`, [prompts/bondly-card.md](prompts/bondly-card.md) | Each card ports named Rust tests, sees them fail, then writes the least code that passes. Merge runs the done-check and the full suite. |

## What Exists Today

- `workspace.blood` with the `bondcore`, `bondnative` and `bondly` packages.
- `core/types.blood`: `Kind`, `Entry`, `Sort`, `SortKey`, `Screen`, `Prefs`, `Pick`, `Naming`, `Pane`, `Geo`, `Ask`, `Action`, `State`, and the new `Key`, `KeyPress`, `Effect`, `Class`, `Need`, `Look`.
- `core/state.blood`: the `apply` stub the join step replaces.
- `scripts/vendor`, `cc`, `card`, `check` and `merge-card`; the `blood-tui` skill; generated package copies.

## Checks And Commands

Blood 0.0.22 lives in `~/.blood/bin` and is not on `PATH`. Clone its source once:

```sh
git clone --depth 1 -b v0.0.22 https://github.com/anomalyco/blood.git .ref/blood
```

Then copy the packages and type-check the workspace:

```sh
scripts/vendor
PATH="$HOME/.blood/bin:$PATH" BLOOD_CC="$PWD/scripts/cc" blood check
```

`scripts/check FILE MIN` runs `blood check`, lints `FILE`, runs its sibling `_tests.blood`, and prints exactly `PASS FILE N tests`. It exits 0 only when N ≥ MIN:

```sh
scripts/check core/types.blood 1
```

`scripts/card CARD` runs one worker in `.worktrees/bondly-CARD` on branch `bondly-CARD`. It takes `--retry-note TEXT` to append a failure note, and `--tree-only` to make the worktree without starting a worker. `scripts/merge-card [--check-only] CARD FILE MIN` performs the scope, done-check and merge. Neither pushes.

## Safety

- Never write in photo folders. The only change to a photo is `gio trash` after a confirmation in the app.
- Real names, paths and frames never enter Git, logs or worker prompts. `.local/` is ignored.
- Tests write only in `std.r#test.TempDir`, and never open the user's real photos.
- Sharp copies live in the folder named by `sharp_dir` in the config; only names of 32 hex digits plus `.bl` inside two-hex-digit folders may be deleted.
- Fondly stays installed. Installation and an uninstall path are planned, not implemented.

## License

MIT. See [LICENSE](LICENSE).
