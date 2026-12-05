#include "avl.h"

#include <stdio.h>
#include <stdlib.h>

struct AVLNo {
    void *chave;
    void *valor;
    AVLNo *esq;
    AVLNo *dir;
    int altura;
};

static int comparar(AVL *arvore, const void *a, const void *b)
{
    arvore->comparacoes++;
    return arvore->comparar(a, b);
}

static int altura_no(const AVLNo *no)
{
    return no == NULL ? 0 : no->altura;
}

static void atualizar_altura(AVLNo *no)
{
    int ae;
    int ad;
    if (no == NULL) {
        return;
    }
    ae = altura_no(no->esq);
    ad = altura_no(no->dir);
    no->altura = 1 + (ae > ad ? ae : ad);
}

static int fator_balanceamento(const AVLNo *no)
{
    return no == NULL ? 0 : altura_no(no->esq) - altura_no(no->dir);
}

/* Rotação simples à direita. */
static AVLNo *rotacao_direita(AVL *arvore, AVLNo *y)
{
    AVLNo *x = y->esq;
    AVLNo *t2 = x->dir;

    x->dir = y;
    y->esq = t2;
    atualizar_altura(y);
    atualizar_altura(x);
    arvore->rotacoes_direita++;
    return x;
}

/* Rotação simples à esquerda. */
static AVLNo *rotacao_esquerda(AVL *arvore, AVLNo *x)
{
    AVLNo *y = x->dir;
    AVLNo *t2 = y->esq;

    y->esq = x;
    x->dir = t2;
    atualizar_altura(x);
    atualizar_altura(y);
    arvore->rotacoes_esquerda++;
    return y;
}

/* Rotação dupla esquerda-direita. */
static AVLNo *rotacao_esquerda_direita(AVL *arvore, AVLNo *z)
{
    z->esq = rotacao_esquerda(arvore, z->esq);
    arvore->rotacoes_duplas++;
    return rotacao_direita(arvore, z);
}

/* Rotação dupla direita-esquerda. */
static AVLNo *rotacao_direita_esquerda(AVL *arvore, AVLNo *z)
{
    z->dir = rotacao_direita(arvore, z->dir);
    arvore->rotacoes_duplas++;
    return rotacao_esquerda(arvore, z);
}

static AVLNo *rebalancear(AVL *arvore, AVLNo *no)
{
    int fb;
    if (no == NULL) {
        return NULL;
    }
    atualizar_altura(no);
    fb = fator_balanceamento(no);

    if (fb > 1) {
        if (fator_balanceamento(no->esq) < 0) {
            return rotacao_esquerda_direita(arvore, no);
        }
        return rotacao_direita(arvore, no);
    }
    if (fb < -1) {
        if (fator_balanceamento(no->dir) > 0) {
            return rotacao_direita_esquerda(arvore, no);
        }
        return rotacao_esquerda(arvore, no);
    }
    return no;
}

AVL *avl_criar(BinariaComparar comparar_fn, BinariaLiberar liberar_chave,
               BinariaLiberar liberar_valor)
{
    AVL *arvore;
    if (comparar_fn == NULL) {
        return NULL;
    }
    arvore = (AVL *)malloc(sizeof(*arvore));
    if (arvore == NULL) {
        return NULL;
    }
    arvore->raiz = NULL;
    arvore->tamanho = 0;
    arvore->comparar = comparar_fn;
    arvore->liberar_chave = liberar_chave;
    arvore->liberar_valor = liberar_valor;
    arvore->comparacoes = 0;
    arvore->rotacoes_esquerda = 0;
    arvore->rotacoes_direita = 0;
    arvore->rotacoes_duplas = 0;
    return arvore;
}

