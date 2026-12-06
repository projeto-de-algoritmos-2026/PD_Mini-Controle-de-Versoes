#include "armazenamento/estrategias.h"
#include <gtest/gtest.h>
#include <string>
#include <vector>
#include "auxiliares.h"
#include "armazenamento/delta.h"

TEST(PlanoCadeia, CadaVersaoApontaParaAAnterior) {
    EXPECT_EQ(planoCadeia(4), (std::vector<int>{-1, 0, 1, 2}));
    EXPECT_TRUE(planoCadeia(0).empty());
    EXPECT_TRUE(planoCadeia(-1).empty());
}

TEST(PlanejarAgm, SemVersoes) {
    const ResultadoAgm agm = planejarAgm({});
    EXPECT_TRUE(agm.base.empty());
    EXPECT_EQ(agm.custoAgm, 0);
    EXPECT_EQ(agm.deltasCalculados, 0);
}

TEST(PlanejarAgm, HistoricosRamificados) {
    Sorteador s;
    for (int rodada = 0; rodada < 15; ++rodada) {
        SCOPED_TRACE("rodada " + std::to_string(rodada));
        const int n = s.sortear(1, 9);
        const std::vector<Texto> versoes = historicoRamificado(s, n, s.sortear(5, 80));
        const ResultadoAgm agm = planejarAgm(versoes);
        EXPECT_LE(agm.custoAgm, agm.custoCadeia);
        EXPECT_EQ(agm.deltasCalculados, n * (n - 1) / 2);
        ASSERT_EQ(agm.base.size(), versoes.size());
        EXPECT_EQ(agm.base[0], -1);
        for (size_t i = 1; i < versoes.size(); ++i) {
            ASSERT_GE(agm.base[i], 0);
            const Texto& base = versoes[static_cast<size_t>(agm.base[i])];
            EXPECT_TRUE(aplicarDelta(base, gerarDelta(base, versoes[i])) == versoes[i]);
            int atual = static_cast<int>(i);
            for (int passos = 0; atual > 0 && passos <= n; ++passos) {
                atual = agm.base[static_cast<size_t>(atual)];
            }
            EXPECT_EQ(atual, 0) << "versão " << i << " não chega à raiz";
        }
    }
}

TEST(MedirEstrategias, AgmVenceACadeiaQuandoUmaVersaoEDesfeita) {
    std::vector<std::string> original;
    std::vector<std::string> reescrito;
    for (int i = 0; i < 60; ++i) {
        original.push_back("texto original da linha " + std::to_string(i));
        reescrito.push_back("conteúdo totalmente reescrito " + std::to_string(i));
    }
    std::vector<std::string> quaseOriginal = original;
    quaseOriginal[10] = "uma única linha diferente";
    const MedidasEstrategias medidas =
        medirEstrategias({textoDe(original), textoDe(reescrito), textoDe(quaseOriginal)});
    EXPECT_LT(medidas.detalhesAgm.custoAgm, medidas.detalhesAgm.custoCadeia);
    EXPECT_EQ(medidas.detalhesAgm.base[2], 0);
    EXPECT_LT(medidas.agm.semHuffman, medidas.cadeia.semHuffman);
    EXPECT_LE(medidas.agm.comHuffman, medidas.agm.semHuffman);
}

TEST(MedirCopiasCompletas, SomaOTamanhoDeCadaVersao) {
    const TamanhoPlano t = medirCopiasCompletas({dividirEmLinhas("abc\n"), dividirEmLinhas("de")});
    EXPECT_EQ(t.semHuffman, 6u);
    EXPECT_EQ(t.comHuffman, 6u);
}

TEST(TamanhoComHuffman, NuncaPassaDoTamanhoBruto) {
    EXPECT_EQ(tamanhoComHuffman("abc"), 3u);
    EXPECT_LT(tamanhoComHuffman(std::string(5000, 'x')), 5000u);
}
