#include <exception>
#include <iostream>
#include <random>
#include <string>
#include <vector>
#include "agm.h"
#include "alinhamento.h"
#include "huffman.h"
#include "texto.h"
static int totalVerificacoes = 0;
static int totalFalhas = 0;
#define VERIFICAR(condicao) \
    do { \
        ++totalVerificacoes; \
        if (!(condicao)) { \
            ++totalFalhas; \
            std::cerr << "    FALHOU: " #condicao " (linha " << __LINE__ << ")\n"; \
        } \
    } while (0)
#define VERIFICAR_ERRO(expressao) \
    do { \
        ++totalVerificacoes; \
        bool lancou = false; \
        try { \
            expressao; \
        } catch (const ErroHist&) { \
            lancou = true; \
        } \
        if (!lancou) { \
            ++totalFalhas; \
            std::cerr << "    FALHOU: deveria lançar ErroHist: " #expressao " (linha " \
                      << __LINE__ << ")\n"; \
        } \
    } while (0)
static void executar(const char* nome, void (*teste)()) {
    const int falhasAntes = totalFalhas;
    try {
        teste();
    } catch (const std::exception& erro) {
        ++totalFalhas;
        std::cerr << "    EXCEÇÃO inesperada: " << erro.what() << "\n";
    }
    std::cout << (totalFalhas == falhasAntes ? "[ ok ] " : "[FALHA] ") << nome << "\n";
}
static std::mt19937 gerador(12345);
static int sortear(int minimo, int maximo) {
    return std::uniform_int_distribution<int>(minimo, maximo)(gerador);
}
static std::string bytesAleatorios(size_t tamanho, int alfabeto) {
    std::string dados;
    for (size_t i = 0; i < tamanho; ++i) dados.push_back(static_cast<char>(sortear(0, alfabeto - 1)));
    return dados;
}
static void testeTextoIdaEVolta() {
    const std::vector<std::string> casos = {
        "", "\n", "\n\n", "a", "a\n", "a\nb", "a\nb\n", "\na\n\n\nb\n", "  \n\t\n", "sem quebra final",
        "=igual\n+mais\n-menos\n"};
    for (const std::string& caso : casos) {
        VERIFICAR(juntarLinhas(dividirEmLinhas(caso)) == caso);
    }
    VERIFICAR(dividirEmLinhas("").linhas.empty());
    VERIFICAR(!dividirEmLinhas("").quebraFinal);
    VERIFICAR(dividirEmLinhas("\n").linhas.size() == 1);
    VERIFICAR(dividirEmLinhas("\n").quebraFinal);
    VERIFICAR(dividirEmLinhas("a\n\nb").linhas.size() == 3);
    VERIFICAR(dividirEmLinhas("a\n\nb").linhas[1].empty());
}
static void testeNormalizacaoCrlf() {
    VERIFICAR(normalizarQuebras("a\r\nb\r\n") == "a\nb\n");
    VERIFICAR(normalizarQuebras("a\r\n\r\nb") == "a\n\nb");
    VERIFICAR(normalizarQuebras("a\rb") == "a\rb");
    VERIFICAR(normalizarQuebras("") == "");
    VERIFICAR(normalizarQuebras("\r\n") == "\n");
    VERIFICAR(normalizarQuebras("misto\r\nlf\n") == "misto\nlf\n");
}
static void testeAnalisarInteiro() {
    int valor = 0;
    VERIFICAR(analisarInteiro("12", valor) && valor == 12);
    VERIFICAR(analisarInteiro("-1", valor) && valor == -1);
    VERIFICAR(!analisarInteiro("", valor));
    VERIFICAR(!analisarInteiro("abc", valor));
    VERIFICAR(!analisarInteiro("3x", valor));
    VERIFICAR(!analisarInteiro("99999999999999999999", valor));
}
static void testeAlinhamento() {
    VERIFICAR(distanciaEdicao("kitten", "sitting") == 3);
    VERIFICAR(distanciaEdicao("sunday", "saturday") == 3);
    VERIFICAR(distanciaEdicao("", "") == 0);
    VERIFICAR(distanciaEdicao("", "abc") == 3);
    VERIFICAR(distanciaEdicao("abc", "") == 3);
    VERIFICAR(distanciaEdicao("abc", "abc") == 0);
    VERIFICAR(distanciaEdicao("flaw", "lawn") == 2);
    VERIFICAR(distanciaEdicao("ação", "acao") == 2);
    VERIFICAR(dividirUtf8("ação").size() == 4);
    const std::vector<std::string> a = dividirUtf8("kitten");
    const std::vector<std::string> b = dividirUtf8("sitting");
    const Alinhamento alinhamento = alinharSequencias(a, b);
    std::string refeitoA;
    std::string refeitoB;
    int custo = 0;
    for (const PassoAlinhamento& passo : alinhamento.passos) {
        if (passo.tipo != '+') refeitoA += a[static_cast<size_t>(passo.indiceA)];
        if (passo.tipo != '-') refeitoB += b[static_cast<size_t>(passo.indiceB)];
        if (passo.tipo != '=') ++custo;
    }
    VERIFICAR(refeitoA == "kitten");
    VERIFICAR(refeitoB == "sitting");
    VERIFICAR(custo == 3);
    VERIFICAR(alinhamento.pontuacao == -3);
    Pontuacao pontuacao;
    pontuacao.acerto = 1;
    pontuacao.erro = -1;
    pontuacao.lacuna = -2;
    VERIFICAR(alinharSequencias(dividirUtf8("GATTACA"), dividirUtf8("GATTACA"), pontuacao).pontuacao == 7);
    VERIFICAR(alinharSequencias(dividirUtf8("AB"), dividirUtf8("A"), pontuacao).pontuacao == -1);
}
static void verificarIdaEVoltaHuffman(const std::string& dados) {
    const std::string comprimido = comprimirHuffman(dados);
    VERIFICAR(descomprimirHuffman(comprimido) == dados);
}
static void testeHuffman() {
    verificarIdaEVoltaHuffman("");
    verificarIdaEVoltaHuffman("a");
    verificarIdaEVoltaHuffman(std::string(1000, 'x'));
    verificarIdaEVoltaHuffman(std::string(7, '\0'));
    verificarIdaEVoltaHuffman("ab");
    verificarIdaEVoltaHuffman("abracadabra");
    verificarIdaEVoltaHuffman("linha 1\nlinha 2\n\n   \n");
    std::string todosOsBytes;
    for (int valor = 0; valor < 256; ++valor) todosOsBytes.push_back(static_cast<char>(valor));
    verificarIdaEVoltaHuffman(todosOsBytes);
    for (int rodada = 0; rodada < 60; ++rodada) {
        verificarIdaEVoltaHuffman(bytesAleatorios(static_cast<size_t>(sortear(0, 3000)),
                                                  sortear(1, 256)));
    }
    std::string fibonacci;
    size_t anterior = 1;
    size_t atual = 1;
    for (int simbolo = 0; simbolo < 20; ++simbolo) {
        fibonacci += std::string(atual, static_cast<char>('a' + simbolo));
        const size_t proximo = anterior + atual;
        anterior = atual;
        atual = proximo;
    }
    verificarIdaEVoltaHuffman(fibonacci);
    const std::string texto = bytesAleatorios(20000, 4);
    const std::string comprimido = comprimirHuffman(texto);
    VERIFICAR(comprimido.size() < texto.size());
    VERIFICAR(taxaCompressao(texto.size(), comprimido.size()) > 0.5);
    VERIFICAR(comprimido.size() <= TAMANHO_CABECALHO_HUFFMAN + 20000 / 4 + 600);
    VERIFICAR_ERRO(descomprimirHuffman("isto não é huffman"));
    VERIFICAR_ERRO(descomprimirHuffman(comprimido.substr(0, comprimido.size() - 10)));
    VERIFICAR(taxaCompressao(0, 0) == 0.0);
}
static void testeUnionFind() {
    UnionFind conjuntos(6);
    VERIFICAR(conjuntos.encontrar(0) != conjuntos.encontrar(1));
    VERIFICAR(conjuntos.unir(0, 1));
    VERIFICAR(conjuntos.unir(2, 3));
    VERIFICAR(!conjuntos.unir(1, 0));
    VERIFICAR(conjuntos.encontrar(0) == conjuntos.encontrar(1));
    VERIFICAR(conjuntos.encontrar(1) != conjuntos.encontrar(2));
    VERIFICAR(conjuntos.unir(1, 3));
    VERIFICAR(conjuntos.encontrar(0) == conjuntos.encontrar(2));
    VERIFICAR(conjuntos.encontrar(4) != conjuntos.encontrar(5));
}
static void testeKruskal() {
    const std::vector<Aresta> arestas = {
        {0, 1, 7}, {0, 3, 5}, {1, 2, 8}, {1, 3, 9}, {1, 4, 7}, {2, 4, 5},
        {3, 4, 15}, {3, 5, 6}, {4, 5, 8}, {4, 6, 9}, {5, 6, 11}};
    long long custo = 0;
    const std::vector<Aresta> arvore = kruskal(7, arestas, &custo);
    VERIFICAR(arvore.size() == 6);
    VERIFICAR(custo == 39);
    const std::vector<int> pai = enraizarArvore(7, arvore, 0);
    VERIFICAR(pai[0] == -1);
    int comPai = 0;
    for (int no = 1; no < 7; ++no) {
        if (pai[static_cast<size_t>(no)] >= 0) ++comPai;
    }
    VERIFICAR(comPai == 6);
    VERIFICAR(kruskal(1, {}, &custo).empty() && custo == 0);
    VERIFICAR(kruskal(0, {}, &custo).empty());
    for (int rodada = 0; rodada < 50; ++rodada) {
        const int n = sortear(2, 8);
        std::vector<std::vector<long long>> peso(static_cast<size_t>(n),
                                                 std::vector<long long>(static_cast<size_t>(n), 0));
        std::vector<Aresta> todas;
        for (int i = 0; i < n; ++i) {
            for (int j = i + 1; j < n; ++j) {
                const long long p = sortear(1, 50);
                peso[static_cast<size_t>(i)][static_cast<size_t>(j)] = p;
                peso[static_cast<size_t>(j)][static_cast<size_t>(i)] = p;
                todas.push_back({i, j, p});
            }
        }
        std::vector<bool> dentro(static_cast<size_t>(n), false);
        std::vector<long long> menor(static_cast<size_t>(n), 1000000);
        menor[0] = 0;
        long long custoPrim = 0;
        for (int passo = 0; passo < n; ++passo) {
            int escolhido = -1;
            for (int v = 0; v < n; ++v) {
                if (!dentro[static_cast<size_t>(v)] &&
                    (escolhido < 0 || menor[static_cast<size_t>(v)] < menor[static_cast<size_t>(escolhido)])) {
                    escolhido = v;
                }
            }
            dentro[static_cast<size_t>(escolhido)] = true;
            custoPrim += menor[static_cast<size_t>(escolhido)];
            for (int v = 0; v < n; ++v) {
                if (!dentro[static_cast<size_t>(v)] &&
                    peso[static_cast<size_t>(escolhido)][static_cast<size_t>(v)] < menor[static_cast<size_t>(v)]) {
                    menor[static_cast<size_t>(v)] = peso[static_cast<size_t>(escolhido)][static_cast<size_t>(v)];
                }
            }
        }
        long long custoKruskal = 0;
        kruskal(n, todas, &custoKruskal);
        VERIFICAR(custoKruskal == custoPrim);
    }
}
int main() {
    std::cout << "Testes do hist\n";
    executar("texto: dividir e juntar linhas (ida e volta)", testeTextoIdaEVolta);
    executar("texto: normalização de \\r\\n", testeNormalizacaoCrlf);
    executar("texto: conversão de números de versão", testeAnalisarInteiro);
    executar("alinhamento: distância de edição e backtracking", testeAlinhamento);
    executar("Huffman: descompressão devolve os bytes originais", testeHuffman);
    executar("Union-Find: união e busca", testeUnionFind);
    executar("Kruskal: custo confere com Prim", testeKruskal);
    std::cout << "\n" << totalVerificacoes << " verificações, " << totalFalhas << " falha(s).\n";
    return totalFalhas == 0 ? 0 : 1;
}
