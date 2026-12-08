# The checks of the repository.
#
#   make check         every test, the links, the front end's native build
#   make check-tests   the same without the native build (the CI runs it)
#   make check-web     the front end's web build (Emscripten, from $EMSDK
#                      or ~/emsdk), as the CI publishes it
#
# The tests: the 8085 emulator and asl's wrapper (emulator/i8085); the
# Portal emulator, its devices, the boot ROM, Prologue's boot, programs
# booted from mkboot.py's disks (emulator). The boot ROM is required:
# without it the Portal tests would be skipped and the check would pass
# having tested nothing. asl is built first (emulator/i8085/build-asl.sh).

PY ?= python3
EMSDK ?= $(HOME)/emsdk
ASL = emulator/i8085/asl/bin/asl
export PORTAL_REQUIRE_ROM = 1

.PHONY: check check-tests check-native check-web asl

check: check-tests check-native

check-tests: asl
	$(MAKE) -C emulator/i8085 test
	$(MAKE) -C emulator test
	$(PY) .github/links.py

check-native: asl
	cd emulator/sdl && cmake --preset native >/dev/null && cmake --build --preset native

check-web: asl
	. $(EMSDK)/emsdk_env.sh >/dev/null 2>&1 && cd emulator/sdl && \
	    cmake --preset web >/dev/null && cmake --build --preset web

asl:
	@test -x $(ASL) || emulator/i8085/build-asl.sh
