# bondly

**A photo viewer and folder browser in [Blood](https://github.com/anomalyco/blood) where zooming never waits for a thumbnail.**

Bondly is a port of Fondly that keeps ready-made GPU copies of every picture on disk, so a zoom step swaps a texture instead of decoding a PNG. Videos play inside the window through bvid's player.

> **Status: scaffold only.** The workspace, scripts, contract types and a stub state function exist. There is no app to run yet. The design, measurements, contract, worker cards and checks are in [plans/bondly.md](plans/bondly.md).

## Checks

```sh
scripts/vendor
PATH="$HOME/.blood/bin:$PATH" BLOOD_CC="$PWD/scripts/cc" blood check
scripts/check core/types.blood 1
scripts/card CARD
```

`blood` is Blood 0.0.22 in `~/.blood/bin` and is not on `PATH`. `scripts/cc` adds the
wgpu-native headers and the `libturbojpeg`, `libheif` and `libmpv` link names.

Every worker card edits only its own file and its sibling `_tests.blood`, then commits
with the card's subject and stops. No card pushes.

## Safety

- Never write in photo folders. The only change to a photo is `gio trash` after a confirmation in the app.
- Real names, paths and frames never enter Git, logs or worker prompts. `.local/` is ignored.
- Tests write only in `std.r#test.TempDir`, and never open the user's real photos.
- Sharp copies live in the folder named by `sharp_dir` in `~/.config/bondly/config`; only names of 32 hex digits plus `.bl` inside two-hex-digit folders may be deleted.
- Fondly stays installed. `scripts/install --uninstall` will remove Bondly once install exists.
