#include "armazenamento/huffman.h"
#include <gtest/gtest.h>
#include <string>
#include "auxiliares.h"
#include "util/texto.h"

class HuffmanIdaEVolta : public ::testing::TestWithParam<std::string> {};

TEST_P(HuffmanIdaEVolta, DevolveOsBytesOriginais) {
    EXPECT_EQ(descomprimirHuffman(comprimirHuffman(GetParam())), GetParam());
}

INSTANTIATE_TEST_SUITE_P(Casos, HuffmanIdaEVolta,
                         ::testing::Values("", "a", std::string(1000, 'x'), std::string(7, '\0'),
                                           "ab", "abracadabra", "linha 1\nlinha 2\n\n   \n"));

TEST(Huffman, TodosOsBytes) {
    std::string dados;
    for (int valor = 0; valor < 256; ++valor) dados.push_back(static_cast<char>(valor));
    EXPECT_EQ(descomprimirHuffman(comprimirHuffman(dados)), dados);
}

TEST(Huffman, DadosAleatorios) {
    Sorteador s;
    for (int rodada = 0; rodada < 60; ++rodada) {
        SCOPED_TRACE("rodada " + std::to_string(rodada));
        const size_t tamanho = static_cast<size_t>(s.sortear(0, 3000));
        const std::string dados = s.bytes(tamanho, s.sortear(1, 256));
        EXPECT_EQ(descomprimirHuffman(comprimirHuffman(dados)), dados);
    }
}

// Frequências de Fibonacci produzem a árvore mais profunda possível.
TEST(Huffman, FrequenciasDeFibonacci) {
    std::string dados;
    size_t anterior = 1;
    size_t atual = 1;
    for (int simbolo = 0; simbolo < 20; ++simbolo) {
        dados += std::string(atual, static_cast<char>('a' + simbolo));
        const size_t proximo = anterior + atual;
        anterior = atual;
        atual = proximo;
    }
    EXPECT_EQ(descomprimirHuffman(comprimirHuffman(dados)), dados);
}

// Frequências 45, 13, 12, 16, 9 e 5: o custo ótimo conhecido é 224 bits.
TEST(Huffman, AtingeOCustoOtimo) {
    const std::string dados = std::string(45, 'a') + std::string(13, 'b') + std::string(12, 'c') +
                              std::string(16, 'd') + std::string(9, 'e') + std::string(5, 'f');
    EXPECT_EQ(comprimirHuffman(dados).size(), TAMANHO_CABECALHO_HUFFMAN + 224 / 8);
}

TEST(Huffman, VazioTemApenasCabecalho) {
    EXPECT_EQ(comprimirHuffman("").size(), TAMANHO_CABECALHO_HUFFMAN);
}

TEST(Huffman, ComprimeAlfabetoPequeno) {
    const std::string dados = Sorteador().bytes(20000, 4);
    const std::string comprimido = comprimirHuffman(dados);
    EXPECT_LE(comprimido.size(), TAMANHO_CABECALHO_HUFFMAN + 20000 / 4 + 600);
    EXPECT_GT(taxaCompressao(dados.size(), comprimido.size()), 0.5);
}

TEST(HuffmanCorrompido, CabecalhoInvalido) {
    EXPECT_THROW(descomprimirHuffman(""), ErroHist);
    EXPECT_THROW(descomprimirHuffman("isto não é huffman"), ErroHist);
    std::string assinaturaErrada = comprimirHuffman("abracadabra");
    assinaturaErrada[0] = 'X';
    EXPECT_THROW(descomprimirHuffman(assinaturaErrada), ErroHist);
}

TEST(HuffmanCorrompido, QualquerTruncamentoEDetectado) {
    const std::string comprimido = comprimirHuffman("abracadabra");
    for (size_t tamanho = 0; tamanho < comprimido.size(); ++tamanho) {
        EXPECT_THROW(descomprimirHuffman(comprimido.substr(0, tamanho)), ErroHist)
            << "tamanho " << tamanho;
    }
}

TEST(HuffmanCorrompido, TotalDeBitsIncoerente) {
    const size_t posicaoTotal = TAMANHO_CABECALHO_HUFFMAN - 8;
    for (const std::string& dados : {std::string("aaaa"), std::string("abracadabra")}) {
        std::string alterado = comprimirHuffman(dados);
        --alterado[posicaoTotal];
        EXPECT_THROW(descomprimirHuffman(alterado), ErroHist) << dados;
    }
    std::string vazio = comprimirHuffman("");
    vazio[posicaoTotal] = 1;
    vazio.push_back('\0');
    EXPECT_THROW(descomprimirHuffman(vazio), ErroHist);
}

TEST(TaxaCompressao, CasosConhecidos) {
    EXPECT_DOUBLE_EQ(taxaCompressao(0, 0), 0.0);
    EXPECT_DOUBLE_EQ(taxaCompressao(100, 25), 0.75);
    EXPECT_DOUBLE_EQ(taxaCompressao(100, 100), 0.0);
    EXPECT_DOUBLE_EQ(taxaCompressao(100, 150), -0.5);
}
