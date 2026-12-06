#include "diff/blame.h"
#include <gtest/gtest.h>
#include <string>
#include <vector>

static std::vector<int> blame(const std::vector<std::string>& conteudos) {
    std::vector<Texto> versoes;
    for (const std::string& conteudo : conteudos) versoes.push_back(dividirEmLinhas(conteudo));
    return calcularBlame(versoes);
}

TEST(Blame, AtribuiCadaLinhaAVersaoQueAIntroduziu) {
    EXPECT_EQ(blame({"a\nb\nc\n", "a\nb2\nc\nd\n", "z\na\nb2\nd\n"}), (std::vector<int>{3, 1, 2, 2}));
}

TEST(Blame, SemVersoesOuSemLinhas) {
    EXPECT_TRUE(blame({}).empty());
    EXPECT_TRUE(blame({""}).empty());
    EXPECT_TRUE(blame({"a\n", ""}).empty());
}

TEST(Blame, VersaoUnica) { EXPECT_EQ(blame({"x\ny\n"}), (std::vector<int>{1, 1})); }

TEST(Blame, LinhaRemovidaERecriadaPertenceAVersaoNova) {
    EXPECT_EQ(blame({"a\n", "", "a\n"}), std::vector<int>{3});
}

TEST(Blame, VersaoIdenticaNaoMudaAOrigem) {
    EXPECT_EQ(blame({"a\nb\n", "a\nb\n"}), (std::vector<int>{1, 1}));
}
