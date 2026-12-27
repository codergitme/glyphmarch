CXX      := g++
CXXFLAGS := -std=c++20 -O3 -Wall -Wextra -Wpedantic -pthread -Isrc
TESTFLAGS := -std=c++20 -O2 -Wall -Wextra -Wpedantic -pthread -Isrc

CORE_SRCS := src/scene.cpp src/renderer.cpp src/output.cpp
BIN       := build/glyphmarch
TEST_BIN  := build/glyphmarch_tests

.PHONY: all test clean

all: $(BIN)

$(BIN): src/main.cpp $(CORE_SRCS) src/*.hpp
	@mkdir -p build
	$(CXX) $(CXXFLAGS) src/main.cpp $(CORE_SRCS) -o $(BIN)

$(TEST_BIN): tests/test_sdf.cpp $(CORE_SRCS) src/*.hpp
	@mkdir -p build
	$(CXX) $(TESTFLAGS) tests/test_sdf.cpp $(CORE_SRCS) -o $(TEST_BIN)

test: $(TEST_BIN)
	./$(TEST_BIN)

clean:
	rm -rf build
