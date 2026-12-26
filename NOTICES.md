# Notices

This project's own code is licensed under the GNU Affero General Public
License, version 3 or later: see [LICENSE](LICENSE).

Nothing of the game's code or data is in the repository or in a built
port: the player gives the port their own install (docs/LAYOUT.md).
Nothing of Microsoft's, Intel's or 3dfx's is here either: the compiler,
the C runtime's objects, `ijl10.dll` and Glide stay on the player's or
developer's machine.

Third-party code gets an entry here, with where it is and on what terms,
when it comes in.

| Component | Where it is | Terms |
| --- | --- | --- |
| zlib 1.1.3 (Jean-loup Gailly, Mark Adler) | not in the repository: `tools/zlib_check.py` and `tools/wd.py` download it (pinned sha256) into `build/zlib/` and compile it there | the zlib license |
| quic-go 0.66.0, qpack 0.6.0 (the quic-go authors, Google, Marten Seemann) | not in the repository: Go fetches it for `port/net/hub` (pinned by `go.sum`); compiled into `libmoon2510-net.so` and `moon2510-hub` | MIT |
| webtransport-go 0.14.0 (Marten Seemann) | as quic-go | MIT |
| httpsfv 1.1.1 (Kévin Dunglas) | as quic-go | BSD, 3 clauses |
| golang.org/x/crypto 0.61.0, net 0.65.0, sys 0.51.0, text 0.45.0, and Go's own runtime and library (the Go authors) | as quic-go; Go's own from the Go that builds it | BSD, 3 clauses |
| Vulkan-Headers 1.3.296 (The Khronos Group) | not in the repository: `tools/vulkan_headers.py` downloads the ones that are used (a pinned commit, sha256 each) into `build/vulkan-headers/`, and port/render/vulkan/ is compiled with them | Apache License 2.0 or MIT |
| Liberation Sans and Liberation Mono 2.00.3 (Red Hat, Google) | not in the repository: three files from AlmaLinux's packages, in the AppImage (`tools/appimage.py`) | SIL Open Font License 1.1 |
| SDL 3.4.22 (Sam Lantinga and others) | not in the repository: `port/appimage/Containerfile` and `tools/mac.py` download it (pinned sha256), and it's linked into the AppImage's and the Mac's program; other builds take the system's | the zlib license |
| FreeType 2.13.3 (David Turner, Robert Wilhelm, Werner Lemberg and others) | not in the repository: `tools/mac.py` downloads it (pinned sha256), and it's linked into the Mac's program; other builds take the system's | the FreeType License |
| MoltenVK 1.4.2 (The Brenwill Workshop, The Khronos Group) | not in the repository: `tools/mac.py` downloads its release (pinned sha256) and packs its library beside the Mac's program | Apache License 2.0 |
| AppImage's type 2 runtime 20251108, with squashfuse, libfuse, zlib, zstd and musl in it (the AppImage, squashfuse and libfuse authors and others) | not in the repository: `tools/appimage.py` downloads it (pinned sha256); it's the start of the AppImage. Its source and all their terms: https://github.com/AppImage/type2-runtime | MIT; libfuse LGPL 2.1; the others BSD, zlib and MIT |
| the GNU C++ library, parts of it (the Free Software Foundation) | not in the repository: linked into the AppImage's program by its compiler, gcc 14 | GPL 3 or later with the GCC Runtime Library Exception |

Whoever passes on a built `libmoon2510-net.so` or `moon2510-hub` has to pass on
these licences' texts with it (`go mod download` puts each in its module's directory).
