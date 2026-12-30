#!/usr/bin/env bash
# Linux. Run from rust/ after building with --features graphics.
set -euo pipefail
if [[ ${1-} != --inside-xvfb ]]; then
    unset WAYLAND_DISPLAY
    exec timeout --kill-after=5s 90s xvfb-run -a -s '-screen 0 1600x1000x24 -nolisten tcp -noreset' bash "$0" --inside-xvfb
fi

# Exercise the bundled Arena meshes even if the developer uses symbols.
unset MOON_MODELS
bin=$(realpath "${CARGO_TARGET_DIR:-target}/debug/moon2510")
work=$(mktemp -d)
cd "$work"
stage='waiting for host'
cleanup() {
    if [[ $? != 0 ]]; then
        echo "Window test failed while $stage" >&2
        cat ./*.err >&2 || true
        tail -n 2 ./*.trace >&2 || true
        ls -l ./*.png >&2 || true
    fi
    for job in $(jobs -pr); do kill "$job" 2>/dev/null || true; done
    wait
    rm -rf -- "$work"
}
trap cleanup EXIT
trap 'exit 1' TERM

opts=(--arena --players 2 --fog --seed 12 --turns 32 --auto --trace)
"$bin" host 127.0.0.1:0 "${opts[@]}" --record host.rec --save host.save >host.trace 2>host.err &
server=$!
until grep -q 'Open guest slots' host.err; do
    kill -0 "$server"
    sleep .1
done
addr=$(awk '/^Waiting for 1 peer/ {print $NF; exit}' host.err)
[[ $addr == 127.0.0.1:* ]]
stage='opening guest window'
"$bin" join "$addr" --slot 1 "${opts[@]}" --window --save guest.save >guest.trace 2>guest.err &
guest=$!
# Keep one X client connected while winit opens the guest. Repeated
# short-lived searches can trigger a server reset between connections.
win=$(timeout 30s xdotool search --sync --onlyvisible --limit 1 --name Moon2510)
xdotool windowfocus --sync "$win"
xdotool windowsize --sync "$win" 1253 787

# A key can land on the lobby or during a pending network turn. Require a
# guest PNG from a nonzero tick and allow the match to finish normally.
stage='capturing a running game with F12'
until compgen -G 'moon-p1-t[1-9]*.png' >/dev/null; do
    kill -0 "$guest"
    xdotool key F12
    sleep .4
done
stage='finishing network play'
wait "$guest"
wait "$server"
stage='checking the guest PNG'
frames=(moon-p1-t[1-9]*.png)
# PNG signature and big-endian IHDR dimensions, including an unaligned row.
[[ $(od -An -tx1 -N8 "${frames[0]}" | tr -d ' \n') == 89504e470d0a1a0a ]]
[[ $(od -An -tx1 -j16 -N8 "${frames[0]}" | tr -d ' \n') == 000004e500000313 ]]
[[ $(tail -c 12 "${frames[0]}" | od -An -tx1 | tr -d ' \n') == 0000000049454e44ae426082 ]]
stage='comparing host, guest and replay'
"$bin" replay host.rec --arena --trace --save replay.save >replay.trace
test "$(wc -l <host.trace)" -eq 160
for peer in guest replay; do
    cmp host.trace "$peer.trace"
    cmp host.save "$peer.save"
done
echo "Captured ${frames[0]}. Host, graphical guest and replay matched through tick 160."

stage='rewinding the graphical replay'
"$bin" replay host.rec --arena --window --no-hud --trace --save review.save >review.trace 2>review.err &
review=$!
win=$(timeout 30s xdotool search --sync --onlyvisible --limit 1 --name Moon2510)
xdotool windowfocus --sync "$win"
until [[ $(wc -l <review.trace) -ge 20 ]]; do
    kill -0 "$review"
    sleep .1
done
# The first Page Up pauses and jumps to the preceding end of turn.
# Read the verified tick only once F12 has processed the earlier keys.
xdotool key Page_Up Page_Up comma F12
until compgen -G 'moon-p0-t*.png' >/dev/null; do
    kill -0 "$review"
    sleep .1
done
past=$(( $(wc -l <review.trace) - 11 ))
test -f "moon-p0-t$past.png"
stage='toggling the replay HUD at a fixed tick'
# Wait for the capture worker to relinquish F12 before the next request.
suffix=0
for key in h h F10 F10; do
    suffix=$((suffix+1))
    sleep .4
    xdotool key "$key" F12
    until test -f "moon-p0-t$past-$suffix.png"; do
        kill -0 "$review"
        sleep .1
    done
done
stage='resuming the graphical replay'
# Escape dismisses replay help. It would quit if F1 did not open it.
xdotool key F1 Escape Return
wait "$review"
# Wait for the writer before comparing files created with O_EXCL.
# The restored battlefield must match, including the replay perspective.
if cmp -s "moon-p0-t$past.png" "moon-p0-t$past-1.png"; then exit 1; fi
cmp "moon-p0-t$past.png" "moon-p0-t$past-2.png"
# At fixed zoom and tick the tactical symbols must visibly replace models,
# and switching back must reproduce the same clean view.
if cmp -s "moon-p0-t$past.png" "moon-p0-t$past-3.png"; then exit 1; fi
cmp "moon-p0-t$past.png" "moon-p0-t$past-4.png"
cmp host.trace review.trace
cmp host.save review.save
echo "Reviewed tick $past. Playback emitted each tick once and matched the host save."
