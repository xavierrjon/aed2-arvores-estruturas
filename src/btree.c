#include "btree.h"

#include <stdio.h>
#include <stdlib.h>

typedef struct BTreeNode {
    int n;
    int folha;
    long *chaves;
    struct BTreeNode **filhos;
} BTreeNode;

struct BTree {
    int ordem;
    int max_chaves;
    int min_chaves;
    int min_filhos;
    BTreeNode *raiz;
    size_t quantidade;
    size_t nos;
    size_t visitados;
};

static BTreeNode *criar_no(BTree *arvore, int folha)
{
    BTreeNode *no = (BTreeNode *)malloc(sizeof(*no));
    if (no == NULL) {
        return NULL;
    }
    no->chaves = (long *)malloc((size_t)(arvore->max_chaves + 1) *
                                sizeof(*no->chaves));
    no->filhos = (BTreeNode **)calloc((size_t)(arvore->max_chaves + 2),
                                      sizeof(*no->filhos));
    if (no->chaves == NULL || no->filhos == NULL) {
        free(no->chaves);
        free(no->filhos);
        free(no);
        return NULL;
    }
    no->n = 0;
    no->folha = folha;
    arvore->nos++;
    return no;
}

static void liberar_no(BTree *arvore, BTreeNode *no)
{
    if (no == NULL) {
        return;
    }
    free(no->chaves);
    free(no->filhos);
    free(no);
    if (arvore->nos > 0) {
        arvore->nos--;
    }
}

static void destruir_no(BTree *arvore, BTreeNode *no)
{
    int i;
    if (no == NULL) {
        return;
    }
    if (!no->folha) {
        for (i = 0; i <= no->n; i++) {
            destruir_no(arvore, no->filhos[i]);
        }
    }
    liberar_no(arvore, no);
}

BTree *btree_criar(int ordem)
{
    BTree *arvore;
    BTreeNode *raiz;
    if (ordem < 4 || (ordem % 2) != 0) {
        return NULL;
    }
    arvore = (BTree *)malloc(sizeof(*arvore));
    if (arvore == NULL) {
        return NULL;
    }
    arvore->ordem = ordem;
    arvore->max_chaves = ordem - 1;
    arvore->min_filhos = ordem / 2;
    arvore->min_chaves = arvore->min_filhos - 1;
    arvore->raiz = NULL;
    arvore->quantidade = 0;
    arvore->nos = 0;
    arvore->visitados = 0;
    raiz = criar_no(arvore, 1);
    if (raiz == NULL) {
        free(arvore);
        return NULL;
    }
    arvore->raiz = raiz;
    return arvore;
}

void btree_destruir(BTree *arvore)
{
    if (arvore == NULL) {
        return;
    }
    destruir_no(arvore, arvore->raiz);
    free(arvore);
}

static int contem(BTree *arvore, BTreeNode *no, long chave)
{
    int i = 0;
    (void)arvore;
    while (i < no->n && chave > no->chaves[i]) {
        i++;
    }
    if (i < no->n && chave == no->chaves[i]) {
        return 1;
    }
    if (no->folha) {
        return 0;
    }
    return contem(arvore, no->filhos[i], chave);
}

static int dividir_filho(BTree *arvore, BTreeNode *x, int i)
{
    BTreeNode *y = x->filhos[i];
    BTreeNode *z = criar_no(arvore, y->folha);
    int j;

    if (z == NULL) {
        return -1;
    }
    z->n = arvore->min_chaves;
    for (j = 0; j < arvore->min_chaves; j++) {
        z->chaves[j] = y->chaves[j + arvore->min_filhos];
    }
    if (!y->folha) {
        for (j = 0; j <= arvore->min_chaves; j++) {
            z->filhos[j] = y->filhos[j + arvore->min_filhos];
        }
    }
    y->n = arvore->min_chaves;

    for (j = x->n; j > i; j--) {
        x->chaves[j] = x->chaves[j - 1];
    }
    x->chaves[i] = y->chaves[arvore->min_chaves];
    for (j = x->n + 1; j > i + 1; j--) {
        x->filhos[j] = x->filhos[j - 1];
    }
    x->filhos[i + 1] = z;
    x->n++;
    return 0;
}

