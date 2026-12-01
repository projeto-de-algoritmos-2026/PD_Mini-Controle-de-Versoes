#pragma once

#include <string>
#include <vector>
struct Operacao {
    char tipo;
    int indiceA;
    int indiceB;
};
using Roteiro = std::vector<Operacao>;
struct SequenciasInternadas {
    std::vector<int> a;
    std::vector<int> b;
    int totalIds = 0;
};
SequenciasInternadas internarLinhas(const std::vector<std::string>& a,
                                    const std::vector<std::string>& b);
void normalizarRoteiro(Roteiro& roteiro);
std::vector<std::string> aplicarRoteiro(const std::vector<std::string>& a,
                                        const std::vector<std::string>& b,
                                        const Roteiro& roteiro);
struct ResumoRoteiro {
    int mantidas = 0;
    int adicionadas = 0;
    int removidas = 0;
};
ResumoRoteiro resumirRoteiro(const Roteiro& roteiro);
