#include "armazenamento/repositorio.h"
#include <cstdio>
#include <ctime>
#include <fstream>
#include <sstream>
#include "armazenamento/delta.h"
#include "armazenamento/estrategias.h"
#include "armazenamento/huffman.h"
namespace fs = std::filesystem;
namespace {
const char* const ASSINATURA_INDICE = "hist-indice";
std::string dataHoraAtual() {
    const std::time_t agora = std::time(nullptr);
    char buffer[32] = "";
    const std::tm* local = std::localtime(&agora);
    if (local != nullptr) std::strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", local);
    return buffer;
}
std::string escaparMensagem(const std::string& mensagem) {
    std::string resultado;
    for (char c : mensagem) {
        if (c == '\\') resultado += "\\\\";
        else if (c == '\t') resultado += "\\t";
        else if (c == '\n') resultado += "\\n";
        else if (c == '\r') resultado += "\\r";
        else resultado.push_back(c);
    }
    return resultado;
}
std::string desescaparMensagem(const std::string& texto) {
    std::string resultado;
    for (size_t i = 0; i < texto.size(); ++i) {
        if (texto[i] == '\\' && i + 1 < texto.size()) {
            ++i;
            if (texto[i] == 't') resultado.push_back('\t');
            else if (texto[i] == 'n') resultado.push_back('\n');
            else if (texto[i] == 'r') resultado.push_back('\r');
            else resultado.push_back(texto[i]);
        } else {
            resultado.push_back(texto[i]);
        }
    }
    return resultado;
}
std::vector<std::string> dividirPorTab(const std::string& linha) {
    std::vector<std::string> campos;
    size_t inicio = 0;
    while (true) {
        const size_t posicao = linha.find('\t', inicio);
        if (posicao == std::string::npos) {
            campos.push_back(linha.substr(inicio));
            break;
        }
        campos.push_back(linha.substr(inicio, posicao - inicio));
        inicio = posicao + 1;
    }
    return campos;
}
std::string hashParaHex(uint64_t hash) {
    char buffer[17];
    std::snprintf(buffer, sizeof(buffer), "%016llx", static_cast<unsigned long long>(hash));
    return buffer;
}
bool hexParaHash(const std::string& texto, uint64_t& hash) {
    if (texto.size() != 16) return false;
    hash = 0;
    for (char c : texto) {
        int digito;
        if (c >= '0' && c <= '9') digito = c - '0';
        else if (c >= 'a' && c <= 'f') digito = c - 'a' + 10;
        else return false;
        hash = (hash << 4) | static_cast<uint64_t>(digito);
    }
    return true;
}
}
Repositorio::Repositorio(const fs::path& arquivo) : arquivo_(arquivo) {
    const fs::path nome = arquivo.filename();
    if (nome.empty() || nome == "." || nome == "..") {
        throw ErroHist("nome de arquivo inválido: '" + arquivo.string() + "'");
    }
    fs::path diretorio = arquivo.parent_path();
    if (diretorio.empty()) diretorio = ".";
    pasta_ = diretorio / ".hist" / nome;
}
fs::path Repositorio::caminhoIndice() const { return pasta_ / "indice.tsv"; }
fs::path Repositorio::caminhoObjeto(int numero) const {
    char nome[32];
    std::snprintf(nome, sizeof(nome), "%06d.obj", numero);
    return pasta_ / "objetos" / nome;
}
bool Repositorio::existe() const {
    std::error_code erro;
    return fs::is_regular_file(caminhoIndice(), erro);
}
void Repositorio::carregar() {
    if (!existe()) {
        throw ErroHist("não há histórico para '" + arquivo_.string() +
                       "' (use: hist salvar <arquivo> \"<mensagem>\")");
    }
    const Texto indice = dividirEmLinhas(lerArquivoBinario(caminhoIndice()));
    const std::string corrompido = "índice do histórico corrompido: " + caminhoIndice().string();
    if (indice.linhas.empty()) throw ErroHist(corrompido);
    const std::vector<std::string> cabecalho = dividirPorTab(indice.linhas[0]);
    if (cabecalho.size() != 3 || cabecalho[0] != ASSINATURA_INDICE || cabecalho[1] != "1" ||
        (cabecalho[2] != "huffman=0" && cabecalho[2] != "huffman=1")) {
        throw ErroHist(corrompido);
    }
    huffman_ = (cabecalho[2] == "huffman=1");
    versoes_.clear();
    for (size_t i = 1; i < indice.linhas.size(); ++i) {
        if (indice.linhas[i].empty()) continue;
        const std::vector<std::string> campos = dividirPorTab(indice.linhas[i]);
        Versao versao;
        if (campos.size() != 7 || !analisarInteiro(campos[0], versao.numero) ||
            campos[2].size() != 1 || !analisarInteiro(campos[3], versao.base) ||
            (campos[4] != "0" && campos[4] != "1") || !hexParaHash(campos[5], versao.hash)) {
            throw ErroHist(corrompido);
        }
        versao.dataHora = campos[1];
        versao.tipo = campos[2][0];
        versao.huffman = (campos[4] == "1");
        versao.mensagem = desescaparMensagem(campos[6]);
        if (versao.numero != static_cast<int>(versoes_.size()) + 1 ||
            (versao.tipo != 'C' && versao.tipo != 'D')) {
            throw ErroHist(corrompido);
        }
        versoes_.push_back(versao);
    }
    for (const Versao& versao : versoes_) {
        if (versao.tipo == 'D' &&
            (versao.base < 1 || versao.base > quantidade() || versao.base == versao.numero)) {
            throw ErroHist(corrompido);
        }
    }
}
void Repositorio::gravarIndice() const {
    std::string conteudo = std::string(ASSINATURA_INDICE) + "\t1\thuffman=" +
                           (huffman_ ? "1" : "0") + "\n";
    for (const Versao& versao : versoes_) {
        conteudo += std::to_string(versao.numero) + '\t' + versao.dataHora + '\t' + versao.tipo +
                    '\t' + std::to_string(versao.base) + '\t' + (versao.huffman ? "1" : "0") +
                    '\t' + hashParaHex(versao.hash) + '\t' + escaparMensagem(versao.mensagem) +
                    '\n';
    }
    const fs::path temporario = pasta_ / "indice.tsv.tmp";
    escreverArquivoBinario(temporario, conteudo);
    fs::rename(temporario, caminhoIndice());
}
const Versao& Repositorio::versao(int numero) const {
    if (numero < 1 || numero > quantidade()) {
        std::string mensagem = "a versão " + std::to_string(numero) + " não existe";
        if (versoes_.empty()) mensagem += " (o histórico está vazio)";
        else mensagem += " (o histórico tem as versões de 1 a " + std::to_string(quantidade()) + ")";
        throw ErroHist(mensagem);
    }
    return versoes_[static_cast<size_t>(numero - 1)];
}
std::string Repositorio::lerObjeto(const Versao& versao) const {
    const fs::path caminho = caminhoObjeto(versao.numero);
    std::error_code erro;
    if (!fs::is_regular_file(caminho, erro)) {
        throw ErroHist("histórico corrompido: falta o objeto " + caminho.string());
    }
    const std::string dados = lerArquivoBinario(caminho);
    return versao.huffman ? descomprimirHuffman(dados) : dados;
}
bool Repositorio::gravarObjeto(int numero, const std::string& bruto) const {
    if (huffman_) {
        const std::string comprimido = comprimirHuffman(bruto);
        if (comprimido.size() < bruto.size()) {
            escreverArquivoBinario(caminhoObjeto(numero), comprimido);
            return true;
        }
    }
    escreverArquivoBinario(caminhoObjeto(numero), bruto);
    return false;
}
Texto Repositorio::reconstruir(int numero, std::map<int, Texto>* cache) const {
    std::vector<int> cadeia;
    Texto texto;
    int atual = numero;
    while (true) {
        if (cache != nullptr) {
            const auto encontrado = cache->find(atual);
            if (encontrado != cache->end()) {
                texto = encontrado->second;
                break;
            }
        }
        const Versao& dados = versao(atual);
        cadeia.push_back(atual);
        if (dados.tipo == 'C') break;
        if (cadeia.size() > versoes_.size()) {
            throw ErroHist("histórico corrompido: ciclo entre versões-base");
        }
        atual = dados.base;
    }
    for (size_t i = cadeia.size(); i > 0; --i) {
        const Versao& dados = versao(cadeia[i - 1]);
        const std::string bruto = lerObjeto(dados);
        texto = (dados.tipo == 'C') ? dividirEmLinhas(bruto) : aplicarDelta(texto, bruto);
        if (hashFnv1a(juntarLinhas(texto)) != dados.hash) {
            throw ErroHist("histórico corrompido: a versão " + std::to_string(dados.numero) +
                           " não confere com o hash registrado");
        }
        if (cache != nullptr) (*cache)[dados.numero] = texto;
    }
    return texto;
}
Texto Repositorio::texto(int numero) const { return reconstruir(numero, nullptr); }
std::string Repositorio::conteudo(int numero) const { return juntarLinhas(texto(numero)); }
std::vector<Texto> Repositorio::todasAsVersoes() const {
    std::map<int, Texto> cache;
    std::vector<Texto> todas;
    todas.reserve(versoes_.size());
    for (int numero = 1; numero <= quantidade(); ++numero) {
        todas.push_back(reconstruir(numero, &cache));
    }
    return todas;
}
bool Repositorio::salvar(const std::string& conteudo, const std::string& mensagem) {
    if (existe()) {
        carregar();
    } else {
        versoes_.clear();
        huffman_ = false;
    }
    const uint64_t hash = hashFnv1a(conteudo);
    Texto anterior;
    if (!versoes_.empty()) {
        anterior = texto(quantidade());
        if (versoes_.back().hash == hash && juntarLinhas(anterior) == conteudo) return false;
    }
    fs::create_directories(pasta_ / "objetos");
    Versao nova;
    nova.numero = quantidade() + 1;
    nova.dataHora = dataHoraAtual();
    nova.hash = hash;
    nova.mensagem = mensagem;
    std::string bruto;
    if (nova.numero == 1) {
        nova.tipo = 'C';
        nova.base = 0;
        bruto = conteudo;
    } else {
        nova.tipo = 'D';
        nova.base = nova.numero - 1;
        bruto = gerarDelta(anterior, dividirEmLinhas(conteudo));
    }
    nova.huffman = gravarObjeto(nova.numero, bruto);
    versoes_.push_back(nova);
    gravarIndice();
    return true;
}
uint64_t Repositorio::tamanhoEmDisco(int numero) const {
    versao(numero);
    std::error_code erro;
    const std::uintmax_t tamanho = fs::file_size(caminhoObjeto(numero), erro);
    return erro ? 0 : static_cast<uint64_t>(tamanho);
}
uint64_t Repositorio::tamanhoTotalEmDisco() const {
    uint64_t total = 0;
    for (int numero = 1; numero <= quantidade(); ++numero) total += tamanhoEmDisco(numero);
    return total;
}
ResultadoCompressao Repositorio::comprimir() {
    ResultadoCompressao resultado;
    resultado.bytesAntes = tamanhoTotalEmDisco();
    for (Versao& versao : versoes_) {
        if (!versao.huffman) {
            const std::string bruto = lerArquivoBinario(caminhoObjeto(versao.numero));
            const std::string comprimido = comprimirHuffman(bruto);
            if (descomprimirHuffman(comprimido) != bruto) {
                throw ErroHist("falha interna: a descompressão não devolveu os dados originais");
            }
            if (comprimido.size() < bruto.size()) {
                escreverArquivoBinario(caminhoObjeto(versao.numero), comprimido);
                versao.huffman = true;
            }
        }
        if (versao.huffman) ++resultado.objetosComprimidos;
        else ++resultado.objetosMantidos;
    }
    huffman_ = true;
    gravarIndice();
    resultado.bytesDepois = tamanhoTotalEmDisco();
    return resultado;
}
ResultadoOtimizacao Repositorio::otimizar() {
    ResultadoOtimizacao resultado;
    resultado.bytesAntes = tamanhoTotalEmDisco();
    resultado.bytesDepois = resultado.bytesAntes;
    for (const Versao& versao : versoes_) resultado.basePorVersao.push_back(versao.base);
    if (quantidade() < 2) return resultado;
    const std::vector<Texto> versoes = todasAsVersoes();
    const ResultadoAgm agm = planejarAgm(versoes);
    resultado.custoAgm = agm.custoAgm;
    resultado.custoCadeia = agm.custoCadeia;
    resultado.deltasCalculados = agm.deltasCalculados;
    std::vector<std::string> novosObjetos(versoes.size());
    uint64_t bytesNovos = 0;
    for (size_t i = 0; i < versoes.size(); ++i) {
        const int base = agm.base[i];
        if (base < 0) {
            novosObjetos[i] = juntarLinhas(versoes[i]);
        } else {
            novosObjetos[i] = gerarDelta(versoes[static_cast<size_t>(base)], versoes[i]);
            if (aplicarDelta(versoes[static_cast<size_t>(base)], novosObjetos[i]) != versoes[i]) {
                throw ErroHist("falha interna: delta da AGM não reconstrói a versão " +
                               std::to_string(i + 1));
            }
        }
        bytesNovos += huffman_ ? tamanhoComHuffman(novosObjetos[i]) : novosObjetos[i].size();
    }
    resultado.bytesDepois = bytesNovos;
    if (bytesNovos >= resultado.bytesAntes) return resultado;
    for (size_t i = 0; i < versoes.size(); ++i) {
        Versao& versao = versoes_[i];
        versao.tipo = (agm.base[i] < 0) ? 'C' : 'D';
        versao.base = (agm.base[i] < 0) ? 0 : agm.base[i] + 1;
        versao.huffman = gravarObjeto(versao.numero, novosObjetos[i]);
        resultado.basePorVersao[i] = versao.base;
    }
    gravarIndice();
    todasAsVersoes();
    resultado.aplicada = true;
    resultado.bytesDepois = tamanhoTotalEmDisco();
    return resultado;
}