static int inserir_nao_cheio(BTree *arvore, BTreeNode *x, long chave)
{
    int i = x->n - 1;
    if (x->folha) {
        while (i >= 0 && chave < x->chaves[i]) {
            x->chaves[i + 1] = x->chaves[i];
            i--;
        }
        x->chaves[i + 1] = chave;
        x->n++;
        return 0;
    }
    while (i >= 0 && chave < x->chaves[i]) {
        i--;
    }
    i++;
    if (x->filhos[i]->n == arvore->max_chaves) {
        if (dividir_filho(arvore, x, i) != 0) {
            return -1;
        }
        if (chave > x->chaves[i]) {
            i++;
        }
    }
    return inserir_nao_cheio(arvore, x->filhos[i], chave);
}

int btree_inserir(BTree *arvore, long chave)
{
    if (arvore == NULL) {
        return -1;
    }
    if (contem(arvore, arvore->raiz, chave)) {
        return 0;
    }
    if (arvore->raiz->n == arvore->max_chaves) {
        BTreeNode *nova = criar_no(arvore, 0);
        if (nova == NULL) {
            return -1;
        }
        nova->filhos[0] = arvore->raiz;
        arvore->raiz = nova;
        if (dividir_filho(arvore, nova, 0) != 0) {
            arvore->raiz = nova->filhos[0];
            liberar_no(arvore, nova);
            return -1;
        }
        if (inserir_nao_cheio(arvore, nova, chave) != 0) {
            return -1;
        }
    } else if (inserir_nao_cheio(arvore, arvore->raiz, chave) != 0) {
        return -1;
    }
    arvore->quantidade++;
    return 1;
}

int btree_buscar(BTree *arvore, long chave)
{
    BTreeNode *x;
    if (arvore == NULL) {
        return 0;
    }
    x = arvore->raiz;
    while (1) {
        int i = 0;
        arvore->visitados++;
        while (i < x->n && chave > x->chaves[i]) {
            i++;
        }
        if (i < x->n && chave == x->chaves[i]) {
            return 1;
        }
        if (x->folha) {
            return 0;
        }
        x = x->filhos[i];
    }
}

static void remover_de_folha(BTreeNode *x, int indice)
{
    int i;
    for (i = indice + 1; i < x->n; i++) {
        x->chaves[i - 1] = x->chaves[i];
    }
    x->n--;
}

static long predecessor(BTreeNode *x)
{
    while (!x->folha) {
        x = x->filhos[x->n];
    }
    return x->chaves[x->n - 1];
}

static long sucessor(BTreeNode *x)
{
    while (!x->folha) {
        x = x->filhos[0];
    }
    return x->chaves[0];
}

static void emprestar_anterior(BTree *arvore, BTreeNode *x, int i)
{
    BTreeNode *filho = x->filhos[i];
    BTreeNode *irmao = x->filhos[i - 1];
    int j;
    (void)arvore;
    for (j = filho->n; j > 0; j--) {
        filho->chaves[j] = filho->chaves[j - 1];
    }
    if (!filho->folha) {
        for (j = filho->n + 1; j > 0; j--) {
            filho->filhos[j] = filho->filhos[j - 1];
        }
        filho->filhos[0] = irmao->filhos[irmao->n];
    }
    filho->chaves[0] = x->chaves[i - 1];
    x->chaves[i - 1] = irmao->chaves[irmao->n - 1];
    filho->n++;
    irmao->n--;
}

