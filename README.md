# Mini Controle de Versões

**Número da Lista:** X<br>
**Conteúdo da Disciplina:** Programação Dinâmica<br>

## Alunos

| Matrícula | Aluno |
| -- | -- |
| 231027159 | Lucas Alves |
| 231027186 | Samuel Nogueira Caetano |

## Sobre

O **Mini Controle de Versões** (comando `hist`) é um sistema de controle de versões para arquivos de texto, inspirado no Git. Ele guarda o histórico de alterações de um arquivo e permite consultar o passado: listar versões, ver o conteúdo de qualquer versão, comparar duas versões e restaurar o arquivo.

O projeto aplica dois tópicos de Programação Dinâmica da disciplina:

- **Alinhamento de Sequências (4.5)**
  - **Por linha:** o diff entre duas versões usa a LCS (Maior Subsequência Comum), um caso particular do alinhamento. A tabela `dp[i][j]` guarda o tamanho da maior subsequência comum entre os prefixos das duas versões, e o backtracking gera as operações de linha mantida (`=`), removida (`-`) e adicionada (`+`). Os deltas armazenados em disco são gerados a partir desse diff.
  - **Por caractere:** nas linhas alteradas, o algoritmo de Needleman-Wunsch (com pontuações de acerto, erro e lacuna) mostra exatamente quais caracteres mudaram.
- **Maior Subsequência Crescente (4.2):** o diff alternativo *patience* escolhe como âncoras as linhas que aparecem uma única vez nas duas versões e calcula a LIS das suas posições em O(n log n) com busca binária. A LCS é aplicada apenas nos trechos entre as âncoras.

Como extensões, o projeto também usa o **código de Huffman** para comprimir o histórico e uma **Árvore Geradora Mínima (Kruskal com Union-Find)** para decidir quais deltas armazenar e gastar menos espaço.

### Algoritmos e complexidades

| Algoritmo | Arquivo | Tempo | Espaço |
| -- | -- | -- | -- |
| LCS (diff por linha) | `src/diff/diff_lcs.cpp` | O(n·m) | O(m) valores + n·m/4 bytes de direções |
| Needleman-Wunsch (diff por caractere) | `src/diff/alinhamento.cpp` | O(n·m) | O(n·m) |
| LIS + patience diff | `src/diff/diff_patience.cpp` | O(n log n) típico; O(n·m) no pior caso | O(n) típico; n·m/4 bytes no pior caso (trechos sem âncoras) |
| Huffman | `src/armazenamento/huffman.cpp` | O(n + k log k), k ≤ 256 | O(k) |
| Kruskal + Union-Find | `src/armazenamento/agm.cpp` | O(E log E) | O(V + E) |

## Screenshots

**Ajuda (`./hist ajuda`):**

![Lista de comandos do hist](docs/imagens/ajuda.svg)

**Salvando versões e listando o histórico (`salvar` e `log`):**

![Duas versões salvas e listadas com hist log](docs/imagens/salvar_log.svg)

**Diff com realce por caractere (`diff --caractere --cor`):** a linha alterada mostra em destaque só o trecho novo (` integral`), calculado pelo Needleman-Wunsch.

![Diff colorido com realce por caractere](docs/imagens/diff_caractere.svg)

**Mesma alteração com os dois algoritmos (LCS × patience):** `titulo` foi movido para o fim. A LCS mantém as três linhas `item`; o patience usa `titulo`, a única linha não repetida, como âncora.

![Comparação entre o diff por LCS e o patience diff](docs/imagens/diff_algoritmos.svg)

**Origem de cada linha e restauração (`blame` e `restaurar`):**

![Saída do hist blame e restauração da versão 1](docs/imagens/blame_restaurar.svg)

**Espaço por estratégia (`estatisticas`):** histórico em que a v2 reescreve o arquivo inteiro e a v3 volta à v1 com uma linha a mais. Em cadeia, a v3 vira um delta grande da v2; a AGM escolhe a v1 como base.

![Comparação do espaço ocupado por estratégia](docs/imagens/estatisticas.svg)

**Reorganização com a AGM e compressão com Huffman (`otimizar` e `comprimir`):**

![Saída dos comandos otimizar e comprimir](docs/imagens/otimizar_comprimir.svg)

**Testes automatizados (GoogleTest):**

![Todos os testes passando](docs/imagens/testes.svg)

**Benchmark (`./bench`)**, executado em um Apple M5 (macOS, Apple Clang, `-O2`):

![Saída do benchmark](docs/imagens/bench.svg)

## Instalação

