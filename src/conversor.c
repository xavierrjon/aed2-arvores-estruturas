#include "conversor.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void destruir_no(ConversorNo *no);

static ConversorNo *converter_no(const NAriaNo *no)
{
    ConversorNo *novo;
    if (no == NULL) {
        return NULL;
    }
    novo = (ConversorNo *)malloc(sizeof(*novo));
    if (novo == NULL) {
        return NULL;
    }
    novo->origem = no;
    novo->esq = NULL;
    novo->dir = NULL;

    novo->esq = converter_no(n_aria_primeiro_filho(no));
    if (n_aria_primeiro_filho(no) != NULL && novo->esq == NULL) {
        free(novo);
        return NULL;
    }
    novo->dir = converter_no(n_aria_proximo_irmao(no));
    if (n_aria_proximo_irmao(no) != NULL && novo->dir == NULL) {
        destruir_no(novo->esq);
        free(novo);
        return NULL;
    }
    return novo;
}

ConversorNo *conversor_de_n_aria(const NAriaNo *raiz)
{
    return converter_no(raiz);
}

static void destruir_no(ConversorNo *no)
{
    if (no == NULL) {
        return;
    }
    destruir_no(no->esq);
    destruir_no(no->dir);
    free(no);
}

void conversor_destruir(ConversorNo *raiz)
{
    destruir_no(raiz);
}

size_t conversor_tamanho(const ConversorNo *raiz)
{
    if (raiz == NULL) {
        return 0;
    }
    return 1 + conversor_tamanho(raiz->esq) + conversor_tamanho(raiz->dir);
}

static void imprimir_bin(const ConversorNo *no, FILE *saida, int nivel,
                         const char *rotulo)
{
    int i;
    if (no == NULL) {
        return;
    }
    for (i = 0; i < nivel; i++) {
        fputs("  ", saida);
    }
    fprintf(saida, "%s%s\n", rotulo, n_aria_nome(no->origem));
    imprimir_bin(no->esq, saida, nivel + 1, "L:");
    imprimir_bin(no->dir, saida, nivel + 1, "R:");
}

void conversor_imprimir(const ConversorNo *raiz, FILE *saida)
{
    if (saida == NULL) {
        return;
    }
    imprimir_bin(raiz, saida, 0, "");
}

static void imprimir_n_aria_rec(const NAriaNo *no, FILE *saida, int nivel)
{
    int i;
    NAriaNo *filho;
    if (no == NULL) {
        return;
    }
    for (i = 0; i < nivel; i++) {
        fputs("  ", saida);
    }
    if (n_aria_tipo(no) == N_ARIA_DIRETORIO) {
        if (n_aria_pai(no) == NULL) {
            fprintf(saida, "%s\n", n_aria_nome(no));
        } else {
            fprintf(saida, "%s/\n", n_aria_nome(no));
        }
    } else {
        fprintf(saida, "%s (%lu bytes)\n", n_aria_nome(no),
                n_aria_tamanho_arquivo(no));
    }
    for (filho = n_aria_primeiro_filho(no); filho != NULL;
         filho = n_aria_proximo_irmao(filho)) {
        imprimir_n_aria_rec(filho, saida, nivel + 1);
    }
}

void conversor_imprimir_n_aria(const NAriaNo *raiz, FILE *saida)
{
    if (saida == NULL) {
        return;
    }
    imprimir_n_aria_rec(raiz, saida, 0);
}

typedef struct {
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

int conversor_validar_equivalencia(const NAriaNo *raiz, char *erro,
                                   size_t tamanho_erro)
{
    ConversorNo *binaria;
    ListaNomes lista_n;
    ListaNomes lista_b;
    size_t i;
    int ok = 1;
    char msg[128];

    if (erro == NULL || tamanho_erro == 0) {
        erro = msg;
        tamanho_erro = sizeof(msg);
    }
    if (raiz == NULL) {
        snprintf(erro, tamanho_erro, "árvore n-ária nula");
        return 0;
    }
    binaria = conversor_de_n_aria(raiz);
    if (binaria == NULL) {
        snprintf(erro, tamanho_erro, "falha ao converter a árvore");
        return 0;
    }

    lista_n.itens = NULL;
    lista_n.quantidade = 0;
    lista_n.capacidade = 0;
    lista_n.falhou = 0;
    lista_b = lista_n;

    n_aria_dfs(raiz, coletar_n_aria, &lista_n);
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
    conversor_destruir(binaria);
    return ok;
}


/* ------------------------------------------------------------------------- */
/* Exportação DOT                                                            */
/* ------------------------------------------------------------------------- */

static void conversor_dot_no(const ConversorNo *no, FILE *saida, unsigned long *id)
{
    unsigned long meu_id;
    if (no == NULL) {
        return;
    }
    meu_id = (*id)++;
    fprintf(saida, "  n%lu [label=\"%s\", shape=box, style=\"rounded,filled\", fillcolor=\"#e8f4f8\", fontname=\"Helvetica\"];\n",
            meu_id, n_aria_nome(no->origem));
    if (no->esq != NULL) {
        unsigned long id_esq = *id;
        conversor_dot_no(no->esq, saida, id);
        fprintf(saida, "  n%lu -> n%lu [label=\"filho\", color=\"#2f855a\"];\n", meu_id, id_esq);
    }
    if (no->dir != NULL) {
        unsigned long id_dir = *id;
        conversor_dot_no(no->dir, saida, id);
        fprintf(saida, "  n%lu -> n%lu [label=\"irmao\", color=\"#c05621\", style=dashed];\n", meu_id, id_dir);
    }
}

void conversor_exportar_dot(const ConversorNo *raiz, FILE *saida)
{
    unsigned long id = 0;
    if (saida == NULL) {
        return;
    }
    fprintf(saida, "digraph Conversao {\n");
    fprintf(saida, "  graph [ordering=out];\n");
    fprintf(saida, "  node [fontname=\"Helvetica\"];\n");
    if (raiz == NULL) {
        fprintf(saida, "  vazio [shape=plaintext, label=\"(arvore vazia)\"];\n");
    } else {
        conversor_dot_no(raiz, saida, &id);
    }
    fprintf(saida, "  legenda [shape=note, label=\"Aresta solida: primeiro filho\\nAresta tracejada: proximo irmao\"];\n");
    fprintf(saida, "}\n");
}
