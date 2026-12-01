#include <exception>
#include <iostream>
#include <string>
#include <vector>
#include "alinhamento.h"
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
int main() {
    std::cout << "Testes do hist\n";
    executar("texto: dividir e juntar linhas (ida e volta)", testeTextoIdaEVolta);
    executar("texto: normalização de \\r\\n", testeNormalizacaoCrlf);
    executar("texto: conversão de números de versão", testeAnalisarInteiro);
    executar("alinhamento: distância de edição e backtracking", testeAlinhamento);
    std::cout << "\n" << totalVerificacoes << " verificações, " << totalFalhas << " falha(s).\n";
    return totalFalhas == 0 ? 0 : 1;
}
