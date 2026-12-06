#pragma once

#include <cstddef>
#include <random>
#include <string>
#include <vector>
#include "util/texto.h"

// Cada teste cria o seu gerador, com semente fixa: o resultado não depende
// da ordem de execução nem de --gtest_filter/--gtest_shuffle.
class Sorteador {
public:
    explicit Sorteador(unsigned semente = 12345) : gerador_(semente) {}
    int sortear(int minimo, int maximo) {
        return std::uniform_int_distribution<int>(minimo, maximo)(gerador_);
    }
    std::string bytes(size_t tamanho, int alfabeto) {
        std::string dados;
        for (size_t i = 0; i < tamanho; ++i) {
            dados.push_back(static_cast<char>(sortear(0, alfabeto - 1)));
        }
        return dados;
    }
    std::vector<std::string> linhas(int quantidade, int vocabulario) {
        std::vector<std::string> resultado;
        for (int i = 0; i < quantidade; ++i) {
            const int sorteio = sortear(0, vocabulario);
            if (sorteio == 0) resultado.push_back("");
            else if (sorteio == 1) resultado.push_back("   ");
            else resultado.push_back("linha " + std::to_string(sorteio));
        }
        return resultado;
    }
    std::vector<std::string> alterar(std::vector<std::string> linhas, int edicoes) {
        for (int e = 0; e < edicoes; ++e) {
            const int tipo = sortear(0, 2);
            const int tamanho = static_cast<int>(linhas.size());
            if (tipo == 0 || linhas.empty()) {
                const int posicao = sortear(0, tamanho);
                linhas.insert(linhas.begin() + posicao, "nova " + std::to_string(sortear(0, 9999)));
            } else if (tipo == 1) {
                linhas.erase(linhas.begin() + sortear(0, tamanho - 1));
            } else {
                const size_t posicao = static_cast<size_t>(sortear(0, tamanho - 1));
                linhas[posicao] = "trocada " + std::to_string(sortear(0, 9999));
            }
        }
        return linhas;
    }

private:
    std::mt19937 gerador_;
};

inline Texto textoDe(const std::vector<std::string>& linhas, bool quebraFinal = true) {
    Texto texto;
    texto.linhas = linhas;
    texto.quebraFinal = quebraFinal && !linhas.empty();
    return texto;
}

// Cada versão nova parte de uma versão anterior qualquer, não só da última.
inline std::vector<Texto> historicoRamificado(Sorteador& s, int versoes, int linhas) {
    std::vector<Texto> historico = {textoDe(s.linhas(linhas, 100000))};
    for (int v = 1; v < versoes; ++v) {
        const std::vector<std::string> origem = historico[static_cast<size_t>(s.sortear(0, v - 1))].linhas;
        historico.push_back(textoDe(s.alterar(origem, s.sortear(1, 8))));
    }
    return historico;
}
