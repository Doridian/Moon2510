#!/bin/sh
# Copy the player's own Lost Souls install into orig-lostsouls/ (ignored by
# git) and check every file against lostsouls.sha1.
#
#   tools/import.sh                 # find the Steam install (app 259300) by itself
#   tools/import.sh /path/to/game   # or name the directory that holds LostSouls.exe
#
# Nothing copied here may ever be committed: tools/guard.py refuses it.
set -eu

root=$(cd "$(dirname "$0")/.." && pwd)
dest="$root/orig-lostsouls" appid=259300 exe=LostSouls.exe sums=lostsouls.sha1

find_steam() {
	for lib in "$HOME/.local/share/Steam" "$HOME/.steam/steam" "$HOME/.var/app/com.valvesoftware.Steam/.local/share/Steam" \
		"$HOME/Library/Application Support/Steam"; do
		vdf="$lib/steamapps/libraryfolders.vdf"
		[ -f "$vdf" ] || continue
		# every library path listed, the default one included
		sed -n 's/^[[:space:]]*"path"[[:space:]]*"\(.*\)"/\1/p' "$vdf" | while read -r p; do
			m="$p/steamapps/appmanifest_$appid.acf"
			[ -f "$m" ] || continue
			dir=$(sed -n 's/^[[:space:]]*"installdir"[[:space:]]*"\(.*\)"/\1/p' "$m")
			# the plain install, the one Steam's Linux wrapper nests under Game/, or the Windows drive in the app for the Mac
			for g in "$p/steamapps/common/$dir" "$p/steamapps/common/$dir/Game/Earth Universe/Earth 2150" \
				"$p/steamapps/common/$dir/$dir.app/Contents/Resources/drive_c/Program Files/Reality Pump/$dir"; do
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
# (a Mac's sha1sum is another program; shasum is there)
sha1=$(command -v shasum || echo sha1sum)
if grep -v '^#' "$root/$sums" | "$sha1" -c --quiet; then
	echo "import: all $(grep -vc '^#' "$root/$sums") files match $sums"
	touch "$dest/.ok"
else
	echo "import: files differ from $sums (another version or a damaged install)" >&2
	exit 1
fi
