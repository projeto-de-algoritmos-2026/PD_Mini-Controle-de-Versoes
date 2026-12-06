#include "armazenamento/estrategias.h"
#include "armazenamento/agm.h"
#include "armazenamento/delta.h"
#include "armazenamento/huffman.h"
std::vector<int> planoCadeia(int quantidade) {
    std::vector<int> base(static_cast<size_t>(quantidade > 0 ? quantidade : 0));
    for (int i = 0; i < quantidade; ++i) base[static_cast<size_t>(i)] = i - 1;
    return base;
}
ResultadoAgm planejarAgm(const std::vector<Texto>& versoes) {
    ResultadoAgm resultado;
    const int quantidade = static_cast<int>(versoes.size());
    if (quantidade == 0) return resultado;
    std::vector<Aresta> arestas;
    arestas.reserve(static_cast<size_t>(quantidade) * static_cast<size_t>(quantidade - 1) / 2);
    for (int i = 0; i < quantidade; ++i) {
        for (int j = i + 1; j < quantidade; ++j) {
            const std::string delta = gerarDelta(versoes[static_cast<size_t>(i)],
                                                 versoes[static_cast<size_t>(j)]);
            const long long peso = static_cast<long long>(delta.size());
            arestas.push_back({i, j, peso});
            ++resultado.deltasCalculados;
            if (j == i + 1) resultado.custoCadeia += peso;
        }
    }
    const std::vector<Aresta> arvore = kruskal(quantidade, arestas, &resultado.custoAgm);
    resultado.base = enraizarArvore(quantidade, arvore, 0);
    return resultado;
}
uint64_t tamanhoComHuffman(const std::string& bruto) {
    const std::string comprimido = comprimirHuffman(bruto);
    return comprimido.size() < bruto.size() ? comprimido.size() : bruto.size();
}
TamanhoPlano medirPlano(const std::vector<Texto>& versoes, const std::vector<int>& base) {
    TamanhoPlano tamanho;
    for (size_t i = 0; i < versoes.size(); ++i) {
        const std::string bruto =
            (base[i] < 0) ? juntarLinhas(versoes[i])
                          : gerarDelta(versoes[static_cast<size_t>(base[i])], versoes[i]);
        tamanho.semHuffman += bruto.size();
        tamanho.comHuffman += tamanhoComHuffman(bruto);
    }
    return tamanho;
}
TamanhoPlano medirCopiasCompletas(const std::vector<Texto>& versoes) {
    TamanhoPlano tamanho;
    for (const Texto& versao : versoes) {
        const std::string bruto = juntarLinhas(versao);
        tamanho.semHuffman += bruto.size();
        tamanho.comHuffman += tamanhoComHuffman(bruto);
    }
    return tamanho;
}
MedidasEstrategias medirEstrategias(const std::vector<Texto>& versoes) {
    MedidasEstrategias medidas;
    medidas.copiasCompletas = medirCopiasCompletas(versoes);
    medidas.cadeia = medirPlano(versoes, planoCadeia(static_cast<int>(versoes.size())));
    medidas.detalhesAgm = planejarAgm(versoes);
    medidas.agm = medirPlano(versoes, medidas.detalhesAgm.base);
    return medidas;
}
