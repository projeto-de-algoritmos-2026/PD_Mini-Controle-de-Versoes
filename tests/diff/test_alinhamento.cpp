#include "diff/alinhamento.h"
#include <gtest/gtest.h>
#include <algorithm>
#include <string>
#include <vector>
#include "auxiliares.h"

struct CasoDistancia {
    std::string a;
    std::string b;
    int esperado;
};

class DistanciaEdicao : public ::testing::TestWithParam<CasoDistancia> {};

TEST_P(DistanciaEdicao, ConfereNosDoisSentidos) {
    const CasoDistancia& caso = GetParam();
    EXPECT_EQ(distanciaEdicao(caso.a, caso.b), caso.esperado);
    EXPECT_EQ(distanciaEdicao(caso.b, caso.a), caso.esperado);
}

INSTANTIATE_TEST_SUITE_P(
    Casos, DistanciaEdicao,
    ::testing::Values(CasoDistancia{"kitten", "sitting", 3}, CasoDistancia{"sunday", "saturday", 3},
                      CasoDistancia{"", "", 0}, CasoDistancia{"", "abc", 3},
                      CasoDistancia{"abc", "abc", 0}, CasoDistancia{"flaw", "lawn", 2},
                      CasoDistancia{"ação", "acao", 2}));

TEST(DividirUtf8, SeparaCaracteresDeUmAQuatroBytes) {
    EXPECT_EQ(dividirUtf8("aç€😀"), (std::vector<std::string>{"a", "ç", "€", "😀"}));
    EXPECT_EQ(dividirUtf8("ação").size(), 4u);
    EXPECT_TRUE(dividirUtf8("").empty());
}

TEST(DividirUtf8, SequenciaInvalidaViraBytesIsolados) {
    EXPECT_EQ(dividirUtf8("\xC3"), std::vector<std::string>{"\xC3"});
    EXPECT_EQ(dividirUtf8("\xE2\x82"), (std::vector<std::string>{"\xE2", "\x82"}));
    EXPECT_EQ(dividirUtf8("\xC3z"), (std::vector<std::string>{"\xC3", "z"}));
}

// Refaz A e B a partir dos passos e recalcula a pontuação do caminho.
static void conferirCaminho(const std::vector<std::string>& a, const std::vector<std::string>& b,
                            const Pontuacao& p) {
    const Alinhamento resultado = alinharSequencias(a, b, p);
    size_t i = 0;
    size_t j = 0;
    int soma = 0;
    for (const PassoAlinhamento& passo : resultado.passos) {
        if (passo.tipo == '=' || passo.tipo == '*') {
            ASSERT_LT(i, a.size());
            ASSERT_LT(j, b.size());
            ASSERT_EQ(passo.indiceA, static_cast<int>(i));
            ASSERT_EQ(passo.indiceB, static_cast<int>(j));
            ASSERT_EQ(a[i] == b[j], passo.tipo == '=');
            soma += (passo.tipo == '=') ? p.acerto : p.erro;
            ++i;
            ++j;
        } else if (passo.tipo == '-') {
            ASSERT_EQ(passo.indiceA, static_cast<int>(i));
            ASSERT_EQ(passo.indiceB, -1);
            soma += p.lacuna;
            ++i;
        } else {
            ASSERT_EQ(passo.tipo, '+');
            ASSERT_EQ(passo.indiceA, -1);
            ASSERT_EQ(passo.indiceB, static_cast<int>(j));
            soma += p.lacuna;
            ++j;
        }
    }
    EXPECT_EQ(i, a.size());
    EXPECT_EQ(j, b.size());
    EXPECT_EQ(soma, resultado.pontuacao);
}

TEST(AlinharSequencias, CaminhoDeKittenParaSitting) {
    const std::vector<std::string> a = dividirUtf8("kitten");
    const std::vector<std::string> b = dividirUtf8("sitting");
    EXPECT_EQ(alinharSequencias(a, b).pontuacao, -3);
    conferirCaminho(a, b, Pontuacao());
}

TEST(AlinharSequencias, PontuacaoPersonalizada) {
    const Pontuacao p{1, -1, -2};
    EXPECT_EQ(alinharSequencias(dividirUtf8("GATTACA"), dividirUtf8("GATTACA"), p).pontuacao, 7);
    EXPECT_EQ(alinharSequencias(dividirUtf8("AB"), dividirUtf8("A"), p).pontuacao, -1);
}

TEST(AlinharSequencias, EntradasVazias) {
    EXPECT_TRUE(alinharSequencias({}, {}).passos.empty());
    conferirCaminho({}, {"x", "y"}, Pontuacao());
    conferirCaminho({"x", "y"}, {}, Pontuacao());
}

// Referência independente: recursão exaustiva, sem tabela.
static int melhorPontuacao(const std::vector<std::string>& a, const std::vector<std::string>& b,
                           const Pontuacao& p, size_t i, size_t j) {
    if (i == a.size()) return static_cast<int>(b.size() - j) * p.lacuna;
    if (j == b.size()) return static_cast<int>(a.size() - i) * p.lacuna;
    const int par = melhorPontuacao(a, b, p, i + 1, j + 1) + (a[i] == b[j] ? p.acerto : p.erro);
    const int remocao = melhorPontuacao(a, b, p, i + 1, j) + p.lacuna;
    const int insercao = melhorPontuacao(a, b, p, i, j + 1) + p.lacuna;
    return std::max(par, std::max(remocao, insercao));
}

TEST(AlinharSequencias, OtimoConfereComForcaBruta) {
    Sorteador s;
    for (int rodada = 0; rodada < 150; ++rodada) {
        SCOPED_TRACE("rodada " + std::to_string(rodada));
        std::vector<std::string> a(static_cast<size_t>(s.sortear(0, 6)));
        std::vector<std::string> b(static_cast<size_t>(s.sortear(0, 6)));
        for (std::string& simbolo : a) simbolo = std::string(1, static_cast<char>('a' + s.sortear(0, 2)));
        for (std::string& simbolo : b) simbolo = std::string(1, static_cast<char>('a' + s.sortear(0, 2)));
        const Pontuacao p{s.sortear(0, 3), -s.sortear(0, 4), -s.sortear(1, 4)};
        EXPECT_EQ(alinharSequencias(a, b, p).pontuacao, melhorPontuacao(a, b, p, 0, 0));
        conferirCaminho(a, b, p);
        if (HasFatalFailure()) return;
    }
}
