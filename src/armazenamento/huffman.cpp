#include "armazenamento/huffman.h"
#include <array>
#include <cstdint>
#include <utility>
#include <vector>
#include "util/texto.h"
namespace {
struct NoHuffman {
    uint64_t frequencia;
    int simbolo;
    int esquerda;
    int direita;
};
class FilaMinima {
public:
    explicit FilaMinima(const std::vector<NoHuffman>& nos) : nos_(nos) {}
    bool vazia() const { return heap_.empty(); }
    size_t tamanho() const { return heap_.size(); }
    void inserir(int indiceNo) {
        heap_.push_back(indiceNo);
        subir(heap_.size() - 1);
    }
    int extrairMinimo() {
        const int minimo = heap_.front();
        heap_.front() = heap_.back();
        heap_.pop_back();
        if (!heap_.empty()) descer(0);
        return minimo;
    }
private:
    bool menor(int x, int y) const {
        const NoHuffman& a = nos_[static_cast<size_t>(x)];
        const NoHuffman& b = nos_[static_cast<size_t>(y)];
        if (a.frequencia != b.frequencia) return a.frequencia < b.frequencia;
        return x < y;
    }
    void subir(size_t posicao) {
        while (posicao > 0) {
            const size_t pai = (posicao - 1) / 2;
            if (!menor(heap_[posicao], heap_[pai])) break;
            std::swap(heap_[posicao], heap_[pai]);
            posicao = pai;
        }
    }
    void descer(size_t posicao) {
        while (true) {
            const size_t esquerda = 2 * posicao + 1;
            const size_t direita = 2 * posicao + 2;
            size_t menorPosicao = posicao;
            if (esquerda < heap_.size() && menor(heap_[esquerda], heap_[menorPosicao])) {
                menorPosicao = esquerda;
            }
            if (direita < heap_.size() && menor(heap_[direita], heap_[menorPosicao])) {
                menorPosicao = direita;
            }
            if (menorPosicao == posicao) break;
            std::swap(heap_[posicao], heap_[menorPosicao]);
            posicao = menorPosicao;
        }
    }
    const std::vector<NoHuffman>& nos_;
    std::vector<int> heap_;
};
int construirArvore(const std::array<uint32_t, 256>& frequencias, std::vector<NoHuffman>& nos) {
    nos.clear();
    nos.reserve(511);
    for (int simbolo = 0; simbolo < 256; ++simbolo) {
        if (frequencias[static_cast<size_t>(simbolo)] > 0) {
            nos.push_back({frequencias[static_cast<size_t>(simbolo)], simbolo, -1, -1});
        }
    }
    if (nos.empty()) return -1;
    FilaMinima fila(nos);
    const int folhas = static_cast<int>(nos.size());
    for (int i = 0; i < folhas; ++i) fila.inserir(i);
    while (fila.tamanho() > 1) {
        const int primeiro = fila.extrairMinimo();
        const int segundo = fila.extrairMinimo();
        const uint64_t soma = nos[static_cast<size_t>(primeiro)].frequencia +
                              nos[static_cast<size_t>(segundo)].frequencia;
        nos.push_back({soma, -1, primeiro, segundo});
        fila.inserir(static_cast<int>(nos.size()) - 1);
    }
    return fila.extrairMinimo();
}
void gerarCodigos(const std::vector<NoHuffman>& nos, int raiz,
                  std::array<std::string, 256>& codigos) {
    if (raiz < 0) return;
    if (nos[static_cast<size_t>(raiz)].simbolo >= 0) {
        codigos[static_cast<size_t>(nos[static_cast<size_t>(raiz)].simbolo)] = "0";
        return;
    }
    std::vector<std::pair<int, std::string>> pilha;
    pilha.push_back({raiz, ""});
    while (!pilha.empty()) {
        const std::pair<int, std::string> topo = pilha.back();
        pilha.pop_back();
        const NoHuffman& no = nos[static_cast<size_t>(topo.first)];
        if (no.simbolo >= 0) {
            codigos[static_cast<size_t>(no.simbolo)] = topo.second;
        } else {
            pilha.push_back({no.esquerda, topo.second + '0'});
            pilha.push_back({no.direita, topo.second + '1'});
        }
    }
}
void escreverInteiro(std::string& saida, uint64_t valor, int bytes) {
    for (int i = 0; i < bytes; ++i) {
        saida.push_back(static_cast<char>((valor >> (8 * i)) & 0xFF));
    }
}
uint64_t lerInteiro(const std::string& dados, size_t posicao, int bytes) {
    uint64_t valor = 0;
    for (int i = 0; i < bytes; ++i) {
        valor |= static_cast<uint64_t>(static_cast<unsigned char>(dados[posicao + static_cast<size_t>(i)]))
                 << (8 * i);
    }
    return valor;
}
}
std::string comprimirHuffman(const std::string& dados) {
    if (dados.size() > 0xFFFFFFFFULL) {
        throw ErroHist("dados grandes demais para o formato Huffman (limite de 4 GB)");
    }
    std::array<uint32_t, 256> frequencias{};
    for (unsigned char byte : dados) ++frequencias[byte];
    std::vector<NoHuffman> nos;
    const int raiz = construirArvore(frequencias, nos);
    std::array<std::string, 256> codigos;
    gerarCodigos(nos, raiz, codigos);
    uint64_t totalBits = 0;
    for (size_t simbolo = 0; simbolo < 256; ++simbolo) {
        totalBits += static_cast<uint64_t>(frequencias[simbolo]) * codigos[simbolo].size();
    }
    std::string saida;
    saida.reserve(TAMANHO_CABECALHO_HUFFMAN + static_cast<size_t>((totalBits + 7) / 8));
    saida += "HUF1";
    for (size_t simbolo = 0; simbolo < 256; ++simbolo) escreverInteiro(saida, frequencias[simbolo], 4);
    escreverInteiro(saida, totalBits, 8);
    unsigned char acumulador = 0;
    int bitsNoAcumulador = 0;
    for (unsigned char byte : dados) {
        for (char bit : codigos[byte]) {
            acumulador = static_cast<unsigned char>((acumulador << 1) | (bit == '1' ? 1 : 0));
            if (++bitsNoAcumulador == 8) {
                saida.push_back(static_cast<char>(acumulador));
                acumulador = 0;
                bitsNoAcumulador = 0;
            }
        }
    }
    if (bitsNoAcumulador > 0) {
        acumulador = static_cast<unsigned char>(acumulador << (8 - bitsNoAcumulador));
        saida.push_back(static_cast<char>(acumulador));
    }
    return saida;
}
std::string descomprimirHuffman(const std::string& comprimido) {
    if (comprimido.size() < TAMANHO_CABECALHO_HUFFMAN || comprimido.compare(0, 4, "HUF1") != 0) {
        throw ErroHist("dados comprimidos inválidos (cabeçalho Huffman ausente)");
    }
    std::array<uint32_t, 256> frequencias{};
    uint64_t totalSimbolos = 0;
    for (size_t simbolo = 0; simbolo < 256; ++simbolo) {
        frequencias[simbolo] = static_cast<uint32_t>(lerInteiro(comprimido, 4 + simbolo * 4, 4));
        totalSimbolos += frequencias[simbolo];
    }
    const uint64_t totalBits = lerInteiro(comprimido, 4 + 256 * 4, 8);
    const size_t inicioDados = TAMANHO_CABECALHO_HUFFMAN;
    if (static_cast<uint64_t>(comprimido.size() - inicioDados) < (totalBits + 7) / 8) {
        throw ErroHist("dados comprimidos truncados");
    }
    std::vector<NoHuffman> nos;
    const int raiz = construirArvore(frequencias, nos);
    std::string saida;
    if (raiz < 0) {
        if (totalBits != 0) throw ErroHist("dados comprimidos corrompidos");
        return saida;
    }
    saida.reserve(static_cast<size_t>(totalSimbolos));
    if (nos[static_cast<size_t>(raiz)].simbolo >= 0) {
        if (totalBits != totalSimbolos) throw ErroHist("dados comprimidos corrompidos");
        saida.assign(static_cast<size_t>(totalSimbolos),
                     static_cast<char>(nos[static_cast<size_t>(raiz)].simbolo));
        return saida;
    }
    int atual = raiz;
    for (uint64_t bit = 0; bit < totalBits; ++bit) {
        const unsigned char byte =
            static_cast<unsigned char>(comprimido[inicioDados + static_cast<size_t>(bit / 8)]);
        const bool um = ((byte >> (7 - static_cast<int>(bit % 8))) & 1) != 0;
        const NoHuffman& no = nos[static_cast<size_t>(atual)];
        atual = um ? no.direita : no.esquerda;
        if (nos[static_cast<size_t>(atual)].simbolo >= 0) {
            saida.push_back(static_cast<char>(nos[static_cast<size_t>(atual)].simbolo));
            atual = raiz;
        }
    }
    if (atual != raiz || saida.size() != totalSimbolos) {
        throw ErroHist("dados comprimidos corrompidos");
    }
    return saida;
}
double taxaCompressao(size_t tamanhoOriginal, size_t tamanhoComprimido) {
    if (tamanhoOriginal == 0) return 0.0;
    return 1.0 - static_cast<double>(tamanhoComprimido) / static_cast<double>(tamanhoOriginal);
}
