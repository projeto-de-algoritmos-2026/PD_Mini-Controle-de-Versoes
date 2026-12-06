#include "armazenamento/delta.h"
#include <gtest/gtest.h>
#include <string>
#include <tuple>
#include <vector>
#include "auxiliares.h"

static const std::vector<std::string> CONTEUDOS = {
    "", "\n", "a", "a\n", "a\nb\n", "\n\n\n", "a\n\n\nb", "  \n \n", "=x\n+y\n-z\n", "=3\n",
    "hist-delta 1 1\n", "x\ny\nz\nw\n"};

class DeltaIdaEVolta : public ::testing::TestWithParam<std::tuple<std::string, std::string>> {};

TEST_P(DeltaIdaEVolta, AplicarDesfazGerar) {
    const Texto base = dividirEmLinhas(std::get<0>(GetParam()));
    const std::string& alvo = std::get<1>(GetParam());
    EXPECT_EQ(juntarLinhas(aplicarDelta(base, gerarDelta(base, dividirEmLinhas(alvo)))), alvo);
}

INSTANTIATE_TEST_SUITE_P(Pares, DeltaIdaEVolta,
                         ::testing::Combine(::testing::ValuesIn(CONTEUDOS),
                                            ::testing::ValuesIn(CONTEUDOS)));

TEST(Delta, TextosAleatorios) {
    Sorteador s;
    for (int rodada = 0; rodada < 200; ++rodada) {
        SCOPED_TRACE("rodada " + std::to_string(rodada));
        const std::vector<std::string> linhas = s.linhas(s.sortear(0, 80), s.sortear(2, 30));
        const Texto base = textoDe(linhas, s.sortear(0, 1) == 1);
        const Texto alvo = textoDe(s.alterar(linhas, s.sortear(0, 20)), s.sortear(0, 1) == 1);
        EXPECT_TRUE(aplicarDelta(base, gerarDelta(base, alvo)) == alvo);
    }
}

TEST(Delta, AlteracaoPequenaGeraDeltaPequeno) {
    std::vector<std::string> linhas;
    for (int i = 0; i < 500; ++i) linhas.push_back("conteúdo da linha número " + std::to_string(i));
    const Texto base = textoDe(linhas);
    linhas[250] = "linha alterada";
    const std::string delta = gerarDelta(base, textoDe(linhas));
    EXPECT_LT(delta.size(), 120u);
    EXPECT_LT(delta.size(), juntarLinhas(base).size() / 50);
}

TEST(Delta, BaseDiferenteERejeitada) {
    const std::string delta = gerarDelta(dividirEmLinhas("a\nb\nc\n"), dividirEmLinhas("a\nx\nc\n"));
    EXPECT_THROW(aplicarDelta(dividirEmLinhas("a\nOUTRA\nc\n"), delta), ErroHist);
    EXPECT_THROW(aplicarDelta(dividirEmLinhas("a\n"), delta), ErroHist);
}

class DeltaInvalido : public ::testing::TestWithParam<std::string> {};

TEST_P(DeltaInvalido, ERejeitado) {
    EXPECT_THROW(aplicarDelta(dividirEmLinhas("a\nb\nc\n"), GetParam()), ErroHist);
}

INSTANTIATE_TEST_SUITE_P(Casos, DeltaInvalido,
                         ::testing::Values("", "lixo\n", "hist-delta 1 1\n=99\n",
                                           "hist-delta 1 1\n?x\n", "hist-delta 1 1\n=1\n",
                                           "hist-delta 1 2\n=3\n", "hist-delta 1 1\n=3",
                                           "hist-delta 1 1\n=3\n\n", "hist-delta 1 1\n=3\n=0\n",
                                           "hist-delta 1 1\n=3\n?x\n", "hist-delta 1 1\n=3\n-c\n",
                                           "hist-delta 1 1\n-z\n=2\n"));
