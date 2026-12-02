# Standalone build of the portable core + its unit tests.
# No Unreal Engine required: g++ with C++20 is enough.
CXX      ?= g++
CXXFLAGS ?= -std=c++20 -O2 -Wall -Wextra -Werror -ISource/LevelQACore/Public
# Everything portable; the UE module glue (LevelQACoreModule.cpp) includes
# Unreal headers and is built by UBT only.
SRC      := $(filter-out Source/LevelQACore/Private/LevelQACoreModule.cpp,$(wildcard Source/LevelQACore/Private/*.cpp))
HDR      := $(wildcard Source/LevelQACore/Public/LevelQA/Core/*.h)

all: build/test_core build/levelqa-cli

build/test_core: $(SRC) Tests/test_core.cpp $(HDR)
	@mkdir -p build
	$(CXX) $(CXXFLAGS) $(SRC) Tests/test_core.cpp -o $@

build/levelqa-cli: $(SRC) Tools/levelqa-cli.cpp $(HDR)
	@mkdir -p build
	$(CXX) $(CXXFLAGS) $(SRC) Tools/levelqa-cli.cpp -o $@

run: build/test_core
	./build/test_core

report: build/levelqa-cli
	./build/levelqa-cli --out docs

clean:
	rm -rf build
