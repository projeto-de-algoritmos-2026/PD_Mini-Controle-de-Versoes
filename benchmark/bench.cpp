#include <chrono>
#include <cstdio>
#include <random>
#include <string>
#include <vector>
#include "diff/diff_comum.h"
#include "diff/diff_lcs.h"
#include "diff/diff_patience.h"
#include "armazenamento/estrategias.h"
#include "util/texto.h"
namespace {
std::mt19937 gerador(42);
int sortear(int minimo, int maximo) {
    return std::uniform_int_distribution<int>(minimo, maximo)(gerador);
}
const char* const PALAVRAS[] = {
    "algoritmo", "grafo", "arvore", "delta", "versao", "linha", "arquivo", "codigo",
    "huffman", "kruskal", "tabela", "custo", "tempo", "espaco", "indice", "valor",
    "soma", "minimo", "maximo", "aresta", "vertice", "prefixo", "sufixo", "busca"};
const int TOTAL_PALAVRAS = static_cast<int>(sizeof(PALAVRAS) / sizeof(PALAVRAS[0]));
std::string gerarLinha() {
    const int sorteio = sortear(0, 99);
    if (sorteio < 6) return "";
    if (sorteio < 11) return "}";
    if (sorteio < 14) return "    return;";
    std::string linha;
    const int palavras = sortear(3, 8);
    for (int i = 0; i < palavras; ++i) {
        if (i > 0) linha += ' ';
        linha += PALAVRAS[sortear(0, TOTAL_PALAVRAS - 1)];
    }
    return linha + " " + std::to_string(sortear(0, 999));
}
std::vector<std::string> gerarArquivo(int linhas) {
    std::vector<std::string> arquivo;
    arquivo.reserve(static_cast<size_t>(linhas));
    for (int i = 0; i < linhas; ++i) arquivo.push_back(gerarLinha());
    return arquivo;
}
std::vector<std::string> alterar(const std::vector<std::string>& original, double percentual) {
    std::vector<std::string> resultado;
    resultado.reserve(original.size() + original.size() / 10);
    const int limiar = static_cast<int>(percentual * 100.0);
    for (const std::string& linha : original) {
        if (sortear(0, 9999) >= limiar) {
            resultado.push_back(linha);
            continue;
        }
        const int tipo = sortear(0, 2);
        if (tipo == 0) {
            resultado.push_back(gerarLinha());
            resultado.push_back(linha);
        } else if (tipo == 1) {
            resultado.push_back(gerarLinha());
        }
    }
    return resultado;
}
std::vector<std::string> moverBloco(const std::vector<std::string>& original, size_t tamanhoBloco) {
    if (tamanhoBloco >= original.size()) return original;
    std::vector<std::string> resultado(original.begin() + static_cast<std::ptrdiff_t>(tamanhoBloco),
                                       original.end());
    resultado.insert(resultado.end(), original.begin(),
                     original.begin() + static_cast<std::ptrdiff_t>(tamanhoBloco));
    return resultado;
}
template <typename Funcao>
double medirMilissegundos(Funcao funcao) {
    const auto inicio = std::chrono::steady_clock::now();
    funcao();
    const auto fim = std::chrono::steady_clock::now();
    return std::chrono::duration<double, std::milli>(fim - inicio).count();
}
void compararDiffs(const char* cenario, const std::vector<std::string>& a,
                   const std::vector<std::string>& b) {
    Roteiro lcs;
    Roteiro patience;
    const double tempoLcs = medirMilissegundos([&] { lcs = diffLcs(a, b); });
    const double tempoPatience = medirMilissegundos([&] { patience = diffPatience(a, b); });
    const ResumoRoteiro resumoLcs = resumirRoteiro(lcs);
    const ResumoRoteiro resumoPatience = resumirRoteiro(patience);
    const bool corretos = aplicarRoteiro(a, b, lcs) == b && aplicarRoteiro(a, b, patience) == b;
    std::printf("%-22s %7zu %11.2f %11.2f %8.1fx %9d %9d %s\n", cenario, a.size(), tempoLcs,
                tempoPatience, tempoPatience > 0.0 ? tempoLcs / tempoPatience : 0.0,
                resumoLcs.adicionadas + resumoLcs.removidas,
                resumoPatience.adicionadas + resumoPatience.removidas, corretos ? "ok" : "ERRO");
}
void benchmarkDiffs() {
    std::printf("== 1) Diff por LCS x diff por patience (LIS) ==\n");
    std::printf("   tempos em ms; \"edicoes\" = linhas '+' e '-' do roteiro (menor = melhor)\n\n");
    std::printf("%-22s %7s %11s %11s %9s %9s %9s\n", "CENARIO", "LINHAS", "LCS (ms)", "PATIENCE",
                "ACELER.", "ED. LCS", "ED. PAT.");
    const int tamanhos[] = {100, 1000, 5000, 20000};
    for (int linhas : tamanhos) {
        const std::vector<std::string> a = gerarArquivo(linhas);
        compararDiffs("5% alteradas", a, alterar(a, 5.0));
    }
    for (int linhas : tamanhos) {
        const std::vector<std::string> a = gerarArquivo(linhas);
        compararDiffs("30% alteradas", a, alterar(a, 30.0));
    }
    for (int linhas : tamanhos) {
        const std::vector<std::string> a = gerarArquivo(linhas);
        compararDiffs("bloco de 10% movido", a, moverBloco(a, a.size() / 10));
    }
    for (int linhas : {1000, 5000}) {
        std::vector<std::string> a;
        for (int i = 0; i < linhas; ++i) a.push_back(sortear(0, 1) == 0 ? "}" : "");
        compararDiffs("sem linhas unicas", a, alterar(a, 5.0));
    }
    std::printf("\n");
}
void benchmarkArmazenamento() {
    std::printf("== 2) Espaco por estrategia de armazenamento (bytes) ==\n");
    std::printf("   10 versoes; cada versao altera ~3%% das linhas de uma versao anterior\n\n");
    std::printf("%-12s %7s | %10s %10s %10s | %10s %10s %10s | %9s\n", "HISTORICO", "LINHAS",
                "COMPLETAS", "CADEIA", "AGM", "COMPL.+H", "CADEIA+H", "AGM+H", "TEMPO AGM");
    const int versoesPorHistorico = 10;
    for (int ramificado = 0; ramificado <= 1; ++ramificado) {
        for (int linhas : {100, 1000, 5000}) {
            std::vector<Texto> versoes;
            Texto primeira;
            primeira.linhas = gerarArquivo(linhas);
            primeira.quebraFinal = true;
            versoes.push_back(primeira);
            for (int v = 1; v < versoesPorHistorico; ++v) {
                const int origem = ramificado ? sortear(0, v - 1) : v - 1;
                Texto nova;
                nova.linhas = alterar(versoes[static_cast<size_t>(origem)].linhas, 3.0);
                nova.quebraFinal = true;
                versoes.push_back(nova);
            }
            MedidasEstrategias medidas;
            const double tempo = medirMilissegundos([&] { medidas = medirEstrategias(versoes); });
            std::printf("%-12s %7d | %10llu %10llu %10llu | %10llu %10llu %10llu | %7.0f ms\n",
                        ramificado ? "ramificado" : "linear", linhas,
                        static_cast<unsigned long long>(medidas.copiasCompletas.semHuffman),
                        static_cast<unsigned long long>(medidas.cadeia.semHuffman),
                        static_cast<unsigned long long>(medidas.agm.semHuffman),
                        static_cast<unsigned long long>(medidas.copiasCompletas.comHuffman),
                        static_cast<unsigned long long>(medidas.cadeia.comHuffman),
                        static_cast<unsigned long long>(medidas.agm.comHuffman), tempo);
        }
    }
    std::printf("\n   \"+H\" = com Huffman (um objeto so e comprimido se ficar menor).\n");
    std::printf("   TEMPO AGM inclui os v(v-1)/2 = %d deltas do grafo completo.\n",
                versoesPorHistorico * (versoesPorHistorico - 1) / 2);
}
}
int main() {
    std::printf("Benchmark do hist (dados sinteticos, semente fixa)\n\n");
    benchmarkDiffs();
    benchmarkArmazenamento();
    return 0;
}
