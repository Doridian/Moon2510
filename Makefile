# Moon2510: a port of Earth 2150 built from its decompilation.
# Phase 0: the player's files imported and checked; the repo guarded.

.PHONY: all setup import check guard selftest

all: check

# once: the commit hook that keeps the game out of the repo
setup:
	git config core.hooksPath tools/hooks
	chmod +x tools/hooks/pre-commit tools/import.sh tools/guard.py

# copy the Steam install (or GAME=/path/to/dir) into orig/ and check it
import:
	tools/import.sh $(GAME)

# orig/ is there and matches e2150.sha1
check:
	@test -f orig/.ok || { echo "no orig/: run make import" >&2; exit 1; }
	@cd orig && grep -v '^#' ../e2150.sha1 | sha1sum -c --quiet && echo "orig/: every file matches e2150.sha1"

# every tracked file passes tools/guard.py
guard:
	python3 -I tools/guard.py --tracked

# the checks CI runs (no game files needed)
selftest: guard
	sh -n tools/import.sh
	python3 -I -m py_compile tools/guard.py
