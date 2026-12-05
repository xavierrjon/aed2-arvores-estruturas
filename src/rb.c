#include "rb.h"

#include <stdio.h>
#include <stdlib.h>

enum {
    RB_PRETO = 0,
    RB_VERMELHO = 1
};

struct RBNo {
    void *chave;
    void *valor;
    RBNo *esq;
    RBNo *dir;
    RBNo *pai;
    int cor;
};

static int comparar(RB *arvore, const void *a, const void *b)
{
    arvore->comparacoes++;
    return arvore->comparar(a, b);
}

RB *rb_criar(BinariaComparar comparar_fn, BinariaLiberar liberar_chave,
             BinariaLiberar liberar_valor)
{
    RB *arvore;
    RBNo *nil;
    if (comparar_fn == NULL) {
        return NULL;
    }
    arvore = (RB *)malloc(sizeof(*arvore));
    if (arvore == NULL) {
        return NULL;
    }
    nil = (RBNo *)malloc(sizeof(*nil));
    if (nil == NULL) {
        free(arvore);
        return NULL;
    }
    nil->chave = NULL;
    nil->valor = NULL;
    nil->esq = nil;
    nil->dir = nil;
    nil->pai = nil;
    nil->cor = RB_PRETO;

    arvore->raiz = nil;
    arvore->nil = nil;
    arvore->tamanho = 0;
    arvore->comparar = comparar_fn;
    arvore->liberar_chave = liberar_chave;
    arvore->liberar_valor = liberar_valor;
    arvore->comparacoes = 0;
    return arvore;
}

static void destruir_no(RBNo *no, RBNo *nil, BinariaLiberar liberar_chave,
                        BinariaLiberar liberar_valor)
{
    if (no == nil) {
        return;
    }
    destruir_no(no->esq, nil, liberar_chave, liberar_valor);
    destruir_no(no->dir, nil, liberar_chave, liberar_valor);
    if (liberar_chave != NULL) {
        liberar_chave(no->chave);
    }
    if (liberar_valor != NULL) {
        liberar_valor(no->valor);
    }
    free(no);
}

void rb_destruir(RB *arvore)
{
    if (arvore == NULL) {
        return;
    }
    destruir_no(arvore->raiz, arvore->nil, arvore->liberar_chave,
                arvore->liberar_valor);
    free(arvore->nil);
    free(arvore);
}

static void rotacao_esquerda(RB *arvore, RBNo *x)
{
    RBNo *y = x->dir;
    x->dir = y->esq;
    if (y->esq != arvore->nil) {
        y->esq->pai = x;
    }
    y->pai = x->pai;
    if (x->pai == arvore->nil) {
        arvore->raiz = y;
    } else if (x == x->pai->esq) {
        x->pai->esq = y;
    } else {
        x->pai->dir = y;
    }
    y->esq = x;
    x->pai = y;
}

static void rotacao_direita(RB *arvore, RBNo *x)
{
    RBNo *y = x->esq;
    x->esq = y->dir;
    if (y->dir != arvore->nil) {
        y->dir->pai = x;
    }
    y->pai = x->pai;
    if (x->pai == arvore->nil) {
        arvore->raiz = y;
    } else if (x == x->pai->dir) {
        x->pai->dir = y;
    } else {
        x->pai->esq = y;
    }
    y->dir = x;
    x->pai = y;
}

