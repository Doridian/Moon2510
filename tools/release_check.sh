#!/bin/sh
# Before a tag is pushed (docs/PORT.md, "Built on GitHub"): what GitHub can't see to, as
# it hasn't got the game. Here the game has to be there.
#
#   release_check.sh         the AppImage and the zip for Windows built from the commit alone, in a
#                            clean copy where the game isn't, as GitHub does it; then looked through.
#                            The copy is a new directory in build/release-check/ each time,
#                            and stays there
#   release_check.sh FILE    one that GitHub built, looked through. The Mac's zip is only made
#                            there, on a Mac: it's always checked this way
#
# Looked through: whether bytes or texts of the game's are in it (tools/game_in.py), and
# whether what the repository says of the executable is so (tools/port_facts.py).
set -eu
cd "$(dirname "$0")/.."
test -f orig-lostsouls/LostSouls.exe || { echo "release-check: no orig-lostsouls/: make import" >&2; exit 1; }
.env/bin/python -I tools/port_facts.py check
if [ -n "${1:-}" ]; then
    set -- "$1"
else
    if [ -n "$(git status --porcelain)" ]; then
        echo "release-check: there's more here than the commit: commit it, or it isn't in what's checked" >&2
        exit 1
    fi
    mkdir -p build/release-check
    clean=$(mktemp -d "$PWD/build/release-check/$(git rev-parse --short HEAD)-XXXXXX")
    git clone -q --no-hardlinks . "$clean"
    if [ -e "$clean/orig-lostsouls" ] || [ -e "$clean/build" ]; then
        echo "release-check: the game or something built is in the repository" >&2
        exit 1
    fi
    make -C "$clean" appimage windows-zip PY='python3 -I'
    set -- "$(ls -t "$clean"/build/appimage/*.AppImage | head -1)" "$clean/build/windows/moon2510-windows-x86_64.zip"
fi
.env/bin/python -I tools/game_in.py "$@"
sha256sum "$@"
