/*
 * Experimento 3: conversão n-ária -> binária (filho-esquerdo/irmão-direito).
 *
 * Em cada repetição:
 *   1. cria uma nova árvore n-ária de exemplo;
 *   2. cronometra somente a conversão;
 *   3. percorre o pré-ordem das duas representações e compara os resultados;
 *   4. registra tempo, quantidade de nós convertidos e validade;
 *   5. libera as duas estruturas.
 *
 * Saída bruta:
 *   experimentos/resultados/brutos/resultados_conversao_brutos.csv
 */
#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../../src/conversor.h"
#include "../../src/n_aria.h"
#include "experimento_config.h"
#include "experimento_util.h"

#define CSV_PADRAO \
    "experimentos/resultados/brutos/resultados_conversao_brutos.csv"

typedef struct ListaNomes {
    const char **itens;
    size_t quantidade;
    size_t capacidade;
    int falhou;
} ListaNomes;

static int lista_adicionar(ListaNomes *lista, const char *nome)
{
    if (lista->falhou) {
        return 0;
    }
    if (lista->quantidade == lista->capacidade) {
        size_t nova = lista->capacidade == 0 ? 16 : lista->capacidade * 2;
        const char **tmp = (const char **)realloc(
            lista->itens, nova * sizeof(*lista->itens));
        if (tmp == NULL) {
            lista->falhou = 1;
            return 0;
        }
        lista->itens = tmp;
        lista->capacidade = nova;
    }
    lista->itens[lista->quantidade++] = nome;
    return 1;
}

static void coletar_n_aria(NAriaNo *no, void *ctx)
{
    ListaNomes *lista = (ListaNomes *)ctx;
    lista_adicionar(lista, n_aria_nome(no));
}

static void coletar_binaria(const ConversorNo *no, ListaNomes *lista)
{
    if (no == NULL || lista->falhou) {
        return;
    }
    lista_adicionar(lista, n_aria_nome(no->origem));
    coletar_binaria(no->esq, lista);
    coletar_binaria(no->dir, lista);
}

static void imprimir_pre_ordem_binaria(const ConversorNo *no, FILE *saida)
{
    if (no == NULL) {
        return;
    }
    fprintf(saida, "%s ", n_aria_nome(no->origem));
    imprimir_pre_ordem_binaria(no->esq, saida);
    imprimir_pre_ordem_binaria(no->dir, saida);
}

static void imprimir_nome_n_aria(NAriaNo *no, void *ctx)
{
    FILE *saida = (FILE *)ctx;
    fprintf(saida, "%s ", n_aria_nome(no));
}

/*
 * Compara o pré-ordem da n-ária com o pré-ordem da representação binária já
 * convertida, sem realizar uma segunda conversão.
 */
static int comparar_pre_ordens(const NAria *arvore, const ConversorNo *binaria,
                               char *erro, size_t tamanho_erro)
{
    ListaNomes lista_n;
    ListaNomes lista_b;
    size_t i;
    int ok = 1;

    lista_n.itens = NULL;
    lista_n.quantidade = 0;
    lista_n.capacidade = 0;
    lista_n.falhou = 0;
    lista_b = lista_n;

    n_aria_dfs(n_aria_raiz(arvore), coletar_n_aria, &lista_n);
    coletar_binaria(binaria, &lista_b);

    if (lista_n.falhou || lista_b.falhou) {
        snprintf(erro, tamanho_erro, "falha de alocação ao validar");
        ok = 0;
    } else if (lista_n.quantidade != lista_b.quantidade) {
        snprintf(erro, tamanho_erro,
                 "quantidade de nós diferente (%zu na n-ária, %zu na binária)",
                 lista_n.quantidade, lista_b.quantidade);
        ok = 0;
    } else {
        for (i = 0; i < lista_n.quantidade; i++) {
            if (strcmp(lista_n.itens[i], lista_b.itens[i]) != 0) {
                snprintf(erro, tamanho_erro,
                         "divergência no pré-ordem na posição %zu ('%s' != '%s')",
                         i, lista_n.itens[i], lista_b.itens[i]);
                ok = 0;
                break;
            }
        }
    }

    free(lista_n.itens);
    free(lista_b.itens);
    return ok;
}

