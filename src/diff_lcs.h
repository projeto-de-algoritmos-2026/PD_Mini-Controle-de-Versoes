#pragma once

#include <string>
#include <vector>
#include "diff/diff_comum.h"
Roteiro diffLcs(const std::vector<std::string>& a, const std::vector<std::string>& b);
void lcsEmIntervalo(const std::vector<int>& a, int inicioA, int fimA,
                    const std::vector<int>& b, int inicioB, int fimB,
                    Roteiro& saida);
int comprimentoLcs(const std::vector<std::string>& a, const std::vector<std::string>& b);
