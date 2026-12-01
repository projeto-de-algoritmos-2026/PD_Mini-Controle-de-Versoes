#pragma once

#include <string>
#include <vector>
struct Pontuacao {
    int acerto = 0;
    int erro = -1;
    int lacuna = -1;
};
struct PassoAlinhamento {
    char tipo;
    int indiceA;
    int indiceB;
};
struct Alinhamento {
    int pontuacao = 0;
    std::vector<PassoAlinhamento> passos;
};
std::vector<std::string> dividirUtf8(const std::string& texto);
Alinhamento alinharSequencias(const std::vector<std::string>& a,
                              const std::vector<std::string>& b,
                              const Pontuacao& pontuacao = Pontuacao());
int distanciaEdicao(const std::string& a, const std::string& b);
