#include "armazenamento/delta.h"
#include "diff/diff_lcs.h"
namespace {
const char* const PREFIXO_CABECALHO = "hist-delta 1 ";
}
std::string gerarDelta(const Texto& base, const Texto& alvo) {
    const Roteiro roteiro = diffLcs(base.linhas, alvo.linhas);
    std::string delta = PREFIXO_CABECALHO;
    delta += alvo.quebraFinal ? "1\n" : "0\n";
    size_t i = 0;
    while (i < roteiro.size()) {
        const Operacao& op = roteiro[i];
        if (op.tipo == '=') {
            size_t fim = i;
            while (fim < roteiro.size() && roteiro[fim].tipo == '=') ++fim;
            delta += '=';
            delta += std::to_string(fim - i);
            delta += '\n';
            i = fim;
        } else if (op.tipo == '-') {
            delta += '-';
            delta += base.linhas[static_cast<size_t>(op.indiceA)];
            delta += '\n';
            ++i;
        } else {
            delta += '+';
            delta += alvo.linhas[static_cast<size_t>(op.indiceB)];
            delta += '\n';
            ++i;
        }
    }
    return delta;
}
Texto aplicarDelta(const Texto& base, const std::string& delta) {
    const Texto operacoes = dividirEmLinhas(delta);
    const std::string cabecalho = PREFIXO_CABECALHO;
    if (operacoes.linhas.empty() || !operacoes.quebraFinal ||
        operacoes.linhas[0].size() != cabecalho.size() + 1 ||
        operacoes.linhas[0].compare(0, cabecalho.size(), cabecalho) != 0 ||
        (operacoes.linhas[0].back() != '0' && operacoes.linhas[0].back() != '1')) {
        throw ErroHist("delta inválido (cabeçalho ausente ou incorreto)");
    }
    Texto alvo;
    alvo.quebraFinal = (operacoes.linhas[0].back() == '1');
    size_t posicaoBase = 0;
    for (size_t i = 1; i < operacoes.linhas.size(); ++i) {
        const std::string& operacao = operacoes.linhas[i];
        if (operacao.empty()) throw ErroHist("delta inválido (operação vazia)");
        const std::string conteudo = operacao.substr(1);
        if (operacao[0] == '=') {
            int quantidade = 0;
            if (!analisarInteiro(conteudo, quantidade) || quantidade <= 0 ||
                static_cast<size_t>(quantidade) > base.linhas.size() - posicaoBase) {
                throw ErroHist("delta não corresponde à versão-base (operação '=')");
            }
            for (int k = 0; k < quantidade; ++k) {
                alvo.linhas.push_back(base.linhas[posicaoBase]);
                ++posicaoBase;
            }
        } else if (operacao[0] == '-') {
            if (posicaoBase >= base.linhas.size() || base.linhas[posicaoBase] != conteudo) {
                throw ErroHist("delta não corresponde à versão-base (operação '-')");
            }
            ++posicaoBase;
        } else if (operacao[0] == '+') {
            alvo.linhas.push_back(conteudo);
        } else {
            throw ErroHist("delta inválido (prefixo desconhecido)");
        }
    }
    if (posicaoBase != base.linhas.size()) {
        throw ErroHist("delta não corresponde à versão-base (sobraram linhas)");
    }
    return alvo;
}
