/*
 * Experimento 2: Árvore B com ordens 4, 8 e 16 e 100.000 chaves.
 *
 * Metodologia:
 *   - cada ordem é um cenário executado 5 vezes;
 *   - o mesmo conjunto de chaves e a mesma sequência de consultas são usados
 *     em todas as ordens e repetições;
 *   - cada repetição reconstrói a árvore e a libera ao final;
 *   - intervalo de 10 s entre repetições, fora da região cronometrada.
 *
 * Saída bruta:
 *   experimentos/resultados/brutos/resultados_btree_brutos.csv
 */
#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../../src/btree.h"
#include "experimento_config.h"
#include "experimento_util.h"

#define CSV_PADRAO "experimentos/resultados/brutos/resultados_btree_brutos.csv"

static size_t aleatorio(size_t limite)
{
    unsigned long long r;
    if (limite == 0) {
        return 0;
    }
    r = ((unsigned long long)(unsigned)rand() << 30) ^
        ((unsigned long long)(unsigned)rand() << 15) ^
        (unsigned long long)(unsigned)rand();
    return (size_t)(r % limite);
}

static void embaralhar(long *vetor, size_t n)
{
    size_t i;
    for (i = n; i > 1; i--) {
        size_t j = aleatorio(i);
        long tmp = vetor[i - 1];
        vetor[i - 1] = vetor[j];
        vetor[j] = tmp;
    }
}

static int executar_ordem(int ordem, const long *chaves, const long *consultas,
                          size_t n, unsigned int execucao, FILE *csv)
{
    BTree *arvore = btree_criar(ordem);
    size_t i;
    size_t faltando = 0;
    size_t visitados;
    double inicio;
    double tempo_busca;
    char erro[256];
    size_t altura;
    size_t nos_totais;

    if (arvore == NULL) {
        fprintf(stderr, "Falha ao criar árvore B de ordem %d\n", ordem);
        return -1;
    }

    for (i = 0; i < n; i++) {
        if (btree_inserir(arvore, chaves[i]) != 1) {
            fprintf(stderr, "Falha de inserção na árvore B(%d), posição %zu\n",
                    ordem, i);
            btree_destruir(arvore);
            return -1;
        }
    }
    if (btree_quantidade(arvore) != n) {
        fprintf(stderr, "Árvore B(%d) com quantidade inconsistente: %zu != %zu\n",
                ordem, btree_quantidade(arvore), n);
        btree_destruir(arvore);
        return -1;
    }
    if (!btree_validar(arvore, erro, sizeof(erro))) {
        fprintf(stderr, "Árvore B(%d) inválida: %s\n", ordem, erro);
        btree_destruir(arvore);
        return -1;
    }

    btree_resetar_visitados(arvore);
    inicio = exp_agora();
    for (i = 0; i < n; i++) {
        if (!btree_buscar(arvore, consultas[i])) {
            faltando++;
        }
    }
    tempo_busca = exp_agora() - inicio;
    visitados = btree_visitados(arvore);
    altura = btree_altura(arvore);
    nos_totais = btree_nos(arvore);

    if (faltando != 0) {
        fprintf(stderr, "Árvore B(%d): %zu chaves não encontradas na busca\n",
                ordem, faltando);
        btree_destruir(arvore);
        return -1;
    }

    fprintf(csv, "%d,%zu,%u,%zu,%.9f,%.9f,%zu,1\n", ordem, n, execucao,
            altura, (double)visitados / (double)n, tempo_busca, nos_totais);
    fflush(csv);
    printf("  ordem %d execução %u: altura=%zu, nós visitados=%.6f, "
           "busca=%.9f s, nós totais=%zu\n",
           ordem, execucao, altura, (double)visitados / (double)n,
           tempo_busca, nos_totais);
    fflush(stdout);

    btree_destruir(arvore);
    return 0;
}

int main(int argc, char **argv)
{
    const int ordens[] = {4, 8, 16};
    const size_t n = 100000;
    ExpOpcoes opcoes;
    FILE *csv;
    long *chaves;
    long *consultas;
    size_t i;
    size_t o;
    unsigned int repeticao;
    int argumentos;

    exp_opcoes_iniciar(&opcoes, CSV_PADRAO);
    argumentos = exp_processar_args(&opcoes, argc, argv);
    if (argumentos == 1) {
        printf("Uso: %s [--repeticoes N] [--intervalo S] [--csv CAMINHO] "
               "[CAMINHO]\n",
               argv[0]);
        return 0;
    }
    if (argumentos != 0) {
        fprintf(stderr,
                "Argumentos inválidos. Use --help para ver as opções.\n");
        return 1;
    }
    if (!exp_criar_pastas_do_arquivo(opcoes.csv)) {
        fprintf(stderr, "Não foi possível criar as pastas de %s\n", opcoes.csv);
        return 1;
    }
    exp_imprimir_config("Experimento 2: Árvore B (ordens 4, 8 e 16)", &opcoes);

    chaves = (long *)malloc(n * sizeof(*chaves));
    consultas = (long *)malloc(n * sizeof(*consultas));
    if (chaves == NULL || consultas == NULL) {
        fprintf(stderr, "Memória insuficiente\n");
        free(chaves);
        free(consultas);
        return 1;
    }
    for (i = 0; i < n; i++) {
        chaves[i] = (long)(i + 1);
        consultas[i] = chaves[i];
    }
    srand(SEMENTE_BTREE);
    embaralhar(chaves, n);
    srand(SEMENTE_BTREE + 1u);
    embaralhar(consultas, n);

    csv = fopen(opcoes.csv, "w");
    if (csv == NULL) {
        fprintf(stderr, "Não foi possível abrir %s\n", opcoes.csv);
        free(chaves);
        free(consultas);
        return 1;
    }
    fprintf(csv,
            "ordem,N,execucao,altura,nos_visitados_medios,tempo_busca_s,"
            "nos_totais,valido\n");

    for (o = 0; o < sizeof(ordens) / sizeof(ordens[0]); o++) {
        printf("\nCenário Árvore B ordem %d\n", ordens[o]);
        fflush(stdout);
        for (repeticao = 1; repeticao <= opcoes.repeticoes; repeticao++) {
            if (executar_ordem(ordens[o], chaves, consultas, n, repeticao,
                               csv) != 0) {
                fclose(csv);
                free(chaves);
                free(consultas);
                return 1;
            }
            if (repeticao < opcoes.repeticoes) {
                printf("  aguardando %u s antes da próxima execução da ordem %d\n",
                       opcoes.intervalo_s, ordens[o]);
                fflush(stdout);
                exp_dormir(opcoes.intervalo_s);
            }
        }
    }

    fclose(csv);
    free(chaves);
    free(consultas);
    printf("\nResultados brutos salvos em %s\n", opcoes.csv);
    return 0;
}
