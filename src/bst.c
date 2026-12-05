#include "bst.h"

#include <stdio.h>
#include <stdlib.h>

struct BSTNo {
    void *chave;
    void *valor;
    BSTNo *esq;
    BSTNo *dir;
};

/* Contador de comparações: toda chamada ao comparador do usuário passa aqui. */
static int comparar(BST *arvore, const void *a, const void *b)
{
    arvore->comparacoes++;
    return arvore->comparar(a, b);
}

BST *bst_criar(BinariaComparar comparar_fn, BinariaLiberar liberar_chave,
               BinariaLiberar liberar_valor)
{
    BST *arvore;
    if (comparar_fn == NULL) {
        return NULL;
    }
    arvore = (BST *)malloc(sizeof(*arvore));
    if (arvore == NULL) {
        return NULL;
    }
    arvore->raiz = NULL;
    arvore->tamanho = 0;
    arvore->comparar = comparar_fn;
    arvore->liberar_chave = liberar_chave;
    arvore->liberar_valor = liberar_valor;
    arvore->comparacoes = 0;
    return arvore;
}

static void destruir_no(BSTNo *no, BinariaLiberar liberar_chave,
                        BinariaLiberar liberar_valor)
{
    if (no == NULL) {
        return;
    }
    destruir_no(no->esq, liberar_chave, liberar_valor);
    destruir_no(no->dir, liberar_chave, liberar_valor);
    if (liberar_chave != NULL) {
        liberar_chave(no->chave);
    }
    if (liberar_valor != NULL) {
        liberar_valor(no->valor);
    }
    free(no);
}

void bst_destruir(BST *arvore)
{
    if (arvore == NULL) {
        return;
    }
    destruir_no(arvore->raiz, arvore->liberar_chave, arvore->liberar_valor);
    free(arvore);
}

int bst_inserir(BST *arvore, void *chave, void *valor)
{
    BSTNo *novo;
    BSTNo *atual;
    BSTNo *pai = NULL;
    int cmp = 0;

    if (arvore == NULL || chave == NULL) {
        return -1;
    }
    atual = arvore->raiz;
    while (atual != NULL) {
        pai = atual;
        cmp = comparar(arvore, chave, atual->chave);
        if (cmp == 0) {
            return 0; /* política: duplicatas rejeitadas */
        }
        atual = (cmp < 0) ? atual->esq : atual->dir;
    }

    novo = (BSTNo *)malloc(sizeof(*novo));
    if (novo == NULL) {
        return -1;
    }
    novo->chave = chave;
    novo->valor = valor;
    novo->esq = NULL;
    novo->dir = NULL;

    if (pai == NULL) {
        arvore->raiz = novo;
    } else if (cmp < 0) {
        pai->esq = novo;
    } else {
        pai->dir = novo;
    }
    arvore->tamanho++;
    return 1;
}

static BSTNo *buscar_no(BST *arvore, const void *chave, BSTNo **pai_saida)
{
    BSTNo *atual = arvore->raiz;
    BSTNo *pai = NULL;
    while (atual != NULL) {
        int cmp = comparar(arvore, chave, atual->chave);
        if (cmp == 0) {
            if (pai_saida != NULL) {
                *pai_saida = pai;
            }
            return atual;
        }
        pai = atual;
        atual = (cmp < 0) ? atual->esq : atual->dir;
    }
    return NULL;
}

int bst_buscar(const BST *arvore, const void *chave, void **valor)
{
    BSTNo *no;
    if (arvore == NULL || chave == NULL) {
        return 0;
    }
    no = buscar_no((BST *)arvore, chave, NULL);
    if (no == NULL) {
        return 0;
    }
    if (valor != NULL) {
        *valor = no->valor;
    }
    return 1;
}

static BSTNo *minimo_no(BSTNo *no)
{
    if (no == NULL) {
        return NULL;
    }
    while (no->esq != NULL) {
        no = no->esq;
    }
    return no;
}