static void corrigir_insercao(RB *arvore, RBNo *z)
{
    while (z->pai->cor == RB_VERMELHO) {
        if (z->pai == z->pai->pai->esq) {
            RBNo *tio = z->pai->pai->dir;
            if (tio->cor == RB_VERMELHO) {
                z->pai->cor = RB_PRETO;
                tio->cor = RB_PRETO;
                z->pai->pai->cor = RB_VERMELHO;
                z = z->pai->pai;
            } else {
                if (z == z->pai->dir) {
                    z = z->pai;
                    rotacao_esquerda(arvore, z);
                }
                z->pai->cor = RB_PRETO;
                z->pai->pai->cor = RB_VERMELHO;
                rotacao_direita(arvore, z->pai->pai);
            }
        } else {
            RBNo *tio = z->pai->pai->esq;
            if (tio->cor == RB_VERMELHO) {
                z->pai->cor = RB_PRETO;
                tio->cor = RB_PRETO;
                z->pai->pai->cor = RB_VERMELHO;
                z = z->pai->pai;
            } else {
                if (z == z->pai->esq) {
                    z = z->pai;
                    rotacao_direita(arvore, z);
                }
                z->pai->cor = RB_PRETO;
                z->pai->pai->cor = RB_VERMELHO;
                rotacao_esquerda(arvore, z->pai->pai);
            }
        }
    }
    arvore->raiz->cor = RB_PRETO;
}

int rb_inserir(RB *arvore, void *chave, void *valor)
{
    RBNo *z;
    RBNo *y;
    RBNo *x;
    if (arvore == NULL || chave == NULL) {
        return -1;
    }
    z = (RBNo *)malloc(sizeof(*z));
    if (z == NULL) {
        return -1;
    }
    z->chave = chave;
    z->valor = valor;
    z->esq = arvore->nil;
    z->dir = arvore->nil;
    z->pai = arvore->nil;
    z->cor = RB_VERMELHO;

    y = arvore->nil;
    x = arvore->raiz;
    while (x != arvore->nil) {
        int cmp;
        y = x;
        cmp = comparar(arvore, z->chave, x->chave);
        if (cmp == 0) {
            free(z);
            return 0; /* duplicata rejeitada */
        }
        x = (cmp < 0) ? x->esq : x->dir;
    }
    z->pai = y;
    if (y == arvore->nil) {
        arvore->raiz = z;
    } else if (comparar(arvore, z->chave, y->chave) < 0) {
        y->esq = z;
    } else {
        y->dir = z;
    }
    corrigir_insercao(arvore, z);
    arvore->tamanho++;
    return 1;
}

static RBNo *buscar_no(RB *arvore, const void *chave)
{
    RBNo *atual = arvore->raiz;
    while (atual != arvore->nil) {
        int cmp = comparar(arvore, chave, atual->chave);
        if (cmp == 0) {
            return atual;
        }
        atual = (cmp < 0) ? atual->esq : atual->dir;
    }
    return NULL;
}

int rb_buscar(const RB *arvore, const void *chave, void **valor)
{
    RBNo *no;
    if (arvore == NULL || chave == NULL) {
        return 0;
    }
    no = buscar_no((RB *)arvore, chave);
    if (no == NULL) {
        return 0;
    }
    if (valor != NULL) {
        *valor = no->valor;
    }
    return 1;
}

static RBNo *minimo_no(RB *arvore, RBNo *no)
{
    while (no != arvore->nil && no->esq != arvore->nil) {
        no = no->esq;
    }
    return no;
}

static RBNo *maximo_no(RB *arvore, RBNo *no)
{
    while (no != arvore->nil && no->dir != arvore->nil) {
        no = no->dir;
    }
    return no;
}

