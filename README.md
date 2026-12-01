# Mini Controle de Versões

**Número da Lista:** X<br>
**Conteúdo da Disciplina:** Programação Dinâmica<br>

## Alunos

| Matrícula | Aluno |
| -- | -- |
| 23/1027159 | Lucas Alves |
| 23/1027186 | Samuel Nogueira Caetano |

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
| LCS (diff por linha) | `src/diff_lcs.cpp` | O(n·m) | O(m) valores + n·m/4 bytes de direções |
| Needleman-Wunsch (diff por caractere) | `src/alinhamento.cpp` | O(n·m) | O(n·m) |
| LIS + patience diff | `src/diff_patience.cpp` | O(n log n) típico; O(n·m) no pior caso | O(n) |
| Huffman | `src/huffman.cpp` | O(n + k log k), k ≤ 256 | O(k) |
| Kruskal + Union-Find | `src/agm.cpp` | O(E log E) | O(V + E) |

## Screenshots

![Salvar versões e listar o histórico](assets/log.png)

![Diff por caractere com cores](assets/diff.png)

![Comparação entre os diffs LCS e patience](assets/patience.png)

![Estatísticas de armazenamento](assets/estatisticas.png)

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

Os testes ficam em `tests/`, com um arquivo por módulo (`test_texto.cpp`, `test_agm.cpp` etc.). Para rodar só um grupo:

```bash
./testes --gtest_filter='Kruskal.*'
```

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

Saída do diff por caractere:

```
--- notas.txt (v1)
+++ notas.txt (v2)   [algoritmo: lcs]
  Lista de compras

- arroz
+ arroz{+ integral+}
  feijão
  café
+ açúcar
-- 2 linha(s) adicionada(s), 1 removida(s), 4 mantida(s)
```

O histórico fica na pasta `.hist/`, ao lado do arquivo. A versão 1 é guardada completa e as demais como deltas.

## Outros

- **Benchmark:** `./bench` compara o tempo do diff por LCS com o do patience em arquivos de 100 a 20.000 linhas e o espaço ocupado por cada estratégia de armazenamento. Em 20.000 linhas com 5% de alterações, a LCS levou cerca de 535 ms e o patience cerca de 6 ms.
- **LCS × patience:** a LCS sempre encontra o menor diff possível. O patience é muito mais rápido e prioriza linhas únicas, o que costuma deixar o diff mais legível, mas nem sempre produz o menor diff.
- **Limitações:**
  - A LCS é quadrática; acima de 10⁹ células da tabela, o trecho recebe um diff simplificado.
  - Blocos de texto movidos aparecem como remoção mais adição.
  - Quebras de linha do Windows (`\r\n`) são normalizadas para `\n`.
- **Melhorias possíveis:** o algoritmo de Hirschberg (LCS em espaço linear) ou o de Myers (diff em O(n·d)).
