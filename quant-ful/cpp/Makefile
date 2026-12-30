# Build every lesson into ./bin/<dir>__<name>
#   make            -> optimised build (-O2 -march=native)
#   make debug      -> -O0 -g with ASan+UBSan
#   make run F=08_low_latency/02_branch_prediction.cpp
CXX      ?= g++
STD      := -std=c++20
WARN     := -Wall -Wextra
OPT      ?= -O2 -march=native
LDFLAGS  := -pthread
SRCS     := $(wildcard */*.cpp)
BINS     := $(patsubst %.cpp,bin/%,$(subst /,__,$(SRCS)))

all: $(BINS)

bin/%: | bin
	$(CXX) $(STD) $(WARN) $(OPT) $(subst __,/,$*).cpp -o $@ $(LDFLAGS)

bin:
	mkdir -p bin

debug: OPT := -O0 -g -fsanitize=address,undefined -fno-omit-frame-pointer
debug: clean all

run:
	$(CXX) $(STD) $(WARN) $(OPT) $(F) -o /tmp/lesson $(LDFLAGS) && /tmp/lesson

clean:
	rm -rf bin

.PHONY: all debug run clean
