#include "diff/blame.h"
#include "diff/diff_lcs.h"
std::vector<int> calcularBlame(const std::vector<Texto>& versoes) {
    if (versoes.empty()) return {};
    std::vector<int> origem(versoes[0].linhas.size(), 1);
    for (size_t v = 1; v < versoes.size(); ++v) {
        const Roteiro roteiro = diffLcs(versoes[v - 1].linhas, versoes[v].linhas);
        std::vector<int> novaOrigem(versoes[v].linhas.size(), static_cast<int>(v) + 1);
        for (const Operacao& op : roteiro) {
            if (op.tipo == '=') {
                novaOrigem[static_cast<size_t>(op.indiceB)] = origem[static_cast<size_t>(op.indiceA)];
            }
        }
        origem.swap(novaOrigem);
    }
    return origem;
}
