#include "diff/alinhamento.h"
#include <algorithm>
std::vector<std::string> dividirUtf8(const std::string& texto) {
    std::vector<std::string> simbolos;
    size_t i = 0;
    while (i < texto.size()) {
        const unsigned char primeiro = static_cast<unsigned char>(texto[i]);
        size_t tamanho = 1;
        if ((primeiro & 0xE0) == 0xC0) tamanho = 2;
        else if ((primeiro & 0xF0) == 0xE0) tamanho = 3;
        else if ((primeiro & 0xF8) == 0xF0) tamanho = 4;
        if (i + tamanho > texto.size()) tamanho = 1;
        for (size_t k = 1; k < tamanho; ++k) {
            if ((static_cast<unsigned char>(texto[i + k]) & 0xC0) != 0x80) {
                tamanho = 1;
                break;
            }
        }
        simbolos.push_back(texto.substr(i, tamanho));
        i += tamanho;
    }
    return simbolos;
}
Alinhamento alinharSequencias(const std::vector<std::string>& a,
                              const std::vector<std::string>& b,
                              const Pontuacao& pontuacao) {
    const size_t n = a.size();
    const size_t m = b.size();
    const size_t largura = m + 1;
    std::vector<int> tabela((n + 1) * largura, 0);
    auto celula = [&tabela, largura](size_t i, size_t j) -> int& {
        return tabela[i * largura + j];
    };
    for (size_t i = 1; i <= n; ++i) celula(i, 0) = static_cast<int>(i) * pontuacao.lacuna;
    for (size_t j = 1; j <= m; ++j) celula(0, j) = static_cast<int>(j) * pontuacao.lacuna;
    for (size_t i = 1; i <= n; ++i) {
        for (size_t j = 1; j <= m; ++j) {
            const int par = (a[i - 1] == b[j - 1]) ? pontuacao.acerto : pontuacao.erro;
            const int diagonal = celula(i - 1, j - 1) + par;
            const int remocao = celula(i - 1, j) + pontuacao.lacuna;
            const int insercao = celula(i, j - 1) + pontuacao.lacuna;
            celula(i, j) = std::max(diagonal, std::max(remocao, insercao));
        }
    }
    Alinhamento resultado;
    resultado.pontuacao = celula(n, m);
    size_t i = n;
    size_t j = m;
    while (i > 0 || j > 0) {
        if (i > 0 && j > 0) {
            const bool iguais = (a[i - 1] == b[j - 1]);
            const int par = iguais ? pontuacao.acerto : pontuacao.erro;
            if (celula(i, j) == celula(i - 1, j - 1) + par) {
                resultado.passos.push_back({iguais ? '=' : '*',
                                            static_cast<int>(i - 1), static_cast<int>(j - 1)});
                --i;
                --j;
                continue;
            }
        }
        if (i > 0 && celula(i, j) == celula(i - 1, j) + pontuacao.lacuna) {
            resultado.passos.push_back({'-', static_cast<int>(i - 1), -1});
            --i;
        } else {
            resultado.passos.push_back({'+', -1, static_cast<int>(j - 1)});
            --j;
        }
    }
    std::reverse(resultado.passos.begin(), resultado.passos.end());
    return resultado;
}
int distanciaEdicao(const std::string& a, const std::string& b) {
    const Alinhamento alinhamento = alinharSequencias(dividirUtf8(a), dividirUtf8(b), Pontuacao());
    return -alinhamento.pontuacao;
}