static BSTNo *maximo_no(BSTNo *no)
{
    if (no == NULL) {
        return NULL;
    }
    while (no->dir != NULL) {
        no = no->dir;
    }
    return no;
}

int bst_minimo(const BST *arvore, void **chave, void **valor)
{
    BSTNo *no;
    if (arvore == NULL) {
        return 0;
    }
    no = minimo_no(arvore->raiz);
    if (no == NULL) {
        return 0;
    }
    if (chave != NULL) {
        *chave = no->chave;
    }
    if (valor != NULL) {
        *valor = no->valor;
    }
    return 1;
}

int bst_maximo(const BST *arvore, void **chave, void **valor)
{
    BSTNo *no;
    if (arvore == NULL) {
        return 0;
    }
    no = maximo_no(arvore->raiz);
    if (no == NULL) {
        return 0;
    }
    if (chave != NULL) {
        *chave = no->chave;
    }
    if (valor != NULL) {
        *valor = no->valor;
    }
    return 1;
}

/* Desliga um nó que possui no máximo um filho. Não libera chave/valor. */
static void desligar_no_com_ate_um_filho(BST *arvore, BSTNo *no, BSTNo *pai)
{
    BSTNo *filho = (no->esq != NULL) ? no->esq : no->dir;
    if (pai == NULL) {
        arvore->raiz = filho;
    } else if (pai->esq == no) {
        pai->esq = filho;
    } else {
        pai->dir = filho;
    }
}

int bst_remover(BST *arvore, const void *chave)
{
    BSTNo *pai = NULL;
    BSTNo *alvo;
    if (arvore == NULL || chave == NULL) {
        return 0;
    }
    alvo = buscar_no(arvore, chave, &pai);
    if (alvo == NULL) {
        return 0;
    }

    if (alvo->esq != NULL && alvo->dir != NULL) {
        /* Caso 3: dois filhos. Usa o predecessor (máximo da subárvore esquerda). */
        BSTNo *pai_pred = alvo;
        BSTNo *pred = alvo->esq;
        while (pred->dir != NULL) {
            pai_pred = pred;
            pred = pred->dir;
        }
        /* Libera a chave/valor antigos do alvo e transfere os do predecessor. */
        if (arvore->liberar_chave != NULL) {
            arvore->liberar_chave(alvo->chave);
        }
        if (arvore->liberar_valor != NULL) {
            arvore->liberar_valor(alvo->valor);
        }
        alvo->chave = pred->chave;
        alvo->valor = pred->valor;
        /* O predecessor tem no máximo o filho esquerdo. */
        if (pai_pred->esq == pred) {
            pai_pred->esq = pred->esq;
        } else {
            pai_pred->dir = pred->esq;
        }
        free(pred);
    } else {
        /* Casos 1 e 2: folha ou um filho. */
        desligar_no_com_ate_um_filho(arvore, alvo, pai);
        if (arvore->liberar_chave != NULL) {
            arvore->liberar_chave(alvo->chave);
        }
        if (arvore->liberar_valor != NULL) {
            arvore->liberar_valor(alvo->valor);
        }
        free(alvo);
    }
    arvore->tamanho--;
    return 1;
}

int bst_sucessor(const BST *arvore, const void *chave, void **chave_succ,
                 void **valor_succ)
{
    BSTNo *atual;
    BSTNo *succ = NULL;
    int achou = 0;
    if (arvore == NULL || chave == NULL) {
        return 0;
    }
    atual = arvore->raiz;
    while (atual != NULL) {
        int cmp = comparar((BST *)arvore, chave, atual->chave);
        if (cmp < 0) {
            succ = atual;
            atual = atual->esq;
        } else if (cmp > 0) {
            atual = atual->dir;
        } else {
            achou = 1;
            if (atual->dir != NULL) {
                succ = minimo_no(atual->dir);
            }
            break;
        }
    }
    if (!achou || succ == NULL) {
        return 0;
    }
    if (chave_succ != NULL) {
        *chave_succ = succ->chave;
    }
    if (valor_succ != NULL) {
        *valor_succ = succ->valor;
    }
    return 1;
}

