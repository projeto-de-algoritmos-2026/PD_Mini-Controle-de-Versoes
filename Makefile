
CXX      ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra
GTEST    ?= -lgtest_main -lgtest -pthread

MODULOS    = texto diff_comum diff_lcs diff_patience alinhamento huffman delta \
             agm estrategias blame repositorio saida cli
TESTES     = texto diff_comum diff_lcs diff_patience alinhamento huffman delta \
             agm estrategias blame repositorio saida
OBJETOS    = $(MODULOS:%=build/%.o)
OBJ_TESTES = $(TESTES:%=build/test_%.o)
CABECALHOS = $(wildcard src/*.h)

.PHONY: all verificar clean

all: hist testes bench

hist: $(OBJETOS) build/main.o
	$(CXX) $(CXXFLAGS) -o $@ $^

testes: $(OBJETOS) $(OBJ_TESTES)
	$(CXX) $(CXXFLAGS) -o $@ $^ $(GTEST)

bench: $(OBJETOS) build/bench.o
	$(CXX) $(CXXFLAGS) -o $@ $^

verificar: testes
	./testes

build/%.o: src/%.cpp $(CABECALHOS) | build
	$(CXX) $(CXXFLAGS) -c -o $@ $<

build/test_%.o: tests/test_%.cpp tests/auxiliares.h $(CABECALHOS) | build
	$(CXX) $(CXXFLAGS) -Isrc -c -o $@ $<

build/bench.o: benchmark/bench.cpp $(CABECALHOS) | build
	$(CXX) $(CXXFLAGS) -Isrc -c -o $@ $<

build:
	mkdir -p build

clean:
	rm -rf build hist testes bench
