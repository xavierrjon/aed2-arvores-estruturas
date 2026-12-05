/*
 * Experimento 1: BST vs AVL vs Rubro-Negra.
 *
 * Metodologia:
 *   - cada cenário (estrutura, N, ordem de inserção) é executado 5 vezes;
 *   - a mesma sequência de chaves e a mesma sequência de consultas são usadas
 *     em todas as estruturas e em todas as repetições;
 *   - cada repetição cria uma árvore nova e a destrói ao final;
 *   - há um intervalo de 10 s entre repetições do mesmo cenário, sempre fora
 *     das regiões cronometradas;
 *   - não há espera após a última repetição do cenário.
 *
 * Saída bruta:
 *   experimentos/resultados/brutos/resultados_arvores_brutos.csv
 *
 * Uso:
 *   exp_arvores [--repeticoes N] [--intervalo S] [--csv CAMINHO] [CAMINHO]
 * Os padrões também podem ser definidos por EXP_REPETICOES e EXP_INTERVALO_S.
 */
#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../../src/avl.h"
#include "../../src/bst.h"
#include "../../src/rb.h"
#include "experimento_config.h"
#include "experimento_util.h"

#define CSV_PADRAO \
    "experimentos/resultados/brutos/resultados_arvores_brutos.csv"

typedef struct ResultadoArvore {
    size_t altura;
    double comparacoes_medias;
    double tempo_insercao_s;
    double tempo_busca_s;
} ResultadoArvore;

static int comparar_long(const void *a, const void *b)
{
    long x = *(const long *)a;
    long y = *(const long *)b;
    return (x > y) - (x < y);
}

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

static void embaralhar(size_t *vetor, size_t n)
{
    size_t i;
    for (i = n; i > 1; i--) {
        size_t j = aleatorio(i);
        size_t tmp = vetor[i - 1];
        vetor[i - 1] = vetor[j];
        vetor[j] = tmp;
    }
}

static void embaralhar_long(long *vetor, size_t n)
{
    size_t i;
    for (i = n; i > 1; i--) {
        size_t j = aleatorio(i);
        long tmp = vetor[i - 1];
        vetor[i - 1] = vetor[j];
        vetor[j] = tmp;
    }
}

static void imprimir_linha(FILE *csv, const char *estrutura, size_t n,
                           const char *ordem, unsigned int execucao,
                           const ResultadoArvore *resultado)
{
    fprintf(csv, "%s,%zu,%s,%u,%zu,%.9f,%.9f,%.9f,1\n", estrutura, n, ordem,
            execucao, resultado->altura, resultado->comparacoes_medias,
            resultado->tempo_insercao_s, resultado->tempo_busca_s);
}

static int executar_bst(size_t n, const long *chaves, const size_t *consulta,
                        ResultadoArvore *resultado)
{
    BST *arvore = bst_criar(comparar_long, NULL, NULL);
    size_t i;
    size_t faltando = 0;
    size_t comparacoes;
    double inicio;
    char erro[256];

    if (arvore == NULL) {
        fprintf(stderr, "Falha ao criar BST\n");
        return -1;
    }

    inicio = exp_agora();
    for (i = 0; i < n; i++) {
        if (bst_inserir(arvore, (void *)&chaves[i], NULL) != 1) {
            fprintf(stderr, "Falha de inserção na BST (posição %zu)\n", i);
            bst_destruir(arvore);
            return -1;
        }
    }
    resultado->tempo_insercao_s = exp_agora() - inicio;

    if (bst_tamanho(arvore) != n) {
        fprintf(stderr, "BST com tamanho inconsistente: %zu != %zu\n",
                bst_tamanho(arvore), n);
        bst_destruir(arvore);
        return -1;
    }

    bst_resetar_comparacoes(arvore);
    inicio = exp_agora();
    for (i = 0; i < n; i++) {
        if (!bst_buscar(arvore, &chaves[consulta[i]], NULL)) {
            faltando++;
        }
    }
    resultado->tempo_busca_s = exp_agora() - inicio;
    comparacoes = bst_comparacoes(arvore);
    resultado->altura = bst_altura(arvore);
    resultado->comparacoes_medias = (double)comparacoes / (double)n;

    if (faltando != 0) {
        fprintf(stderr, "BST: %zu chaves não encontradas na busca\n", faltando);
        bst_destruir(arvore);
        return -1;
    }

    /*
     * A validação recursiva da BST é evitada apenas na árvore degenerada de
     * 100.000 nós (profundidade 100.000), para não arriscar estouro de pilha.
     * Nesse caso, a consistência é conferida por tamanho e por todas as
     * buscas terem encontrado as chaves.
     */
    if (resultado->altura <= 10000) {
        if (!bst_validar(arvore, erro, sizeof(erro))) {
            fprintf(stderr, "BST inválida: %s\n", erro);
            bst_destruir(arvore);
            return -1;
        }
    }

    bst_destruir(arvore);
    return 0;
}

