CXX      ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra
GTEST    ?= -lgtest_main -lgtest -pthread

# Módulos do programa, no formato [pasta/]modulo (relativo a src/).
MODULOS = util/texto \
          diff/diff_comum diff/diff_lcs diff/diff_patience diff/alinhamento diff/blame \
          armazenamento/huffman armazenamento/delta armazenamento/agm \
          armazenamento/estrategias armazenamento/repositorio \
          cli/saida cli/cli

# Cada teste fica em tests/<pasta>/test_<modulo>.cpp.
TESTES = util/texto \
         diff/diff_comum diff/diff_lcs diff/diff_patience diff/alinhamento diff/blame \
         armazenamento/huffman armazenamento/delta armazenamento/agm \
         armazenamento/estrategias armazenamento/repositorio \
         cli/saida

OBJETOS    = $(MODULOS:%=build/src/%.o)
OBJ_TESTES = $(foreach t,$(TESTES),build/tests/$(dir $(t))test_$(notdir $(t)).o)
CABECALHOS = $(wildcard src/*.h src/*/*.h)
INCLUDES   = -Isrc

.PHONY: all verificar clean

all: hist testes bench

hist: $(OBJETOS) build/src/cli/main.o
	$(CXX) $(CXXFLAGS) -o $@ $^

testes: $(OBJETOS) $(OBJ_TESTES)
	$(CXX) $(CXXFLAGS) -o $@ $^ $(GTEST)

bench: $(OBJETOS) build/benchmark/bench.o
	$(CXX) $(CXXFLAGS) -o $@ $^

verificar: testes
	./testes

build/src/%.o: src/%.cpp $(CABECALHOS)
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c -o $@ $<

build/tests/%.o: tests/%.cpp tests/auxiliares.h $(CABECALHOS)
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(INCLUDES) -Itests -c -o $@ $<

build/benchmark/%.o: benchmark/%.cpp $(CABECALHOS)
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c -o $@ $<

clean:
	rm -rf build hist testes bench
