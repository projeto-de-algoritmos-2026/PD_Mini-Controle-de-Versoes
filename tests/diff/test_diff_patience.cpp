#include "diff/diff_patience.h"
#include <gtest/gtest.h>
#include <algorithm>
#include <string>
#include <vector>
#include "auxiliares.h"
#include "diff/diff_lcs.h"

using Linhas = std::vector<std::string>;

struct CasoLis {
    std::vector<int> valores;
    size_t esperado;
};

class Lis : public ::testing::TestWithParam<CasoLis> {};

TEST_P(Lis, ComprimentoConhecido) {
    EXPECT_EQ(maiorSubsequenciaCrescente(GetParam().valores).size(), GetParam().esperado);
}

INSTANTIATE_TEST_SUITE_P(
    Casos, Lis,
    ::testing::Values(CasoLis{{}, 0}, CasoLis{{7}, 1}, CasoLis{{10, 9, 2, 5, 3, 7, 101, 18}, 4},
                      CasoLis{{1, 2, 3, 4, 5}, 5}, CasoLis{{5, 4, 3, 2, 1}, 1}, CasoLis{{2, 2, 2}, 1},
                      CasoLis{{0, 8, 4, 12, 2, 10, 6, 14, 1, 9, 5, 13, 3, 11, 7, 15}, 6}));

TEST(Lis, ConfereComARecorrenciaQuadratica) {
    Sorteador s;
    for (int rodada = 0; rodada < 200; ++rodada) {
        SCOPED_TRACE("rodada " + std::to_string(rodada));
        std::vector<int> valores(static_cast<size_t>(s.sortear(0, 40)));
        for (int& valor : valores) valor = s.sortear(0, 30);
        std::vector<int> melhor(valores.size(), 1);
        int esperado = 0;
        for (size_t i = 0; i < valores.size(); ++i) {
            for (size_t j = 0; j < i; ++j) {
                if (valores[j] < valores[i]) melhor[i] = std::max(melhor[i], melhor[j] + 1);
            }
            esperado = std::max(esperado, melhor[i]);
        }
        const std::vector<int> indices = maiorSubsequenciaCrescente(valores);
        EXPECT_EQ(static_cast<int>(indices.size()), esperado);
        for (size_t k = 1; k < indices.size(); ++k) {
            EXPECT_LT(indices[k - 1], indices[k]);
            EXPECT_LT(valores[static_cast<size_t>(indices[k - 1])], valores[static_cast<size_t>(indices[k])]);
        }
    }
}

TEST(DiffPatience, CasosDeBorda) {
    const Linhas vazio;
    const Linhas umaVazia = {""};
    const Linhas varias = {"a", "", "", "b", ""};
    EXPECT_TRUE(diffPatience(vazio, vazio).empty());
    EXPECT_EQ(aplicarRoteiro(vazio, varias, diffPatience(vazio, varias)), varias);
    EXPECT_EQ(aplicarRoteiro(varias, vazio, diffPatience(varias, vazio)), vazio);
    EXPECT_EQ(aplicarRoteiro(umaVazia, varias, diffPatience(umaVazia, varias)), varias);
    EXPECT_EQ(resumirRoteiro(diffPatience(varias, varias)).mantidas, 5);
}

// "U" é a única linha única nos dois lados: vira âncora, e a LCS global
// (que preferiria manter os três "x") fica para trás.
TEST(DiffPatience, AncoraLinhasUnicas) {
    const Linhas a = {"U", "x", "x", "x"};
    const Linhas b = {"x", "x", "x", "U"};
    EXPECT_EQ(resumirRoteiro(diffLcs(a, b)).mantidas, 3);
    const Roteiro roteiro = diffPatience(a, b);
    EXPECT_EQ(aplicarRoteiro(a, b, roteiro), b);
    int ancoras = 0;
    for (const Operacao& op : roteiro) {
        if (op.tipo == '=' && a[static_cast<size_t>(op.indiceA)] == "U") ++ancoras;
    }
    EXPECT_EQ(ancoras, 1);
}

TEST(DiffPatience, ReconstroiBSemSuperarALcs) {
    Sorteador s;
    for (int rodada = 0; rodada < 300; ++rodada) {
        SCOPED_TRACE("rodada " + std::to_string(rodada));
        const Linhas a = s.linhas(s.sortear(0, 60), s.sortear(2, 40));
        const Linhas b = rodada % 3 == 0 ? s.linhas(s.sortear(0, 60), s.sortear(2, 40))
                                         : s.alterar(a, s.sortear(0, 15));
        const Roteiro roteiro = diffPatience(a, b);
        EXPECT_EQ(aplicarRoteiro(a, b, roteiro), b);
        EXPECT_LE(resumirRoteiro(roteiro).mantidas, resumirRoteiro(diffLcs(a, b)).mantidas);
    }
}

// "x" se repete em um dos lados: não pode virar âncora, senão os "y" se perdem.
TEST(DiffPatience, LinhaRepetidaEmUmDosLadosNaoEAncora) {
    const Linhas a = {"x", "x", "y", "y"};
    const Linhas b = {"y", "y", "x"};
    EXPECT_EQ(resumirRoteiro(diffPatience(a, b)).mantidas, 2);
    EXPECT_EQ(resumirRoteiro(diffPatience(b, a)).mantidas, 2);
}
