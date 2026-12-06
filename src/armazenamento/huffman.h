#pragma once

#include <cstddef>
#include <string>
constexpr size_t TAMANHO_CABECALHO_HUFFMAN = 4 + 256 * 4 + 8;
std::string comprimirHuffman(const std::string& dados);
std::string descomprimirHuffman(const std::string& comprimido);
double taxaCompressao(size_t tamanhoOriginal, size_t tamanhoComprimido);
