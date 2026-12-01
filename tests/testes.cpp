#include <exception>
#include <iostream>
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
int main() {
    std::cout << "Testes do hist\n";
    std::cout << "\n" << totalVerificacoes << " verificações, " << totalFalhas << " falha(s).\n";
    return totalFalhas == 0 ? 0 : 1;
}
