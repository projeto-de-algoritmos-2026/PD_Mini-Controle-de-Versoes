#pragma once

#include <cstdint>
#include <filesystem>
#include <stdexcept>
#include <string>
#include <vector>
struct ErroHist : std::runtime_error {
    using std::runtime_error::runtime_error;
};
struct Texto {
    std::vector<std::string> linhas;
    bool quebraFinal = false;
    bool operator==(const Texto& outro) const {
        return quebraFinal == outro.quebraFinal && linhas == outro.linhas;
    }
    bool operator!=(const Texto& outro) const { return !(*this == outro); }
};
std::string lerArquivoBinario(const std::filesystem::path& caminho);
void escreverArquivoBinario(const std::filesystem::path& caminho,
                            const std::string& conteudo);
std::string normalizarQuebras(const std::string& conteudo);
Texto dividirEmLinhas(const std::string& conteudo);
std::string juntarLinhas(const Texto& texto);
uint64_t hashFnv1a(const std::string& conteudo);
bool analisarInteiro(const std::string& texto, int& valor);
