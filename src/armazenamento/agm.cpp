#include "armazenamento/agm.h"
#include <algorithm>
#include <queue>
#include <utility>
UnionFind::UnionFind(int quantidade)
    : pai_(static_cast<size_t>(quantidade)), tamanho_(static_cast<size_t>(quantidade), 1) {
    for (int i = 0; i < quantidade; ++i) pai_[static_cast<size_t>(i)] = i;
}
int UnionFind::encontrar(int x) {
    int raiz = x;
    while (pai_[static_cast<size_t>(raiz)] != raiz) raiz = pai_[static_cast<size_t>(raiz)];
    while (pai_[static_cast<size_t>(x)] != raiz) {
        const int proximo = pai_[static_cast<size_t>(x)];
        pai_[static_cast<size_t>(x)] = raiz;
        x = proximo;
    }
    return raiz;
}
bool UnionFind::unir(int x, int y) {
    int raizX = encontrar(x);
    int raizY = encontrar(y);
    if (raizX == raizY) return false;
    if (tamanho_[static_cast<size_t>(raizX)] < tamanho_[static_cast<size_t>(raizY)]) {
        std::swap(raizX, raizY);
    }
    pai_[static_cast<size_t>(raizY)] = raizX;
    tamanho_[static_cast<size_t>(raizX)] += tamanho_[static_cast<size_t>(raizY)];
    return true;
}
std::vector<Aresta> kruskal(int numeroNos, std::vector<Aresta> arestas, long long* custoTotal) {
    std::sort(arestas.begin(), arestas.end(), [](const Aresta& a, const Aresta& b) {
        if (a.peso != b.peso) return a.peso < b.peso;
        if (a.u != b.u) return a.u < b.u;
        return a.v < b.v;
    });
    UnionFind conjuntos(numeroNos);
    std::vector<Aresta> arvore;
    long long custo = 0;
    for (const Aresta& aresta : arestas) {
        if (static_cast<int>(arvore.size()) == numeroNos - 1) break;
        if (conjuntos.unir(aresta.u, aresta.v)) {
            arvore.push_back(aresta);
            custo += aresta.peso;
        }
    }
    if (custoTotal != nullptr) *custoTotal = custo;
    return arvore;
}
std::vector<int> enraizarArvore(int numeroNos, const std::vector<Aresta>& arvore, int raiz) {
    std::vector<std::vector<int>> vizinhos(static_cast<size_t>(numeroNos));
    for (const Aresta& aresta : arvore) {
        vizinhos[static_cast<size_t>(aresta.u)].push_back(aresta.v);
        vizinhos[static_cast<size_t>(aresta.v)].push_back(aresta.u);
    }
    std::vector<int> pai(static_cast<size_t>(numeroNos), -1);
    std::vector<bool> visitado(static_cast<size_t>(numeroNos), false);
    if (raiz < 0 || raiz >= numeroNos) return pai;
    std::queue<int> fila;
    fila.push(raiz);
    visitado[static_cast<size_t>(raiz)] = true;
    while (!fila.empty()) {
        const int atual = fila.front();
        fila.pop();
        for (int vizinho : vizinhos[static_cast<size_t>(atual)]) {
            if (!visitado[static_cast<size_t>(vizinho)]) {
                visitado[static_cast<size_t>(vizinho)] = true;
                pai[static_cast<size_t>(vizinho)] = atual;
                fila.push(vizinho);
            }
        }
    }
    return pai;
}
