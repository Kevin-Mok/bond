#!/usr/bin/env bash
# drag: a drop target under the pointer receives the file as `text/uri-list`, and nothing happens
# when no window accepts it. Run under `xvfb-run` by scripts/check-host; `$1` is the build directory.
set -uo pipefail
out=${1:?usage: drag.sh OUTDIR}
case "$out" in
/*) ;;
*) echo "error: drag: OUTDIR must be absolute, so the URI is one" >&2; exit 1 ;;
esac

# A space in the name proves the URI escaping, not only the handshake.
path="$out/drag target.txt"
want="file://${path// /%20}"

# 1. The target maps first, so the pointer can sit on it before the app offers anything.
rm -f "$out/target.log" "$out/drag.log" "$out/drag-none.log"
"$out/drag-target" >"$out/target.log" 2>&1 &
tpid=$!
trap 'kill "$tpid" 2>/dev/null || true' EXIT
ready=""
for _ in $(seq 1 150); do
    grep -q '^ready ' "$out/target.log" 2>/dev/null && { ready=1; break; }
    kill -0 "$tpid" 2>/dev/null || break
    sleep 0.1
done
if [ -z "$ready" ]; then
    cat "$out/target.log" >&2
    echo "error: drag: the target window never appeared" >&2
    exit 1
fi
tx=$(awk '/^ready /{print substr($3, 3); exit}' "$out/target.log")
ty=$(awk '/^ready /{print substr($4, 3); exit}' "$out/target.log")
if [ -z "$tx" ] || [ -z "$ty" ]; then
    cat "$out/target.log" >&2
    echo "error: drag: the target printed no window position" >&2
    exit 1
fi
xdotool mousemove $((tx + 200)) $((ty + 150))
sleep 0.2

# 2. The app offers the file. Its log says whether a target took it.
"$out/spike-host" --mode drag --path "$path" >"$out/drag.log" 2>&1
rc=$?
if [ "$rc" -ne 0 ]; then
    cat "$out/drag.log" >&2
    tail -20 "$out/target.log" >&2
    echo "error: drag: the app did not report a taken drop (exit $rc)" >&2
    exit 1
fi
grep -qx 'drag=1' "$out/drag.log" || {
    cat "$out/drag.log" >&2
    echo "error: drag: the app did not report drag=1" >&2
    exit 1
}
wait "$tpid"
trc=$?
trap - EXIT
if [ "$trc" -ne 0 ]; then
    cat "$out/target.log" >&2
    echo "error: drag: the target did not finish (exit $trc)" >&2
    exit 1
fi
grep -qxF "uri=$want" "$out/target.log" || {
    cat "$out/target.log" >&2
    echo "error: drag: the target did not read $want" >&2
    exit 1
}
grep -qx 'done accepted=1 finished=1' "$out/target.log" || {
    cat "$out/target.log" >&2
    echo "error: drag: the target did not accept and finish the drop" >&2
    exit 1
}

# 3. Over the app's own window nothing accepts a drop: the app says so and changes nothing.
xdotool mousemove 10 10
"$out/spike-host" --mode drag --path "$path" >"$out/drag-none.log" 2>&1 || true
grep -qx 'drag=0' "$out/drag-none.log" || {
    cat "$out/drag-none.log" >&2
    echo "error: drag: a drag over the app itself was not refused" >&2
    exit 1
}
echo "PASS host drag"
