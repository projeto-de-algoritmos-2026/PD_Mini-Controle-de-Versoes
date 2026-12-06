#include "cli/saida.h"
#include <algorithm>
#include <string>
#include <vector>
#include "diff/alinhamento.h"
namespace {
const char* const COR_VERMELHA = "\033[31m";
const char* const COR_VERDE = "\033[32m";
const char* const COR_INVERSA = "\033[7m";
const char* const COR_SEM_INVERSA = "\033[27m";
const char* const COR_PADRAO = "\033[0m";
constexpr size_t LIMITE_CELULAS_ALINHAMENTO = 4000000;
constexpr double SEMELHANCA_MINIMA = 0.5;
std::string montarLinhaMarcada(const std::vector<std::string>& simbolos,
                               const std::vector<bool>& alterado,
                               const std::string& abre, const std::string& fecha) {
    std::string linha;
    bool dentro = false;
    for (size_t i = 0; i < simbolos.size(); ++i) {
        if (alterado[i] && !dentro) {
            linha += abre;
            dentro = true;
        } else if (!alterado[i] && dentro) {
            linha += fecha;
            dentro = false;
        }
        linha += simbolos[i];
    }
    if (dentro) linha += fecha;
    return linha;
}
bool realcarPar(const std::string& removida, const std::string& adicionada,
                const OpcoesDiff& opcoes, std::string& removidaMarcada,
                std::string& adicionadaMarcada) {
    const std::vector<std::string> simbolosA = dividirUtf8(removida);
    const std::vector<std::string> simbolosB = dividirUtf8(adicionada);
    if (simbolosA.empty() || simbolosB.empty()) return false;
    if (simbolosA.size() * simbolosB.size() > LIMITE_CELULAS_ALINHAMENTO) return false;
    const Alinhamento alinhamento = alinharSequencias(simbolosA, simbolosB);
    std::vector<bool> alteradoA(simbolosA.size(), false);
    std::vector<bool> alteradoB(simbolosB.size(), false);
    size_t iguais = 0;
    for (const PassoAlinhamento& passo : alinhamento.passos) {
        if (passo.tipo == '=') {
            ++iguais;
        } else if (passo.tipo == '*') {
            alteradoA[static_cast<size_t>(passo.indiceA)] = true;
            alteradoB[static_cast<size_t>(passo.indiceB)] = true;
        } else if (passo.tipo == '-') {
            alteradoA[static_cast<size_t>(passo.indiceA)] = true;
        } else {
            alteradoB[static_cast<size_t>(passo.indiceB)] = true;
        }
    }
    const double semelhanca = 2.0 * static_cast<double>(iguais) /
                              static_cast<double>(simbolosA.size() + simbolosB.size());
    if (semelhanca < SEMELHANCA_MINIMA) return false;
    if (opcoes.cor) {
        removidaMarcada = montarLinhaMarcada(simbolosA, alteradoA, COR_INVERSA, COR_SEM_INVERSA);
        adicionadaMarcada = montarLinhaMarcada(simbolosB, alteradoB, COR_INVERSA, COR_SEM_INVERSA);
    } else {
        removidaMarcada = montarLinhaMarcada(simbolosA, alteradoA, "[-", "-]");
        adicionadaMarcada = montarLinhaMarcada(simbolosB, alteradoB, "{+", "+}");
    }
    return true;
}
void imprimirLinha(std::ostream& saida, char prefixo, const std::string& conteudo, bool cor) {
    if (cor && prefixo == '-') saida << COR_VERMELHA;
    if (cor && prefixo == '+') saida << COR_VERDE;
    saida << prefixo << ' ' << conteudo;
    if (cor && prefixo != ' ') saida << COR_PADRAO;
    saida << '\n';
}
}
void imprimirDiff(std::ostream& saida, const Texto& a, const Texto& b,
                  const Roteiro& roteiro, const OpcoesDiff& opcoes) {
    size_t i = 0;
    while (i < roteiro.size()) {
        if (roteiro[i].tipo == '=') {
            imprimirLinha(saida, ' ', a.linhas[static_cast<size_t>(roteiro[i].indiceA)], opcoes.cor);
            ++i;
            continue;
        }
        std::vector<int> removidas;
        std::vector<int> adicionadas;
        while (i < roteiro.size() && roteiro[i].tipo != '=') {
            if (roteiro[i].tipo == '-') removidas.push_back(roteiro[i].indiceA);
            else adicionadas.push_back(roteiro[i].indiceB);
            ++i;
        }
        std::vector<std::string> textoRemovidas;
        std::vector<std::string> textoAdicionadas;
        for (int indice : removidas) textoRemovidas.push_back(a.linhas[static_cast<size_t>(indice)]);
        for (int indice : adicionadas) textoAdicionadas.push_back(b.linhas[static_cast<size_t>(indice)]);
        if (opcoes.caractere) {
            const size_t pares = std::min(textoRemovidas.size(), textoAdicionadas.size());
            for (size_t k = 0; k < pares; ++k) {
                std::string removidaMarcada;
                std::string adicionadaMarcada;
                if (realcarPar(textoRemovidas[k], textoAdicionadas[k], opcoes,
                               removidaMarcada, adicionadaMarcada)) {
                    textoRemovidas[k] = removidaMarcada;
                    textoAdicionadas[k] = adicionadaMarcada;
                }
            }
        }
        for (const std::string& linha : textoRemovidas) imprimirLinha(saida, '-', linha, opcoes.cor);
        for (const std::string& linha : textoAdicionadas) imprimirLinha(saida, '+', linha, opcoes.cor);
    }
    if (a.quebraFinal != b.quebraFinal) {
        saida << "\\ a quebra de linha no fim do arquivo "
              << (b.quebraFinal ? "foi adicionada" : "foi removida") << '\n';
    }
    const ResumoRoteiro resumo = resumirRoteiro(roteiro);
    saida << "-- " << resumo.adicionadas << " linha(s) adicionada(s), " << resumo.removidas
          << " removida(s), " << resumo.mantidas << " mantida(s)\n";
}
