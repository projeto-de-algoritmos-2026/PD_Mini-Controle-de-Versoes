#include "cli/saida.h"
#include <gtest/gtest.h>
#include <sstream>
#include <string>
#include "diff/diff_lcs.h"

static std::string diff(const std::string& a, const std::string& b, bool cor, bool caractere) {
    const Texto textoA = dividirEmLinhas(a);
    const Texto textoB = dividirEmLinhas(b);
    OpcoesDiff opcoes;
    opcoes.cor = cor;
    opcoes.caractere = caractere;
    std::ostringstream saida;
    imprimirDiff(saida, textoA, textoB, diffLcs(textoA.linhas, textoB.linhas), opcoes);
    return saida.str();
}

TEST(ImprimirDiff, PorLinha) {
    EXPECT_EQ(diff("a\nb\nc\n", "a\nx\nc\n", false, false),
              "  a\n- b\n+ x\n  c\n-- 1 linha(s) adicionada(s), 1 removida(s), 2 mantida(s)\n");
}

TEST(ImprimirDiff, CorEnvolveApenasLinhasAlteradas) {
    EXPECT_EQ(diff("a\nb\n", "a\nx\n", true, false),
              "  a\n\033[31m- b\033[0m\n\033[32m+ x\033[0m\n"
              "-- 1 linha(s) adicionada(s), 1 removida(s), 1 mantida(s)\n");
}

TEST(ImprimirDiff, PorCaractereMarcaOTrechoAlterado) {
    const std::string saida = diff("gato\n", "gado\n", false, true);
    EXPECT_NE(saida.find("- ga[-t-]o\n"), std::string::npos) << saida;
    EXPECT_NE(saida.find("+ ga{+d+}o\n"), std::string::npos) << saida;
}

TEST(ImprimirDiff, PorCaractereComCorUsaVideoInverso) {
    const std::string saida = diff("ação\n", "açao\n", true, true);
    EXPECT_NE(saida.find("aç\033[7mã\033[27mo"), std::string::npos) << saida;
    EXPECT_NE(saida.find("aç\033[7ma\033[27mo"), std::string::npos) << saida;
}

TEST(ImprimirDiff, LinhasPoucoSemelhantesNaoSaoRealcadas) {
    const std::string saida = diff("abcdef\n", "uvwxyz\n", false, true);
    EXPECT_NE(saida.find("- abcdef\n+ uvwxyz\n"), std::string::npos) << saida;
}

TEST(ImprimirDiff, AvisaMudancaNaQuebraFinal) {
    EXPECT_NE(diff("a", "a\n", false, false).find("foi adicionada"), std::string::npos);
    EXPECT_NE(diff("a\n", "a", false, false).find("foi removida"), std::string::npos);
    EXPECT_EQ(diff("a\n", "a\n", false, false).find("quebra de linha"), std::string::npos);
}
