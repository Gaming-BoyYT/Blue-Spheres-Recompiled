PKGS = Qt6Widgets libarchive sdl2
OBJ = $(patsubst src/%.cpp,build/%.o,$(wildcard src/*.cpp))
build/blue-spheres: $(OBJ)
	$(CXX) $^ -o $@ $(shell pkg-config --libs $(PKGS))
build/%.o: src/%.cpp Makefile
	mkdir -p build
	$(CXX) -std=c++20 -O2 -fPIC -MMD -Wall -Wextra $(shell pkg-config --cflags $(PKGS)) -c $< -o $@
test: build/blue-spheres
	$< --test
-include $(OBJ:.o=.d)
smoke: build/blue-spheres
	QT_QPA_PLATFORM=offscreen SDL_AUDIODRIVER=dummy XDG_CONFIG_HOME="$(CURDIR)/build/settings" $< --smoke
