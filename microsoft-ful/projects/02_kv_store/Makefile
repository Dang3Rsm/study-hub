CXX ?= g++
CXXFLAGS ?= -std=c++20 -O2 -Wall -Wextra
all: test_kv bench_kv
test_kv: test_kv.cpp kv.hpp
	$(CXX) $(CXXFLAGS) -g -fsanitize=address,undefined $< -o $@
bench_kv: bench_kv.cpp kv.hpp
	$(CXX) $(CXXFLAGS) $< -o $@
test: test_kv
	./test_kv
bench: bench_kv
	./bench_kv
clean:
	rm -f test_kv bench_kv
.PHONY: all test bench clean
