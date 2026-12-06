#include "util/texto.h"
#include <charconv>
#include <fstream>
#include <sstream>
namespace fs = std::filesystem;
std::string lerArquivoBinario(const fs::path& caminho) {
    std::ifstream entrada(caminho, std::ios::binary);
    if (!entrada) {
        throw ErroHist("não foi possível abrir '" + caminho.string() + "' para leitura");
    }
    std::ostringstream buffer;
    buffer << entrada.rdbuf();
    return buffer.str();
}
void escreverArquivoBinario(const fs::path& caminho, const std::string& conteudo) {
    std::ofstream saida(caminho, std::ios::binary | std::ios::trunc);
    if (!saida) {
        throw ErroHist("não foi possível abrir '" + caminho.string() + "' para escrita");
    }
    saida.write(conteudo.data(), static_cast<std::streamsize>(conteudo.size()));
    saida.flush();
    if (!saida) {
        throw ErroHist("falha ao gravar '" + caminho.string() + "'");
    }
}
std::string normalizarQuebras(const std::string& conteudo) {
    std::string resultado;
    resultado.reserve(conteudo.size());
    for (size_t i = 0; i < conteudo.size(); ++i) {
        if (conteudo[i] == '\r' && i + 1 < conteudo.size() && conteudo[i + 1] == '\n') {
            continue;
        }
        resultado.push_back(conteudo[i]);
    }
    return resultado;
}
Texto dividirEmLinhas(const std::string& conteudo) {
    Texto texto;
    size_t inicio = 0;
    while (true) {
        size_t posicao = conteudo.find('\n', inicio);
        if (posicao == std::string::npos) break;
        texto.linhas.push_back(conteudo.substr(inicio, posicao - inicio));
        inicio = posicao + 1;
    }
    if (inicio < conteudo.size()) {
        texto.linhas.push_back(conteudo.substr(inicio));
        texto.quebraFinal = false;
    } else {
        texto.quebraFinal = !conteudo.empty();
    }
    return texto;
}
std::string juntarLinhas(const Texto& texto) {
    std::string conteudo;
    size_t total = 0;
    for (const std::string& linha : texto.linhas) total += linha.size() + 1;
    conteudo.reserve(total);
    for (size_t i = 0; i < texto.linhas.size(); ++i) {
        conteudo += texto.linhas[i];
        if (i + 1 < texto.linhas.size() || texto.quebraFinal) conteudo.push_back('\n');
    }
    return conteudo;
}
uint64_t hashFnv1a(const std::string& conteudo) {
    uint64_t hash = 14695981039346656037ULL;
    for (unsigned char byte : conteudo) {
        hash ^= byte;
        hash *= 1099511628211ULL;
    }
    return hash;
}
bool analisarInteiro(const std::string& texto, int& valor) {
    if (texto.empty()) return false;
    const char* inicio = texto.data();
    const char* fim = texto.data() + texto.size();
    auto resultado = std::from_chars(inicio, fim, valor);
    return resultado.ec == std::errc() && resultado.ptr == fim;
}
