#include "diff/diff_patience.h"
#include "diff/diff_lcs.h"
std::vector<int> maiorSubsequenciaCrescente(const std::vector<int>& valores) {
    const int n = static_cast<int>(valores.size());
    std::vector<int> topos;
    std::vector<int> predecessor(static_cast<size_t>(n), -1);
    for (int i = 0; i < n; ++i) {
        const int valor = valores[static_cast<size_t>(i)];
        int esquerda = 0;
        int direita = static_cast<int>(topos.size());
        while (esquerda < direita) {
            const int meio = esquerda + (direita - esquerda) / 2;
            if (valores[static_cast<size_t>(topos[static_cast<size_t>(meio)])] < valor) {
                esquerda = meio + 1;
            } else {
                direita = meio;
            }
        }
        if (esquerda > 0) {
            predecessor[static_cast<size_t>(i)] = topos[static_cast<size_t>(esquerda - 1)];
        }
        if (esquerda == static_cast<int>(topos.size())) {
            topos.push_back(i);
        } else {
            topos[static_cast<size_t>(esquerda)] = i;
        }
    }
    std::vector<int> indices(topos.size());
    int atual = topos.empty() ? -1 : topos.back();
    for (size_t k = topos.size(); k > 0; --k) {
        indices[k - 1] = atual;
        atual = predecessor[static_cast<size_t>(atual)];
    }
    return indices;
}
Roteiro diffPatience(const std::vector<std::string>& a, const std::vector<std::string>& b) {
    SequenciasInternadas seq = internarLinhas(a, b);
    Roteiro roteiro;
    roteiro.reserve(a.size() + b.size());
    int inicioA = 0;
    int fimA = static_cast<int>(seq.a.size());
    int inicioB = 0;
    int fimB = static_cast<int>(seq.b.size());
    while (inicioA < fimA && inicioB < fimB &&
           seq.a[static_cast<size_t>(inicioA)] == seq.b[static_cast<size_t>(inicioB)]) {
        roteiro.push_back({'=', inicioA, inicioB});
        ++inicioA;
        ++inicioB;
    }
    int sufixo = 0;
    while (fimA - sufixo > inicioA && fimB - sufixo > inicioB &&
           seq.a[static_cast<size_t>(fimA - 1 - sufixo)] ==
               seq.b[static_cast<size_t>(fimB - 1 - sufixo)]) {
        ++sufixo;
    }
    const int limiteA = fimA - sufixo;
    const int limiteB = fimB - sufixo;
    const size_t totalIds = static_cast<size_t>(seq.totalIds);
    std::vector<int> ocorrenciasA(totalIds, 0);
    std::vector<int> ocorrenciasB(totalIds, 0);
    std::vector<int> posicaoEmB(totalIds, -1);
    for (int i = inicioA; i < limiteA; ++i) {
        ++ocorrenciasA[static_cast<size_t>(seq.a[static_cast<size_t>(i)])];
    }
    for (int j = inicioB; j < limiteB; ++j) {
        const size_t id = static_cast<size_t>(seq.b[static_cast<size_t>(j)]);
        ++ocorrenciasB[id];
        posicaoEmB[id] = j;
    }
    std::vector<int> candidatasA;
    std::vector<int> candidatasB;
    for (int i = inicioA; i < limiteA; ++i) {
        const size_t id = static_cast<size_t>(seq.a[static_cast<size_t>(i)]);
        if (ocorrenciasA[id] == 1 && ocorrenciasB[id] == 1) {
            candidatasA.push_back(i);
            candidatasB.push_back(posicaoEmB[id]);
        }
    }
    const std::vector<int> ancoras = maiorSubsequenciaCrescente(candidatasB);
    int cursorA = inicioA;
    int cursorB = inicioB;
    for (int indice : ancoras) {
        const int ancoraA = candidatasA[static_cast<size_t>(indice)];
        const int ancoraB = candidatasB[static_cast<size_t>(indice)];
        lcsEmIntervalo(seq.a, cursorA, ancoraA, seq.b, cursorB, ancoraB, roteiro);
        roteiro.push_back({'=', ancoraA, ancoraB});
        cursorA = ancoraA + 1;
        cursorB = ancoraB + 1;
    }
    lcsEmIntervalo(seq.a, cursorA, limiteA, seq.b, cursorB, limiteB, roteiro);
    for (int k = 0; k < sufixo; ++k) {
        roteiro.push_back({'=', limiteA + k, limiteB + k});
    }
    normalizarRoteiro(roteiro);
    return roteiro;
}