int bst_predecessor(const BST *arvore, const void *chave, void **chave_pred,
                    void **valor_pred)
{
    BSTNo *atual;
    BSTNo *pred = NULL;
    int achou = 0;
    if (arvore == NULL || chave == NULL) {
        return 0;
    }
    atual = arvore->raiz;
    while (atual != NULL) {
        int cmp = comparar((BST *)arvore, chave, atual->chave);
        if (cmp > 0) {
            pred = atual;
            atual = atual->dir;
        } else if (cmp < 0) {
            atual = atual->esq;
        } else {
            achou = 1;
            if (atual->esq != NULL) {
                pred = maximo_no(atual->esq);
            }
            break;
        }
    }
    if (!achou || pred == NULL) {
        return 0;
    }
    if (chave_pred != NULL) {
        *chave_pred = pred->chave;
    }
    if (valor_pred != NULL) {
        *valor_pred = pred->valor;
    }
    return 1;
}

static size_t altura_no(const BSTNo *no)
{
    size_t ae;
    size_t ad;
    if (no == NULL) {
        return 0;
    }
    ae = altura_no(no->esq);
    ad = altura_no(no->dir);
    return 1 + (ae > ad ? ae : ad);
}

size_t bst_altura(const BST *arvore)
{
    return arvore == NULL ? 0 : altura_no(arvore->raiz);
}

size_t bst_tamanho(const BST *arvore)
{
    return arvore == NULL ? 0 : arvore->tamanho;
}

void bst_resetar_comparacoes(BST *arvore)
{
    if (arvore != NULL) {
        arvore->comparacoes = 0;
    }
}

size_t bst_comparacoes(const BST *arvore)
{
    return arvore == NULL ? 0 : arvore->comparacoes;
}

static void em_ordem_no(const BSTNo *no, BSTVisita visita, void *ctx)
{
    if (no == NULL) {
        return;
    }
    em_ordem_no(no->esq, visita, ctx);
    visita(no->chave, no->valor, ctx);
    em_ordem_no(no->dir, visita, ctx);
}

void bst_em_ordem(const BST *arvore, BSTVisita visita, void *ctx)
{
    if (arvore == NULL || visita == NULL) {
        return;
    }
    em_ordem_no(arvore->raiz, visita, ctx);
}

static void imprimir_no(const BSTNo *no, FILE *saida, BSTImprimirChave imprimir)
{
    if (no == NULL) {
        return;
    }
    imprimir_no(no->esq, saida, imprimir);
    imprimir(no->chave, saida);
    fputc('\n', saida);
    imprimir_no(no->dir, saida, imprimir);
}

void bst_imprimir(const BST *arvore, FILE *saida, BSTImprimirChave imprimir)
{
    if (arvore == NULL || saida == NULL || imprimir == NULL) {
        return;
    }
    imprimir_no(arvore->raiz, saida, imprimir);
}

static int validar_no(BST *arvore, BSTNo *no, const void *minimo,
                      const void *maximo, size_t *contagem, size_t *altura,
                      char *erro, size_t tamanho_erro)
{
    size_t ae = 0;
    size_t ad = 0;
    if (no == NULL) {
        return 0;
    }
    if (minimo != NULL && arvore->comparar(no->chave, minimo) <= 0) {
        snprintf(erro, tamanho_erro, "chave fora da faixa mínima");
        return -1;
    }
    if (maximo != NULL && arvore->comparar(no->chave, maximo) >= 0) {
        snprintf(erro, tamanho_erro, "chave fora da faixa máxima");
        return -1;
    }
    ae = validar_no(arvore, no->esq, minimo, no->chave, contagem, altura,
                    erro, tamanho_erro);
    if ((int)ae < 0) {
        return -1;
    }
    ad = validar_no(arvore, no->dir, no->chave, maximo, contagem, altura,
                    erro, tamanho_erro);
    if ((int)ad < 0) {
        return -1;
    }
    (*contagem)++;
    *altura = 1 + (ae > ad ? ae : ad);
    return (int)*altura;
}

