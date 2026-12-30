CXX ?= g++
CXXFLAGS ?= -std=c++20 -O2 -Wall -Wextra -pthread
server: server.cpp
	$(CXX) $(CXXFLAGS) $< -o $@
asan: server.cpp
	$(CXX) $(CXXFLAGS) -g -fsanitize=address,undefined $< -o server
test: server
	python3 test_server.py
clean:
	rm -f server
.PHONY: test clean asan