**Linguagem:** C++17<br>
**Framework:** nenhum no programa (apenas a biblioteca padrão); [GoogleTest](https://github.com/google/googletest) nos testes<br>

Pré-requisitos: Linux ou WSL2, com `g++` 9 ou mais novo, `make` e GoogleTest (usado apenas para compilar os testes).

```bash
sudo apt update
sudo apt install -y build-essential libgtest-dev
```

Para compilar e rodar os testes:

```bash
make            # gera os executáveis hist, testes e bench
make verificar  # roda todos os testes; deve terminar com "[  PASSED  ]"
```

Sem o GoogleTest, `make hist bench` compila apenas o programa e o benchmark.

Os testes ficam em `tests/`, com um arquivo por módulo, na mesma pasta do módulo em `src/` (por exemplo, `tests/diff/test_diff_lcs.cpp` e `tests/armazenamento/test_agm.cpp`). Para rodar só um grupo:

```bash
./testes --gtest_filter='Kruskal.*'
```

## Estrutura do projeto

```
.
├── src/
│   ├── util/            # leitura, escrita e divisão de texto em linhas (texto)
│   ├── diff/            # diff por LCS e patience, Needleman-Wunsch e blame
│   ├── armazenamento/   # deltas, Huffman, AGM (Kruskal), estratégias e repositório .hist/
│   └── cli/             # interface de linha de comando, impressão do diff e main
├── tests/               # testes GoogleTest, nas mesmas pastas de src/
│   └── auxiliares.h     # funções de apoio compartilhadas pelos testes
├── benchmark/           # bench.cpp: tempo do diff e espaço por estratégia
├── scripts/             # gerar_capturas.py: gera as imagens do README
├── docs/imagens/        # capturas de terminal usadas no README
└── Makefile
```

Os `#include` usam o caminho a partir de `src/` (por exemplo, `#include "diff/diff_lcs.h"`). Os objetos compilados ficam em `build/`, que repete essa mesma estrutura de pastas.

## Uso

```
./hist salvar <arquivo> "<mensagem>"      salva uma nova versão (ignora conteúdo idêntico ao da última)
./hist log <arquivo>                      lista as versões: número, data/hora, tipo, tamanho e mensagem
./hist mostrar <arquivo> <v>              imprime o conteúdo da versão v
./hist diff <arquivo> <v1> <v2> [opções]  mostra as diferenças entre duas versões
      --algoritmo lcs|patience            algoritmo do diff (padrão: lcs)
      --caractere                         realça os caracteres alterados
      --cor                               cores no terminal
./hist restaurar <arquivo> <v>            sobrescreve o arquivo com a versão v
./hist blame <arquivo>                    mostra em qual versão cada linha surgiu
./hist comprimir <arquivo>                comprime o histórico com Huffman
./hist otimizar <arquivo>                 reorganiza os deltas usando a AGM
./hist estatisticas <arquivo>             compara o espaço das estratégias de armazenamento
./hist ajuda                              mostra a lista de comandos
```

Exemplo passo a passo:

```bash
printf 'Lista de compras\n\narroz\nfeijão\ncafé\n' > notas.txt
./hist salvar notas.txt "versão inicial"

printf 'Lista de compras\n\narroz integral\nfeijão\ncafé\naçúcar\n' > notas.txt
./hist salvar notas.txt "arroz integral e açúcar"

./hist log notas.txt
./hist diff notas.txt 1 2 --caractere --cor
./hist diff notas.txt 1 2 --algoritmo patience
./hist restaurar notas.txt 1
```

A saída de cada comando aparece nas [Screenshots](#screenshots).

O histórico fica na pasta `.hist/`, ao lado do arquivo. A versão 1 é guardada completa e cada versão nova é salva como delta da anterior. O comando `otimizar` pode trocar a versão-base dos deltas, mas só reescreve o histórico se isso reduzir o espaço em disco.

## Outros

- **Benchmark:** `./bench` compara o tempo do diff por LCS com o do patience em arquivos de 100 a 20.000 linhas e o espaço ocupado por cada estratégia de armazenamento em históricos de 10 versões, com arquivos de 100 a 5.000 linhas. Em 20.000 linhas com 5% de alterações, a LCS levou de 1.459 a 1.610 ms e o patience de 6 a 12 ms (3 execuções em um Intel Core i7-1165G7, WSL2, `g++` 15 com `-O2`). Os tempos variam conforme a máquina; as contagens de edições e de bytes se repetem, porque a semente é fixa.
- **LCS × patience:** a LCS encontra o menor diff possível, exceto acima do limite descrito abaixo. O patience costuma ser muito mais rápido e prioriza linhas únicas, o que costuma deixar o diff mais legível, mas nem sempre produz o menor diff. Sem linhas únicas em comum, ele recorre à LCS e o tempo dos dois é semelhante.
- **Limitações:**
  - A LCS é quadrática; acima de 10⁹ células da tabela, o trecho recebe um diff simplificado.
  - Blocos de texto movidos aparecem como remoção mais adição.
  - Quebras de linha do Windows (`\r\n`) são normalizadas para `\n`.
- **Imagens do README:** depois de `make`, rode `python3 scripts/gerar_capturas.py` (Python 3, sem dependências externas). O script executa os comandos numa pasta temporária e grava as capturas em `docs/imagens/`, com as cores do terminal.
- **Melhorias possíveis:** o algoritmo de Hirschberg (LCS em espaço linear) ou o de Myers (diff em O(n·d)).
