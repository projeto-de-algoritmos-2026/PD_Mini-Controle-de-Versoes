#include "cli/cli.h"
#include <cstdio>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>
#include "diff/blame.h"
#include "diff/diff_lcs.h"
#include "diff/diff_patience.h"
#include "armazenamento/estrategias.h"
#include "armazenamento/huffman.h"
#include "armazenamento/repositorio.h"
#include "cli/saida.h"
#include "util/texto.h"
namespace fs = std::filesystem;
namespace {
void imprimirAjuda(std::ostream& saida) {
    saida <<
        "hist - mini controle de versões para arquivos de texto\n"
        "\n"
        "Uso:\n"
        "  hist salvar <arquivo> \"<mensagem>\"      salva uma nova versão\n"
        "  hist log <arquivo>                      lista as versões\n"
        "  hist mostrar <arquivo> <v>              imprime o conteúdo da versão v\n"
        "  hist diff <arquivo> <v1> <v2> [opções]  diferenças entre duas versões\n"
        "      --algoritmo lcs|patience            algoritmo do diff (padrão: lcs)\n"
        "      --caractere                         realça os caracteres alterados\n"
        "      --cor                               cores ANSI no terminal\n"
        "  hist restaurar <arquivo> <v>            sobrescreve o arquivo com a versão v\n"
        "  hist blame <arquivo>                    versão em que cada linha surgiu\n"
        "  hist comprimir <arquivo>                comprime o histórico com Huffman\n"
        "  hist otimizar <arquivo>                 reorganiza os deltas com a AGM\n"
        "  hist estatisticas <arquivo>             compara as estratégias de armazenamento\n"
        "  hist ajuda                              mostra esta ajuda\n";
}
[[noreturn]] void erroDeUso(const std::string& mensagem) {
    throw ErroHist(mensagem + "\n(use \"hist ajuda\" para ver os comandos)");
}
int analisarVersao(const std::string& texto, const Repositorio& repositorio) {
    std::string digitos = texto;
    if (!digitos.empty() && (digitos[0] == 'v' || digitos[0] == 'V')) digitos.erase(0, 1);
    int numero = 0;
    if (!analisarInteiro(digitos, numero)) {
        throw ErroHist("versão inválida: '" + texto + "' (informe um número inteiro, como 2)");
    }
    repositorio.versao(numero);
    return numero;
}
Repositorio abrirRepositorio(const std::string& arquivo) {
    Repositorio repositorio(arquivo);
    repositorio.carregar();
    return repositorio;
}
std::string lerArquivoDeTrabalho(const std::string& arquivo) {
    std::error_code erro;
    if (!fs::exists(arquivo, erro)) {
        throw ErroHist("o arquivo '" + arquivo + "' não existe");
    }
    if (!fs::is_regular_file(arquivo, erro)) {
        throw ErroHist("'" + arquivo + "' não é um arquivo comum");
    }
    return normalizarQuebras(lerArquivoBinario(arquivo));
}
std::string percentual(uint64_t valor, uint64_t referencia) {
    if (referencia == 0) return "-";
    char buffer[32];
    std::snprintf(buffer, sizeof(buffer), "%.1f%%",
                  100.0 * static_cast<double>(valor) / static_cast<double>(referencia));
    return buffer;
}
std::string descricaoTipo(const Versao& versao) {
    std::string descricao = (versao.tipo == 'C')
                                ? "completa"
                                : "delta de v" + std::to_string(versao.base);
    if (versao.huffman) descricao += " +huff";
    return descricao;
}
int comandoSalvar(const std::vector<std::string>& argumentos) {
    if (argumentos.size() != 2) erroDeUso("uso: hist salvar <arquivo> \"<mensagem>\"");
    const std::string& arquivo = argumentos[0];
    const std::string conteudo = lerArquivoDeTrabalho(arquivo);
    Repositorio repositorio(arquivo);
    if (!repositorio.salvar(conteudo, argumentos[1])) {
        std::cout << "Nenhuma alteração: o conteúdo é idêntico ao da versão "
                  << repositorio.quantidade() << ". Nada foi salvo.\n";
        return 0;
    }
    const int numero = repositorio.quantidade();
    std::cout << "Versão " << numero << " salva (" << descricaoTipo(repositorio.versao(numero))
              << ", " << repositorio.tamanhoEmDisco(numero) << " bytes em disco).\n";
    return 0;
}
int comandoLog(const std::vector<std::string>& argumentos) {
    if (argumentos.size() != 1) erroDeUso("uso: hist log <arquivo>");
    const Repositorio repositorio = abrirRepositorio(argumentos[0]);
    std::printf("%-5s %-19s  %-18s %10s  %s\n", "VER", "DATA/HORA", "TIPO", "DISCO", "MENSAGEM");
    for (int numero = 1; numero <= repositorio.quantidade(); ++numero) {
        const Versao& versao = repositorio.versao(numero);
        const std::string rotulo = "v" + std::to_string(numero);
        const std::string tamanho = std::to_string(repositorio.tamanhoEmDisco(numero)) + " B";
        std::printf("%-5s %-19s  %-18s %10s  %s\n", rotulo.c_str(), versao.dataHora.c_str(),
                    descricaoTipo(versao).c_str(), tamanho.c_str(), versao.mensagem.c_str());
    }
    std::printf("Total: %d versão(ões), %llu bytes em disco.\n", repositorio.quantidade(),
                static_cast<unsigned long long>(repositorio.tamanhoTotalEmDisco()));
    return 0;
}
int comandoMostrar(const std::vector<std::string>& argumentos) {
    if (argumentos.size() != 2) erroDeUso("uso: hist mostrar <arquivo> <v>");
    const Repositorio repositorio = abrirRepositorio(argumentos[0]);
    const int numero = analisarVersao(argumentos[1], repositorio);
    const std::string conteudo = repositorio.conteudo(numero);
    std::cout.write(conteudo.data(), static_cast<std::streamsize>(conteudo.size()));
    return 0;
}
int comandoDiff(const std::vector<std::string>& argumentos) {
    const std::string uso =
        "uso: hist diff <arquivo> <v1> <v2> [--algoritmo lcs|patience] [--caractere] [--cor]";
    std::vector<std::string> posicionais;
    std::string algoritmo = "lcs";
    OpcoesDiff opcoes;
    for (size_t i = 0; i < argumentos.size(); ++i) {
        const std::string& argumento = argumentos[i];
        if (argumento == "--cor") {
            opcoes.cor = true;
        } else if (argumento == "--caractere") {
            opcoes.caractere = true;
        } else if (argumento == "--algoritmo") {
            if (i + 1 >= argumentos.size()) erroDeUso("falta o valor de --algoritmo (lcs ou patience)");
            algoritmo = argumentos[++i];
        } else if (argumento.rfind("--algoritmo=", 0) == 0) {
            algoritmo = argumento.substr(12);
        } else if (argumento.rfind("--", 0) == 0) {
            erroDeUso("opção desconhecida: " + argumento);
        } else {
            posicionais.push_back(argumento);
        }
    }
    if (posicionais.size() != 3) erroDeUso(uso);
    if (algoritmo != "lcs" && algoritmo != "patience") {
        erroDeUso("algoritmo desconhecido: '" + algoritmo + "' (use lcs ou patience)");
    }
    const Repositorio repositorio = abrirRepositorio(posicionais[0]);
    const int v1 = analisarVersao(posicionais[1], repositorio);
    const int v2 = analisarVersao(posicionais[2], repositorio);
    const Texto a = repositorio.texto(v1);
    const Texto b = repositorio.texto(v2);
    const Roteiro roteiro = (algoritmo == "lcs") ? diffLcs(a.linhas, b.linhas)
                                                 : diffPatience(a.linhas, b.linhas);
    std::cout << "--- " << posicionais[0] << " (v" << v1 << ")\n"
              << "+++ " << posicionais[0] << " (v" << v2 << ")   [algoritmo: " << algoritmo << "]\n";
    imprimirDiff(std::cout, a, b, roteiro, opcoes);
    return 0;
}
int comandoRestaurar(const std::vector<std::string>& argumentos) {
    if (argumentos.size() != 2) erroDeUso("uso: hist restaurar <arquivo> <v>");
    const Repositorio repositorio = abrirRepositorio(argumentos[0]);
    const int numero = analisarVersao(argumentos[1], repositorio);
    escreverArquivoBinario(argumentos[0], repositorio.conteudo(numero));
    std::cout << "Arquivo '" << argumentos[0] << "' restaurado para a versão " << numero << ".\n";
    return 0;
}
int comandoBlame(const std::vector<std::string>& argumentos) {
    if (argumentos.size() != 1) erroDeUso("uso: hist blame <arquivo>");
    const Repositorio repositorio = abrirRepositorio(argumentos[0]);
    const std::vector<Texto> versoes = repositorio.todasAsVersoes();
    const std::vector<int> origem = calcularBlame(versoes);
    const Texto& atual = versoes.back();
    std::error_code erro;
    if (fs::is_regular_file(argumentos[0], erro) &&
        normalizarQuebras(lerArquivoBinario(argumentos[0])) != juntarLinhas(atual)) {
        std::cerr << "aviso: o arquivo tem alterações não salvas; o blame refere-se à versão "
                  << repositorio.quantidade() << ".\n";
    }
    for (size_t i = 0; i < atual.linhas.size(); ++i) {
        const Versao& versao = repositorio.versao(origem[i]);
        const std::string rotulo = "v" + std::to_string(versao.numero);
        std::printf("%-5s %s  %4zu | %s\n", rotulo.c_str(), versao.dataHora.c_str(), i + 1,
                    atual.linhas[i].c_str());
    }
    if (atual.linhas.empty()) std::cout << "(a versão atual não tem linhas)\n";
    return 0;
}
int comandoComprimir(const std::vector<std::string>& argumentos) {
    if (argumentos.size() != 1) erroDeUso("uso: hist comprimir <arquivo>");
    Repositorio repositorio = abrirRepositorio(argumentos[0]);
    const ResultadoCompressao resultado = repositorio.comprimir();
    std::cout << "Compressão com Huffman:\n"
              << "  antes:   " << resultado.bytesAntes << " bytes\n"
              << "  depois:  " << resultado.bytesDepois << " bytes\n";
    std::printf("  taxa de compressão: %.1f%% de economia\n",
                100.0 * taxaCompressao(static_cast<size_t>(resultado.bytesAntes),
                                       static_cast<size_t>(resultado.bytesDepois)));
    std::cout << "  objetos comprimidos: " << resultado.objetosComprimidos
              << "; mantidos sem compressão: " << resultado.objetosMantidos << "\n";
    if (resultado.objetosMantidos > 0) {
        std::cout << "  (um objeto só é comprimido se ficar menor: o cabeçalho do formato\n"
                  << "   ocupa " << TAMANHO_CABECALHO_HUFFMAN
                  << " bytes, o que não compensa em objetos pequenos)\n";
    }
    std::cout << "As próximas versões salvas também serão comprimidas quando compensar.\n";
    return 0;
}
int comandoOtimizar(const std::vector<std::string>& argumentos) {
    if (argumentos.size() != 1) erroDeUso("uso: hist otimizar <arquivo>");
    Repositorio repositorio = abrirRepositorio(argumentos[0]);
    if (repositorio.quantidade() < 2) {
        std::cout << "O histórico tem menos de 2 versões: não há deltas para reorganizar.\n";
        return 0;
    }
    const ResultadoOtimizacao resultado = repositorio.otimizar();
    std::cout << "Otimização com Árvore Geradora Mínima (Kruskal):\n"
              << "  deltas calculados para montar o grafo: " << resultado.deltasCalculados << "\n"
              << "  custo das arestas - cadeia: " << resultado.custoCadeia
              << " bytes; AGM: " << resultado.custoAgm << " bytes\n"
              << "  em disco antes:  " << resultado.bytesAntes << " bytes\n"
              << "  com a AGM:       " << resultado.bytesDepois << " bytes\n";
    if (resultado.aplicada) {
        std::printf("  economia: %llu bytes (%.1f%%)\n",
                    static_cast<unsigned long long>(resultado.bytesAntes - resultado.bytesDepois),
                    100.0 * taxaCompressao(static_cast<size_t>(resultado.bytesAntes),
                                           static_cast<size_t>(resultado.bytesDepois)));
        std::cout << "  nova árvore de deltas:\n";
        for (size_t i = 0; i < resultado.basePorVersao.size(); ++i) {
            std::cout << "    v" << (i + 1) << ": ";
            if (resultado.basePorVersao[i] == 0) std::cout << "completa (raiz)\n";
            else std::cout << "delta de v" << resultado.basePorVersao[i] << "\n";
        }
        std::cout << "Todas as versões foram reconstruídas e conferidas após a reescrita.\n";
    } else {
        std::cout << "  A AGM não reduz o espaço atual; o armazenamento foi mantido como está.\n";
    }
    return 0;
}
int comandoEstatisticas(const std::vector<std::string>& argumentos) {
    if (argumentos.size() != 1) erroDeUso("uso: hist estatisticas <arquivo>");
    const Repositorio repositorio = abrirRepositorio(argumentos[0]);
    const std::vector<Texto> versoes = repositorio.todasAsVersoes();
    const MedidasEstrategias medidas = medirEstrategias(versoes);
    const uint64_t referencia = medidas.copiasCompletas.semHuffman;
    std::cout << "Espaço ocupado por estratégia (" << versoes.size() << " versões; "
              << medidas.detalhesAgm.deltasCalculados << " deltas calculados para a AGM)\n\n";
    std::printf("%-20s %14s %8s %14s %8s\n", "ESTRATEGIA", "SEM HUFFMAN", "", "COM HUFFMAN", "");
    auto linha = [referencia](const char* nome, const TamanhoPlano& tamanho) {
        std::printf("%-20s %12llu B %8s %12llu B %8s\n", nome,
                    static_cast<unsigned long long>(tamanho.semHuffman),
                    percentual(tamanho.semHuffman, referencia).c_str(),
                    static_cast<unsigned long long>(tamanho.comHuffman),
                    percentual(tamanho.comHuffman, referencia).c_str());
    };
    linha("Copias completas", medidas.copiasCompletas);
    linha("Deltas em cadeia", medidas.cadeia);
    linha("Deltas da AGM", medidas.agm);
    std::cout << "\n(percentuais em relação às cópias completas sem Huffman; com Huffman,\n"
              << " cada objeto só é comprimido se ficar menor do que o original)\n"
              << "Em disco agora: " << repositorio.tamanhoTotalEmDisco() << " bytes (Huffman "
              << (repositorio.huffmanAtivo() ? "ligado" : "desligado") << ").\n";
    return 0;
}
}
int executarCli(int argc, char** argv) {
    std::vector<std::string> argumentos;
    for (int i = 2; i < argc; ++i) argumentos.push_back(argv[i]);
    const std::string comando = (argc >= 2) ? argv[1] : "";
    try {
        if (comando.empty()) {
            imprimirAjuda(std::cerr);
            return 1;
        }
        if (comando == "ajuda" || comando == "--ajuda" || comando == "--help" || comando == "-h") {
            imprimirAjuda(std::cout);
            return 0;
        }
        if (comando == "salvar") return comandoSalvar(argumentos);
        if (comando == "log") return comandoLog(argumentos);
        if (comando == "mostrar") return comandoMostrar(argumentos);
        if (comando == "diff") return comandoDiff(argumentos);
        if (comando == "restaurar") return comandoRestaurar(argumentos);
        if (comando == "blame") return comandoBlame(argumentos);
        if (comando == "comprimir") return comandoComprimir(argumentos);
        if (comando == "otimizar") return comandoOtimizar(argumentos);
        if (comando == "estatisticas") return comandoEstatisticas(argumentos);
        erroDeUso("comando desconhecido: '" + comando + "'");
    } catch (const ErroHist& erro) {
        std::cerr << "erro: " << erro.what() << "\n";
        return 1;
    } catch (const std::exception& erro) {
        std::cerr << "erro inesperado: " << erro.what() << "\n";
        return 1;
    }
}
