# Moon2510: a port of Earth 2150 built from its decompilation.

PY := .env/bin/python -I

.PHONY: all setup import check guard selftest analyze map regions-check symbols-check export-names compare zlib-check script-bindings classes classes-check class-pairs class-pairs-check subsystems objects objects-check wd-check wd-extract eco-check eco-c eco-c-test script-usage tex-check par-check lan-check wpk-check msh-check lnd-check mis-check par-reads hook hook-objects hooks-check replay-check frames-check typecheck progress port port-facts port-facts-check port-check port-missing address-check port-slots port-types port-replay port-originals port-x11 port-play appimage release-check platform-check equivcheck equivcheck-test tellcheck blocks blocks-check calls-check calls-test hooktable-test register-check index-check queue-check goal-check pairs pairs-check pairs-symbols shifts hand-check imports consts-check consts-test floats-check floats-test names-check port-width samecheck samecheck-test late-check late-test hub hub-check net-check port-vc6 turns-check setup-check orders-check same-check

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

# copy the Steam install (or GAME=/path/to/dir) into orig/ and check it
import:
	tools/import.sh $(if $(GAME),"$(GAME)")

# MOON_GAME=lostsouls: Lost Souls' import, project, map and config (tools/game.py) instead of the first game's
ifeq ($(MOON_GAME),lostsouls)
ORIG := orig-lostsouls
MAP := build/lostsouls/map
SUMS := lostsouls.sha1
# its hook DLL isn't built yet: the objects alone
HOOK := hook-objects
else
ORIG := orig
MAP := build/map
SUMS := e2150.sha1
HOOK := hook
endif

# the import is there and matches its sha1s
check:
	@test -f $(ORIG)/.ok || { echo "no $(ORIG)/: run make import" >&2; exit 1; }
	@cd $(ORIG) && grep -v '^#' $(CURDIR)/$(SUMS) | sha1sum -c --quiet && echo "$(ORIG)/: every file matches $(SUMS)"

# the Ghidra project from orig/ and config/, and the map in build/map/ (FRESH=1 re-imports)
analyze:
	$(PY) tools/analyze.py $(if $(FRESH),--fresh)

map:
	$(PY) tools/map.py

# config/regions.tsv holds up against the call graph
regions-check:
	$(PY) tools/regions.py

symbols-check:
	python3 -I tools/symbols.py

# functions tagged by the APIs they reach (imports, run-time GetProcAddress, COM GUIDs), into build/map/
subsystems:
	$(PY) tools/subsystems.py

# every import and the functions that use it, into build/map/imports.tsv (docs/PLATFORM.md)
imports:
	$(PY) tools/imports.py

# candidate object boundaries from data order, into build/map/ (not proof: docs/SUBSYSTEMS.md)
objects:
	$(PY) tools/objects.py

objects-check:
	python3 -I tools/objects.py --check

# names given in the Ghidra GUI, into config/symbols.tsv (evidence TODO until written)
export-names:
	$(PY) tools/export_names.py

# our compiled functions against the original's: make compare OBJ=build/obj/foo.obj
compare:
	$(PY) tools/fcompare.py $(OBJ) $(if $(V),-v)

# config/classes.tsv (config/lostsouls/classes.tsv) from the vtables (names and evidence kept); and the check that it agrees
classes:
	$(PY) tools/classes.py

classes-check:
	$(PY) tools/classes.py --check

# Lost Souls' classes beside the first game's: config/lostsouls/class-pairs.tsv, from both classes.tsv, both
# maps and pairs.tsv (notes kept); and the check that it has every class of both (docs/LOSTSOULS.md)
class-pairs:
	$(PY) tools/class_pairs.py

class-pairs-check:
	python3 -I tools/class_pairs.py --check

# the toolchain's test: zlib 1.1.3 built with VC6 matches the game's copy (tools/get_vc6.sh first)
zlib-check:
	$(PY) tools/zlib_check.py $(if $(V),-v)

# every .wd archive in orig/ rebuilt by tools/wd.py and compared byte for byte (docs/FORMATS.md)
wd-check:
	$(PY) tools/wd.py check

