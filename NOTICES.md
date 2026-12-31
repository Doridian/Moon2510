# Notices

This project's own code is licensed under the GNU Affero General Public
License, version 3 or later: see [LICENSE](LICENSE).

Nothing of the game's code or data is in the repository or in a built
port: the player gives the port their own install (docs/LAYOUT.md).

The pictures in `art/pictures/` are the exception to the licence above. They were redrawn
from the artwork of the game's interface, whose rights are its rights
holder's, and nobody here can give a licence for them (art/README.md). They're
in the AppImage and in the zip for Windows, too.

The same goes for the building models in `art/models/`, their meshes and their pictures. They were made anew
after the game's buildings, and parts that stayed as they were, such as lamps and gates, have the shape they have
in the game's own meshes (art/README.md, "The models").
Nothing of Microsoft's, Intel's or 3dfx's is here either: `ijl10.dll`, Glide
and the C runtime stay on the player's machine.

Third-party code gets an entry here, with where it is and on what terms,
when it comes in.

| Component | Where it is | Terms |
| --- | --- | --- |
| flate2 1.2.0 and its Rust decompression dependencies | Cargo fetches them for the Rust level reader, pinned in `rust/Cargo.lock` | MIT |
| unicode-normalization 0.1.26, tinyvec 1.13.3 | Cargo fetches them for Rust archive name ordering, pinned in `rust/Cargo.lock` | unicode-normalization MIT or Apache License 2.0, with Unicode License v3 for the Unicode data. tinyvec zlib, MIT or Apache License 2.0 |
| socket2 0.6.7 | Cargo fetches it to detect lost connections in the Rust client, pinned in `rust/Cargo.lock` | MIT or Apache License 2.0 |
| arboard 3.7.0 | Optional Rust graphics dependency for copying and pasting network addresses | MIT or Apache License 2.0 |
| fontdue 0.9.5, ttf-parser 0.25.1, core_maths 0.1.1 | Optional Rust graphics dependencies for locally installed fonts. No font files are included in the Rust client. | fontdue MIT, Apache License 2.0 or zlib. ttf-parser MIT or Apache License 2.0. core_maths MIT |
| png 0.18.1 | Optional Rust graphics dependency fetched by Cargo, pinned in `rust/Cargo.lock` | MIT or Apache License 2.0 |
| cpal 0.18.2 | Optional Rust device output for local sound effects, pinned in `rust/Cargo.lock` | Apache License 2.0 |
| wgpu 31.0.1, winit 0.30.13, pollster 0.4.0, font8x8 0.3.1 | Optional Rust graphics dependencies fetched by Cargo, pinned in `rust/Cargo.lock` | wgpu and pollster MIT or Apache License 2.0, winit Apache License 2.0, font8x8 MIT. See the packages' licence files for their dependencies |
| zlib 1.1.3 (Jean-loup Gailly, Mark Adler) | not in the repository: `tools/wd.py` downloads it (pinned sha256) into `build/zlib/` and compiles it there | the zlib license |
| quic-go 0.66.0, qpack 0.6.0 (the quic-go authors, Google, Marten Seemann) | not in the repository: Go fetches it for `port/net/hub` (pinned by `go.sum`); compiled into `libmoon2510-net.so` (for Windows `moon2510-net.dll`) and `moon2510-hub` | MIT |
| webtransport-go 0.14.0 (Marten Seemann) | as quic-go | MIT |
| httpsfv 1.1.1 (Kévin Dunglas) | as quic-go | BSD, 3 clauses |
| golang.org/x/crypto 0.61.0, net 0.65.0, sys 0.51.0, text 0.45.0, and Go's own runtime and library (the Go authors) | as quic-go; Go's own from the Go that builds it | BSD, 3 clauses |
| Vulkan-Headers 1.3.296 (The Khronos Group) | not in the repository: `tools/vulkan_headers.py` downloads the ones that are used (a pinned commit, sha256 each) into `build/vulkan-headers/`, and port/render/vulkan/ is compiled with them | Apache License 2.0 or MIT |
| Liberation Sans and Liberation Mono 2.00.3 (Red Hat, Google) | not in the repository: three files from AlmaLinux's packages, in the AppImage (`tools/appimage.py`) | SIL Open Font License 1.1 |
| SDL 3.4.22 (Sam Lantinga and others) | not in the repository: `port/appimage/Containerfile` downloads it (pinned sha256), and it's linked into the AppImage's program; `flake.nix` has it built for Windows, and it's linked into that program; `tools/mac.py` downloads it (pinned sha256) and links it into the Mac's; other builds take the system's | the zlib license |
| FreeType 2.13.3, for the Mac (David Turner, Robert Wilhelm, Werner Lemberg) | not in the repository: `tools/mac.py` downloads it (pinned sha256) and links it into the program | the FreeType License |
| MoltenVK 1.4.2 (The Brenwill Workshop, The Khronos Group) | not in the repository: `tools/mac.py` downloads its release (pinned sha256); its library lies in the Mac's app | Apache License 2.0 |
| FreeType 2 (David Turner, Robert Wilhelm, Werner Lemberg), zlib, mcfgthread (LH_Mouse) and MinGW-w64's runtime | not in the repository: from Nix (`flake.lock`), linked into the program for Windows | the FreeType License; the zlib license; LGPL 3 with the GCC Runtime Library Exception; public domain, ZPL 2.1 and others |
| AppImage's type 2 runtime 20251108, with squashfuse, libfuse, zlib, zstd and musl in it (the AppImage, squashfuse and libfuse authors and others) | not in the repository: `tools/appimage.py` downloads it (pinned sha256); it's the start of the AppImage. Its source and all their terms: https://github.com/AppImage/type2-runtime | MIT; libfuse LGPL 2.1; the others BSD, zlib and MIT |
| the GNU C++ library, parts of it (the Free Software Foundation) | not in the repository: linked into the AppImage's program by its compiler, gcc 14, and into the one for Windows, by MinGW-w64's gcc 16 | GPL 3 or later with the GCC Runtime Library Exception |

The AppImage (`usr/share/doc/moon2510`) and the zip for Windows (`licences`) have the texts of all that's in
them (`tools/licences.py`, `flake.nix`).
Whoever passes on a built `libmoon2510-net.so`, `moon2510-net.dll` or `moon2510-hub` has to pass on
these licences' texts with it (`go mod download` puts each in its module's directory).