int bst_validar(const BST *arvore, char *erro, size_t tamanho_erro)
{
    size_t contagem = 0;
    size_t altura = 0;
    char msg[128];
    int res;
    if (erro == NULL || tamanho_erro == 0) {
        erro = msg;
        tamanho_erro = sizeof(msg);
    }
    if (arvore == NULL) {
        snprintf(erro, tamanho_erro, "árvore nula");
        return 0;
    }
    res = validar_no((BST *)arvore, arvore->raiz, NULL, NULL, &contagem,
                     &altura, erro, tamanho_erro);
    if (res < 0) {
        return 0;
    }
    if (contagem != arvore->tamanho) {
        snprintf(erro, tamanho_erro,
                 "tamanho inconsistente: %zu nós, contador %zu", contagem,
                 arvore->tamanho);
        return 0;
    }
    return 1;
}


/* ------------------------------------------------------------------------- */
/* Exportação DOT                                                            */
/* ------------------------------------------------------------------------- */


static void dot_imprimir_label(FILE *saida, void (*imprimir)(const void *, FILE *),
                               const void *dado)
{
    FILE *tmp = tmpfile();
    int c;
    int pendente_nl = 0;
    if (tmp == NULL) {
        if (imprimir != NULL) {
            imprimir(dado, saida);
        }
        return;
    }
    if (imprimir != NULL) {
        imprimir(dado, tmp);
    } else {
        fprintf(tmp, "%p", dado);
    }
    fflush(tmp);
    rewind(tmp);
    while ((c = fgetc(tmp)) != EOF) {
        if (c == '\n' || c == '\r') {
            pendente_nl = 1;
            continue;
        }
        if (pendente_nl) {
            fputs("\\n", saida);
            pendente_nl = 0;
        }
        if (c == '"' || c == '\\') {
            fputc('\\', saida);
        }
        fputc(c, saida);
    }
    fclose(tmp);
}

static void bst_dot_no(const BSTNo *no, FILE *saida, BSTImprimirChave imprimir,
                       unsigned long *id)
{
    unsigned long meu_id;
    if (no == NULL) {
        return;
    }
    meu_id = (*id)++;
    fprintf(saida, "  n%lu [label=\"", meu_id);
    dot_imprimir_label(saida, (void (*)(const void *, FILE *))imprimir, no->chave);
    fprintf(saida, "\"];\n");

    if (no->esq != NULL) {
        unsigned long id_esq = *id;
        bst_dot_no(no->esq, saida, imprimir, id);
        fprintf(saida, "  n%lu -> n%lu;\n", meu_id, id_esq);
    }
    if (no->dir != NULL) {
        unsigned long id_dir = *id;
        bst_dot_no(no->dir, saida, imprimir, id);
        fprintf(saida, "  n%lu -> n%lu;\n", meu_id, id_dir);
    }
}

void bst_exportar_dot(const BST *arvore, FILE *saida, BSTImprimirChave imprimir)
{
    unsigned long id = 0;
    if (saida == NULL) {
        return;
    }
    fprintf(saida, "digraph BST {\n");
    fprintf(saida, "  graph [ordering=out];\n");
    fprintf(saida, "  node [shape=circle, style=filled, fillcolor=\"#e8f4f8\", fontname=\"Helvetica\"];\n");
    if (arvore == NULL || arvore->raiz == NULL) {
        fprintf(saida, "  vazio [shape=plaintext, label=\"(arvore vazia)\"];\n");
    } else {
        bst_dot_no(arvore->raiz, saida, imprimir, &id);
    }
    fprintf(saida, "}\n");
}
