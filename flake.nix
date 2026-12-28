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

      # For Windows (docs/PORT.md, "For Windows"): MinGW-w64's GCC with the newer C
      # runtime. Its libraries go into the program, FreeType without what it takes for
      # pictures and packed fonts, which the port has none of
      windows = pkgs.pkgsCross.mingw-ucrt-x86_64;
      zlib = windows.zlib.override { shared = false; };
      freetype = (windows.freetype.override { inherit zlib; }).overrideAttrs (old: {
        propagatedBuildInputs = [ zlib ];
        configureFlags = old.configureFlags ++ [ "--enable-static" "--disable-shared"
          "--with-png=no" "--with-bzip2=no" "--with-brotli=no" "--with-harfbuzz=no" ];
      });
      threads = windows.windows.mcfgthreads;
      # With what the AppImage's has (port/appimage/Containerfile): the port draws by itself
      # and takes a mouse and a keyboard
      sdl = (windows.sdl3.override { vulkanSupport = false; openglSupport = false; }).overrideAttrs (old: {
        outputs = [ "out" "lib" "dev" ];
        cmakeFlags = old.cmakeFlags ++ [ "-DSDL_SHARED=OFF" "-DSDL_STATIC=ON" "-DSDL_TESTS=OFF"
          "-DSDL_INSTALL_TESTS=OFF" "-DSDL_TEST_LIBRARY=OFF" "-DSDL_CAMERA=OFF" "-DSDL_GPU=OFF" "-DSDL_RENDER=OFF"
          "-DSDL_JOYSTICK=OFF" "-DSDL_HAPTIC=OFF" "-DSDL_HIDAPI=OFF" "-DSDL_SENSOR=OFF" ];
        postInstall = "";
      });
      # The licences' texts of all that ends in the program, for who gets it (tools/windows_zip.py)
      licences = pkgs.runCommand "moon2510-for-windows-licences" { } ''
        to=$out/share/licences
        take() {        # NAME SOURCE FILE...: files of a source, an archive or a directory
          name=$1 source=$2
          shift 2
          mkdir -p "$to/$name" unpacked
          if [ -d "$source" ]; then cp -r --no-preserve=mode "$source" unpacked/source
          else tar xf "$source" -C unpacked --no-same-owner $(printf -- '--wildcards */%s ' "$@"); fi
          for file in "$@"; do cp unpacked/*/"$file" "$to/$name/"; done
          rm -rf unpacked
        }
        take SDL3 ${sdl.src} LICENSE.txt
        take FreeType ${freetype.src} LICENSE.TXT docs/FTL.TXT
        take zlib ${zlib.src} LICENSE
        take mcfgthread ${threads.src} LICENSE.md licenses/{gcc-exception-3.1,gpl-3.0,lgpl-3.0}.txt
        take MinGW-w64 ${windows.windows.mingw_w64.src} COPYING COPYING.MinGW-w64-runtime/COPYING.MinGW-w64-runtime.txt
        take GCC ${windows.stdenv.cc.cc.src} COPYING3 COPYING.RUNTIME
      '';
      forWindows = pkgs.symlinkJoin {
        name = "moon2510-for-windows";
        paths = [ zlib zlib.dev freetype freetype.dev threads threads.dev sdl.lib sdl.dev licences ];
      };
      tools = [ pkgs.gdb pkgs.go pkgs.pkg-config pkgs.git
        (pkgs.python3.withPackages (p: [ p.capstone p.pefile p.unicorn ])) ];
    in
    {
      # (multiStdenv: the compiler is asked how the original's 32 bits lay things
      # out, and make eco-c-test runs the scripts' own code, which is i386's)
      devShells.x86_64-linux.default = (pkgs.mkShell.override { stdenv = pkgs.multiStdenv; }) {
        packages = tools ++ [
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

      # `nix develop .#windows`, then tools/port.py link --target windows. The usual
      # compiler too: it's asked how the original's 32 bits lay things out
      devShells.x86_64-linux.windows = (pkgs.mkShell.override { stdenv = pkgs.multiStdenv; }) {
        packages = tools ++ [ windows.stdenv.cc pkgs.librsvg ];       # (which draws the program's icon)
        buildInputs = [ pkgs.zlib ];        # for tools/models.cpp, which runs here
        hardeningDisable = [ "all" ];
        MOON_WINDOWS = "${forWindows}";
      };

      # Those libraries by themselves, which nobody else has built: GitHub keeps them (build.yml)
      packages.x86_64-linux.for-windows = forWindows;
    };
}
