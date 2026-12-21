CXXFLAGS := -std=c++23 -Wall -Wextra -Wpedantic -Wshadow
CPPFLAGS := -I../util/

RELEASE_FLAGS := -O2 -DNDEBUG

DEBUG_FLAGS := -O0 -g3 -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer \
               -D_GLIBCXX_DEBUG -D_GLIBCXX_DEBUG_PEDANTIC -D_LIBCPP_HARDENING_MODE=_LIBCPP_HARDENING_MODE_DEBUG

SRC := main.cpp
HDRS := ../util/ChunkedReader.hpp
INPUT ?= input.txt

.PHONY: release debug run run-debug clean

release: main

debug: main_debug

main: $(SRC) $(HDRS) Makefile
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(RELEASE_FLAGS) $(SRC) -o $@

main_debug: $(SRC) $(HDRS) Makefile
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(DEBUG_FLAGS) $(SRC) -o $@

clean:
	rm -rf main main_debug *.dSYM
