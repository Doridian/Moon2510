#!/bin/sh
# Visual C++ 6 from the player's own Visual Studio 6 disc, for compiling
# and comparing (docs/DECOMPILING.md, "The compiler"). It's Microsoft's: it
# goes to $VC6_DIR (default ~/.local/share/moon2510/vc6), outside the
# repository, and is never committed.
#
#   tools/get_vc6.sh /path/to/VS6-disc1.iso      # or a mounted/copied disc directory
#
# Needs 7z (p7zip) or bsdtar for an ISO. Copies VC98/ (compiler, headers,
# libraries) and Common/MSDev98/Bin's DLLs that the compiler loads
# (MSPDB60.DLL, MSDIS110.DLL, ...), then prints cl's version.
set -eu

src=${1:?usage: tools/get_vc6.sh VS6-DISC.iso|DIR}
dest=${VC6_DIR:-${XDG_DATA_HOME:-$HOME/.local/share}/moon2510/vc6}

tmp=
if [ -f "$src" ]; then
	tmp=$(mktemp -d)
	trap 'rm -rf "$tmp"' EXIT
	if command -v 7z >/dev/null; then
		7z x -y -o"$tmp" "$src" 'VC98/*' 'COMMON/MSDEV98/BIN/*' 'Common/MSDev98/Bin/*' >/dev/null
	elif command -v bsdtar >/dev/null; then
		bsdtar -xf "$src" -C "$tmp" VC98 COMMON Common 2>/dev/null || true
	else
		echo "get_vc6: need 7z or bsdtar to read $src (or pass a mounted disc directory)" >&2
		exit 1
	fi
	src=$tmp
fi

# the disc's case varies between pressings
vc=$(find "$src" -maxdepth 1 -iname vc98 | head -n 1)
bin=$(find "$src" -maxdepth 3 -ipath '*common/msdev98/bin' | head -n 1)
[ -n "$vc" ] && [ -f "$(find "$vc" -maxdepth 2 -ipath '*bin/cl.exe' | head -n 1)" ] || {
	echo "get_vc6: no VC98/BIN/CL.EXE in $1 (Visual Studio 6 Enterprise disc 1, or the Visual C++ 6 disc)" >&2
	exit 1
}

mkdir -p "$dest"
rm -rf "$dest/VC98" "$dest/vc98"
cp -r "$vc" "$dest/vc98"
chmod -R u+w "$dest/vc98"
# lowercase names: Wine is case-insensitive, but our tools and Make aren't
(cd "$dest/vc98" && find . -depth -name '*[A-Z]*' | while read -r p; do
	d=$(dirname "$p"); b=$(basename "$p"); l=$(echo "$b" | tr 'A-Z' 'a-z')
	[ "$b" = "$l" ] || mv "$p" "$d/$l"
done)
# the DLLs cl and link load from MSDev98's Bin (MSPDB60.DLL, ...), next to the compiler
if [ -n "$bin" ]; then
	for f in "$bin"/*; do
		case "$f" in *.dll|*.DLL) cp "$f" "$dest/vc98/bin/$(basename "$f" | tr 'A-Z' 'a-z')" ;; esac
	done
fi
echo "get_vc6: installed to $dest/vc98"
"$(dirname "$0")/vc6.sh" -version