static void emprestar_proximo(BTree *arvore, BTreeNode *x, int i)
{
    BTreeNode *filho = x->filhos[i];
    BTreeNode *irmao = x->filhos[i + 1];
    int j;
    (void)arvore;
    filho->chaves[filho->n] = x->chaves[i];
    x->chaves[i] = irmao->chaves[0];
    if (!filho->folha) {
        filho->filhos[filho->n + 1] = irmao->filhos[0];
    }
    for (j = 1; j < irmao->n; j++) {
        irmao->chaves[j - 1] = irmao->chaves[j];
    }
    if (!irmao->folha) {
        for (j = 1; j <= irmao->n; j++) {
            irmao->filhos[j - 1] = irmao->filhos[j];
        }
    }
    filho->n++;
    irmao->n--;
}

static void fundir_filhos(BTree *arvore, BTreeNode *x, int i)
{
    BTreeNode *y = x->filhos[i];
    BTreeNode *z = x->filhos[i + 1];
    int pos = y->n;
    int j;

    y->chaves[pos++] = x->chaves[i];
    for (j = 0; j < z->n; j++) {
        y->chaves[pos++] = z->chaves[j];
    }
    if (!y->folha) {
        int base = y->n + 1;
        for (j = 0; j <= z->n; j++) {
            y->filhos[base + j] = z->filhos[j];
        }
    }
    y->n = pos;
    for (j = i + 1; j < x->n; j++) {
        x->chaves[j - 1] = x->chaves[j];
    }
    for (j = i + 2; j <= x->n; j++) {
        x->filhos[j - 1] = x->filhos[j];
    }
    x->n--;
    liberar_no(arvore, z);
}

static void preencher(BTree *arvore, BTreeNode *x, int i)
{
    if (i > 0 && x->filhos[i - 1]->n >= arvore->min_filhos) {
        emprestar_anterior(arvore, x, i);
    } else if (i < x->n && x->filhos[i + 1]->n >= arvore->min_filhos) {
        emprestar_proximo(arvore, x, i);
    } else if (i < x->n) {
        fundir_filhos(arvore, x, i);
    } else {
        fundir_filhos(arvore, x, i - 1);
    }
}

static void remover_interno(BTree *arvore, BTreeNode *x, long chave);

static void remover_de_interno(BTree *arvore, BTreeNode *x, int indice)
{
    long k = x->chaves[indice];
    BTreeNode *esq = x->filhos[indice];
    BTreeNode *dir = x->filhos[indice + 1];
    if (esq->n >= arvore->min_filhos) {
        long pred = predecessor(esq);
        x->chaves[indice] = pred;
        remover_interno(arvore, esq, pred);
    } else if (dir->n >= arvore->min_filhos) {
        long succ = sucessor(dir);
        x->chaves[indice] = succ;
        remover_interno(arvore, dir, succ);
    } else {
        fundir_filhos(arvore, x, indice);
        remover_interno(arvore, x->filhos[indice], k);
    }
}

static int encontrar_chave(BTreeNode *x, long chave)
{
    int i = 0;
    while (i < x->n && chave > x->chaves[i]) {
        i++;
    }
    return i;
}

static void remover_interno(BTree *arvore, BTreeNode *x, long chave)
{
    int i = encontrar_chave(x, chave);
    if (i < x->n && x->chaves[i] == chave) {
        if (x->folha) {
            remover_de_folha(x, i);
        } else {
            remover_de_interno(arvore, x, i);
        }
    } else {
        int era_ultimo;
        if (x->folha) {
            return;
        }
        era_ultimo = (i == x->n);
        if (x->filhos[i]->n < arvore->min_filhos) {
            preencher(arvore, x, i);
        }
        if (era_ultimo && i > x->n) {
            remover_interno(arvore, x->filhos[i - 1], chave);
        } else {
            remover_interno(arvore, x->filhos[i], chave);
        }
    }
}

int btree_remover(BTree *arvore, long chave)
{
    if (arvore == NULL || !contem(arvore, arvore->raiz, chave)) {
        return 0;
    }
    remover_interno(arvore, arvore->raiz, chave);
    arvore->quantidade--;
    if (arvore->raiz->n == 0 && !arvore->raiz->folha) {
        BTreeNode *nova = arvore->raiz->filhos[0];
        liberar_no(arvore, arvore->raiz);
        arvore->raiz = nova;
    }
    return 1;
}

