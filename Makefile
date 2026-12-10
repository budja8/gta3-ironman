GAME_DIR ?= /mnt/1TB/Juegos/GTA/3.Grand Theft Auto III/Ironman
SCRIPTS  := $(GAME_DIR)/scripts

CXX_NATIVE := g++
CXX_WIN    := i686-w64-mingw32-g++
CXXFLAGS   := -std=c++17 -Wall -Wextra -O2

CORE_SRC  := $(wildcard src/core/*.cpp)
TEST_SRC  := $(wildcard tests/*.cpp)
GAME_SRC  := $(wildcard src/game/*.cpp)

.PHONY: test asi install clean

build/tests: $(CORE_SRC) $(TEST_SRC) $(wildcard src/core/*.h tests/*.h)
	@mkdir -p build
	$(CXX_NATIVE) $(CXXFLAGS) -Isrc/core $(CORE_SRC) $(TEST_SRC) -o $@

test: build/tests
	./build/tests

build/IronmanFlight.asi: $(CORE_SRC) $(GAME_SRC) $(wildcard src/core/*.h src/game/*.h)
	@mkdir -p build
	$(CXX_WIN) $(CXXFLAGS) -Isrc/core -Isrc/game -shared -static -static-libgcc -static-libstdc++ -s \
		$(CORE_SRC) $(GAME_SRC) -o $@ -Wl,--kill-at

asi: build/IronmanFlight.asi

install: asi
	cp build/IronmanFlight.asi "$(SCRIPTS)/IronmanFlight.asi"
	@if [ -f IronmanFlight.ini ] && [ ! -f "$(SCRIPTS)/IronmanFlight.ini" ]; then \
		cp IronmanFlight.ini "$(SCRIPTS)/IronmanFlight.ini"; fi

clean:
	rm -rf build
