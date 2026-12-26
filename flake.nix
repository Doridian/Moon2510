# What the native port is built with (docs/PORT.md, "Playing it"), for Nix:
# `nix develop`, then make as anywhere else
{
  description = "Moon2510's build environment";

  # Unstable, for its glibc: the program loads the system's Vulkan
  # drivers, which on NixOS need one at least as new as the system's
  inputs.nixpkgs.url = "github:NixOS/nixpkgs/nixos-unstable";

  outputs = { nixpkgs, ... }:
    let
      pkgs = nixpkgs.legacyPackages.x86_64-linux;
      linked = [ pkgs.freetype pkgs.sdl3 pkgs.zlib ];
      # Looked for as the program runs, and done without where they aren't
      opened = [ pkgs.vulkan-loader ];
    in
    {
      # (multiStdenv: the compiler is asked how the original's 32 bits lay things
      # out, and make eco-c-test runs the scripts' own code, which is i386's)
      devShells.x86_64-linux.default = (pkgs.mkShell.override { stdenv = pkgs.multiStdenv; }) {
        packages = [ pkgs.gdb pkgs.go pkgs.pkg-config pkgs.git
          (pkgs.python3.withPackages (p: [ p.capstone p.pefile p.unicorn ]))
          # the tests on a hidden display
          pkgs.xvfb pkgs.xvfb-run pkgs.xauth pkgs.xdotool pkgs.imagemagick ];
        buildInputs = linked;
        # The flags are port/flags.txt's, with none of Nix's own
        hardeningDisable = [ "all" ];
        NIX_LDFLAGS = map (p: "-rpath ${pkgs.lib.getLib p}/lib") opened;
        # A Vulkan in software and the layers that check one, for tools/render_check.py
        MOON_LAVAPIPE = "${pkgs.mesa}/share/vulkan/icd.d/lvp_icd.x86_64.json";
        VK_LAYER_PATH = "${pkgs.vulkan-validation-layers}/share/vulkan/explicit_layer.d";
      };
    };
}
