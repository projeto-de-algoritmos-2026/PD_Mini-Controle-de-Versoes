#include "diff/diff_lcs.h"
#include <gtest/gtest.h>
#include <algorithm>
#include <string>
#include <vector>
#include "auxiliares.h"

using Linhas = std::vector<std::string>;

static Linhas letras(const std::string& texto) {
    Linhas linhas;
    for (char c : texto) linhas.push_back(std::string(1, c));
    return linhas;
}

struct CasoLcs {
    const char* a;
    const char* b;
    int esperado;
};

class ComprimentoLcs : public ::testing::TestWithParam<CasoLcs> {};

TEST_P(ComprimentoLcs, ConfereNosDoisSentidos) {
    const CasoLcs caso = GetParam();
    EXPECT_EQ(comprimentoLcs(letras(caso.a), letras(caso.b)), caso.esperado);
    EXPECT_EQ(comprimentoLcs(letras(caso.b), letras(caso.a)), caso.esperado);
}

INSTANTIATE_TEST_SUITE_P(Casos, ComprimentoLcs,
                         ::testing::Values(CasoLcs{"ABCBDAB", "BDCABA", 4},
                                           CasoLcs{"AGGTAB", "GXTXAYB", 4}, CasoLcs{"", "ABC", 0},
                                           CasoLcs{"", "", 0}, CasoLcs{"ABC", "ABC", 3},
                                           CasoLcs{"ABC", "XYZ", 0}));

TEST(DiffLcs, TrocaDeLinhaRemoveAntesDeAdicionar) {
    const Roteiro roteiro = diffLcs({"a", "b", "c"}, {"a", "x", "c"});
    std::string tipos;
    for (const Operacao& op : roteiro) tipos.push_back(op.tipo);
    EXPECT_EQ(tipos, "=-+=");
}

TEST(DiffLcs, CasosDeBorda) {
    const Linhas vazio;
    const Linhas umaVazia = {""};
    const Linhas varias = {"a", "", "", "b", ""};
    EXPECT_TRUE(diffLcs(vazio, vazio).empty());
    EXPECT_EQ(aplicarRoteiro(vazio, varias, diffLcs(vazio, varias)), varias);
    EXPECT_EQ(aplicarRoteiro(varias, vazio, diffLcs(varias, vazio)), vazio);
    EXPECT_EQ(aplicarRoteiro(umaVazia, varias, diffLcs(umaVazia, varias)), varias);
    EXPECT_EQ(resumirRoteiro(diffLcs(varias, varias)).mantidas, 5);
}

TEST(LcsEmIntervalo, RespeitaOsLimitesEUsaIndicesAbsolutos) {
    Roteiro roteiro;
    lcsEmIntervalo({9, 1, 2, 9}, 1, 3, {1, 7, 2, 9}, 0, 3, roteiro);
    int mantidas = 0;
    for (const Operacao& op : roteiro) {
        if (op.tipo != '+') { EXPECT_TRUE(op.indiceA == 1 || op.indiceA == 2); }
        if (op.tipo != '-') { EXPECT_TRUE(op.indiceB >= 0 && op.indiceB < 3); }
        if (op.tipo == '=') ++mantidas;
    }
    EXPECT_EQ(mantidas, 2);
    EXPECT_EQ(roteiro.size(), 3u);
}

// Referência independente: tabela completa, sem otimização de espaço.
static int lcsReferencia(const Linhas& a, const Linhas& b) {
    std::vector<std::vector<int>> dp(a.size() + 1, std::vector<int>(b.size() + 1, 0));
    for (size_t i = 1; i <= a.size(); ++i) {
        for (size_t j = 1; j <= b.size(); ++j) {
            dp[i][j] = a[i - 1] == b[j - 1] ? dp[i - 1][j - 1] + 1 : std::max(dp[i - 1][j], dp[i][j - 1]);
        }
    }
    return dp[a.size()][b.size()];
}

TEST(DiffLcs, ReconstroiBComOMaximoDeLinhasMantidas) {
    Sorteador s;
    for (int rodada = 0; rodada < 300; ++rodada) {
        SCOPED_TRACE("rodada " + std::to_string(rodada));
        const Linhas a = s.linhas(s.sortear(0, 60), s.sortear(2, 40));
        const Linhas b = rodada % 3 == 0 ? s.linhas(s.sortear(0, 60), s.sortear(2, 40))
                                         : s.alterar(a, s.sortear(0, 15));
        const Roteiro roteiro = diffLcs(a, b);
        EXPECT_EQ(aplicarRoteiro(a, b, roteiro), b);
        EXPECT_EQ(resumirRoteiro(roteiro).mantidas, lcsReferencia(a, b));
        EXPECT_EQ(comprimentoLcs(a, b), lcsReferencia(a, b));
    }
}

// Acima de 10^9 células o trecho vira "remove tudo, adiciona tudo", com aviso.
TEST(LcsEmIntervalo, TrechoGigantescoUsaDiffTrivial) {
    const int n = 32000;
    const std::vector<int> a(static_cast<size_t>(n), 1);
    const std::vector<int> b(static_cast<size_t>(n), 2);
    Roteiro roteiro;
    ::testing::internal::CaptureStderr();
    lcsEmIntervalo(a, 0, n, b, 0, n, roteiro);
    EXPECT_NE(::testing::internal::GetCapturedStderr().find("aviso"), std::string::npos);
    ASSERT_EQ(roteiro.size(), static_cast<size_t>(2 * n));
    EXPECT_EQ(roteiro.front().tipo, '-');
    EXPECT_EQ(roteiro.back().tipo, '+');
}
