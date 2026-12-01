
CXX      ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra

MODULOS    = texto diff_comum alinhamento huffman agm
OBJETOS    = $(MODULOS:%=build/%.o)
CABECALHOS = $(wildcard src/*.h)

.PHONY: all verificar clean

all: testes

testes: $(OBJETOS) build/testes.o
	$(CXX) $(CXXFLAGS) -o $@ $^

verificar: testes
	./testes

build/%.o: src/%.cpp $(CABECALHOS) | build
	$(CXX) $(CXXFLAGS) -c -o $@ $<

build/testes.o: tests/testes.cpp $(CABECALHOS) | build
	$(CXX) $(CXXFLAGS) -Isrc -c -o $@ $<

build:
	mkdir -p build

clean:
	rm -rf build testes
