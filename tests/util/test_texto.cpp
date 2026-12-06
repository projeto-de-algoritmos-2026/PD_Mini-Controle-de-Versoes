#include "util/texto.h"
#include <gtest/gtest.h>
#include <filesystem>
#include <random>
#include <string>

namespace fs = std::filesystem;

class TextoIdaEVolta : public ::testing::TestWithParam<std::string> {};

TEST_P(TextoIdaEVolta, JuntarDesfazDividir) {
    EXPECT_EQ(juntarLinhas(dividirEmLinhas(GetParam())), GetParam());
}

INSTANTIATE_TEST_SUITE_P(Casos, TextoIdaEVolta,
                         ::testing::Values("", "\n", "\n\n", "a", "a\n", "a\nb", "a\nb\n",
                                           "\na\n\n\nb\n", "  \n\t\n", "sem quebra final",
                                           "=igual\n+mais\n-menos\n"));

TEST(DividirEmLinhas, VazioNaoTemLinhasNemQuebraFinal) {
    const Texto texto = dividirEmLinhas("");
    EXPECT_TRUE(texto.linhas.empty());
    EXPECT_FALSE(texto.quebraFinal);
}

TEST(DividirEmLinhas, ApenasQuebraTemUmaLinhaVazia) {
    const Texto texto = dividirEmLinhas("\n");
    EXPECT_EQ(texto.linhas, std::vector<std::string>{""});
    EXPECT_TRUE(texto.quebraFinal);
}

TEST(DividirEmLinhas, PreservaLinhaVaziaNoMeio) {
    const Texto texto = dividirEmLinhas("a\n\nb");
    EXPECT_EQ(texto.linhas, (std::vector<std::string>{"a", "", "b"}));
    EXPECT_FALSE(texto.quebraFinal);
}

TEST(Texto, IgualdadeConsideraLinhasEQuebraFinal) {
    EXPECT_TRUE(dividirEmLinhas("a\n") == dividirEmLinhas("a\n"));
    EXPECT_TRUE(dividirEmLinhas("a\n") != dividirEmLinhas("a"));
    EXPECT_TRUE(dividirEmLinhas("a\n") != dividirEmLinhas("b\n"));
}

TEST(NormalizarQuebras, RemoveCrApenasAntesDeLf) {
    EXPECT_EQ(normalizarQuebras("a\r\nb\r\n"), "a\nb\n");
    EXPECT_EQ(normalizarQuebras("a\r\n\r\nb"), "a\n\nb");
    EXPECT_EQ(normalizarQuebras("a\rb"), "a\rb");
    EXPECT_EQ(normalizarQuebras("a\r"), "a\r");
    EXPECT_EQ(normalizarQuebras(""), "");
    EXPECT_EQ(normalizarQuebras("\r\n"), "\n");
    EXPECT_EQ(normalizarQuebras("misto\r\nlf\n"), "misto\nlf\n");
}

TEST(AnalisarInteiro, AceitaInteirosValidos) {
    int valor = 0;
    ASSERT_TRUE(analisarInteiro("12", valor));
    EXPECT_EQ(valor, 12);
    ASSERT_TRUE(analisarInteiro("-1", valor));
    EXPECT_EQ(valor, -1);
    ASSERT_TRUE(analisarInteiro("2147483647", valor));
    EXPECT_EQ(valor, 2147483647);
}

class InteiroInvalido : public ::testing::TestWithParam<std::string> {};

TEST_P(InteiroInvalido, ERejeitado) {
    int valor = 0;
    EXPECT_FALSE(analisarInteiro(GetParam(), valor));
}

INSTANTIATE_TEST_SUITE_P(Casos, InteiroInvalido,
                         ::testing::Values("", "abc", "3x", " 3", "+3", "1.5", "2147483648",
                                           "99999999999999999999"));

// Vetores de referência publicados para o FNV-1a de 64 bits.
TEST(HashFnv1a, ConfereComVetoresDeReferencia) {
    EXPECT_EQ(hashFnv1a(""), 0xcbf29ce484222325ULL);
    EXPECT_EQ(hashFnv1a("a"), 0xaf63dc4c8601ec8cULL);
    EXPECT_EQ(hashFnv1a("foobar"), 0x85944171f73967e8ULL);
}

class ArquivoBinario : public ::testing::Test {
protected:
    void SetUp() override {
        pasta = fs::temp_directory_path() /
                ("hist_test_texto_" + std::to_string(std::random_device{}()));
        ASSERT_TRUE(fs::create_directories(pasta));
    }
    void TearDown() override {
        std::error_code erro;
        fs::remove_all(pasta, erro);
    }
    fs::path pasta;
};

TEST_F(ArquivoBinario, PreservaTodosOsBytes) {
    std::string dados;
    for (int valor = 0; valor < 256; ++valor) dados.push_back(static_cast<char>(valor));
    dados += "\r\n\n";
    escreverArquivoBinario(pasta / "dados", dados);
    EXPECT_EQ(lerArquivoBinario(pasta / "dados"), dados);
}

TEST_F(ArquivoBinario, EscritaSubstituiConteudoAnterior) {
    escreverArquivoBinario(pasta / "dados", "conteúdo longo");
    escreverArquivoBinario(pasta / "dados", "x");
    EXPECT_EQ(lerArquivoBinario(pasta / "dados"), "x");
}

TEST_F(ArquivoBinario, ArquivoVazio) {
    escreverArquivoBinario(pasta / "vazio", "");
    EXPECT_EQ(lerArquivoBinario(pasta / "vazio"), "");
}

TEST_F(ArquivoBinario, CaminhoInvalidoLancaErro) {
    EXPECT_THROW(lerArquivoBinario(pasta / "inexistente"), ErroHist);
    EXPECT_THROW(escreverArquivoBinario(pasta / "sem_pasta" / "x", "y"), ErroHist);
}
