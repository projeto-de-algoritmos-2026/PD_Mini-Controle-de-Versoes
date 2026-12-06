#include "diff/diff_comum.h"
#include <algorithm>
#include <unordered_map>
#include "util/texto.h"
SequenciasInternadas internarLinhas(const std::vector<std::string>& a,
                                    const std::vector<std::string>& b) {
    SequenciasInternadas resultado;
    std::unordered_map<std::string, int> ids;
    ids.reserve(a.size() + b.size());
    auto obterId = [&ids](const std::string& linha) {
        auto encontrado = ids.find(linha);
        if (encontrado != ids.end()) return encontrado->second;
        int novoId = static_cast<int>(ids.size());
        ids.emplace(linha, novoId);
        return novoId;
    };
    resultado.a.reserve(a.size());
    resultado.b.reserve(b.size());
    for (const std::string& linha : a) resultado.a.push_back(obterId(linha));
    for (const std::string& linha : b) resultado.b.push_back(obterId(linha));
    resultado.totalIds = static_cast<int>(ids.size());
    return resultado;
}
void normalizarRoteiro(Roteiro& roteiro) {
    size_t i = 0;
    while (i < roteiro.size()) {
        if (roteiro[i].tipo == '=') {
            ++i;
            continue;
        }
        size_t j = i;
        while (j < roteiro.size() && roteiro[j].tipo != '=') ++j;
        std::stable_partition(roteiro.begin() + static_cast<std::ptrdiff_t>(i),
                              roteiro.begin() + static_cast<std::ptrdiff_t>(j),
                              [](const Operacao& op) { return op.tipo == '-'; });
        i = j;
    }
}
std::vector<std::string> aplicarRoteiro(const std::vector<std::string>& a,
                                        const std::vector<std::string>& b,
                                        const Roteiro& roteiro) {
    std::vector<std::string> resultado;
    int proximoA = 0;
    int proximoB = 0;
    const int tamanhoA = static_cast<int>(a.size());
    const int tamanhoB = static_cast<int>(b.size());
    for (const Operacao& op : roteiro) {
        if (op.tipo == '=') {
            if (op.indiceA != proximoA || op.indiceB != proximoB ||
                proximoA >= tamanhoA || proximoB >= tamanhoB ||
                a[static_cast<size_t>(proximoA)] != b[static_cast<size_t>(proximoB)]) {
                throw ErroHist("roteiro de edição inválido (operação '=')");
            }
            resultado.push_back(a[static_cast<size_t>(proximoA)]);
            ++proximoA;
            ++proximoB;
        } else if (op.tipo == '-') {
            if (op.indiceA != proximoA || proximoA >= tamanhoA) {
                throw ErroHist("roteiro de edição inválido (operação '-')");
            }
            ++proximoA;
        } else if (op.tipo == '+') {
            if (op.indiceB != proximoB || proximoB >= tamanhoB) {
                throw ErroHist("roteiro de edição inválido (operação '+')");
            }
            resultado.push_back(b[static_cast<size_t>(proximoB)]);
            ++proximoB;
        } else {
            throw ErroHist("roteiro de edição inválido (operação desconhecida)");
        }
    }
    if (proximoA != tamanhoA || proximoB != tamanhoB) {
        throw ErroHist("roteiro de edição incompleto");
    }
    return resultado;
}
ResumoRoteiro resumirRoteiro(const Roteiro& roteiro) {
    ResumoRoteiro resumo;
    for (const Operacao& op : roteiro) {
        if (op.tipo == '=') ++resumo.mantidas;
        else if (op.tipo == '+') ++resumo.adicionadas;
        else ++resumo.removidas;
    }
    return resumo;
}