static int executar_avl(size_t n, const long *chaves, const size_t *consulta,
                        ResultadoArvore *resultado)
{
    AVL *arvore = avl_criar(comparar_long, NULL, NULL);
    size_t i;
    size_t faltando = 0;
    size_t comparacoes;
    double inicio;
    char erro[256];

    if (arvore == NULL) {
        fprintf(stderr, "Falha ao criar AVL\n");
        return -1;
    }

    inicio = exp_agora();
    for (i = 0; i < n; i++) {
        if (avl_inserir(arvore, (void *)&chaves[i], NULL) != 1) {
            fprintf(stderr, "Falha de inserção na AVL (posição %zu)\n", i);
            avl_destruir(arvore);
            return -1;
        }
    }
    resultado->tempo_insercao_s = exp_agora() - inicio;

    if (avl_tamanho(arvore) != n) {
        fprintf(stderr, "AVL com tamanho inconsistente: %zu != %zu\n",
                avl_tamanho(arvore), n);
        avl_destruir(arvore);
        return -1;
    }

    avl_resetar_comparacoes(arvore);
    inicio = exp_agora();
    for (i = 0; i < n; i++) {
        if (!avl_buscar(arvore, &chaves[consulta[i]], NULL)) {
            faltando++;
        }
    }
    resultado->tempo_busca_s = exp_agora() - inicio;
    comparacoes = avl_comparacoes(arvore);
    resultado->altura = avl_altura(arvore);
    resultado->comparacoes_medias = (double)comparacoes / (double)n;

    if (faltando != 0) {
        fprintf(stderr, "AVL: %zu chaves não encontradas na busca\n", faltando);
        avl_destruir(arvore);
        return -1;
    }
    if (!avl_validar(arvore, erro, sizeof(erro))) {
        fprintf(stderr, "AVL inválida: %s\n", erro);
        avl_destruir(arvore);
        return -1;
    }

    avl_destruir(arvore);
    return 0;
}

static int executar_rb(size_t n, const long *chaves, const size_t *consulta,
                       ResultadoArvore *resultado)
{
    RB *arvore = rb_criar(comparar_long, NULL, NULL);
    size_t i;
    size_t faltando = 0;
    size_t comparacoes;
    double inicio;
    char erro[256];

    if (arvore == NULL) {
        fprintf(stderr, "Falha ao criar Rubro-Negra\n");
        return -1;
    }

    inicio = exp_agora();
    for (i = 0; i < n; i++) {
        if (rb_inserir(arvore, (void *)&chaves[i], NULL) != 1) {
            fprintf(stderr, "Falha de inserção na Rubro-Negra (posição %zu)\n",
                    i);
            rb_destruir(arvore);
            return -1;
        }
    }
    resultado->tempo_insercao_s = exp_agora() - inicio;

    if (rb_tamanho(arvore) != n) {
        fprintf(stderr, "Rubro-Negra com tamanho inconsistente: %zu != %zu\n",
                rb_tamanho(arvore), n);
        rb_destruir(arvore);
        return -1;
    }

    rb_resetar_comparacoes(arvore);
    inicio = exp_agora();
    for (i = 0; i < n; i++) {
        if (!rb_buscar(arvore, &chaves[consulta[i]], NULL)) {
            faltando++;
        }
    }
    resultado->tempo_busca_s = exp_agora() - inicio;
    comparacoes = rb_comparacoes(arvore);
    resultado->altura = rb_altura(arvore);
    resultado->comparacoes_medias = (double)comparacoes / (double)n;

    if (faltando != 0) {
        fprintf(stderr, "Rubro-Negra: %zu chaves não encontradas na busca\n",
                faltando);
        rb_destruir(arvore);
        return -1;
    }
    if (!rb_validar(arvore, erro, sizeof(erro))) {
        fprintf(stderr, "Rubro-Negra inválida: %s\n", erro);
        rb_destruir(arvore);
        return -1;
    }

    rb_destruir(arvore);
    return 0;
}

