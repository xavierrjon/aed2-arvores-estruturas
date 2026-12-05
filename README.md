# Árvores em C: gerenciador de diretórios e arquivos

Trabalho de **Algoritmos e Estruturas de Dados II**

- **Autores:** Johnny da Silva Xavier e Raíssa Martins de Oliveira
- **Cenário escolhido:** gerenciamento de diretórios e arquivos (árvore N-ária + índice AVL)

Este projeto foi desenvolvido como atividade prática da disciplina de Algoritmos e Estruturas de Dados II, com o objetivo de implementar e avaliar diferentes estruturas de árvores, aplicando os conceitos em um sistema de gerenciamento de diretórios e arquivos.

Biblioteca de árvores em C11 e uma aplicação que a utiliza: a hierarquia de diretórios e arquivos fica em uma **árvore N-ária**, e uma **árvore AVL** indexa os caminhos absolutos (chave = caminho, valor = nó da N-ária) para localizar elementos sem percorrer a hierarquia.

## Relatório final

O relatório completo do projeto, incluindo fundamentação teórica, implementação, metodologia dos experimentos e análise dos resultados, está disponível em:

[📄 Acessar relatório final (PDF)](docs/relatorio-final.pdf)

## Sumário

1. [Estruturas implementadas](#estruturas-implementadas)
2. [Organização do repositório](#organização-do-repositório)
3. [Requisitos](#requisitos)
4. [Compilação e execução](#compilação-e-execução)
5. [Aplicação: menu e exemplo de uso](#aplicação-menu-e-exemplo-de-uso)
6. [Testes, memória e cobertura](#testes-memória-e-cobertura)
7. [Experimentos e gráficos](#experimentos-e-gráficos)
8. [Visualização com Graphviz](#visualização-com-graphviz)
9. [Comandos do Makefile](#comandos-do-makefile)
10. [Limitações](#limitações)

## Estruturas implementadas

| Módulo | Descrição |
|---|---|
| `src/binaria.c/.h` | Árvore binária genérica (`void *`): inserção por nível, busca, remoção, percursos em pré-ordem, em ordem e pós-ordem (recursivos e iterativos) e em largura (BFS). |
| `src/bst.c/.h` | Árvore binária de busca: inserção, busca, remoção (três casos), mínimo, máximo, sucessor, predecessor e validação. |
| `src/avl.c/.h` | Árvore AVL: altura por nó, fator de balanceamento, quatro rotações (simples e duplas) e validação. |
| `src/rb.c/.h` | Árvore Rubro-Negra: sentinela `NIL`, correções de inserção e remoção, rotações, recoloração e validação das cinco propriedades. |
| `src/n_aria.c/.h` | Árvore N-ária de diretórios e arquivos (primeiro filho / próximo irmão, com ponteiro para o pai), busca por caminho, remoção, DFS e BFS. |
| `src/btree.c/.h` | Árvore B de ordem configurável (ordens pares, a partir de 4): busca, inserção com *split*, remoção com empréstimo e fusão, e validação. |
| `src/conversor.c/.h` | Conversão da N-ária para binária filho-esquerdo/irmão-direito (LCRS) e validação da pré-ordem. |
| `src/app.c/.h` | Aplicação: hierarquia N-ária + índice AVL, menu interativo e executor de scripts de comandos (usado pelos testes). |
| `src/main.c` | Ponto de entrada (abre o menu). |
| `src/visualizar.c` | Exportação das estruturas para `.dot` (Graphviz). |

As árvores binária, BST, AVL e Rubro-Negra são genéricas: recebem por parâmetro as funções de comparação e de liberação. Cada estrutura possui uma função de validação das suas propriedades, usada pelos testes, e contabiliza comparações para os experimentos.

## Organização do repositório

```text
.
├── Makefile
├── README.md
├── src/                    # Código-fonte e cabeçalhos
├── tests/
│   ├── test_runner.c       # Testes automatizados
│   ├── casos_entrada/      # Script de comandos da aplicação
│   └── saidas_esperadas/   # Saída esperada do teste de integração
├── experimentos/
│   ├── scripts/            # Programas C, configuração, consolidação e gráficos
│   └── resultados/
│       ├── brutos/         # Uma linha por execução individual
│       ├── consolidados/   # Médias, desvios, mínimos, máximos e outliers
│       ├── graficos/       # PNGs gerados a partir dos consolidados
├── visualizacoes/          # Arquivos .dot e .png (make visualizar)
└── docs/                   # Relatório final (PDF)
```

Os arquivos de compilação ficam em `build/` (ignorado pelo `.gitignore`).

## Requisitos

- GCC (ou compilador C compatível com C11) e `make`;
- Python 3 com `matplotlib` (somente para `make graficos`);
- `valgrind` (opcional, para `make valgrind`);
- Graphviz, comando `dot` (opcional, para gerar os PNG);
- `gcov` (incluído com o GCC) e, opcionalmente, `lcov`/`genhtml` para o relatório HTML de cobertura.

**Compatibilidade:** todos os comandos de instalação, compilação, execução e experimentação apresentados neste documento são destinados a ambientes Linux. O projeto foi desenvolvido e testado no Fedora Linux 44.

Instalação das dependências opcionais no Fedora:

```bash
sudo dnf install graphviz valgrind lcov python3-matplotlib
```

### Ambiente de execução registrado

| Item | Valor |
|---|---|
| Sistema operacional | Fedora Linux 44 (Workstation Edition), x86_64 |
| Processador | 11th Gen Intel(R) Core(TM) i5-1135G7 @ 2,40 GHz (8 CPUs lógicas) |
| Memória RAM | 8 GB (7,5 GiB visíveis no `free -h`) |
| Compilador | GCC 16.2.1 20261029 (Red Hat 16.2.1-3) |
| Flags | `-Wall -Wextra -Wpedantic -std=c11 -O2` |
| Includes | `-Isrc` (`CPPFLAGS`) |
| Relógio das medições | `clock_gettime(CLOCK_MONOTONIC)` |
| Python dos gráficos | Python 3 com Matplotlib 3.10.8 |

Os comandos executados na raiz do projeto foram `make all tests experiments` e `make all-experiments`. O ambiente acima foi obtido do próprio sistema em que os experimentos foram executados; nenhum dado de hardware foi inventado.

O intervalo de 10 segundos entre repetições serve para **espaçar as medições**. Ele não garante que a máquina esteja livre de interferências externas (outros processos, escalonamento, frequência da CPU, cache etc.). Por isso os resultados são apresentados com média, desvio-padrão e identificação de possíveis outliers.

## Compilação e execução

Todos os comandos são executados na raiz do projeto.

```bash
make            # Compila a aplicação em build/trabalho_arvores
make run        # Compila (se preciso) e executa a aplicação interativa
```

Também é possível executar o binário diretamente:

```bash
./build/trabalho_arvores
```

## Aplicação: menu e exemplo de uso

O menu interativo oferece:

| Opção | Ação |
|---|---|
| 1 | Criar diretório |
| 2 | Criar arquivo |
| 3 | Listar conteúdo de diretório |
| 4 | Buscar por nome |
| 5 | Buscar por caminho (tradicional e AVL) |
| 6 | Remover arquivo |
| 7 | Remover diretório vazio |
| 8 | Remover diretório recursivamente |
| 9 | Calcular tamanho de diretório |
| 10 | Exibir árvore completa |
| 11 | Mostrar quantidade de arquivos e diretórios |
| 12 | Mostrar informações de um diretório |
| 13 | Demonstrar percursos DFS e BFS |
| 14 | Demonstrar conversão N-ária para binária (LCRS) |
| 15 | Demonstrar operações das estruturas |
| 0 | Sair |

Regras da hierarquia: os nomes são únicos dentro de cada diretório, a raiz `/` não pode ser removida e diretórios não vazios só são removidos de forma recursiva (opção 8). Toda criação e remoção atualiza a árvore N-ária e o índice AVL juntos.

Trecho de uma sessão real (as linhas com o texto do menu foram omitidas; os valores digitados após `Opção:`, `Caminho:` e `Tamanho em bytes:` estão indicados nos comentários):

```text
Opção: 1                      (Caminho: /docs)
OK: mkdir /docs

Opção: 2                      (Caminho: /docs/a.txt, Tamanho: 120)
OK: touch /docs/a.txt

Opção: 2                      (Caminho: /docs/b.txt, Tamanho: 300)
OK: touch /docs/b.txt

Opção: 3                      (Caminho: /docs)
Conteúdo de /docs:
[arq]  a.txt (120 bytes)
[arq]  b.txt (300 bytes)

Opção: 5                      (Caminho: /docs/a.txt)
Busca por caminho: /docs/a.txt
  tradicional: encontrado (2 comparações, 2 elementos analisados)
  AVL: encontrado (2 comparações)

Opção: 14
Árvore n-ária original:
/
  docs/
    a.txt (120 bytes)
Representação filho-esquerdo/irmão-direito:
/
  L:docs
    L:a.txt
Equivalência dos percursos: VALIDADA

Opção: 0
Aplicação encerrada.
```

O executor de comandos textuais (`mkdir`, `touch`, `tree`, `count`, `ls`, `find`, `path`, `size`, `info`, `dfs`, `bfs`, `convert`, `rm`, `rmdir`, `rm -r`, `quit`) é usado pelos testes de integração; um exemplo está em `tests/casos_entrada/aplicacao_basica.txt`.

## Testes, memória e cobertura

```bash
make tests      # Compila os testes
make test       # Compila e executa os testes
```

O `test_runner` verifica todas as estruturas (binária, BST, AVL, Rubro-Negra, árvore B, N-ária e conversor), a aplicação e um teste de integração que executa `tests/casos_entrada/aplicacao_basica.txt` e compara a saída com `tests/saidas_esperadas/aplicacao_basica.txt`. Na execução registrada: **4.696 verificações, 0 falhas**.

```bash
make valgrind   # Executa os testes sob Valgrind
make coverage   # Cobertura com gcov (e relatório HTML, se houver lcov)
```

O relatório HTML fica em `build/coverage/html/index.html`. Cobertura registrada: **73,1% das linhas** (2.287 de 3.129) e **92,4% das funções** (254 de 275); o menor valor é `app.c`, com 55,8%, por conter fluxos de menu e de erro não exercitados pelos testes automatizados. No Valgrind, o executável de testes registrou 3.521 alocações e 3.521 liberações, sem erros nem vazamentos. Esses números valem para os caminhos exercitados pelos testes.

Os experimentos 2, 3 e 4 também foram verificados sob Valgrind com `EXP_REPETICOES=1 EXP_INTERVALO_S=0` (para não somar o custo do Valgrind ao tempo): `exp_conversao` fez 36 alocações/liberações, `exp_aplicacao` 50.513 e `exp_btree` 265.415, todos com 0 bytes em uso ao final e 0 erros. O experimento 1 não foi repetido sob Valgrind porque a BST degenerada de 100.000 nós executa inserção e busca quadráticas; as mesmas estruturas são exercitadas pelos testes automatizados.

## Experimentos e gráficos

### Objetivo dos quatro experimentos

| Experimento | Cenários preservados | Métricas registradas por execução | CSV bruto |
|---|---|---|---|
| 1 — `exp_arvores` | BST, AVL e Rubro-Negra; N = 1.000, 10.000 e 100.000; inserção crescente e aleatória | Altura, comparações médias por busca, tempo de inserção, tempo de busca | `experimentos/resultados/brutos/resultados_arvores_brutos.csv` |
| 2 — `exp_btree` | Árvore B de ordens 4, 8 e 16 com 100.000 chaves | Altura, nós visitados por busca, tempo de busca, total de nós | `experimentos/resultados/brutos/resultados_btree_brutos.csv` |
| 3 — `exp_conversao` | Conversão N-ária → binária filho-esquerdo/irmão-direito (LCRS) | Tempo de conversão, nós convertidos, validação da pré-ordem | `experimentos/resultados/brutos/resultados_conversao_brutos.csv` |
| 4 — `exp_aplicacao` | Busca tradicional na hierarquia × busca no índice AVL | Elementos cadastrados, consultas, tempo de construção, tempo total/médio, comparações médias, elementos analisados médios | `experimentos/resultados/brutos/resultados_aplicacao_brutos.csv` |

As entradas são as mesmas para as estruturas comparadas. Em cada repetição as estruturas são **criadas do zero**, usadas, validadas e destruídas; nenhuma árvore é reutilizada entre repetições. As sementes aleatórias são fixas e documentadas em `experimentos/scripts/experimento_config.h`:

- experimento 1: `20240517`;
- experimento 2: `20240518`;
- experimento 4: `20240519`.

### Repetições e intervalos

A configuração padrão fica centralizada em `experimentos/scripts/experimento_config.h`:

```c
#define NUM_REPETICOES 5
#define INTERVALO_ENTRE_EXECUCOES_S 10
```

- Cada cenário é executado **5 vezes**.
- Entre duas execuções do mesmo cenário há uma espera real de **10 segundos**.
- A espera acontece **fora** das regiões cronometradas: nunca é somada ao tempo de inserção, busca ou conversão.
- Não há espera após a quinta e última execução do cenário.
- O experimento 1 executa cada combinação (estrutura, N, ordem) como um cenário independente. O experimento 2 faz o mesmo para cada ordem da árvore B. O experimento 3 repete a conversão. O experimento 4 repete o bloco com as duas abordagens sobre os mesmos dados e consultas.
- O intervalo apenas espaça as medições; não há garantia de que o computador esteja completamente livre de interferências externas.

Os valores podem ser alterados sem recompilar, por opções de linha de comando ou variáveis de ambiente, mantendo 5 e 10 como padrões:

```bash
./build/experimentos/exp_arvores --repeticoes 5 --intervalo 10
EXP_REPETICOES=3 EXP_INTERVALO_S=5 ./build/experimentos/exp_btree
```

### Como executar

```bash
make experiments       # Apenas compila os quatro programas
make run-experiments   # Executa os quatro com 5 repetições e 10 s entre elas
make consolidate       # Identifica outliers (IQR) e gera os CSVs consolidados
make graficos          # Consolida e gera os gráficos a partir dos consolidados
make all-experiments   # Fluxo completo: compila, executa, consolida e gera gráficos
```

`make all-experiments` interrompe o fluxo se algum experimento falhar, se uma validação de equivalência falhar, se houver busca divergente ou se o processo de consolidação encontrar dados incompletos.

Também é possível executar um programa isoladamente:

```bash
./build/experimentos/exp_arvores
./build/experimentos/exp_btree
./build/experimentos/exp_conversao
./build/experimentos/exp_aplicacao

# Parâmetros:
./build/experimentos/exp_aplicacao 50000 /tmp/aplicacao.csv
./build/experimentos/exp_arvores --csv /tmp/arvores.csv
./build/experimentos/exp_conversao --repeticoes 5 --intervalo 10
```

### Método de identificação de outliers

Para cada **cenário e métrica separadamente**:

1. Os valores são ordenados;
2. Calcula-se o primeiro quartil (Q1) e o terceiro quartil (Q3) por **interpolação linear na posição `(n - 1) × p`**, com `p = 0,25` e `p = 0,75` — com 5 valores, Q1 é o 2º valor ordenado e Q3 é o 4º;
3. Calcula-se `IQR = Q3 - Q1`;
4. Calculam-se os limites `Q1 - 1,5 × IQR` e `Q3 + 1,5 × IQR`;
5. Valores fora desses limites são registrados como possíveis outliers;
6. Esses valores são excluídos **somente das estatísticas finais** e permanecem intactos nos CSVs brutos.

O número de outliers e os próprios valores identificados são gravados nas colunas `<metrica>_outliers` e `<metrica>_valores_outliers` dos CSVs consolidados. Com apenas 5 execuções, o método tem limitações estatísticas; se nenhum valor ficar fora dos limites, todas as 5 medições são mantidas e isso é registrado normalmente (0 outliers).

### Cálculo das estatísticas

Depois do tratamento de outliers, para cada cenário e métrica:

- **Média aritmética** = soma das medições válidas ÷ quantidade de medições válidas;
- **Desvio-padrão amostral** = `sqrt(Σ(xᵢ - média)² / (n - 1))`, em que `n` é a quantidade de medições válidas;
- **Mínimo** e **máximo** são calculados sobre as medições válidas;
- São registrados o total de execuções, o total de execuções válidas e quantos outliers foram descartados.

Métricas determinísticas (por exemplo, altura com a mesma entrada e a mesma ordem de inserção) aparecem com os valores observados; o desvio-padrão zero não deve ser interpretado como “variação de desempenho”, mas como ausência de variação naquela métrica.

### Organização dos resultados

```text
experimentos/resultados/
├── brutos/          # Uma linha por execução individual, para auditoria
├── consolidados/    # Uma linha por cenário, com média, DP, mín./máx. e outliers
├── graficos/        # PNGs gerados a partir dos consolidados
```

Os CSVs brutos preservam cada execução. Os CSVs consolidados **não sobrescrevem** os brutos: são gravados em outro diretório. Os gráficos usam exclusivamente os consolidados e mostram a média; quando faz sentido, usam o desvio-padrão como barra de erro.

Arquivos consolidados em `experimentos/resultados/consolidados/`:

- `resultados_arvores.csv`
- `resultados_btree.csv`
- `resultados_conversao.csv`
- `resultados_aplicacao.csv`

Gráficos gerados em `experimentos/resultados/graficos/`:

- `grafico_altura.png`
- `grafico_comparacoes.png`
- `grafico_tempo_insercao.png`
- `grafico_tempo_busca.png`
- `grafico_btree_altura.png`
- `grafico_btree_visitados.png`
- `grafico_aplicacao_tempo.png`
- `grafico_aplicacao_comparacoes.png`
- `grafico_conversao_tempo.png` (gráfico adicional do experimento 3)

## Visualização com Graphviz

```bash
make visualizar
```

Gera em `visualizacoes/` os arquivos `.dot` de `binaria`, `bst`, `avl`, `rubro_negra`, `btree`, `n_aria` e `conversor`, e os `.png` correspondentes quando o comando `dot` está instalado (sem ele, só os `.dot` são gerados).

Também é possível gerar uma estrutura isolada:

```bash
./build/visualizar all visualizacoes
./build/visualizar avl visualizacoes
./build/visualizar naria visualizacoes
```

## Comandos do Makefile

| Comando | Descrição |
|---|---|
| `make` | Compila a aplicação. |
| `make run` | Executa a aplicação interativa. |
| `make tests` | Compila os testes. |
| `make test` | Compila e executa os testes. |
| `make experiments` | Compila os experimentos (não os executa). |
| `make run-experiments` | Executa os quatro experimentos com 5 repetições e 10 s entre repetições (configurável por `EXP_REPETICOES` e `EXP_INTERVALO_S`). |
| `make consolidate` | Identifica outliers por IQR e gera os CSVs consolidados a partir dos brutos. |
| `make graficos` | Executa a consolidação e gera os gráficos a partir dos CSVs consolidados. |
| `make all-experiments` | Fluxo completo: compila, executa, consolida e gera os gráficos. |
| `make coverage` | Mede a cobertura dos testes com `gcov`/`lcov`. |
| `make visualizar` | Gera os `.dot` e `.png` das estruturas. |
| `make valgrind` | Executa os testes sob Valgrind. |
| `make clean` | Remove `build/` **e a pasta `visualizacoes/`**. |

> **Atenção:** `make clean` também apaga `visualizacoes/`. Se quiser manter os diagramas, copie a pasta antes ou rode `make visualizar` depois.

## Limitações

- São apenas 5 execuções por cenário; o tratamento por IQR é descritivo e tem poder estatístico limitado, especialmente se os tempos forem muito próximos.
- O intervalo de 10 s espaça as medições, mas não isola a máquina de outros processos, variações de frequência da CPU, cache e escalonamento.
- O experimento 4 usa uma única forma de hierarquia (100 diretórios com 100 arquivos cada, larga e rasa); o ganho do índice AVL pode ser menor em outras formas.
- A árvore B armazena apenas chaves inteiras (`long`) e aceita somente ordens pares.
- A cobertura de linhas é de 73,1%, e a de `app.c`, de 55,8%.