static void em_ordem_no(BTreeNode *x, BTreeVisita visita, void *ctx)
{
    int i;
    for (i = 0; i < x->n; i++) {
        if (!x->folha) {
            em_ordem_no(x->filhos[i], visita, ctx);
        }
        visita(x->chaves[i], ctx);
    }
    if (!x->folha) {
        em_ordem_no(x->filhos[x->n], visita, ctx);
    }
}

void btree_em_ordem(const BTree *arvore, BTreeVisita visita, void *ctx)
{
    if (arvore == NULL || visita == NULL) {
        return;
    }
    em_ordem_no(arvore->raiz, visita, ctx);
}

static void imprimir_chave(long chave, void *ctx)
{
    FILE *saida = (FILE *)ctx;
    fprintf(saida, "%ld ", chave);
}

void btree_percurso(const BTree *arvore, FILE *saida)
{
    if (arvore == NULL || saida == NULL) {
        return;
    }
    em_ordem_no(arvore->raiz, imprimir_chave, saida);
    fputc('\n', saida);
}

static size_t altura_no(BTreeNode *no)
{
    size_t maior = 0;
    int i;
    if (no->folha) {
        return 1;
    }
    for (i = 0; i <= no->n; i++) {
        size_t h = altura_no(no->filhos[i]);
        if (h > maior) {
            maior = h;
        }
    }
    return 1 + maior;
}

size_t btree_altura(const BTree *arvore)
{
    if (arvore == NULL || arvore->quantidade == 0) {
        return 0;
    }
    return altura_no(arvore->raiz);
}

size_t btree_quantidade(const BTree *arvore)
{
    return arvore == NULL ? 0 : arvore->quantidade;
}

size_t btree_nos(const BTree *arvore)
{
    return arvore == NULL ? 0 : arvore->nos;
}

int btree_ordem(const BTree *arvore)
{
    return arvore == NULL ? 0 : arvore->ordem;
}

void btree_resetar_visitados(BTree *arvore)
{
    if (arvore != NULL) {
        arvore->visitados = 0;
    }
}

size_t btree_visitados(const BTree *arvore)
{
    return arvore == NULL ? 0 : arvore->visitados;
}

static int validar_no(BTree *arvore, BTreeNode *x, int raiz, int profundidade,
                      int *profundidade_folha, int tem_min, long min,
                      int tem_max, long max, size_t *cont_nos,
                      size_t *cont_chaves, char *erro, size_t tamanho_erro)
{
    int i;
    if (x == NULL) {
        snprintf(erro, tamanho_erro, "filho nulo");
        return 0;
    }
    if (x->n < 0 || x->n > arvore->max_chaves) {
        snprintf(erro, tamanho_erro, "quantidade de chaves inválida (%d)",
                 x->n);
        return 0;
    }
    if (!raiz && x->n < arvore->min_chaves) {
        snprintf(erro, tamanho_erro, "nó não raiz abaixo da ocupação mínima");
        return 0;
    }
    if (raiz && !x->folha && x->n == 0) {
        snprintf(erro, tamanho_erro, "raiz interna vazia");
        return 0;
    }
    for (i = 1; i < x->n; i++) {
        if (x->chaves[i - 1] >= x->chaves[i]) {
            snprintf(erro, tamanho_erro, "chaves fora de ordem");
            return 0;
        }
    }
    if (x->n > 0) {
        if (tem_min && x->chaves[0] <= min) {
            snprintf(erro, tamanho_erro, "chave menor que o limite");
            return 0;
        }
        if (tem_max && x->chaves[x->n - 1] >= max) {
            snprintf(erro, tamanho_erro, "chave maior que o limite");
            return 0;
        }
    }
    (*cont_nos)++;
    (*cont_chaves) += (size_t)x->n;

    if (x->folha) {
        if (*profundidade_folha < 0) {
            *profundidade_folha = profundidade;
        } else if (*profundidade_folha != profundidade) {
            snprintf(erro, tamanho_erro,
                     "folhas em profundidades diferentes");
            return 0;
        }
        return 1;
    }

    for (i = 0; i <= x->n; i++) {
        int filho_tem_min = tem_min;
        int filho_tem_max = tem_max;
        long filho_min = min;
        long filho_max = max;
        if (i > 0) {
            filho_tem_min = 1;
            filho_min = x->chaves[i - 1];
        }
        if (i < x->n) {
            filho_tem_max = 1;
            filho_max = x->chaves[i];
        }
        if (!validar_no(arvore, x->filhos[i], 0, profundidade + 1,
                        profundidade_folha, filho_tem_min, filho_min,
                        filho_tem_max, filho_max, cont_nos, cont_chaves, erro,
                        tamanho_erro)) {
            return 0;
        }
    }
    return 1;
}