static void destruir_no(AVLNo *no, BinariaLiberar liberar_chave,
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

void avl_destruir(AVL *arvore)
{
    if (arvore == NULL) {
        return;
    }
    destruir_no(arvore->raiz, arvore->liberar_chave, arvore->liberar_valor);
    free(arvore);
}

static AVLNo *inserir_no(AVL *arvore, AVLNo *no, void *chave, void *valor,
                         int *status)
{
    if (no == NULL) {
        AVLNo *novo = (AVLNo *)malloc(sizeof(*novo));
        if (novo == NULL) {
            *status = -1;
            return NULL;
        }
        novo->chave = chave;
        novo->valor = valor;
        novo->esq = NULL;
        novo->dir = NULL;
        novo->altura = 1;
        *status = 1;
        return novo;
    }

    {
        int cmp = comparar(arvore, chave, no->chave);
        if (cmp == 0) {
            *status = 0;
            return no;
        }
        if (cmp < 0) {
            no->esq = inserir_no(arvore, no->esq, chave, valor, status);
        } else {
            no->dir = inserir_no(arvore, no->dir, chave, valor, status);
        }
    }

    if (*status != 1) {
        return no;
    }
    return rebalancear(arvore, no);
}

int avl_inserir(AVL *arvore, void *chave, void *valor)
{
    int status = 0;
    AVLNo *nova_raiz;
    if (arvore == NULL || chave == NULL) {
        return -1;
    }
    nova_raiz = inserir_no(arvore, arvore->raiz, chave, valor, &status);
    if (status == 1) {
        arvore->raiz = nova_raiz;
        arvore->tamanho++;
    }
    return status;
}

static AVLNo *buscar_no(AVL *arvore, const void *chave)
{
    AVLNo *atual = arvore->raiz;
    while (atual != NULL) {
        int cmp = comparar(arvore, chave, atual->chave);
        if (cmp == 0) {
            return atual;
        }
        atual = (cmp < 0) ? atual->esq : atual->dir;
    }
    return NULL;
}

int avl_buscar(const AVL *arvore, const void *chave, void **valor)
{
    AVLNo *no;
    if (arvore == NULL || chave == NULL) {
        return 0;
    }
    no = buscar_no((AVL *)arvore, chave);
    if (no == NULL) {
        return 0;
    }
    if (valor != NULL) {
        *valor = no->valor;
    }
    return 1;
}

static AVLNo *minimo_no(AVLNo *no)
{
    if (no == NULL) {
        return NULL;
    }
    while (no->esq != NULL) {
        no = no->esq;
    }
    return no;
}

static AVLNo *maximo_no(AVLNo *no)
{
    if (no == NULL) {
        return NULL;
    }
    while (no->dir != NULL) {
        no = no->dir;
    }
    return no;
}

/*
 * Remove o mínimo da subárvore sem liberar chave/valor (os dados são
 * transferidos para o nó que está sendo removido).
 */
static AVLNo *remover_minimo_sem_dados(AVL *arvore, AVLNo *no)
{
    if (no->esq == NULL) {
        AVLNo *dir = no->dir;
        free(no);
        return dir;
    }
    no->esq = remover_minimo_sem_dados(arvore, no->esq);
    return rebalancear(arvore, no);
}

static AVLNo *remover_no(AVL *arvore, AVLNo *no, const void *chave,
                         int *status)
{
    int cmp;
    if (no == NULL) {
        *status = 0;
        return NULL;
    }
    cmp = comparar(arvore, chave, no->chave);
    if (cmp < 0) {
        no->esq = remover_no(arvore, no->esq, chave, status);
    } else if (cmp > 0) {
        no->dir = remover_no(arvore, no->dir, chave, status);
    } else {
        *status = 1;
        if (no->esq == NULL || no->dir == NULL) {
            AVLNo *filho = (no->esq != NULL) ? no->esq : no->dir;
            if (arvore->liberar_chave != NULL) {
                arvore->liberar_chave(no->chave);
            }
            if (arvore->liberar_valor != NULL) {
                arvore->liberar_valor(no->valor);
            }
            free(no);
            return filho;
        }
        {
            AVLNo *succ = minimo_no(no->dir);
            if (arvore->liberar_chave != NULL) {
                arvore->liberar_chave(no->chave);
            }
            if (arvore->liberar_valor != NULL) {
                arvore->liberar_valor(no->valor);
            }
            no->chave = succ->chave;
            no->valor = succ->valor;
            no->dir = remover_minimo_sem_dados(arvore, no->dir);
        }
    }
    if (*status != 1) {
        return no;
    }
    return rebalancear(arvore, no);
}

int avl_remover(AVL *arvore, const void *chave)
{
    int status = 0;
    AVLNo *nova_raiz;
    if (arvore == NULL || chave == NULL) {
        return 0;
    }
    nova_raiz = remover_no(arvore, arvore->raiz, chave, &status);
    if (status == 1) {
        arvore->raiz = nova_raiz;
        arvore->tamanho--;
    }
    return status;
}

int avl_minimo(const AVL *arvore, void **chave, void **valor)
{
    AVLNo *no;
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

int avl_maximo(const AVL *arvore, void **chave, void **valor)
{
    AVLNo *no;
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

size_t avl_altura(const AVL *arvore)
{
    return arvore == NULL ? 0 : (size_t)altura_no(arvore->raiz);
}

size_t avl_tamanho(const AVL *arvore)
{
    return arvore == NULL ? 0 : arvore->tamanho;
}

void avl_resetar_comparacoes(AVL *arvore)
{
    if (arvore != NULL) {
        arvore->comparacoes = 0;
    }
}

size_t avl_comparacoes(const AVL *arvore)
{
    return arvore == NULL ? 0 : arvore->comparacoes;
}

size_t avl_rotacoes_esquerda(const AVL *arvore)
{
    return arvore == NULL ? 0 : arvore->rotacoes_esquerda;
}

size_t avl_rotacoes_direita(const AVL *arvore)
{
    return arvore == NULL ? 0 : arvore->rotacoes_direita;
}

size_t avl_rotacoes_duplas(const AVL *arvore)
{
    return arvore == NULL ? 0 : arvore->rotacoes_duplas;
}

static void em_ordem_no(const AVLNo *no, AVLVisita visita, void *ctx)
{
    if (no == NULL) {
        return;
    }
    em_ordem_no(no->esq, visita, ctx);
    visita(no->chave, no->valor, ctx);
    em_ordem_no(no->dir, visita, ctx);
}

void avl_em_ordem(const AVL *arvore, AVLVisita visita, void *ctx)
{
    if (arvore == NULL || visita == NULL) {
        return;
    }
    em_ordem_no(arvore->raiz, visita, ctx);
}

static void imprimir_no(const AVLNo *no, FILE *saida, AVLImprimirChave imprimir)
{
    if (no == NULL) {
        return;
    }
    imprimir_no(no->esq, saida, imprimir);
    imprimir(no->chave, saida);
    fputc('\n', saida);
    imprimir_no(no->dir, saida, imprimir);
}

void avl_imprimir(const AVL *arvore, FILE *saida, AVLImprimirChave imprimir)
{
    if (arvore == NULL || saida == NULL || imprimir == NULL) {
        return;
    }
    imprimir_no(arvore->raiz, saida, imprimir);
}

static int validar_no(AVL *arvore, AVLNo *no, const void *minimo,
                      const void *maximo, size_t *contagem, char *erro,
                      size_t tamanho_erro)
{
    int ae = 0;
    int ad = 0;
    int altura_calculada;
    int fb;

    if (no == NULL) {
        return 0;
    }
    if (minimo != NULL && arvore->comparar(no->chave, minimo) <= 0) {
        snprintf(erro, tamanho_erro, "violação da ordenação BST (mínimo)");
        return -1;
    }
    if (maximo != NULL && arvore->comparar(no->chave, maximo) >= 0) {
        snprintf(erro, tamanho_erro, "violação da ordenação BST (máximo)");
        return -1;
    }

    ae = validar_no(arvore, no->esq, minimo, no->chave, contagem, erro,
                    tamanho_erro);
    if (ae < 0) {
        return -1;
    }
    ad = validar_no(arvore, no->dir, no->chave, maximo, contagem, erro,
                    tamanho_erro);
    if (ad < 0) {
        return -1;
    }

    altura_calculada = 1 + (ae > ad ? ae : ad);
    if (no->altura != altura_calculada) {
        snprintf(erro, tamanho_erro,
                 "altura armazenada incorreta (armazenada=%d, calculada=%d)",
                 no->altura, altura_calculada);
        return -1;
    }
    fb = ae - ad;
    if (fb < -1 || fb > 1) {
        snprintf(erro, tamanho_erro, "fator de balanceamento inválido (%d)",
                 fb);
        return -1;
    }
    (*contagem)++;
    return altura_calculada;
}

int avl_validar(const AVL *arvore, char *erro, size_t tamanho_erro)
{
    size_t contagem = 0;
    char msg[128];
    int altura;
    if (erro == NULL || tamanho_erro == 0) {
        erro = msg;
        tamanho_erro = sizeof(msg);
    }
    if (arvore == NULL) {
        snprintf(erro, tamanho_erro, "árvore nula");
        return 0;
    }
    altura = validar_no((AVL *)arvore, arvore->raiz, NULL, NULL, &contagem,
                        erro, tamanho_erro);
    if (altura < 0) {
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

static void avl_dot_no(const AVLNo *no, FILE *saida, AVLImprimirChave imprimir,
                       unsigned long *id)
{
    unsigned long meu_id;
    int fb;
    if (no == NULL) {
        return;
    }
    meu_id = (*id)++;
    fb = altura_no(no->esq) - altura_no(no->dir);
    fprintf(saida, "  n%lu [label=\"", meu_id);
    dot_imprimir_label(saida, (void (*)(const void *, FILE *))imprimir, no->chave);
    fprintf(saida, "\\nh=%d fb=%d\"];\n", no->altura, fb);

    if (no->esq != NULL) {
        unsigned long id_esq = *id;
        avl_dot_no(no->esq, saida, imprimir, id);
        fprintf(saida, "  n%lu -> n%lu;\n", meu_id, id_esq);
    }
    if (no->dir != NULL) {
        unsigned long id_dir = *id;
        avl_dot_no(no->dir, saida, imprimir, id);
        fprintf(saida, "  n%lu -> n%lu;\n", meu_id, id_dir);
    }
}

void avl_exportar_dot(const AVL *arvore, FILE *saida, AVLImprimirChave imprimir)
{
    unsigned long id = 0;
    if (saida == NULL) {
        return;
    }
    fprintf(saida, "digraph AVL {\n");
    fprintf(saida, "  graph [ordering=out];\n");
    fprintf(saida, "  node [shape=box, style=\"rounded,filled\", fillcolor=\"#eaf7ea\", fontname=\"Helvetica\"];\n");
    if (arvore == NULL || arvore->raiz == NULL) {
        fprintf(saida, "  vazio [shape=plaintext, label=\"(arvore vazia)\"];\n");
    } else {
        avl_dot_no(arvore->raiz, saida, imprimir, &id);
    }
    fprintf(saida, "}\n");
}
