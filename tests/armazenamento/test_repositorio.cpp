#include "armazenamento/repositorio.h"
#include <gtest/gtest.h>
#include <filesystem>
#include <random>
#include <string>
#include <vector>
#include "auxiliares.h"

namespace fs = std::filesystem;

// Cada teste recebe uma pasta temporária própria, apagada ao final.
class RepositorioTest : public ::testing::Test {
protected:
    void SetUp() override {
        pasta = fs::temp_directory_path() / ("hist_test_repo_" + std::to_string(std::random_device{}()));
        ASSERT_TRUE(fs::create_directories(pasta));
        arquivo = pasta / "arquivo.txt";
    }
    void TearDown() override {
        std::error_code erro;
        fs::remove_all(pasta, erro);
    }
    void conferirReconstrucao(const std::vector<std::string>& originais) {
        Repositorio relido(arquivo);
        relido.carregar();
        ASSERT_EQ(relido.quantidade(), static_cast<int>(originais.size()));
        const std::vector<Texto> todas = relido.todasAsVersoes();
        ASSERT_EQ(todas.size(), originais.size());
        for (size_t i = 0; i < originais.size(); ++i) {
            EXPECT_EQ(relido.conteudo(static_cast<int>(i) + 1), originais[i]) << "versão " << i + 1;
            EXPECT_EQ(juntarLinhas(todas[i]), originais[i]) << "versão " << i + 1;
        }
    }
    fs::path pasta;
    fs::path arquivo;
};

TEST_F(RepositorioTest, InexistenteNaoCarrega) {
    Repositorio repositorio(arquivo);
    EXPECT_FALSE(repositorio.existe());
    EXPECT_THROW(repositorio.carregar(), ErroHist);
}

TEST_F(RepositorioTest, CaminhoVazioERejeitado) {
    EXPECT_THROW(Repositorio{fs::path("")}, ErroHist);
}

TEST_F(RepositorioTest, SalvaReconstroiERecusaDuplicatas) {
    Repositorio repositorio(arquivo);
    const std::vector<std::string> originais = {
        "primeira linha\nsegunda linha\n",
        "primeira linha\nsegunda linha alterada\nterceira linha\n",
        "",
        "\n\n\n",
        "sem quebra no final",
        "primeira linha\nsegunda linha\n",
    };
    for (size_t i = 0; i < originais.size(); ++i) {
        EXPECT_TRUE(repositorio.salvar(originais[i], "m"));
        EXPECT_FALSE(repositorio.salvar(originais[i], "duplicata"));
        EXPECT_EQ(repositorio.quantidade(), static_cast<int>(i) + 1);
    }
    EXPECT_TRUE(repositorio.existe());
    conferirReconstrucao(originais);
}

TEST_F(RepositorioTest, MetadadosDasVersoes) {
    const std::string primeira = "a\nb\n";
    Repositorio repositorio(arquivo);
    for (const std::string& conteudo : {primeira, std::string("a\nc\n"), std::string("a\nd\n")}) {
        ASSERT_TRUE(repositorio.salvar(conteudo, "mensagem"));
    }
    Repositorio relido(arquivo);
    relido.carregar();
    EXPECT_EQ(relido.versao(1).tipo, 'C');
    EXPECT_EQ(relido.versao(1).base, 0);
    for (int numero = 2; numero <= 3; ++numero) {
        EXPECT_EQ(relido.versao(numero).tipo, 'D');
        EXPECT_EQ(relido.versao(numero).base, numero - 1);
    }
    EXPECT_EQ(relido.versao(2).mensagem, "mensagem");
    EXPECT_EQ(relido.versao(1).dataHora.size(), 19u);
    EXPECT_EQ(relido.tamanhoEmDisco(1), primeira.size());
}

TEST_F(RepositorioTest, NumeroDeVersaoInvalido) {
    Repositorio repositorio(arquivo);
    ASSERT_TRUE(repositorio.salvar("a\n", "m"));
    for (int numero : {-1, 0, 2, 99}) {
        EXPECT_THROW(repositorio.versao(numero), ErroHist) << numero;
        EXPECT_THROW(repositorio.conteudo(numero), ErroHist) << numero;
    }
}

TEST_F(RepositorioTest, MensagensComCaracteresEspeciais) {
    const std::string mensagem = "ação com\ttab, \\barra\\ e\nquebra de linha";
    Repositorio repositorio(arquivo);
    ASSERT_TRUE(repositorio.salvar("conteúdo\n", mensagem));
    ASSERT_TRUE(repositorio.salvar("conteúdo 2\n", ""));
    Repositorio relido(arquivo);
    relido.carregar();
    EXPECT_EQ(relido.versao(1).mensagem, mensagem);
    EXPECT_EQ(relido.versao(2).mensagem, "");
}

TEST_F(RepositorioTest, QuebrasDoWindowsNormalizadasNaoGeramVersaoNova) {
    Repositorio repositorio(arquivo);
    EXPECT_TRUE(repositorio.salvar(normalizarQuebras("um\r\ndois\r\n\r\ntrês\r\n"), "windows"));
    EXPECT_FALSE(repositorio.salvar(normalizarQuebras("um\ndois\n\ntrês\n"), "unix"));
    EXPECT_EQ(repositorio.conteudo(1), "um\ndois\n\ntrês\n");
}