static NAria *construir_exemplo(void)
{
    NAria *arvore = n_aria_criar("/");
    if (arvore == NULL) {
        return NULL;
    }
    if (n_aria_criar_diretorio(arvore, "/docs", NULL) != N_ARIA_OK ||
        n_aria_criar_diretorio(arvore, "/fotos", NULL) != N_ARIA_OK ||
        n_aria_criar_diretorio(arvore, "/docs/aed", NULL) != N_ARIA_OK ||
        n_aria_criar_arquivo(arvore, "/docs/leia.txt", 120, NULL) != N_ARIA_OK ||
        n_aria_criar_arquivo(arvore, "/docs/aed/arvores.c", 4096, NULL) !=
            N_ARIA_OK ||
        n_aria_criar_arquivo(arvore, "/docs/aed/lista.c", 2048, NULL) !=
            N_ARIA_OK ||
        n_aria_criar_arquivo(arvore, "/fotos/praia.jpg", 300000, NULL) !=
            N_ARIA_OK ||
        n_aria_criar_diretorio(arvore, "/fotos/2026", NULL) != N_ARIA_OK ||
        n_aria_criar_arquivo(arvore, "/fotos/2026/ferias.jpg", 500000, NULL) !=
            N_ARIA_OK) {
        n_aria_destruir(arvore);
        return NULL;
    }
    return arvore;
}

int main(int argc, char **argv)
{
    ExpOpcoes opcoes;
    FILE *csv;
    unsigned int repeticao;
    int argumentos;
    int falhou = 0;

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
    exp_imprimir_config("Experimento 3: conversão N-ária -> LCRS", &opcoes);

    csv = fopen(opcoes.csv, "w");
    if (csv == NULL) {
        fprintf(stderr, "Não foi possível abrir %s\n", opcoes.csv);
        return 1;
    }
    fprintf(csv, "execucao,tempo_conversao_s,nos_convertidos,validado\n");

    for (repeticao = 1; repeticao <= opcoes.repeticoes; repeticao++) {
        NAria *arvore = construir_exemplo();
        ConversorNo *binaria;
        char erro[256];
        double inicio;
        double tempo_conversao;
        size_t nos_convertidos;
        int validado;

        if (arvore == NULL) {
            fprintf(stderr, "Falha ao construir a árvore de exemplo\n");
            fclose(csv);
            return 1;
        }

        inicio = exp_agora();
        binaria = conversor_de_n_aria(n_aria_raiz(arvore));
        tempo_conversao = exp_agora() - inicio;

        if (binaria == NULL) {
            fprintf(stderr, "Falha na conversão (repetição %u)\n", repeticao);
            n_aria_destruir(arvore);
            fclose(csv);
            return 1;
        }

        nos_convertidos = conversor_tamanho(binaria);
        if (nos_convertidos != n_aria_quantidade(arvore)) {
            snprintf(erro, sizeof(erro),
                     "quantidade convertida (%zu) diferente da n-ária (%zu)",
                     nos_convertidos, n_aria_quantidade(arvore));
            validado = 0;
        } else {
            validado = comparar_pre_ordens(arvore, binaria, erro, sizeof(erro));
        }

        if (repeticao == 1) {
            printf("\nÁrvore n-ária original:\n");
            conversor_imprimir_n_aria(n_aria_raiz(arvore), stdout);
            printf("\nPré-ordem n-ária: ");
            n_aria_dfs(n_aria_raiz(arvore), imprimir_nome_n_aria, stdout);
            printf("\nRepresentação LCRS:\n");
            conversor_imprimir(binaria, stdout);
            printf("\nPré-ordem binária: ");
            imprimir_pre_ordem_binaria(binaria, stdout);
            printf("\n");
        }

        fprintf(csv, "%u,%.9f,%zu,%d\n", repeticao, tempo_conversao,
                nos_convertidos, validado ? 1 : 0);
        fflush(csv);
        printf("  execução %u: nós=%zu, tempo=%.9f s, equivalência=%s\n",
               repeticao, nos_convertidos, tempo_conversao,
               validado ? "VALIDADA" : "FALHOU");
        if (!validado) {
            fprintf(stderr, "  erro: %s\n", erro);
            falhou = 1;
        }
        fflush(stdout);

        conversor_destruir(binaria);
        n_aria_destruir(arvore);

        if (falhou) {
            break;
        }
        if (repeticao < opcoes.repeticoes) {
            printf("  aguardando %u s antes da próxima execução\n",
                   opcoes.intervalo_s);
            fflush(stdout);
            exp_dormir(opcoes.intervalo_s);
        }
    }

    fclose(csv);
    if (falhou) {
        fprintf(stderr, "Experimento 3 falhou: equivalência não validada.\n");
        return 1;
    }
    printf("\nResultados brutos salvos em %s\n", opcoes.csv);
    return 0;
}
