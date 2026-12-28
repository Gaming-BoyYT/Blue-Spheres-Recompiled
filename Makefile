ROM ?= test roms/Sonic & Knuckles.zip
.PHONY: disassemble verify
disassemble:
	PYTHONPATH=build/tools python3 tools/disassemble.py "$(ROM)"
verify: disassemble
	PYTHONPATH=build/tools python3 tools/disassemble.py "reference roms/Sonic & Knuckles + Sonic The Hedgehog.zip" build/reference
	diff -r -x "*.s" build/disasm build/reference
.PHONY: crosscheck
crosscheck: verify
	PYTHONPATH=build/tools python3 tools/crosscheck.py "$(ROM)"

HOST = prototype/src
PKGS = Qt6Widgets libarchive sdl2
SOURCES = $(addprefix $(HOST)/,main.cpp files.cpp stage.cpp cartridge.cpp view.cpp player.cpp game.cpp) native/host.cpp native/sound.cpp native/graphics.cpp native/title.cpp native/test.cpp build/lifted.cpp
.PHONY: linux-test
linux-test: build/blue-spheres-test
	build/blue-spheres-test --test
	QT_QPA_PLATFORM=offscreen SDL_AUDIODRIVER=dummy XDG_CONFIG_HOME="$(CURDIR)/build/settings" build/blue-spheres-test --smoke
build/lifted.cpp: tools/lift.py tools/crosscheck.py tools/disassemble.py Makefile
	$(MAKE) crosscheck
	python3 tools/lift.py > $@.tmp && mv $@.tmp $@
OBJECTS = $(patsubst %.cpp,build/linux/%.o,$(SOURCES))
build/blue-spheres-test: $(OBJECTS) build/sound/driver.a build/sound/psg.a
	$(CXX) $^ -o $@ $(shell pkg-config --libs $(PKGS))
build/linux/%.o: %.cpp Makefile
	mkdir -p $(@D)
	$(CXX) -DNATIVE_TEST -Ibuild/z80-recomp-core-HEAD/include -Ibuild/sega-psg-core-HEAD/include -isystem build/segagenesisrecomp-master/runner/external/ymfm/src -Inative -I$(HOST) -std=c++20 -O2 -fPIC -MMD -Wall -Wextra $(shell pkg-config --cflags $(PKGS)) -c $< -o $@
-include $(OBJECTS:.o=.d)

build/sound/driver.a: tools/sound-build.sh tools/driver.cpp prototype/src/stage.cpp
	bash tools/sound-build.sh "$(ROM)"
build/sound/psg.a:
	mkdir -p build/sound
	cd build/sound && $(CC) -O2 -fPIC -I../sega-psg-core-HEAD/include -c ../sega-psg-core-HEAD/src/*.c && ar rcs psg.a sega_psg.o genesis.o sms.o

# Only the verified special-stage sprite subset is linked into the test build.
TAILS_ROM ?= $(HOME)/Downloads/Sonic The Hedgehog 3 (USA).zip
build/linux/prototype/src/player.o: build/tails.inc
build/tails.inc: tools/tails.py
	mkdir -p build
	python3 tools/tails.py "$(TAILS_ROM)" $@
include branding.mk
