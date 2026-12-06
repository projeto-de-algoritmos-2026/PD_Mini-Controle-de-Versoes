#pragma once

#include <ostream>
#include "diff/diff_comum.h"
#include "util/texto.h"
struct OpcoesDiff {
    bool cor = false;
    bool caractere = false;
};
void imprimirDiff(std::ostream& saida, const Texto& a, const Texto& b,
                  const Roteiro& roteiro, const OpcoesDiff& opcoes);