int rb_minimo(const RB *arvore, void **chave, void **valor)
{
    RBNo *no;
    if (arvore == NULL) {
        return 0;
    }
    no = minimo_no((RB *)arvore, arvore->raiz);
    if (no == arvore->nil) {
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

int rb_maximo(const RB *arvore, void **chave, void **valor)
{
    RBNo *no;
    if (arvore == NULL) {
        return 0;
    }
    no = maximo_no((RB *)arvore, arvore->raiz);
    if (no == arvore->nil) {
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

static void transplantar(RB *arvore, RBNo *u, RBNo *v)
{
    if (u->pai == arvore->nil) {
        arvore->raiz = v;
    } else if (u == u->pai->esq) {
        u->pai->esq = v;
    } else {
        u->pai->dir = v;
    }
    v->pai = u->pai;
}

static void corrigir_remocao(RB *arvore, RBNo *x)
{
    while (x != arvore->raiz && x->cor == RB_PRETO) {
        if (x == x->pai->esq) {
            RBNo *w = x->pai->dir;
            if (w->cor == RB_VERMELHO) {
                w->cor = RB_PRETO;
                x->pai->cor = RB_VERMELHO;
                rotacao_esquerda(arvore, x->pai);
                w = x->pai->dir;
            }
            if (w->esq->cor == RB_PRETO && w->dir->cor == RB_PRETO) {
                w->cor = RB_VERMELHO;
                x = x->pai;
            } else {
                if (w->dir->cor == RB_PRETO) {
                    w->esq->cor = RB_PRETO;
                    w->cor = RB_VERMELHO;
                    rotacao_direita(arvore, w);
                    w = x->pai->dir;
                }
                w->cor = x->pai->cor;
                x->pai->cor = RB_PRETO;
                w->dir->cor = RB_PRETO;
                rotacao_esquerda(arvore, x->pai);
                x = arvore->raiz;
            }
        } else {
            RBNo *w = x->pai->esq;
            if (w->cor == RB_VERMELHO) {
                w->cor = RB_PRETO;
                x->pai->cor = RB_VERMELHO;
                rotacao_direita(arvore, x->pai);
                w = x->pai->esq;
            }
            if (w->dir->cor == RB_PRETO && w->esq->cor == RB_PRETO) {
                w->cor = RB_VERMELHO;
                x = x->pai;
            } else {
                if (w->esq->cor == RB_PRETO) {
                    w->dir->cor = RB_PRETO;
                    w->cor = RB_VERMELHO;
                    rotacao_esquerda(arvore, w);
                    w = x->pai->esq;
                }
                w->cor = x->pai->cor;
                x->pai->cor = RB_PRETO;
                w->esq->cor = RB_PRETO;
                rotacao_direita(arvore, x->pai);
                x = arvore->raiz;
            }
        }
    }
    x->cor = RB_PRETO;
}

static void remover_no(RB *arvore, RBNo *z)
{
    RBNo *y = z;
    RBNo *x;
    int cor_original = y->cor;

    if (z->esq == arvore->nil) {
        x = z->dir;
        transplantar(arvore, z, z->dir);
    } else if (z->dir == arvore->nil) {
        x = z->esq;
        transplantar(arvore, z, z->esq);
    } else {
        y = minimo_no(arvore, z->dir);
        cor_original = y->cor;
        x = y->dir;
        if (y->pai == z) {
            x->pai = y;
        } else {
            transplantar(arvore, y, y->dir);
            y->dir = z->dir;
            y->dir->pai = y;
        }
        transplantar(arvore, z, y);
        y->esq = z->esq;
        y->esq->pai = y;
        y->cor = z->cor;
    }

    if (arvore->liberar_chave != NULL) {
        arvore->liberar_chave(z->chave);
    }
    if (arvore->liberar_valor != NULL) {
        arvore->liberar_valor(z->valor);
    }
    free(z);

    if (cor_original == RB_PRETO) {
        corrigir_remocao(arvore, x);
    }
    /* O sentinela pode ter sido usado como x; restaura seu estado canônico. */
    arvore->nil->pai = arvore->nil;
    arvore->nil->esq = arvore->nil;
    arvore->nil->dir = arvore->nil;
}

int rb_remover(RB *arvore, const void *chave)
{
    RBNo *z;
    if (arvore == NULL || chave == NULL || arvore->raiz == arvore->nil) {
        return 0;
    }
    z = buscar_no(arvore, chave);
    if (z == NULL) {
        return 0;
    }
    remover_no(arvore, z);
    arvore->tamanho--;
    return 1;
}

static size_t altura_no(const RBNo *no, const RBNo *nil)
{
    size_t ae;
    size_t ad;
    if (no == nil) {
        return 0;
    }
    ae = altura_no(no->esq, nil);
    ad = altura_no(no->dir, nil);
    return 1 + (ae > ad ? ae : ad);
}

size_t rb_altura(const RB *arvore)
{
    return arvore == NULL ? 0 : altura_no(arvore->raiz, arvore->nil);
}

size_t rb_tamanho(const RB *arvore)
{
    return arvore == NULL ? 0 : arvore->tamanho;
}

void rb_resetar_comparacoes(RB *arvore)
{
    if (arvore != NULL) {
        arvore->comparacoes = 0;
    }
}

size_t rb_comparacoes(const RB *arvore)
{
    return arvore == NULL ? 0 : arvore->comparacoes;
}

static void em_ordem_no(const RBNo *no, const RBNo *nil, RBVisita visita,
                        void *ctx)
{
    if (no == nil) {
        return;
    }
    em_ordem_no(no->esq, nil, visita, ctx);
    visita(no->chave, no->valor, ctx);
    em_ordem_no(no->dir, nil, visita, ctx);
}

void rb_em_ordem(const RB *arvore, RBVisita visita, void *ctx)
{
    if (arvore == NULL || visita == NULL) {
        return;
    }
    em_ordem_no(arvore->raiz, arvore->nil, visita, ctx);
}

static void imprimir_no(const RBNo *no, const RBNo *nil, FILE *saida,
                        RBImprimirChave imprimir)
{
    if (no == nil) {
        return;
    }
    imprimir_no(no->esq, nil, saida, imprimir);
    imprimir(no->chave, saida);
    fputc('\n', saida);
    imprimir_no(no->dir, nil, saida, imprimir);
}

void rb_imprimir(const RB *arvore, FILE *saida, RBImprimirChave imprimir)
{
    if (arvore == NULL || saida == NULL || imprimir == NULL) {
        return;
    }
    imprimir_no(arvore->raiz, arvore->nil, saida, imprimir);
}

static int validar_no(RB *arvore, RBNo *no, RBNo *nil, const void *minimo,
                      const void *maximo, size_t *contagem, int *altura_preta,
                      char *erro, size_t tamanho_erro)
{
    int ab_esq = 0;
    int ab_dir = 0;
    if (no == nil) {
        *altura_preta = 1;
        return 1;
    }
    if (no->cor != RB_PRETO && no->cor != RB_VERMELHO) {
        snprintf(erro, tamanho_erro, "cor inválida");
        return 0;
    }
    if (no->pai != nil && no->pai->esq != no && no->pai->dir != no) {
        snprintf(erro, tamanho_erro, "ponteiro de pai inconsistente");
        return 0;
    }
    if (no->cor == RB_VERMELHO &&
        (no->esq->cor == RB_VERMELHO || no->dir->cor == RB_VERMELHO)) {
        snprintf(erro, tamanho_erro, "nó vermelho com filho vermelho");
        return 0;
    }
    if (minimo != NULL && arvore->comparar(no->chave, minimo) <= 0) {
        snprintf(erro, tamanho_erro, "violação da ordenação BST (mínimo)");
        return 0;
    }
    if (maximo != NULL && arvore->comparar(no->chave, maximo) >= 0) {
        snprintf(erro, tamanho_erro, "violação da ordenação BST (máximo)");
        return 0;
    }
    if (!validar_no(arvore, no->esq, nil, minimo, no->chave, contagem,
                    &ab_esq, erro, tamanho_erro)) {
        return 0;
    }
    if (!validar_no(arvore, no->dir, nil, no->chave, maximo, contagem,
                    &ab_dir, erro, tamanho_erro)) {
        return 0;
    }
    if (ab_esq != ab_dir) {
        snprintf(erro, tamanho_erro,
                 "alturas negras diferentes (%d e %d)", ab_esq, ab_dir);
        return 0;
    }
    (*contagem)++;
    *altura_preta = ab_esq + (no->cor == RB_PRETO ? 1 : 0);
    return 1;
}

int rb_validar(const RB *arvore, char *erro, size_t tamanho_erro)
{
    size_t contagem = 0;
    int altura_preta = 0;
    char msg[128];
    if (erro == NULL || tamanho_erro == 0) {
        erro = msg;
        tamanho_erro = sizeof(msg);
    }
    if (arvore == NULL || arvore->nil == NULL) {
        snprintf(erro, tamanho_erro, "árvore nula");
        return 0;
    }
    if (arvore->nil->cor != RB_PRETO || arvore->nil->esq != arvore->nil ||
        arvore->nil->dir != arvore->nil) {
        snprintf(erro, tamanho_erro, "sentinela NIL inválido");
        return 0;
    }
    if (arvore->raiz == arvore->nil) {
        return contagem == arvore->tamanho;
    }
    if (arvore->raiz->cor != RB_PRETO) {
        snprintf(erro, tamanho_erro, "raiz não é preta");
        return 0;
    }
    if (arvore->raiz->pai != arvore->nil) {
        snprintf(erro, tamanho_erro, "pai da raiz não é NIL");
        return 0;
    }
    if (!validar_no((RB *)arvore, arvore->raiz, arvore->nil, NULL, NULL,
                    &contagem, &altura_preta, erro, tamanho_erro)) {
        return 0;
    }
    if (contagem != arvore->tamanho) {
        snprintf(erro, tamanho_erro, "tamanho inconsistente");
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

static void rb_dot_no(const RB *arvore, const RBNo *no, FILE *saida,
                      RBImprimirChave imprimir, unsigned long *id)
{
    unsigned long meu_id;
    const char *cor;
    const char *fonte;
    if (no == arvore->nil) {
        return;
    }
    meu_id = (*id)++;
    cor = (no->cor == RB_VERMELHO) ? "#d73a49" : "#2f363d";
    fonte = "white";
    fprintf(saida, "  n%lu [label=\"", meu_id);
    dot_imprimir_label(saida, (void (*)(const void *, FILE *))imprimir, no->chave);
    fprintf(saida, "\", style=filled, fillcolor=\"%s\", fontcolor=\"%s\", color=\"%s\"];\n",
            cor, fonte, cor);

    if (no->esq != arvore->nil) {
        unsigned long id_esq = *id;
        rb_dot_no(arvore, no->esq, saida, imprimir, id);
        fprintf(saida, "  n%lu -> n%lu;\n", meu_id, id_esq);
    } else {
        unsigned long id_nil = (*id)++;
        fprintf(saida, "  n%lu [shape=box, label=\"NIL\", style=filled, fillcolor=\"#2f363d\", fontcolor=\"white\", fontsize=8];\n", id_nil);
        fprintf(saida, "  n%lu -> n%lu;\n", meu_id, id_nil);
    }
    if (no->dir != arvore->nil) {
        unsigned long id_dir = *id;
        rb_dot_no(arvore, no->dir, saida, imprimir, id);
        fprintf(saida, "  n%lu -> n%lu;\n", meu_id, id_dir);
    } else {
        unsigned long id_nil = (*id)++;
        fprintf(saida, "  n%lu [shape=box, label=\"NIL\", style=filled, fillcolor=\"#2f363d\", fontcolor=\"white\", fontsize=8];\n", id_nil);
        fprintf(saida, "  n%lu -> n%lu;\n", meu_id, id_nil);
    }
}

void rb_exportar_dot(const RB *arvore, FILE *saida, RBImprimirChave imprimir)
{
    unsigned long id = 0;
    if (saida == NULL) {
        return;
    }
    fprintf(saida, "digraph RubroNegra {\n");
    fprintf(saida, "  graph [ordering=out];\n");
    fprintf(saida, "  node [shape=circle, fontname=\"Helvetica\"];\n");
    if (arvore == NULL || arvore->raiz == arvore->nil) {
        fprintf(saida, "  vazio [shape=plaintext, label=\"(arvore vazia)\"];\n");
    } else {
        rb_dot_no(arvore, arvore->raiz, saida, imprimir, &id);
    }
    fprintf(saida, "}\n");
}
