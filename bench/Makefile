CXXFLAGS := -std=c++23 -Wall -Wextra -Wpedantic -Wshadow
CPPFLAGS := -I../util/

RELEASE_FLAGS := -O3 -march=native -DNDEBUG

SRC := reader_bench.cpp
HDRS := ../util/ChunkedReader.hpp

.PHONY: release debug run run-debug clean

release: bench

bench: $(SRC) $(HDRS) Makefile
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(RELEASE_FLAGS) $(SRC) -o $@

clean:
	rm -rf bench *.dSYM
