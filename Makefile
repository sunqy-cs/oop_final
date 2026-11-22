CXX      ?= clang++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra
QMAKE    ?= qmake

CORE := $(wildcard src/core/*.cpp)
CLI  := src/cli/console_ui.cpp src/cli/console_client.cpp

.PHONY: all test gui demo clean

all: chess

chess: $(CORE) $(CLI) src/cli/main.cpp $(wildcard src/*/*.h)
	$(CXX) $(CXXFLAGS) -o $@ $(CORE) $(CLI) src/cli/main.cpp

test_core: $(CORE) $(CLI) tests/test_core.cpp $(wildcard src/*/*.h)
	$(CXX) $(CXXFLAGS) -o $@ $(CORE) $(CLI) tests/test_core.cpp

test: test_core
	./test_core

gui:
	cd gui && $(QMAKE) gui.pro && $(MAKE)

demo:
	cd gui/demo && $(QMAKE) demo.pro && $(MAKE)

clean:
	rm -f chess test_core
	-cd gui && $(MAKE) distclean
	-cd gui/demo && $(MAKE) distclean