static int executar_estrutura(const char *estrutura, size_t n,
                              const char *ordem, const long *chaves,
                              const size_t *consulta, unsigned int execucao,
                              FILE *csv)
{
    ResultadoArvore resultado;
    int status;

    memset(&resultado, 0, sizeof(resultado));
    if (strcmp(estrutura, "BST") == 0) {
        status = executar_bst(n, chaves, consulta, &resultado);
    } else if (strcmp(estrutura, "AVL") == 0) {
        status = executar_avl(n, chaves, consulta, &resultado);
    } else {
        status = executar_rb(n, chaves, consulta, &resultado);
    }
    if (status != 0) {
        return -1;
    }
    imprimir_linha(csv, estrutura, n, ordem, execucao, &resultado);
    fflush(csv);
    printf("  %s N=%zu %s execução %u: altura=%zu, comparações=%.6f, "
           "inserção=%.9f s, busca=%.9f s\n",
           estrutura, n, ordem, execucao, resultado.altura,
           resultado.comparacoes_medias, resultado.tempo_insercao_s,
           resultado.tempo_busca_s);
    fflush(stdout);
    return 0;
}

static int executar_cenario(const char *estrutura, size_t n, const char *ordem,
                            const long *chaves, const size_t *consulta,
                            const ExpOpcoes *opcoes, FILE *csv)
{
    unsigned int repeticao;
    for (repeticao = 1; repeticao <= opcoes->repeticoes; repeticao++) {
        if (executar_estrutura(estrutura, n, ordem, chaves, consulta,
                               repeticao, csv) != 0) {
            return -1;
        }
        if (repeticao < opcoes->repeticoes) {
            printf("  aguardando %u s antes da próxima execução de %s N=%zu %s\n",
                   opcoes->intervalo_s, estrutura, n, ordem);
            fflush(stdout);
            exp_dormir(opcoes->intervalo_s);
        }
    }
    return 0;
}

int main(int argc, char **argv)
{
    const size_t tamanhos[] = {1000, 10000, 100000};
    const char *estruturas[] = {"BST", "AVL", "Rubro-Negra"};
    const char *ordens[] = {"crescente", "aleatoria"};
    ExpOpcoes opcoes;
    FILE *csv;
    size_t t;
    size_t o;
    size_t e;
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
    exp_imprimir_config("Experimento 1: BST × AVL × Rubro-Negra", &opcoes);

    csv = fopen(opcoes.csv, "w");
    if (csv == NULL) {
        fprintf(stderr, "Não foi possível abrir %s\n", opcoes.csv);
        return 1;
    }
    fprintf(csv,
            "estrutura,N,ordem_insercao,execucao,altura,comparacoes_medias,"
            "tempo_insercao_s,tempo_busca_s,valido\n");

    for (t = 0; t < sizeof(tamanhos) / sizeof(tamanhos[0]); t++) {
        size_t n = tamanhos[t];
        long *crescente = (long *)malloc(n * sizeof(*crescente));
        long *aleatoria = (long *)malloc(n * sizeof(*aleatoria));
        size_t *consulta_crescente =
            (size_t *)malloc(n * sizeof(*consulta_crescente));
        size_t *consulta_aleatoria =
            (size_t *)malloc(n * sizeof(*consulta_aleatoria));
        size_t i;

        if (crescente == NULL || aleatoria == NULL ||
            consulta_crescente == NULL || consulta_aleatoria == NULL) {
            fprintf(stderr, "Memória insuficiente para N=%zu\n", n);
            free(crescente);
            free(aleatoria);
            free(consulta_crescente);
            free(consulta_aleatoria);
            fclose(csv);
            return 1;
        }

        for (i = 0; i < n; i++) {
            crescente[i] = (long)(i + 1);
            aleatoria[i] = crescente[i];
            consulta_crescente[i] = i;
            consulta_aleatoria[i] = i;
        }
        /* Sementes fixas: documentadas no README. */
        srand(SEMENTE_ARVORES + (unsigned int)n);
        embaralhar_long(aleatoria, n);
        srand(SEMENTE_ARVORES + 1000000u + (unsigned int)n);
        embaralhar(consulta_aleatoria, n);

        for (o = 0; o < sizeof(ordens) / sizeof(ordens[0]); o++) {
            const long *chaves =
                (o == 0) ? crescente : (const long *)aleatoria;
            const size_t *consulta =
                (o == 0) ? consulta_crescente
                         : (const size_t *)consulta_aleatoria;
            printf("\nCenário N=%zu, inserção %s\n", n, ordens[o]);
            fflush(stdout);
            for (e = 0; e < sizeof(estruturas) / sizeof(estruturas[0]); e++) {
                if (executar_cenario(estruturas[e], n, ordens[o], chaves,
                                     consulta, &opcoes, csv) != 0) {
                    free(crescente);
                    free(aleatoria);
                    free(consulta_crescente);
                    free(consulta_aleatoria);
                    fclose(csv);
                    return 1;
                }
            }
        }

        free(crescente);
        free(aleatoria);
        free(consulta_crescente);
        free(consulta_aleatoria);
    }

    fclose(csv);
    printf("\nResultados brutos salvos em %s\n", opcoes.csv);
    return 0;
}
