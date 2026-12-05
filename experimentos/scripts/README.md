# Experimentos

Esta pasta reúne os quatro programas de experimento, a configuração comum, o
consolidador estatístico e o gerador de gráficos. O alvo `make experiments`
apenas compila os binários em `build/experimentos/`; para executar o fluxo
completo use `make all-experiments` na raiz do projeto.

| Programa | CSV bruto padrão | Descrição |
|---|---|---|
| `exp_arvores` | `experimentos/resultados/brutos/resultados_arvores_brutos.csv` | BST × AVL × Rubro-Negra (1.000, 10.000 e 100.000 chaves; inserção crescente e aleatória) |
| `exp_btree` | `experimentos/resultados/brutos/resultados_btree_brutos.csv` | Árvore B de ordens 4, 8 e 16 com 100.000 chaves |
| `exp_conversao` | `experimentos/resultados/brutos/resultados_conversao_brutos.csv` | Conversão N-ária → binária LCRS e validação da pré-ordem |
| `exp_aplicacao` | `experimentos/resultados/brutos/resultados_aplicacao_brutos.csv` | Busca tradicional na N-ária × busca no índice AVL |

Cada cenário é executado **5 vezes**, com **10 segundos** de espera entre
repetições do mesmo cenário (fora das regiões cronometradas). Os padrões ficam
em `experimento_config.h`:

```c
#define NUM_REPETICOES 5
#define INTERVALO_ENTRE_EXECUCOES_S 10
```

As sementes aleatórias também são fixas nesse cabeçalho. Cada repetição cria
estruturas novas, usa as mesmas entradas das demais estruturas comparadas,
valida o resultado e libera toda a memória.

## Execução manual (a partir da raiz do projeto)

```bash
make experiments

./build/experimentos/exp_arvores
./build/experimentos/exp_btree
./build/experimentos/exp_conversao
./build/experimentos/exp_aplicacao
```

Os programas aceitam `--repeticoes N`, `--intervalo S` e `--csv CAMINHO` (ou um
caminho posicional para o CSV). O experimento 4 aceita também `--arquivos N` ou
um primeiro argumento posicional com a quantidade de arquivos:

```bash
./build/experimentos/exp_arvores --repeticoes 3 --intervalo 5 --csv /tmp/arvores.csv
EXP_REPETICOES=1 EXP_INTERVALO_S=0 ./build/experimentos/exp_conversao
./build/experimentos/exp_aplicacao 50000 /tmp/aplicacao.csv
```

## Consolidação e gráficos

```bash
make consolidate   # outliers por IQR + médias/desvios/mín./máx.
make graficos      # consolida e gera os gráficos a partir dos consolidados
make all-experiments
```

O consolidador lê os CSV brutos e grava, em
`experimentos/resultados/consolidados/`, os arquivos:

- `resultados_arvores.csv`
- `resultados_btree.csv`
- `resultados_conversao.csv`
- `resultados_aplicacao.csv`

Para cada cenário e métrica, os valores são ordenados; Q1 e Q3 são obtidos por
interpolação linear em `(n - 1) × p`, com `p = 0,25` e `p = 0,75`; o IQR é
`Q3 - Q1`; valores fora de `Q1 - 1,5 × IQR` e `Q3 + 1,5 × IQR` são registrados
como outliers e excluídos apenas das estatísticas finais. Os valores brutos são
preservados. A média é aritmética e o desvio-padrão é amostral
(`sqrt(Σ(xᵢ - média)² / (n - 1))`).

O gerador de gráficos lê exclusivamente os CSVs consolidados e salva os PNGs em
`experimentos/resultados/graficos/`. Quando há desvio-padrão, ele é usado como
barra de erro. Nenhum dado é inventado: arquivos ausentes ou incompletos fazem o
respectivo gráfico ser ignorado ou o fluxo falhar na validação mínima de
execuções.

## Arquivos auxiliares

- `experimento_config.h`: repetições, intervalo e sementes.
- `experimento_util.h`: relógio monotônico, espera, opções de linha de comando e
  criação de diretórios.
- `consolidar_resultados.py`: estatísticas, IQR e CSVs consolidados.
- `gerar_graficos.py`: gráficos a partir dos consolidados.
