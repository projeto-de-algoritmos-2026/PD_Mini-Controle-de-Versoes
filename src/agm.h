#pragma once

#include <vector>
struct Aresta {
    int u;
    int v;
    long long peso;
};
class UnionFind {
public:
    explicit UnionFind(int quantidade);
    int encontrar(int x);
    bool unir(int x, int y);
private:
    std::vector<int> pai_;
    std::vector<int> tamanho_;
};
std::vector<Aresta> kruskal(int numeroNos, std::vector<Aresta> arestas,
                            long long* custoTotal = nullptr);
std::vector<int> enraizarArvore(int numeroNos, const std::vector<Aresta>& arvore, int raiz);
