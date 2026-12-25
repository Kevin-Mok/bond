#!/usr/bin/env bash
# scale: the desktop scale comes from Xft.dpi (135 dpi is 1.40625) and stays 1.0 without it.
# Run under `xvfb-run` by scripts/check-host; `$1` is the build directory.
set -uo pipefail
out=${1:?usage: scale.sh OUTDIR}

# A fresh Xvfb server carries no resources: the scale must stay one point per pixel.
xrdb -remove >/dev/null 2>&1 || true
if ! "$out/spike-host" --mode scale >"$out/scale-none.log" 2>&1; then
    cat "$out/scale-none.log" >&2
    echo "error: scale: the app failed with no Xft.dpi" >&2
    exit 1
fi
grep -qx 'scale_100k=100000' "$out/scale-none.log" || {
    cat "$out/scale-none.log" >&2
    echo "error: scale: expected 1.0 (100000) with no Xft.dpi, read what the log shows" >&2
    exit 1
}

# Xft.dpi 135 is a scale of 135/96 = 1.40625. xrdb's own format is `name:<TAB>value`, and the
# stored string keeps the colon and the tab, so the host must skip both.
printf 'Xft.dpi:\t135\n' >"$out/xft.dpi"
xrdb -load "$out/xft.dpi"
if ! xrdb -query | grep -q '^Xft\.dpi'; then
    echo "error: scale: xrdb did not take Xft.dpi" >&2
    exit 1
fi
if ! "$out/spike-host" --mode scale >"$out/scale-135.log" 2>&1; then
    cat "$out/scale-135.log" >&2
    echo "error: scale: the app failed with Xft.dpi=135" >&2
    exit 1
fi
grep -qx 'scale_100k=140625' "$out/scale-135.log" || {
    cat "$out/scale-135.log" >&2
    echo "error: scale: expected 1.40625 (140625) at 135 dpi, read what the log shows" >&2
    exit 1
}
echo "PASS host scale"
