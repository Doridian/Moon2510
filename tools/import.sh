#!/bin/sh
# Copy the player's own Earth 2150 install into orig/ (ignored by git) and
# check every file against e2150.sha1; with MOON_GAME=lostsouls, Lost Souls'
# (app 259300, LostSouls.exe) into orig-lostsouls/, against lostsouls.sha1.
#
#   tools/import.sh                 # find the Steam install (app 253880) by itself
#   tools/import.sh /path/to/game   # or name the directory that holds Earth2150.exe
#
# Nothing copied here may ever be committed: tools/guard.py refuses it.
set -eu

root=$(cd "$(dirname "$0")/.." && pwd)
case "${MOON_GAME:-e2150}" in
e2150) dest="$root/orig" appid=253880 exe=Earth2150.exe sums=e2150.sha1 ;;
lostsouls) dest="$root/orig-lostsouls" appid=259300 exe=LostSouls.exe sums=lostsouls.sha1 ;;
*) echo "import: MOON_GAME=$MOON_GAME: e2150 or lostsouls" >&2; exit 1 ;;
esac

find_steam() {
	for lib in "$HOME/.local/share/Steam" "$HOME/.steam/steam" "$HOME/.var/app/com.valvesoftware.Steam/.local/share/Steam"; do
		vdf="$lib/steamapps/libraryfolders.vdf"
		[ -f "$vdf" ] || continue
		# every library path listed, the default one included
		sed -n 's/^[[:space:]]*"path"[[:space:]]*"\(.*\)"/\1/p' "$vdf" | while read -r p; do
			m="$p/steamapps/appmanifest_$appid.acf"
			[ -f "$m" ] || continue
			dir=$(sed -n 's/^[[:space:]]*"installdir"[[:space:]]*"\(.*\)"/\1/p' "$m")
			# the plain install, or the one Steam's Linux wrapper nests under Game/
			for g in "$p/steamapps/common/$dir" "$p/steamapps/common/$dir/Game/Earth Universe/Earth 2150"; do
				[ -f "$g/$exe" ] && { echo "$g"; return 0; }
			done
		done
	done
	return 1
}

src=${1:-}
if [ -z "$src" ]; then
	src=$(find_steam | head -n 1) || true
	[ -n "$src" ] || { echo "import: no Steam install of app $appid found; pass the game's directory" >&2; exit 1; }
fi
[ -f "$src/$exe" ] || { echo "import: $src has no $exe" >&2; exit 1; }

echo "import: $src -> $dest"
mkdir -p "$dest"
grep -v '^#' "$root/$sums" | while read -r sum path; do
	mkdir -p "$dest/$(dirname "$path")"
	cp -p "$src/$path" "$dest/$path"
done

cd "$dest"
if grep -v '^#' "$root/$sums" | sha1sum -c --quiet; then
	echo "import: all $(grep -vc '^#' "$root/$sums") files match $sums"
	touch "$dest/.ok"
else
	echo "import: files differ from $sums (another version or a damaged install)" >&2
	exit 1
fi
