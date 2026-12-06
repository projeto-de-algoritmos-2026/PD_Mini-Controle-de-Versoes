#include "diff/diff_lcs.h"
#include <algorithm>
#include <cstdint>
#include <iostream>
namespace {
constexpr uint8_t DIRECAO_CIMA = 0;
constexpr uint8_t DIRECAO_ESQUERDA = 1;
constexpr uint8_t DIRECAO_DIAGONAL = 2;
constexpr uint64_t LIMITE_CELULAS = 1000000000ULL;
}
void lcsEmIntervalo(const std::vector<int>& a, int inicioA, int fimA,
                    const std::vector<int>& b, int inicioB, int fimB,
                    Roteiro& saida) {
    while (inicioA < fimA && inicioB < fimB &&
           a[static_cast<size_t>(inicioA)] == b[static_cast<size_t>(inicioB)]) {
        saida.push_back({'=', inicioA, inicioB});
        ++inicioA;
        ++inicioB;
    }
    int sufixo = 0;
    while (fimA - sufixo > inicioA && fimB - sufixo > inicioB &&
           a[static_cast<size_t>(fimA - 1 - sufixo)] == b[static_cast<size_t>(fimB - 1 - sufixo)]) {
        ++sufixo;
    }
    const int n = fimA - sufixo - inicioA;
    const int m = fimB - sufixo - inicioB;
    if (n == 0) {
        for (int j = 0; j < m; ++j) saida.push_back({'+', -1, inicioB + j});
    } else if (m == 0) {
        for (int i = 0; i < n; ++i) saida.push_back({'-', inicioA + i, -1});
    } else if (static_cast<uint64_t>(n) * static_cast<uint64_t>(m) > LIMITE_CELULAS) {
        std::cerr << "aviso: trecho de " << n << " x " << m
                  << " linhas é grande demais para a LCS; usando diff trivial nele\n";
        for (int i = 0; i < n; ++i) saida.push_back({'-', inicioA + i, -1});
        for (int j = 0; j < m; ++j) saida.push_back({'+', -1, inicioB + j});
    } else {
        const size_t colunas = static_cast<size_t>(m);
        std::vector<int> anterior(colunas + 1, 0);
        std::vector<int> atual(colunas + 1, 0);
        std::vector<uint8_t> direcoes((static_cast<size_t>(n) * colunas + 3) / 4, 0);
        for (int i = 1; i <= n; ++i) {
            atual[0] = 0;
            const int linhaA = a[static_cast<size_t>(inicioA + i - 1)];
            size_t celula = static_cast<size_t>(i - 1) * colunas;
            for (int j = 1; j <= m; ++j, ++celula) {
                const size_t coluna = static_cast<size_t>(j);
                uint8_t direcao;
                if (linhaA == b[static_cast<size_t>(inicioB + j - 1)]) {
                    atual[coluna] = anterior[coluna - 1] + 1;
                    direcao = DIRECAO_DIAGONAL;
                } else if (atual[coluna - 1] >= anterior[coluna]) {
                    atual[coluna] = atual[coluna - 1];
                    direcao = DIRECAO_ESQUERDA;
                } else {
                    atual[coluna] = anterior[coluna];
                    direcao = DIRECAO_CIMA;
                }
                direcoes[celula >> 2] |= static_cast<uint8_t>(direcao << ((celula & 3) * 2));
            }
            std::swap(anterior, atual);
        }
        Roteiro inverso;
        int i = n;
        int j = m;
        while (i > 0 && j > 0) {
            const size_t celula = static_cast<size_t>(i - 1) * colunas + static_cast<size_t>(j - 1);
            const uint8_t direcao = (direcoes[celula >> 2] >> ((celula & 3) * 2)) & 3;
            if (direcao == DIRECAO_DIAGONAL) {
                inverso.push_back({'=', inicioA + i - 1, inicioB + j - 1});
                --i;
                --j;
            } else if (direcao == DIRECAO_ESQUERDA) {
                inverso.push_back({'+', -1, inicioB + j - 1});
                --j;
            } else {
                inverso.push_back({'-', inicioA + i - 1, -1});
                --i;
            }
        }
        while (i > 0) {
            inverso.push_back({'-', inicioA + i - 1, -1});
            --i;
        }
        while (j > 0) {
            inverso.push_back({'+', -1, inicioB + j - 1});
            --j;
        }
        saida.insert(saida.end(), inverso.rbegin(), inverso.rend());
    }
    for (int k = 0; k < sufixo; ++k) {
        saida.push_back({'=', fimA - sufixo + k, fimB - sufixo + k});
    }
}
Roteiro diffLcs(const std::vector<std::string>& a, const std::vector<std::string>& b) {
    SequenciasInternadas seq = internarLinhas(a, b);
    Roteiro roteiro;
    roteiro.reserve(a.size() + b.size());
    lcsEmIntervalo(seq.a, 0, static_cast<int>(seq.a.size()),
                   seq.b, 0, static_cast<int>(seq.b.size()), roteiro);
    normalizarRoteiro(roteiro);
    return roteiro;
}
int comprimentoLcs(const std::vector<std::string>& a, const std::vector<std::string>& b) {
    return resumirRoteiro(diffLcs(a, b)).mantidas;
}
