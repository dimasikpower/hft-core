# hft-core/Makefile
CXX = g++
CXXFLAGS = -O3 -march=native -std=c++17 -DNDEBUG -Wall

# Пути
ORDERBOOK_INC = -Icore/orderbook/include
QUEUES_INC = -Icore/queues
CORE_INC = $(ORDERBOOK_INC) $(QUEUES_INC)

# Источники
ORDERBOOK_SRC = core/orderbook/src/orderbook.cpp
BENCH_SRC = benchmarks/latency_test.cpp

all: latency_test

latency_test: $(BENCH_SRC) $(ORDERBOOK_SRC)
	$(CXX) $(CXXFLAGS) $(CORE_INC) -o $@ $^

.PHONY: clean
clean:
	rm -f latency_test