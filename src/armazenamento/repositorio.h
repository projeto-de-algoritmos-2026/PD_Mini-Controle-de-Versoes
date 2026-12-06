#pragma once

#include <cstdint>
#include <filesystem>
#include <map>
#include <string>
#include <vector>
#include "util/texto.h"
struct Versao {
    int numero = 0;
    std::string dataHora;
    char tipo = 'C';
    int base = 0;
    bool huffman = false;
    uint64_t hash = 0;
    std::string mensagem;
};
struct ResultadoCompressao {
    uint64_t bytesAntes = 0;
    uint64_t bytesDepois = 0;
    int objetosComprimidos = 0;
    int objetosMantidos = 0;
};
struct ResultadoOtimizacao {
    bool aplicada = false;
    uint64_t bytesAntes = 0;
    uint64_t bytesDepois = 0;
    long long custoAgm = 0;
    long long custoCadeia = 0;
    int deltasCalculados = 0;
    std::vector<int> basePorVersao;
};
class Repositorio {
public:
    explicit Repositorio(const std::filesystem::path& arquivo);
    bool existe() const;
    void carregar();
    int quantidade() const { return static_cast<int>(versoes_.size()); }
    bool huffmanAtivo() const { return huffman_; }
    const std::filesystem::path& pasta() const { return pasta_; }
    const Versao& versao(int numero) const;
    std::string conteudo(int numero) const;
    Texto texto(int numero) const;
    std::vector<Texto> todasAsVersoes() const;
    bool salvar(const std::string& conteudo, const std::string& mensagem);
    uint64_t tamanhoEmDisco(int numero) const;
    uint64_t tamanhoTotalEmDisco() const;
    ResultadoCompressao comprimir();
    ResultadoOtimizacao otimizar();
private:
    std::filesystem::path caminhoIndice() const;
    std::filesystem::path caminhoObjeto(int numero) const;
    void gravarIndice() const;
    std::string lerObjeto(const Versao& versao) const;
    bool gravarObjeto(int numero, const std::string& bruto) const;
    Texto reconstruir(int numero, std::map<int, Texto>* cache) const;
    std::filesystem::path arquivo_;
    std::filesystem::path pasta_;
    bool huffman_ = false;
    std::vector<Versao> versoes_;
};