# every .wd archive's members into dump/wd/ (ignored), with a manifest each for tools/wd.py build
wd-extract:
	$(PY) tools/wd.py extract $(ORIG)/WDFiles/*.wd

# every .eco script in orig/'s archives parsed, its relocations checked, written back byte for byte
eco-check:
	$(PY) tools/eco.py check

# the scripts the game loads translated to C for the port, each compiled by cc: build/eco/ (docs/SCRIPTS.md)
eco-c:
	$(PY) tools/eco_c.py check

# every script's translation run beside its original code and compared, built 32-bit (cc -m32)
eco-c-test:
	$(PY) tools/eco_c.py test

# every native's call sites across all scripts: build/map/script_usage.tsv (make script-bindings first, for names)
script-usage:
	$(PY) tools/eco.py natives -o $(MAP)/script_usage.tsv

# every .tex in orig/'s archives parsed and written back byte for byte
tex-check:
	$(PY) tools/tex.py check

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

# the hook DLL and its loader, build/hook/ (docs/HOOK.md); the table's check
hook:
	$(PY) tools/hook.py build

# src/ alone compiled, for compare and equivcheck
hook-objects:
	$(PY) tools/hook.py objects

hooks-check:
	python3 -I tools/hook.py check

# the native build (docs/PORT.md): src/ compiled by clang (CXX=g++: gcc) in both widths
port-check: PORT_CXX := $(if $(filter command environment,$(firstword $(origin CXX))),$(CXX),clang++)
port-check:
	$(PY) tools/port.py compile --cxx $(PORT_CXX) --bits 32
	$(PY) tools/port.py compile --cxx $(PORT_CXX) --bits 64

# the handles that stand for addresses in 32-bit words (src/address.h), without the game
address-check: PORT_CXX := $(if $(filter command environment,$(firstword $(origin CXX))),$(CXX),clang++)
address-check:
	mkdir -p build/port
	for bits in 64 32; do \
		$(PORT_CXX) -m$$bits -std=gnu++17 -Wall -Wextra -DPORT -pthread \
			port/runtime/addresses.cpp port/tests/addresses.cpp -o build/port/addresses-$$bits \
			&& build/port/addresses-$$bits 2>/dev/null || exit 1; done

# what it's missing to link: functions, vtables, data, Windows' functions
port-missing:
	$(PY) tools/port.py missing

# the i386 program, linked with stubs that say their name and stop (docs/PORT.md, "Linking"); needs orig-lostsouls/ and make map
port port-replay: BITS ?= 32
port:
	$(PY) tools/port.py link --bits $(BITS)

# the native game with a window of X11's, to play (docs/PORT.md, "Playing it")
port-x11:
	$(PY) tools/port.py link --window x11 --again

port-play: port-x11
	build/lostsouls/port/g++-32/moon2510-x11 --install orig-lostsouls $(ARGS)

# the port as one file for others, build/appimage/: podman, Go (docs/PORT.md, "The AppImage"); MOON_JOBS=6
appimage: export MOON_GAME := lostsouls
appimage:
	$(PY) tools/appimage.py --again
	@if test -f orig-lostsouls/LostSouls.exe; then $(PY) tools/game_in.py "$$(ls -t build/appimage/*.AppImage | head -1)"; \
	else echo "appimage: the game isn't here to compare it with: make release-check where it is"; fi

# before a tag: the AppImage built from the commit where the game isn't, then compared with the game;
# FILE=x.AppImage: one that GitHub built (docs/PORT.md, "Built on GitHub")
release-check:
	tools/release_check.sh $(if $(FILE),"$(FILE)")

# what the port's link knows of the original's layout, config/lostsouls/port-*.tsv, from the player's executable
# (docs/PORT.md, "Linking"); port-facts-check: whether they're what it says
port-facts port-facts-check: export MOON_GAME = lostsouls
port-facts:
	$(PY) tools/port_facts.py make
port-facts-check:
	$(PY) tools/port_facts.py check

# the original's traces for port-replay, by its OpenGL renderer (GAME=skirmish,lc): Wine, make hook
port-originals:
	$(PY) tools/port_replay.py --play-original $(if $(GAME),--game $(GAME)) $(if $(ORIGINAL),--original $(ORIGINAL))

# the replay's games by the native build, against the original's traces (make port-originals;
# or ORIGINAL=DIR; GAME=skirmish,lc; SHOT=PNG; BITS=64): docs/PORT.md, "The replay"
port-replay:
	$(PY) tools/port.py link --bits $(BITS) --window x11 --harness --again
	$(PY) tools/port_replay.py --bits $(BITS) $(if $(GAME),--game $(GAME)) $(if $(ORIGINAL),--original $(ORIGINAL)) $(if $(SHOT),--shot $(SHOT))

# the vtables' slots as declared against the functions there; and names declared differently in two files
port-slots:
	$(PY) tools/port.py slots
port-types:
	$(PY) tools/port.py types

# where src/ counts on addresses of 4 bytes (KIND=cut,abi,...): each a question; needs clang's headers
port-width:
	$(PY) tools/port_width.py $(if $(KIND),--kind $(KIND))

# how much of the game's own code is in config/hooks.tsv, by functions and bytes
progress:
	$(PY) tools/progress.py

replay-check: hook
	$(PY) tools/replay.py check

# the skirmish drawn twice by the OpenGL renderer, chosen frames' GL calls and pictures compared
frames-check: hook
	$(PY) tools/frames.py check

# our functions run beside the original's in an emulator and compared (docs/HOOK.md, "Running both"):
# the equiv and fix rows, or FN=NAME|ADDRESS, OBJ=part (src/part.cpp's), STATUS=match SAMPLE=200; V=1, J=jobs
equivcheck: $(HOOK)
	nice -n 10 $(PY) tools/equivcheck.py $(FN) $(if $(OBJ),--obj $(OBJ)) $(if $(STATUS),--status $(STATUS)) \
		$(if $(SAMPLE),--sample $(SAMPLE)) $(if $(RUNS),--runs $(RUNS)) $(if $(J),-j $(J)) $(if $(V),-v) \
		$(if $(TREE),--tree $(TREE)) $(if $(BREAK),--break $(BREAK))

# what our functions' instructions say about types, calls and strings against the original's, without a run
# (docs/HOOK.md, "What the instructions tell"); FN=NAME|ADDRESS, ALL=1: the weak kinds too
tellcheck: hook-objects
	$(PY) tools/tellcheck.py $(FN) $(if $(ALL),--all)

# whom our functions call and how often against the original's, what the compiler does by itself set aside
# (docs/HOOK.md, "Whom they call"); FN=NAME|ADDRESS, ALL=1: what's only likely explained too
calls-check: hook-objects
	$(PY) tools/callcheck.py $(FN) $(if $(ALL),--all)

# and callcheck itself, on made-up functions with errors planted (the venv, but neither the game nor VC6)
calls-test:
	$(PY) tools/callcheck_test.py

# what tools/hooktable.py makes of the reasons why a function is an equivalent
hooktable-test:
	$(PY) tools/hooktable_test.py

# the blocks no run of equivcheck reached, ours beside the original's, and those read so far (tools/blocks.py,
# docs/HOOK.md, "Reading what no run reached"); FN=NAME|ADDRESS, ALL=1: long stretches of equal lines too
blocks: hook-objects
	$(PY) tools/blocks.py show $(FN) $(if $(ALL),--all)

blocks-check:
	$(PY) tools/blocks.py check
	$(PY) tools/samecheck.py check

# functions of ours as they are beside what they were at a commit, in the emulator (tools/samecheck.py, docs/HOOK.md,
# "Two versions of ours"); BASE=COMMIT, FN=NAME|ADDRESS (none: each whose compiled code has changed)
samecheck: hook-objects
	$(PY) tools/samecheck.py --base $(or $(BASE),HEAD) $(FN)

# fields that ours reads after a call where the original reads them before it, or the other way round, found without
# running anything (tools/latecheck.py, docs/HOOK.md, "Read before or after a call"); FN=NAME|ADDRESS shows the code
late-check: hook-objects
	$(PY) tools/latecheck.py $(FN)

# and latecheck itself, on made-up functions (the venv, but neither the game nor VC6)
late-test:
	$(PY) tools/latecheck_test.py

# its reading of the jumps' conditions against the processor's (the venv, but neither the game nor VC6)
samecheck-test:
	$(PY) tools/samecheck_test.py

# and which fields, bits, bounds and variables only one side has (tools/constcheck.py); FN, ALL=1 as above
consts-check: hook-objects
	$(PY) tools/constcheck.py $(FN) $(if $(ALL),--all)

# and constcheck itself, on made-up functions with errors planted (the venv, but neither the game nor VC6)
consts-test:
	$(PY) tools/constcheck_test.py

# and in which order they add their floats, and where they round them (tools/floatcheck.py); FN as above; ALL=1:
# also what only one side computes; OUT=1: those of ours that no table has
floats-check: hook-objects
	$(PY) tools/floatcheck.py $(FN) $(if $(ALL),--all) $(if $(OUT),--out)

# and floatcheck itself, on made-up functions with an order or a rounding planted
floats-test:
	$(PY) tools/floatcheck_test.py

# the scripts' natives registered by ours (after hook-objects) as by Lost Souls': the same calls, in order
register-check:
	$(PY) tools/registercheck.py

# the index of the game's files by our functions and the original's, compared
index-check:
	$(PY) tools/indexcheck.py
	$(PY) tools/indexcheck.py --install

# A network game's turns by several machines in an emulator, ours against the original's
queue-check:
	$(PY) tools/queuecheck.py --runs 300

# the port's turns natively: random games, and each mend of the original's faults taken out (docs/NETPLAY.md)
turns-check:
	$(PY) tools/turns_check.py --runs 300
	$(PY) tools/turns_check.py --mends --runs 300

# what other machines send before a game, good and changed, looked through by the port's checks (docs/NETPLAY.md)
setup-check:
	$(PY) tools/setup_check.py

# sessions whose players haven't the same game, and files asked for (docs/NETPLAY.md, "The same game");
# after tools/port.py link --bits 64 (and 32) --window x11 --harness
same-check:
	$(PY) tools/same_check.py --bits 64,32

# the orders of played games and recordings through the port's check of orders: none refused (docs/NETPLAY.md)
orders-check:
	$(PY) tools/port.py link --bits 64 --window x11 --harness --again
	$(PY) tools/orders_check.py $(foreach r,$(wildcard $(RECORDINGS)),--recording $(r))

# functions that equivcheck can't take far, run whole with ours and the original's (Lost Souls)
hand-check:
	$(PY) tools/handcheck.py

# the RegisterGoal_* natives by ours and the original's, compared
goal-check:
	$(PY) tools/goalcheck.py

# equivcheck itself on made-up functions (the venv, but neither the game nor VC6)
equivcheck-test:
	$(PY) tools/equivcheck_test.py

# where the map objects' vtables read their parameter values: build/map/par_reads.tsv (docs/FORMATS.md)
par-reads:
	$(PY) tools/par_reads.py

# the scripts' natives: build/map/script_bindings.tsv (docs/SCRIPTS.md); PROPOSE=1 prints new names
script-bindings:
	$(PY) tools/script_bindings.py $(if $(PROPOSE),--propose)

# which function, vtable and global of Lost Souls is which of the first game's: config/lostsouls/pairs.tsv
# and pairs-data.tsv, from both executables and maps (docs/LOSTSOULS.md); TEST=1 measures the methods
pairs:
	$(PY) tools/pair.py $(if $(TEST),--test)

pairs-check:
	python3 -I tools/pair.py --check
	python3 -I tools/shifts.py --check

# the first game's names into config/lostsouls/symbols.tsv through the pairs (make script-bindings for both first)
pairs-symbols:
	$(PY) tools/pair.py --symbols

# where the classes' fields went, from the pairs: config/lostsouls/shifts.tsv; AT="ADDRESS ..." one function's instead
shifts:
	$(PY) tools/shifts.py $(if $(AT),--at $(AT))

# the tools' type annotations, checked by ty (pyproject.toml, [tool.ty])
typecheck:
	.env/bin/ty check

# our own names, config/lostsouls/names.tsv: well-formed, free, in the style of docs/NAMING.md
names-check:
	python3 -I tools/names_test.py
	MOON_GAME=lostsouls python3 -I tools/names.py check

# every tracked file passes tools/guard.py
guard:
	python3 -I tools/guard.py --tracked

# the checks CI runs (no game files needed)
selftest: guard names-check symbols-check objects-check hooks-check pairs-check class-pairs-check
	for f in tools/*.sh; do sh -n $$f; done
	python3 -I -m py_compile tools/*.py
	python3 -I tools/scripts_test.py
	python3 -I tools/shown_test.py
	python3 -I tools/shaders.py check
	MOON_GAME=lostsouls python3 -I tools/port_facts.py form

# the network game's hub, which is Go: the library beside the native program and the
# hub by itself; hub-check: its tests, and two programs in a session (docs/NETPLAY.md, "The hub")
hub:
	$(PY) tools/hub.py build --bits 64 --bits 32
hub-check:
	$(PY) tools/hub.py check --bits 64 --bits 32

# whole network games among native programs on this machine, and the menu's pages for them;
# needs tools/port.py link --window x11 --harness --net hub at both widths (docs/NETPLAY.md,
# "Playing it here"). The last one has a program cheat, and has to fail
NETPLAY := $(PY) tools/netplay.py --speed 12
net-check: hub
	$(NETPLAY) --hub --bits 32,64 --orders --ticks 4000 --map 6 --boxes 0x45e:3,0x461:0,0x52f:3,0x530:3 \
	    --loss 5 --delay 40 --jitter 60
	$(NETPLAY) --hub --bits 64,32 --kinds
	$(NETPLAY) --server --bits 64,32 --players 4 --map 6 --orders --ticks 3000 --leave 0:800 --loss 2 --delay 20
	$(NETPLAY) --server --bits 64,32 --orders --ticks 2500 --cut 0:800
	$(NETPLAY) --hub --bits 32,64 --orders --kind 0 --map 9 --boxes 0x461:0 --ticks 4000
	$(PY) tools/net_pages.py --bits 64,32
	! $(NETPLAY) --hub --bits 32,64 --orders --cheat 1 --ticks 1500

# the classes that VC6 and g++ at 32 bits lay out differently (docs/PORT.md)
port-vc6:
	$(PY) tools/port_vc6.py

# the platform layer's tests, headless at 64 and 32 bits, and its SDL3 side where SDL3 is (docs/PORT.md)
platform-check: PORT_CXX := $(if $(filter command environment,$(firstword $(origin CXX))),$(CXX),clang++)
platform-check:
	$(PY) tools/platform_check.py --cxx $(PORT_CXX) --bits 64 --bits 32
