#!/usr/bin/env bash
# buttons: XTest clicks of button 2 and 3 reach the host and are logged with the right button.
# Run under `xvfb-run` by scripts/check-host; `$1` is the build directory.
set -uo pipefail
out=${1:?usage: buttons.sh OUTDIR}
log=$out/buttons.log
rm -f "$log"
"$out/spike-host" --mode buttons --seconds 6 >"$log" 2>&1 &
pid=$!
trap 'kill "$pid" 2>/dev/null || true' EXIT

# The window is up when xdotool finds it by title; without a window manager it sits at 0,0.
wid=""
for _ in $(seq 1 150); do
    wid=$(xdotool search --name "bondly host check" 2>/dev/null | head -1)
    [ -n "$wid" ] && break
    kill -0 "$pid" 2>/dev/null || break
    sleep 0.1
done
if [ -z "$wid" ]; then
    tail -20 "$log" >&2
    echo "error: buttons: the check window never appeared" >&2
    exit 1
fi
# Let the app reach its polling loop before a click can land.
sleep 0.5

geom=$(xdotool getwindowgeometry --shell "$wid" 2>/dev/null)
x=$(sed -n 's/^X=//p' <<<"$geom")
y=$(sed -n 's/^Y=//p' <<<"$geom")
if [ -z "$x" ] || [ -z "$y" ]; then
    echo "error: buttons: no window geometry from xdotool" >&2
    exit 1
fi
# XTest never moves the real desktop: this pointer belongs to the check's own Xvfb server.
xdotool mousemove $((x + 100)) $((y + 100)) click 2
sleep 0.4
xdotool mousemove $((x + 120)) $((y + 120)) click 3

wait "$pid"
rc=$?
trap - EXIT
if [ "$rc" -ne 0 ]; then
    tail -20 "$log" >&2
    echo "error: buttons: the app exited $rc" >&2
    exit 1
fi
for want in 'event=down button=middle' 'event=up button=middle' 'event=down button=right' 'event=up button=right'; do
    grep -qF "$want" "$log" || {
        cat "$log" >&2
        echo "error: buttons: no '$want' line" >&2
        exit 1
    }
done
# A left press here would mean the click missed the window, so the check would prove nothing.
if grep -qF 'button=left' "$log"; then
    cat "$log" >&2
    echo "error: buttons: a left button arrived, so the click went astray" >&2
    exit 1
fi
echo "PASS host buttons"
