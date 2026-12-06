CXX ?= g++
CXXFLAGS ?= -std=c++20 -O2 -Wall -Wextra -Wpedantic
.PHONY: all test bench sanitize clean
all: test
test: main.cpp
	$(CXX) $(CXXFLAGS) main.cpp -o test_orderbook
	./test_orderbook
bench: benchmark.cpp main.cpp
	$(CXX) $(CXXFLAGS) -DORDERBOOK_BENCH benchmark.cpp -o benchmark
	./benchmark
sanitize: main.cpp
	$(CXX) -std=c++20 -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer main.cpp -o test_orderbook_san
	./test_orderbook_san
clean:
	rm -f test_orderbook benchmark test_orderbook_san
