#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include "util/texto.h"
struct ResultadoAgm {
    std::vector<int> base;
    long long custoAgm = 0;
    long long custoCadeia = 0;
    int deltasCalculados = 0;
};
struct TamanhoPlano {
    uint64_t semHuffman = 0;
    uint64_t comHuffman = 0;
};
struct MedidasEstrategias {
    TamanhoPlano copiasCompletas;
    TamanhoPlano cadeia;
    TamanhoPlano agm;
    ResultadoAgm detalhesAgm;
};
std::vector<int> planoCadeia(int quantidade);
ResultadoAgm planejarAgm(const std::vector<Texto>& versoes);
uint64_t tamanhoComHuffman(const std::string& bruto);
TamanhoPlano medirPlano(const std::vector<Texto>& versoes, const std::vector<int>& base);
TamanhoPlano medirCopiasCompletas(const std::vector<Texto>& versoes);
MedidasEstrategias medirEstrategias(const std::vector<Texto>& versoes);
