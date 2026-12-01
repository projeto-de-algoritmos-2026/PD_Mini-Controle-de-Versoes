#pragma once

#include <ostream>
#include "diff_comum.h"
#include "texto.h"
struct OpcoesDiff {
    bool cor = false;
    bool caractere = false;
};
void imprimirDiff(std::ostream& saida, const Texto& a, const Texto& b,
                  const Roteiro& roteiro, const OpcoesDiff& opcoes);