class RepositorioGrandeTest : public RepositorioTest {
protected:
    void SetUp() override {
        RepositorioTest::SetUp();
        Sorteador s;
        Repositorio repositorio(arquivo);
        for (const Texto& versao : historicoRamificado(s, 8, 400)) {
            const std::string conteudo = juntarLinhas(versao);
            if (!originais.empty() && originais.back() == conteudo) continue;
            originais.push_back(conteudo);
            ASSERT_TRUE(repositorio.salvar(conteudo, "versão"));
        }
    }
    std::vector<std::string> originais;
};

TEST_F(RepositorioGrandeTest, ComprimirReduzEPreservaAsVersoes) {
    Repositorio repositorio(arquivo);
    repositorio.carregar();
    EXPECT_FALSE(repositorio.huffmanAtivo());
    const uint64_t tamanhoCadeia = repositorio.tamanhoTotalEmDisco();
    const ResultadoCompressao compressao = repositorio.comprimir();
    EXPECT_EQ(compressao.bytesAntes, tamanhoCadeia);
    EXPECT_LT(compressao.bytesDepois, compressao.bytesAntes);
    EXPECT_EQ(compressao.bytesDepois, repositorio.tamanhoTotalEmDisco());
    EXPECT_GE(compressao.objetosComprimidos, 1);
    EXPECT_EQ(compressao.objetosComprimidos + compressao.objetosMantidos,
              static_cast<int>(originais.size()));
    EXPECT_TRUE(repositorio.huffmanAtivo());
    conferirReconstrucao(originais);
    EXPECT_EQ(repositorio.comprimir().bytesDepois, compressao.bytesDepois);
    conferirReconstrucao(originais);
}

TEST_F(RepositorioGrandeTest, OtimizarDepoisDeComprimirPreservaAsVersoes) {
    Repositorio repositorio(arquivo);
    repositorio.carregar();
    const ResultadoCompressao compressao = repositorio.comprimir();
    const ResultadoOtimizacao otimizacao = repositorio.otimizar();
    EXPECT_LE(otimizacao.custoAgm, otimizacao.custoCadeia);
    EXPECT_LE(otimizacao.bytesDepois, otimizacao.bytesAntes);
    EXPECT_LE(repositorio.tamanhoTotalEmDisco(), compressao.bytesDepois);
    EXPECT_EQ(repositorio.versao(1).tipo, 'C');
    conferirReconstrucao(originais);
    EXPECT_LE(repositorio.otimizar().bytesDepois, otimizacao.bytesDepois);
    conferirReconstrucao(originais);
}

TEST_F(RepositorioGrandeTest, SalvarContinuaFuncionandoDepoisDeOtimizar) {
    Repositorio repositorio(arquivo);
    repositorio.carregar();
    repositorio.comprimir();
    repositorio.otimizar();
    originais.push_back(originais.back() + "linha nova depois da otimização\n");
    EXPECT_TRUE(repositorio.salvar(originais.back(), "depois da AGM"));
    EXPECT_FALSE(repositorio.salvar(originais.back(), "duplicata"));
    conferirReconstrucao(originais);
}

TEST_F(RepositorioTest, AgmEstritamenteMelhorQueACadeia) {
    std::string v1;
    std::string v2;
    for (int i = 0; i < 80; ++i) {
        v1 += "texto original da linha " + std::to_string(i) + "\n";
        v2 += "conteúdo totalmente reescrito " + std::to_string(i) + "\n";
    }
    const std::vector<std::string> originais = {v1, v2, v1 + "uma linha a mais\n"};
    Repositorio repositorio(arquivo);
    for (const std::string& conteudo : originais) ASSERT_TRUE(repositorio.salvar(conteudo, "m"));
    const ResultadoOtimizacao otimizacao = repositorio.otimizar();
    EXPECT_TRUE(otimizacao.aplicada);
    EXPECT_LT(otimizacao.bytesDepois, otimizacao.bytesAntes);
    EXPECT_EQ(otimizacao.deltasCalculados, 3);
    EXPECT_EQ(repositorio.versao(3).base, 1);
    EXPECT_EQ(repositorio.tamanhoTotalEmDisco(), otimizacao.bytesDepois);
    conferirReconstrucao(originais);
}

TEST_F(RepositorioTest, ObjetoCorrompidoEDetectado) {
    Repositorio repositorio(arquivo);
    ASSERT_TRUE(repositorio.salvar("a\nb\nc\n", "v1"));
    ASSERT_TRUE(repositorio.salvar("a\nB\nc\n", "v2"));
    escreverArquivoBinario(repositorio.pasta() / "objetos" / "000001.obj", "a\nX\nc\n");
    Repositorio relido(arquivo);
    relido.carregar();
    EXPECT_THROW(relido.conteudo(1), ErroHist);
    EXPECT_THROW(relido.conteudo(2), ErroHist);
}

TEST_F(RepositorioTest, IndiceCorrompidoEDetectado) {
    Repositorio repositorio(arquivo);
    ASSERT_TRUE(repositorio.salvar("a\n", "v1"));
    for (const std::string& indice : {std::string(""), std::string("qualquer coisa\n")}) {
        escreverArquivoBinario(repositorio.pasta() / "indice.tsv", indice);
        Repositorio relido(arquivo);
        EXPECT_THROW(relido.carregar(), ErroHist) << indice;
    }
}
