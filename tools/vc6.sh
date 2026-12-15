#!/bin/sh
# Run VC6's cl (or `vc6.sh link ...`, `vc6.sh lib ...`) under Wine, in its
# own prefix, headless.
#
#   tools/vc6.sh /c /O2 /Fofoo.obj foo.cpp     # cl
#   tools/vc6.sh link ...                      # another tool from vc98/bin
#   tools/vc6.sh -version                      # cl's banner and the files' versions
#
# $VC6_DIR (default ~/.local/share/moon2510/vc6), from tools/get_vc6.sh.
# The Wine prefix is $VC6_DIR/prefix, made on first use.
set -eu

dir=${VC6_DIR:-${XDG_DATA_HOME:-$HOME/.local/share}/moon2510/vc6}
vc=$dir/vc98
[ -f "$vc/bin/cl.exe" ] || { echo "vc6: no $vc/bin/cl.exe: run tools/get_vc6.sh with your Visual Studio 6 disc" >&2; exit 1; }

export WINEPREFIX="$dir/prefix" WINEDEBUG=-all WINEDLLOVERRIDES="mscoree,mshtml="
export DISPLAY= WAYLAND_DISPLAY=
if [ ! -f "$WINEPREFIX/system.reg" ]; then
	# a 32-bit prefix where Wine can make one; WoW64 builds (Wine 9 on)
	# refuse win32 and run 32-bit programs in their default prefix
	if ! WINEARCH=win32 wineboot -i >/dev/null 2>&1 || [ ! -f "$WINEPREFIX/system.reg" ]; then
		rm -rf "$WINEPREFIX"
		wineboot -i >/dev/null 2>&1 || true
	fi
fi

winpath() { winepath -w "$1" 2>/dev/null; }
export INCLUDE="$(winpath "$vc/include");$(winpath "$vc/atl/include");$(winpath "$vc/mfc/include")"
export LIB="$(winpath "$vc/lib");$(winpath "$vc/mfc/lib")"
export WINEPATH="$(winpath "$vc/bin")"

if [ "${1:-}" = "-version" ]; then
	wine "$vc/bin/cl.exe" 2>&1 | tr -d '\r' | head -n 2
	exit 0
fi
case "${1:-}" in
	link|lib|dumpbin|editbin|nmake|ml|rc|cvtres)
		tool=$1; shift
		exec wine "$vc/bin/$tool.exe" "$@" ;;
esac
exec wine "$vc/bin/cl.exe" "$@"
