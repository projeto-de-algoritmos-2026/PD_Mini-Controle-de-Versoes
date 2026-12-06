#include "armazenamento/agm.h"
#include <gtest/gtest.h>
#include <algorithm>
#include <string>
#include <vector>
#include "auxiliares.h"

TEST(UnionFind, ElementosComecamSeparados) {
    UnionFind conjuntos(6);
    for (int i = 0; i < 6; ++i) EXPECT_EQ(conjuntos.encontrar(i), i);
}

TEST(UnionFind, UnirJuntaConjuntosETransitivamente) {
    UnionFind conjuntos(6);
    EXPECT_TRUE(conjuntos.unir(0, 1));
    EXPECT_TRUE(conjuntos.unir(2, 3));
    EXPECT_EQ(conjuntos.encontrar(0), conjuntos.encontrar(1));
    EXPECT_NE(conjuntos.encontrar(1), conjuntos.encontrar(2));
    EXPECT_TRUE(conjuntos.unir(1, 3));
    EXPECT_EQ(conjuntos.encontrar(0), conjuntos.encontrar(2));
    EXPECT_NE(conjuntos.encontrar(4), conjuntos.encontrar(5));
}

TEST(UnionFind, UnirMesmoConjuntoRetornaFalso) {
    UnionFind conjuntos(3);
    ASSERT_TRUE(conjuntos.unir(0, 1));
    EXPECT_FALSE(conjuntos.unir(1, 0));
    EXPECT_FALSE(conjuntos.unir(2, 2));
}

static const std::vector<Aresta> GRAFO = {
    {0, 1, 7}, {0, 3, 5}, {1, 2, 8}, {1, 3, 9}, {1, 4, 7}, {2, 4, 5},
    {3, 4, 15}, {3, 5, 6}, {4, 5, 8}, {4, 6, 9}, {5, 6, 11}};

TEST(Kruskal, GrafoConhecido) {
    long long custo = 0;
    EXPECT_EQ(kruskal(7, GRAFO, &custo).size(), 6u);
    EXPECT_EQ(custo, 39);
}

TEST(Kruskal, CustoEOpcional) { EXPECT_EQ(kruskal(7, GRAFO).size(), 6u); }

TEST(Kruskal, GrafosSemArestas) {
    long long custo = -1;
    EXPECT_TRUE(kruskal(1, {}, &custo).empty());
    EXPECT_EQ(custo, 0);
    custo = -1;
    EXPECT_TRUE(kruskal(0, {}, &custo).empty());
    EXPECT_EQ(custo, 0);
}

TEST(Kruskal, GrafoDesconexoGeraFloresta) {
    long long custo = 0;
    EXPECT_EQ(kruskal(4, {{0, 1, 2}, {2, 3, 3}}, &custo).size(), 2u);
    EXPECT_EQ(custo, 5);
}

TEST(Kruskal, EscolheAMenorEntreArestasParalelas) {
    const std::vector<Aresta> arvore = kruskal(2, {{0, 1, 9}, {0, 1, 4}});
    ASSERT_EQ(arvore.size(), 1u);
    EXPECT_EQ(arvore[0].peso, 4);
}

TEST(Kruskal, EmpateDePesoEResolvidoPelosIndices) {
    const std::vector<Aresta> arvore = kruskal(3, {{1, 2, 1}, {0, 2, 1}, {0, 1, 1}});
    ASSERT_EQ(arvore.size(), 2u);
    EXPECT_EQ(arvore[0].v, 1);
    EXPECT_EQ(arvore[1].u, 0);
    EXPECT_EQ(arvore[1].v, 2);
}

TEST(EnraizarArvore, GrafoConhecido) {
    const std::vector<int> pai = enraizarArvore(7, kruskal(7, GRAFO), 0);
    EXPECT_EQ(pai[0], -1);
    EXPECT_EQ(std::count(pai.begin(), pai.end(), -1), 1);
}

TEST(EnraizarArvore, PaisSeguemARaizEscolhida) {
    const std::vector<Aresta> caminho = {{0, 1, 1}, {1, 2, 1}};
    EXPECT_EQ(enraizarArvore(3, caminho, 0), (std::vector<int>{-1, 0, 1}));
    EXPECT_EQ(enraizarArvore(3, caminho, 1), (std::vector<int>{1, -1, 1}));
    EXPECT_EQ(enraizarArvore(3, caminho, 2), (std::vector<int>{1, 2, -1}));
}

TEST(EnraizarArvore, RaizInvalidaDeixaTodosSemPai) {
    const std::vector<Aresta> caminho = {{0, 1, 1}};
    EXPECT_EQ(enraizarArvore(2, caminho, -1), (std::vector<int>{-1, -1}));
    EXPECT_EQ(enraizarArvore(2, caminho, 2), (std::vector<int>{-1, -1}));
}

static long long custoPrim(const std::vector<std::vector<long long>>& peso) {
    const size_t n = peso.size();
    std::vector<bool> dentro(n, false);
    std::vector<long long> menor(n, 1000000);
    menor[0] = 0;
    long long custo = 0;
    for (size_t passo = 0; passo < n; ++passo) {
        size_t escolhido = n;
        for (size_t v = 0; v < n; ++v) {
            if (!dentro[v] && (escolhido == n || menor[v] < menor[escolhido])) escolhido = v;
        }
        dentro[escolhido] = true;
        custo += menor[escolhido];
        for (size_t v = 0; v < n; ++v) {
            if (!dentro[v]) menor[v] = std::min(menor[v], peso[escolhido][v]);
        }
    }
    return custo;
}

TEST(Kruskal, CustoConfereComPrim) {
    Sorteador s;
    for (int rodada = 0; rodada < 50; ++rodada) {
        SCOPED_TRACE("rodada " + std::to_string(rodada));
        const int n = s.sortear(2, 8);
        const size_t tamanho = static_cast<size_t>(n);
        std::vector<std::vector<long long>> peso(tamanho, std::vector<long long>(tamanho, 0));
        std::vector<Aresta> arestas;
        for (int i = 0; i < n; ++i) {
            for (int j = i + 1; j < n; ++j) {
                const long long p = s.sortear(1, 50);
                peso[static_cast<size_t>(i)][static_cast<size_t>(j)] = p;
                peso[static_cast<size_t>(j)][static_cast<size_t>(i)] = p;
                arestas.push_back({i, j, p});
            }
        }
        long long custo = 0;
        EXPECT_EQ(kruskal(n, arestas, &custo).size(), tamanho - 1);
        EXPECT_EQ(custo, custoPrim(peso));
    }
}
