#include "diff/diff_comum.h"
#include <gtest/gtest.h>
#include <string>
#include <vector>
#include "util/texto.h"

using Linhas = std::vector<std::string>;

static std::string tipos(const Roteiro& roteiro) {
    std::string resultado;
    for (const Operacao& op : roteiro) resultado.push_back(op.tipo);
    return resultado;
}

TEST(InternarLinhas, LinhasIguaisRecebemOMesmoId) {
    const SequenciasInternadas s = internarLinhas({"x", "y", "x"}, {"y", "z", ""});
    EXPECT_EQ(s.a, (std::vector<int>{0, 1, 0}));
    EXPECT_EQ(s.b, (std::vector<int>{1, 2, 3}));
    EXPECT_EQ(s.totalIds, 4);
}

TEST(InternarLinhas, EntradasVazias) {
    const SequenciasInternadas s = internarLinhas({}, {});
    EXPECT_TRUE(s.a.empty());
    EXPECT_TRUE(s.b.empty());
    EXPECT_EQ(s.totalIds, 0);
}

TEST(NormalizarRoteiro, RemocoesVemAntesDasAdicoesEmCadaBloco) {
    Roteiro roteiro = {{'+', -1, 0}, {'-', 0, -1}, {'=', 1, 1}, {'+', -1, 2}, {'-', 2, -1}};
    normalizarRoteiro(roteiro);
    EXPECT_EQ(tipos(roteiro), "-+=-+");
}

TEST(NormalizarRoteiro, PreservaAOrdemRelativa) {
    Roteiro roteiro = {{'+', -1, 0}, {'-', 0, -1}, {'+', -1, 1}, {'-', 1, -1}};
    normalizarRoteiro(roteiro);
    ASSERT_EQ(tipos(roteiro), "--++");
    EXPECT_EQ(roteiro[0].indiceA, 0);
    EXPECT_EQ(roteiro[1].indiceA, 1);
    EXPECT_EQ(roteiro[2].indiceB, 0);
    EXPECT_EQ(roteiro[3].indiceB, 1);
}

TEST(NormalizarRoteiro, VazioContinuaVazio) {
    Roteiro roteiro;
    normalizarRoteiro(roteiro);
    EXPECT_TRUE(roteiro.empty());
}

TEST(AplicarRoteiro, ReconstroiB) {
    const Linhas a = {"a", "b", "c"};
    const Linhas b = {"a", "x", "c"};
    const Roteiro roteiro = {{'=', 0, 0}, {'-', 1, -1}, {'+', -1, 1}, {'=', 2, 2}};
    EXPECT_EQ(aplicarRoteiro(a, b, roteiro), b);
}

TEST(AplicarRoteiro, EntradasVazias) { EXPECT_TRUE(aplicarRoteiro({}, {}, {}).empty()); }

struct CasoInvalido {
    const char* nome;
    Linhas a;
    Linhas b;
    Roteiro roteiro;
};

class RoteiroInvalido : public ::testing::TestWithParam<CasoInvalido> {};

TEST_P(RoteiroInvalido, LancaErro) {
    const CasoInvalido& caso = GetParam();
    EXPECT_THROW(aplicarRoteiro(caso.a, caso.b, caso.roteiro), ErroHist);
}

INSTANTIATE_TEST_SUITE_P(
    Casos, RoteiroInvalido,
    ::testing::Values(
        CasoInvalido{"MantidaComLinhasDiferentes", {"a"}, {"b"}, {{'=', 0, 0}}},
        CasoInvalido{"MantidaComIndiceAErrado", {"a"}, {"a"}, {{'=', 1, 0}}},
        CasoInvalido{"MantidaComIndiceBErrado", {"a"}, {"a"}, {{'=', 0, 1}}},
        CasoInvalido{"MantidaAlemDeA", {}, {"a"}, {{'=', 0, 0}}},
        CasoInvalido{"MantidaAlemDeB", {"a"}, {}, {{'=', 0, 0}}},
        CasoInvalido{"RemocaoComIndiceErrado", {"a"}, {}, {{'-', 1, -1}}},
        CasoInvalido{"RemocaoAlemDoFim", {}, {}, {{'-', 0, -1}}},
        CasoInvalido{"AdicaoComIndiceErrado", {}, {"a"}, {{'+', -1, 1}}},
        CasoInvalido{"AdicaoAlemDoFim", {}, {}, {{'+', -1, 0}}},
        CasoInvalido{"OperacaoDesconhecida", {"a"}, {"a"}, {{'?', 0, 0}}},
        CasoInvalido{"IncompletoEmA", {"a"}, {}, {}},
        CasoInvalido{"IncompletoEmB", {}, {"a"}, {}}),
    [](const ::testing::TestParamInfo<CasoInvalido>& info) { return info.param.nome; });

TEST(ResumirRoteiro, ContaCadaTipo) {
    const ResumoRoteiro resumo =
        resumirRoteiro({{'=', 0, 0}, {'-', 1, -1}, {'+', -1, 1}, {'+', -1, 2}, {'=', 2, 3}, {'+', -1, 4}});
    EXPECT_EQ(resumo.mantidas, 2);
    EXPECT_EQ(resumo.removidas, 1);
    EXPECT_EQ(resumo.adicionadas, 3);
}