int btree_validar(const BTree *arvore, char *erro, size_t tamanho_erro)
{
    size_t cont_nos = 0;
    size_t cont_chaves = 0;
    int profundidade_folha = -1;
    char msg[128];
    if (erro == NULL || tamanho_erro == 0) {
        erro = msg;
        tamanho_erro = sizeof(msg);
    }
    if (arvore == NULL || arvore->raiz == NULL) {
        snprintf(erro, tamanho_erro, "árvore nula");
        return 0;
    }
    if (arvore->ordem < 4 || (arvore->ordem % 2) != 0) {
        snprintf(erro, tamanho_erro, "ordem inválida");
        return 0;
    }
    if (!validar_no((BTree *)arvore, arvore->raiz, 1, 0,
                    &profundidade_folha, 0, 0, 0, 0, &cont_nos, &cont_chaves,
                    erro, tamanho_erro)) {
        return 0;
    }
    if (cont_chaves != arvore->quantidade) {
        snprintf(erro, tamanho_erro, "contador de chaves inconsistente");
        return 0;
    }
    if (cont_nos != arvore->nos) {
        snprintf(erro, tamanho_erro, "contador de nós inconsistente");
        return 0;
    }
    return 1;
}


/* ------------------------------------------------------------------------- */
/* Exportação DOT                                                            */
/* ------------------------------------------------------------------------- */

static void btree_dot_no(const BTreeNode *no, FILE *saida, unsigned long *id)
{
    unsigned long meu_id;
    int i;
    if (no == NULL) {
        return;
    }
    meu_id = (*id)++;
    fprintf(saida, "  n%lu [shape=record, style=filled, fillcolor=\"#fff8dc\", label=\"", meu_id);
    if (no->n == 0) {
        fprintf(saida, "(vazio)");
    } else {
        for (i = 0; i < no->n; i++) {
            fprintf(saida, "<f%d>|%ld|", i, no->chaves[i]);
        }
        fprintf(saida, "<f%d>", no->n);
    }
    fprintf(saida, "\"];\n");

    if (!no->folha) {
        for (i = 0; i <= no->n; i++) {
            if (no->filhos[i] != NULL) {
                unsigned long id_filho = *id;
                btree_dot_no(no->filhos[i], saida, id);
                fprintf(saida, "  n%lu:f%d -> n%lu;\n", meu_id, i, id_filho);
            }
        }
    }
}

void btree_exportar_dot(const BTree *arvore, FILE *saida)
{
    unsigned long id = 0;
    if (saida == NULL) {
        return;
    }
    fprintf(saida, "digraph BTree {\n");
    fprintf(saida, "  graph [ordering=out];\n");
    fprintf(saida, "  node [fontname=\"Helvetica\"];\n");
    if (arvore == NULL || arvore->raiz == NULL) {
        fprintf(saida, "  vazio [shape=plaintext, label=\"(arvore vazia)\"];\n");
    } else {
        btree_dot_no(arvore->raiz, saida, &id);
    }
    fprintf(saida, "}\n");
}
