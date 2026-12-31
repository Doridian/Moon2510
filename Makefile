# Moon2510: a port of Earth 2150 built from its decompilation.

PY := .env/bin/python -I

.PHONY: all setup import check guard selftest analyze map regions-check symbols-check export-names script-bindings classes classes-check subsystems objects objects-check wd-check wd-extract eco-check eco-c eco-c-test script-usage tex-check par-check lan-check wpk-check msh-check lnd-check mis-check par-reads typecheck port port-facts port-facts-check port-check port-missing address-check maths-check port-slots port-types port-replay port-play appimage windows-zip windows-check release-check platform-check render-check imports names-check port-width hub hub-check net-check net-check-windows turns-check setup-check files-check orders-check same-check underground-check lint lint-baseline mends-check pictures-check models-check

all: check

# once: the commit hook that keeps the game out of the repo, and the tools' venv
# (pyproject.toml, uv.lock; uv lock after changing a dependency)
setup:
	git config core.hooksPath tools/hooks
	chmod +x tools/hooks/pre-commit tools/*.sh tools/*.py
	@if command -v uv >/dev/null; then UV_PROJECT_ENVIRONMENT=.env uv sync -q --locked; \
	else python3 -m venv .env && .env/bin/pip install -q 'pip>=25.1' && .env/bin/pip install -q --group tools --group dev; fi
	@$(PY) -c 'import sys; sys.path.insert(0, "tools"); import genv; g = genv.ghidra_dir(); print("setup: Ghidra", g); print("setup: JDK", genv.java_home(g))' \
		|| echo "setup: only make analyze and what reads its project need those; the port is built without"

# copy the Steam install (or GAME=/path/to/dir) into orig-lostsouls/ and check it
import:
	tools/import.sh $(if $(GAME),"$(GAME)")

ORIG := orig-lostsouls
MAP := build/lostsouls/map
SUMS := lostsouls.sha1

# the import is there and matches its sha1s
check:
	@test -f $(ORIG)/.ok || { echo "no $(ORIG)/: run make import" >&2; exit 1; }
	@cd $(ORIG) && grep -v '^#' $(CURDIR)/$(SUMS) | "$$(command -v shasum || echo sha1sum)" -c --quiet && echo "$(ORIG)/: every file matches $(SUMS)"

# the Ghidra project from orig-lostsouls/ and config/, and the map in build/lostsouls/map/ (FRESH=1 re-imports)
analyze:
	$(PY) tools/analyze.py $(if $(FRESH),--fresh)

map:
	$(PY) tools/map.py

# config/regions.tsv holds up against the call graph
regions-check:
	$(PY) tools/regions.py

symbols-check:
	python3 -I tools/symbols.py

# functions tagged by the APIs they reach (imports, run-time GetProcAddress, COM GUIDs), into build/lostsouls/map/
subsystems:
	$(PY) tools/subsystems.py

# every import and the functions that use it, into build/lostsouls/map/imports.tsv (docs/PLATFORM.md)
imports:
	$(PY) tools/imports.py

# candidate object boundaries from data order, into build/lostsouls/map/ (not proof: docs/SUBSYSTEMS.md)
objects:
	$(PY) tools/objects.py

objects-check:
	python3 -I tools/objects.py --check

# names given in the Ghidra GUI, into config/symbols.tsv (evidence TODO until written)
export-names:
	$(PY) tools/export_names.py

# config/classes.tsv from the vtables (names and evidence kept); and the check that it agrees
classes:
	$(PY) tools/classes.py

classes-check:
	$(PY) tools/classes.py --check

# every .wd archive in orig-lostsouls/ rebuilt by tools/wd.py and compared byte for byte (docs/FORMATS.md)
wd-check:
	$(PY) tools/wd.py check

# every .wd archive's members into dump/lostsouls/wd/ (ignored), with a manifest each for tools/wd.py build
wd-extract:
	$(PY) tools/wd.py extract $(ORIG)/WDFiles/*.wd

# every .eco script in orig-lostsouls/'s archives parsed, its relocations checked, written back byte for byte
eco-check:
	$(PY) tools/eco.py check

# the scripts the game loads translated to C for the port, each compiled by cc: build/lostsouls/eco/ (docs/SCRIPTS.md)
eco-c:
	$(PY) tools/eco_c.py check

# every script's translation run beside its original code, which is i386's, and compared: built 32-bit (cc -m32)
eco-c-test:
	$(PY) tools/eco_c.py test

# every native's call sites across all scripts: build/lostsouls/map/script_usage.tsv (make script-bindings first, for names)
script-usage:
	$(PY) tools/eco.py natives -o $(MAP)/script_usage.tsv

# every .tex in orig-lostsouls/'s archives parsed and written back byte for byte
tex-check:
	$(PY) tools/tex.py check

# the redrawn pictures, or another pack (DIR=...): whether the port takes them, and, where the game is,
# whether they fit its own (art/README.md, "Checking a pack")
pictures-check:
	$(PY) tools/pictures.py check $(if $(DIR),"$(DIR)")

# the port's own models, art/models/: whole, all of them used, and, where the game is, none of the game's
# files, and with what the simulation reads as in the game's (art/README.md, "The models")
models-check:
	$(PY) tools/models.py check

par-check:
	$(PY) tools/par.py check

lan-check:
	$(PY) tools/lan.py check

wpk-check:
	$(PY) tools/wpk.py check

msh-check:
	$(PY) tools/msh.py check

lnd-check:
	$(PY) tools/lnd.py check

mis-check:
	$(PY) tools/mis.py check

# the native build (docs/PORT.md): src/ compiled by clang (CXX=g++: gcc)
port-check: PORT_CXX := $(if $(filter command environment,$(firstword $(origin CXX))),$(CXX),clang++)
port-check:
	$(PY) tools/port.py compile --cxx $(PORT_CXX)

# the handles that stand for addresses in 32-bit words (src/address.h), without the game
address-check: PORT_CXX := $(if $(filter command environment,$(firstword $(origin CXX))),$(CXX),clang++)
address-check:
	mkdir -p build/port
	$(PORT_CXX) -std=gnu++17 -Wall -Wextra -DPORT -pthread \
		port/runtime/addresses.cpp port/tests/addresses.cpp -o build/port/addresses
	build/port/addresses 2>/dev/null

# whether the logic could tell one C library's sines from another's, without the game (docs/PORT.md, "For Windows")
maths-check:
	mkdir -p build/port
	$(CXX) -std=gnu++17 -O2 -Wall -Wextra port/tests/maths.cpp -o build/port/maths
	build/port/maths

# what it's missing to link: functions, vtables, data, Windows' functions
port-missing:
	$(PY) tools/port.py missing

# the program, linked with stubs that say their name and stop (docs/PORT.md, "Linking"); needs orig-lostsouls/ and make map
port:
	$(PY) tools/port.py link --again

# built and started, to play (docs/PORT.md, "Playing it")
port-play: port
	build/lostsouls/port/g++/moon2510 --install orig-lostsouls $(ARGS)

# the port as one file for others, build/appimage/: podman, Go (docs/PORT.md, "The AppImage"); MOON_JOBS=6
appimage:
	$(PY) tools/appimage.py --again
	@if test -f orig-lostsouls/LostSouls.exe; then $(PY) tools/game_in.py "$$(ls -t build/appimage/*.AppImage | head -1)"; \
	else echo "appimage: the game isn't here to compare it with: make release-check where it is"; fi

# the port for Windows as a zip for others, build/windows/: Nix (docs/PORT.md, "The zip for Windows")
windows-zip:
	$(PY) tools/windows_zip.py
	@if test -f orig-lostsouls/LostSouls.exe; then $(PY) tools/game_in.py build/windows/moon2510-windows-x86_64.zip; \
	else echo "windows-zip: the game isn't here to compare it with: make release-check where it is"; fi

# that zip and the port's tests in Wine, without the game, as GitHub runs them on Windows itself: Nix, Wine,
# Xvfb; PART="zip program platform desktop hub maths": some of it
windows-check:
	nix develop .#windows -c python3 -I tools/windows_check.py build
	xvfb-run -a $(PY) tools/windows_check.py run --zip build/windows/moon2510-windows-x86_64.zip $(PART)

# before a tag: the AppImage and the zip for Windows built from the commit where the game isn't, then compared
# with the game; FILE=x.AppImage or x.zip: one that GitHub built (docs/PORT.md, "Built on GitHub")
release-check:
	tools/release_check.sh $(if $(FILE),"$(FILE)")

# what the port's link knows of the original's layout, config/port-*.tsv, from the player's executable
# (docs/PORT.md, "Linking"); port-facts-check: whether they're what it says
port-facts:
	$(PY) tools/port_facts.py make
port-facts-check:
	$(PY) tools/port_facts.py check

# the recorded games by the native build, against the original's traces (docs/REPLAY.md;
# or ORIGINAL=DIR; GAME=skirmish,lc; SHOT=PNG; J=8: at a time; FAST=1: a first answer): docs/PORT.md, "The replay"
port-replay:
	$(PY) tools/port.py link --harness --again
	$(PY) tools/port_replay.py -j $(or $(J),8) $(if $(FAST),--fast) $(if $(GAME),--game $(GAME)) $(if $(ORIGINAL),--original $(ORIGINAL)) $(if $(SHOT),--shot $(SHOT))

# the vtables' slots as declared against the functions there; and names declared differently in two files
port-slots:
	$(PY) tools/port.py slots
port-types:
	$(PY) tools/port.py types

# where src/ counts on addresses of 4 bytes (KIND=cut,abi,...): each a question; needs clang's headers
port-width:
	$(PY) tools/port_width.py $(if $(KIND),--kind $(KIND))

# the port's turns natively: random games, and each mend of the original's faults taken out (docs/NETPLAY.md)
turns-check:
	$(PY) tools/turns_check.py --runs 300
	$(PY) tools/turns_check.py --mends --runs 300

# what other machines send before a game and in its turns, good and changed, looked through by the port's checks (docs/NETPLAY.md)
setup-check:
	$(PY) tools/setup_check.py

# the readers of the game's files, of mods' and of the player's own, given good files and changed ones (docs/PORT.md,
# "Damaged files"); MORE="--game", "--seconds 600 -j 6"
files-check:
	$(PY) tools/files_check.py $(MORE)

# sessions whose players haven't the same game, and files asked for (docs/NETPLAY.md, "The same game");
# after tools/port.py link --harness
same-check:
	$(PY) tools/same_check.py

# nobody is shown through the ground whom the player doesn't see (docs/PORT.md, "Units underground"); needs a
# graphics card for its battle; after tools/port.py link --harness
underground-check:
	$(PY) tools/underground_check.py

# the faults that a switch mends, each shown without it and gone with it (docs/PORT.md, "Mended faults");
# after tools/port.py link --harness
mends-check:
	$(PY) tools/mends_check.py

# the orders of played games and recordings through the port's check of orders: none refused (docs/NETPLAY.md)
orders-check:
	$(PY) tools/port.py link --harness --again
	$(PY) tools/orders_check.py $(foreach r,$(wildcard $(RECORDINGS)),--recording $(r))

# where the map objects' vtables read their parameter values: build/lostsouls/map/par_reads.tsv (docs/FORMATS.md)
par-reads:
	$(PY) tools/par_reads.py

# the scripts' natives: build/lostsouls/map/script_bindings.tsv (docs/SCRIPTS.md); PROPOSE=1 prints new names
script-bindings:
	$(PY) tools/script_bindings.py $(if $(PROPOSE),--propose)

# the tools' type annotations, checked by ty (pyproject.toml, [tool.ty])
typecheck:
	.env/bin/ty check

# the linters: clang-tidy, g++'s warnings, ruff, go vet and staticcheck, shellcheck (docs/LINTING.md). What config/lint-baseline.tsv
# has is known, more fails; PART="python shell": only these; WHOLE=1: clang's analyzer over every file, as on main; ALL=1: the known ones too
lint:
	$(PY) tools/lint.py $(PART) $(if $(WHOLE),,--quick) $(if $(ALL),--all)

# after mending some: the baseline, smaller
lint-baseline:
	$(PY) tools/lint.py baseline $(PART)

# our own names, config/names.tsv: well-formed, free, in the style of docs/NAMING.md
names-check:
	python3 -I tools/names_test.py
	python3 -I tools/names.py check

# every tracked file passes tools/guard.py
guard:
	python3 -I tools/guard.py --tracked

# the checks CI runs (no game files needed)
selftest: guard names-check symbols-check objects-check
	for f in tools/*.sh; do sh -n $$f; done
	python3 -I -m py_compile tools/*.py
	python3 -I tools/scripts_test.py
	python3 -I tools/shown_test.py
	python3 -I tools/netplay_test.py
	python3 -I tools/review_test.py
	python3 -I tools/unit_pack_test.py
	python3 -I tools/objcache_test.py
	python3 -I tools/lint_test.py
	python3 -I tools/eco_machine_test.py
	python3 -I tools/heavy_test.py
	python3 -I tools/pictures_test.py
	python3 -I tools/macho_test.py
	python3 -I tools/shaders.py check
	python3 -I tools/port_facts.py form

# the network game's hub, which is Go: the library beside the native program and the
# hub by itself; hub-check: its tests, and two programs in a session (docs/NETPLAY.md, "The hub")
hub:
	$(PY) tools/hub.py build
hub-check:
	$(PY) tools/hub.py check

# whole network games among native programs on this machine, and the menu's pages for them;
# needs tools/port.py link --harness --net hub (docs/NETPLAY.md, "Playing
# it here"). The last one has a program cheat, and has to fail
NETPLAY := $(PY) tools/netplay.py --speed 12
net-check: hub
	$(PY) tools/turns_check.py --runs 50
	$(NETPLAY) --hub --orders --ticks 4000 --map 6 --boxes 0x45e:3,0x461:0,0x52f:3,0x530:3 \
	    --loss 5 --delay 40 --jitter 60
	$(NETPLAY) --hub --kinds
	$(NETPLAY) --server --players 4 --map 6 --orders --ticks 3000 --leave 0:800 --loss 2 --delay 20
	$(NETPLAY) --server --orders --ticks 2500 --cut 0:800
	$(NETPLAY) --hub --orders --kind 0 --map 9 --boxes 0x461:0 --ticks 4000
	$(NETPLAY) --hub --orders --players 3 --map 20 --boxes 0x530:3 --save 1000 --ticks 1000 --mends all
	$(NETPLAY) --hub --orders --players 3 --map 20 --boxes 0x530:3 --save 1000 --ticks 1000 --absent 2
	$(PY) tools/save_check.py trial --map Providence --boxes 0x52f:1,0x530:1,0x540:3
	$(PY) tools/save_check.py damaged --map Providence --boxes 0x52f:1,0x530:1,0x540:3
	$(PY) tools/net_pages.py
	$(PY) tools/save_pages.py
	! $(NETPLAY) --hub --orders --cheat 1 --ticks 1500
# the same with the build for Windows, in Wine (MOON_WINE=DIR), against itself and Linux'; both
# harnesses linked with --net hub before (docs/PORT.md, "For Windows")
net-check-windows: hub
	$(NETPLAY) --hub --windows 0 --orders --ticks 4000 --map 6 --boxes 0x45e:3,0x461:0,0x52f:3,0x530:3 \
	    --loss 5 --delay 40 --jitter 60
	$(NETPLAY) --hub --windows 1 --kinds
	$(NETPLAY) --server --players 4 --windows 0,2 --map 6 --orders --ticks 3000 --leave 0:800 --loss 2 --delay 20
	$(NETPLAY) --server --windows 0 --orders --ticks 2500 --cut 0:800
	$(NETPLAY) --hub --windows 1 --orders --ticks 2500 --cut 1:800:12
	$(NETPLAY) --hub --windows 1 --orders --ticks 2500 --pause 1:800:10
	$(NETPLAY) --hub --windows all --orders --kind 0 --map 9 --boxes 0x461:0 --ticks 4000
	$(PY) tools/same_check.py --windows 1
	$(NETPLAY) --hub --windows 1,3 --orders --players 4 --map 20 --boxes 0x530:3 --save 1000 --ticks 1000
	$(PY) tools/net_pages.py --windows all
	$(PY) tools/save_pages.py --windows 1
	! $(NETPLAY) --hub --windows 1 --orders --cheat 1 --ticks 1500

# the platform layer's tests, headless, and its SDL3 side where SDL3 is (docs/PORT.md)
platform-check: PORT_CXX := $(if $(filter command environment,$(firstword $(origin CXX))),$(CXX),clang++)
platform-check:
	$(PY) tools/platform_check.py --cxx $(PORT_CXX)

# the drawing by Vulkan, tried without the game on a hidden display: on the graphics card
# or in software (ON=card, ON=software; docs/PORT.md, "Vulkan")
render-check: PORT_CXX := $(if $(filter command environment,$(firstword $(origin CXX))),$(CXX),clang++)
render-check:
	$(PY) tools/render_check.py --cxx $(PORT_CXX) $(if $(ON),--on $(ON))
