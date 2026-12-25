# What the native port is built with (docs/PORT.md, "Playing it"), for Nix:
# `nix develop`, then make as anywhere else. Both widths from one shell: the
# linker passes over the libraries that aren't of the width it links
{
  description = "Moon2510's build environment";

  # Unstable, for its glibc: the program loads the system's OpenGL and Vulkan
  # drivers, which on NixOS need one at least as new as the system's
  inputs.nixpkgs.url = "github:NixOS/nixpkgs/nixos-unstable";

  outputs = { nixpkgs, ... }:
    let
      pkgs = nixpkgs.legacyPackages.x86_64-linux;
      both = choose: choose pkgs ++ choose pkgs.pkgsi686Linux;
      linked = both (p: [ p.freetype p.libGL p.libx11 p.libxi p.xorgproto p.zlib ]);
      # Looked for as the program runs, and done without where they aren't
      opened = both (p: [ p.alsa-lib p.libxi p.libxrandr p.vulkan-loader ]);
    in
    {
      devShells.x86_64-linux.default = (pkgs.mkShell.override { stdenv = pkgs.multiStdenv; }) {
        packages = [ pkgs.gdb pkgs.go pkgs.pkg-config ];
        buildInputs = linked ++ [ pkgs.sdl3 ];
        # The flags are port/flags.txt's, with none of Nix's own
        hardeningDisable = [ "all" ];
        NIX_LDFLAGS = map (p: "-rpath ${pkgs.lib.getLib p}/lib") opened;
      };
    };
}
