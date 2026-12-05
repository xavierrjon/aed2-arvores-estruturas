#include "binaria.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ------------------------------------------------------------------------- */
/* Estruturas auxiliares privadas: fila e pilha de ponteiros para nós.       */
/* ------------------------------------------------------------------------- */

typedef struct {
    BinariaNo **itens;
    size_t inicio;
    size_t fim;
    size_t capacidade;
} FilaNos;

typedef struct {
    BinariaNo **itens;
    size_t topo;
    size_t capacidade;
} PilhaNos;

typedef struct {
    BinariaNo *no;
    BinariaNo *pai;
} NoComPai;

typedef struct {
    NoComPai *itens;
    size_t inicio;
    size_t fim;
    size_t capacidade;
} FilaComPai;

static int fila_iniciar(FilaNos *f, size_t capacidade)
{
    if (capacidade < 8) {
        capacidade = 8;
    }
    f->itens = (BinariaNo **)malloc(capacidade * sizeof(*f->itens));
    if (f->itens == NULL) {
        return -1;
    }
    f->inicio = 0;
    f->fim = 0;
    f->capacidade = capacidade;
    return 0;
}

static void fila_liberar(FilaNos *f)
{
    free(f->itens);
    f->itens = NULL;
}

static int fila_vazia(const FilaNos *f)
{
    return f->inicio == f->fim;
}

static int fila_empurrar(FilaNos *f, BinariaNo *no)
{
    if (f->fim == f->capacidade) {
        if (f->inicio > 0) {
            memmove(f->itens, f->itens + f->inicio,
                    (f->fim - f->inicio) * sizeof(*f->itens));
            f->fim -= f->inicio;
            f->inicio = 0;
        } else {
            size_t nova = f->capacidade * 2;
            BinariaNo **tmp = (BinariaNo **)realloc(
                f->itens, nova * sizeof(*f->itens));
            if (tmp == NULL) {
                return -1;
            }
            f->itens = tmp;
            f->capacidade = nova;
        }
    }
    f->itens[f->fim++] = no;
    return 0;
}

static BinariaNo *fila_retirar(FilaNos *f)
{
    if (fila_vazia(f)) {
        return NULL;
    }
    return f->itens[f->inicio++];
}

static int pilha_iniciar(PilhaNos *p, size_t capacidade)
{
    if (capacidade < 8) {
        capacidade = 8;
    }
    p->itens = (BinariaNo **)malloc(capacidade * sizeof(*p->itens));
    if (p->itens == NULL) {
        return -1;
    }
    p->topo = 0;
    p->capacidade = capacidade;
    return 0;
}

static void pilha_liberar(PilhaNos *p)
{
    free(p->itens);
    p->itens = NULL;
}

static int pilha_vazia(const PilhaNos *p)
{
    return p->topo == 0;
}

static int pilha_empurrar(PilhaNos *p, BinariaNo *no)
{
    if (p->topo == p->capacidade) {
        size_t nova = p->capacidade * 2;
        BinariaNo **tmp = (BinariaNo **)realloc(
            p->itens, nova * sizeof(*p->itens));
        if (tmp == NULL) {
            return -1;
        }
        p->itens = tmp;
        p->capacidade = nova;
    }
    p->itens[p->topo++] = no;
    return 0;
}

static BinariaNo *pilha_retirar(PilhaNos *p)
{
    if (pilha_vazia(p)) {
        return NULL;
    }
    return p->itens[--p->topo];
}

static int fila_pai_iniciar(FilaComPai *f, size_t capacidade)
{
    if (capacidade < 8) {
        capacidade = 8;
    }
    f->itens = (NoComPai *)malloc(capacidade * sizeof(*f->itens));
    if (f->itens == NULL) {
        return -1;
    }
    f->inicio = 0;
    f->fim = 0;
    f->capacidade = capacidade;
    return 0;
}

static void fila_pai_liberar(FilaComPai *f)
{
    free(f->itens);
    f->itens = NULL;
}

static int fila_pai_vazia(const FilaComPai *f)
{
    return f->inicio == f->fim;
}

static int fila_pai_empurrar(FilaComPai *f, BinariaNo *no, BinariaNo *pai)
{
    if (f->fim == f->capacidade) {
        size_t nova = f->capacidade * 2;
        NoComPai *tmp = (NoComPai *)realloc(
            f->itens, nova * sizeof(*f->itens));
        if (tmp == NULL) {
            return -1;
        }
        f->itens = tmp;
        f->capacidade = nova;
    }
    f->itens[f->fim].no = no;
    f->itens[f->fim].pai = pai;
    f->fim++;
    return 0;
}

static NoComPai fila_pai_retirar(FilaComPai *f)
{
    NoComPai vazio = {NULL, NULL};
    if (fila_pai_vazia(f)) {
        return vazio;
    }
    return f->itens[f->inicio++];
}

/* ------------------------------------------------------------------------- */
/* Criação, destruição e métricas                                            */
/* ------------------------------------------------------------------------- */

Binaria *binaria_criar(BinariaComparar comparar, BinariaLiberar liberar)
{
    Binaria *arvore = (Binaria *)malloc(sizeof(*arvore));
    if (arvore == NULL) {
        return NULL;
    }
    arvore->raiz = NULL;
    arvore->tamanho = 0;
    arvore->comparar = comparar;
    arvore->liberar = liberar;
    return arvore;
}

static void destruir_no(BinariaNo *no, BinariaLiberar liberar)
{
    if (no == NULL) {
        return;
    }
    destruir_no(no->esq, liberar);
    destruir_no(no->dir, liberar);
    if (liberar != NULL) {
        liberar(no->dado);
    }
    free(no);
}

void binaria_destruir(Binaria *arvore)
{
    if (arvore == NULL) {
        return;
    }
    destruir_no(arvore->raiz, arvore->liberar);
    free(arvore);
}

static size_t altura_no(const BinariaNo *no)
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

size_t binaria_altura(const Binaria *arvore)
{
    return arvore == NULL ? 0 : altura_no(arvore->raiz);
}

size_t binaria_tamanho(const Binaria *arvore)
{
    return arvore == NULL ? 0 : arvore->tamanho;
}

/* ------------------------------------------------------------------------- */
/* Inserção, busca e acesso                                                  */
/* ------------------------------------------------------------------------- */

int binaria_inserir(Binaria *arvore, void *dado)
{
    BinariaNo *novo;
    FilaNos fila;

    if (arvore == NULL) {
        return -1;
    }
    novo = (BinariaNo *)malloc(sizeof(*novo));
    if (novo == NULL) {
        return -1;
    }
    novo->dado = dado;
    novo->esq = NULL;
    novo->dir = NULL;

    if (arvore->raiz == NULL) {
        arvore->raiz = novo;
        arvore->tamanho++;
        return 1;
    }

    if (fila_iniciar(&fila, arvore->tamanho + 1) != 0) {
        free(novo);
        return -1;
    }
    if (fila_empurrar(&fila, arvore->raiz) != 0) {
        fila_liberar(&fila);
        free(novo);
        return -1;
    }

    while (!fila_vazia(&fila)) {
        BinariaNo *atual = fila_retirar(&fila);
        if (atual->esq == NULL) {
            atual->esq = novo;
            arvore->tamanho++;
            fila_liberar(&fila);
            return 1;
        }
        if (fila_empurrar(&fila, atual->esq) != 0) {
            fila_liberar(&fila);
            free(novo);
            return -1;
        }
        if (atual->dir == NULL) {
            atual->dir = novo;
            arvore->tamanho++;
            fila_liberar(&fila);
            return 1;
        }
        if (fila_empurrar(&fila, atual->dir) != 0) {
            fila_liberar(&fila);
            free(novo);
            return -1;
        }
    }

    fila_liberar(&fila);
    free(novo);
    return -1; /* inalcançável enquanto a árvore for consistente */
}

static BinariaNo *buscar_no(BinariaNo *no, const void *chave,
                            BinariaComparar comparar)
{
    BinariaNo *achado;
    if (no == NULL || comparar == NULL) {
        return NULL;
    }
    if (comparar(no->dado, chave) == 0) {
        return no;
    }
    achado = buscar_no(no->esq, chave, comparar);
    if (achado != NULL) {
        return achado;
    }
    return buscar_no(no->dir, chave, comparar);
}

BinariaNo *binaria_buscar(const Binaria *arvore, const void *chave)
{
    if (arvore == NULL) {
        return NULL;
    }
    return buscar_no(arvore->raiz, chave, arvore->comparar);
}

void *binaria_obter(const Binaria *arvore, size_t indice_pre_ordem)
{
    PilhaNos pilha;
    size_t contador = 0;
    void *resultado = NULL;

    if (arvore == NULL || arvore->raiz == NULL) {
        return NULL;
    }
    if (pilha_iniciar(&pilha, arvore->tamanho) != 0) {
        return NULL;
    }
    if (pilha_empurrar(&pilha, arvore->raiz) != 0) {
        pilha_liberar(&pilha);
        return NULL;
    }
    while (!pilha_vazia(&pilha)) {
        BinariaNo *no = pilha_retirar(&pilha);
        if (contador == indice_pre_ordem) {
            resultado = no->dado;
            break;
        }
        contador++;
        if (no->dir != NULL && pilha_empurrar(&pilha, no->dir) != 0) {
            break;
        }
        if (no->esq != NULL && pilha_empurrar(&pilha, no->esq) != 0) {
            break;
        }
    }
    pilha_liberar(&pilha);
    return resultado;
}

/* ------------------------------------------------------------------------- */
/* Remoção genérica                                                          */
/* ------------------------------------------------------------------------- */

static BinariaNo *buscar_com_pai(BinariaNo *no, BinariaNo *pai,
                                 const void *chave, BinariaComparar comparar,
                                 BinariaNo **pai_encontrado)
{
    BinariaNo *achado;
    if (no == NULL) {
        return NULL;
    }
    if (comparar(no->dado, chave) == 0) {
        if (pai_encontrado != NULL) {
            *pai_encontrado = pai;
        }
        return no;
    }
    achado = buscar_com_pai(no->esq, no, chave, comparar, pai_encontrado);
    if (achado != NULL) {
        return achado;
    }
    return buscar_com_pai(no->dir, no, chave, comparar, pai_encontrado);
}

int binaria_remover(Binaria *arvore, const void *chave)
{
    BinariaNo *alvo;
    BinariaNo *pai_alvo = NULL;
    FilaComPai fila;
    NoComPai ultimo = {NULL, NULL};

    if (arvore == NULL || arvore->raiz == NULL) {
        return 0;
    }
    alvo = buscar_com_pai(arvore->raiz, NULL, chave, arvore->comparar,
                          &pai_alvo);
    if (alvo == NULL) {
        return 0;
    }

    if (fila_pai_iniciar(&fila, arvore->tamanho) != 0) {
        return 0;
    }
    if (fila_pai_empurrar(&fila, arvore->raiz, NULL) != 0) {
        fila_pai_liberar(&fila);
        return 0;
    }
    while (!fila_pai_vazia(&fila)) {
        NoComPai atual = fila_pai_retirar(&fila);
        ultimo = atual;
        if (atual.no->esq != NULL &&
            fila_pai_empurrar(&fila, atual.no->esq, atual.no) != 0) {
            break;
        }
        if (atual.no->dir != NULL &&
            fila_pai_empurrar(&fila, atual.no->dir, atual.no) != 0) {
            break;
        }
    }
    fila_pai_liberar(&fila);

    if (ultimo.no == NULL) {
        return 0;
    }

    if (ultimo.no != alvo) {
        /* O alvo assume o dado do último nó; o último nó é desligado. */
        if (arvore->liberar != NULL) {
            arvore->liberar(alvo->dado);
        }
        alvo->dado = ultimo.no->dado;
        if (ultimo.pai == NULL) {
            arvore->raiz = NULL;
        } else if (ultimo.pai->esq == ultimo.no) {
            ultimo.pai->esq = NULL;
        } else {
            ultimo.pai->dir = NULL;
        }
        free(ultimo.no);
    } else {
        if (pai_alvo == NULL) {
            arvore->raiz = NULL;
        } else if (pai_alvo->esq == alvo) {
            pai_alvo->esq = NULL;
        } else {
            pai_alvo->dir = NULL;
        }
        if (arvore->liberar != NULL) {
            arvore->liberar(alvo->dado);
        }
        free(alvo);
    }

    if (arvore->tamanho > 0) {
        arvore->tamanho--;
    }
    return 1;
}

/* ------------------------------------------------------------------------- */
/* Impressão hierárquica                                                     */
/* ------------------------------------------------------------------------- */

static void imprimir_no(const BinariaNo *no, FILE *saida,
                        BinariaImprimirDado imprimir, char *prefixo,
                        size_t comprimento, size_t capacidade, int eh_ultimo)
{
    char novo_prefixo[512];

    if (no == NULL || imprimir == NULL) {
        return;
    }
    if (comprimento > 0) {
        fputs(prefixo, saida);
        fputs(eh_ultimo ? "\\-- " : "|-- ", saida);
    }
    imprimir(no->dado, saida);
    fputc('\n', saida);

    if (no->esq == NULL && no->dir == NULL) {
        return;
    }
    if (comprimento + 4 < capacidade && comprimento + 4 < sizeof(novo_prefixo)) {
        memcpy(novo_prefixo, prefixo, comprimento);
        if (comprimento > 0) {
            memcpy(novo_prefixo + comprimento, eh_ultimo ? "    " : "|   ", 4);
        } else {
            memcpy(novo_prefixo + comprimento, "    ", 4);
        }
        comprimento += 4;
    }
    novo_prefixo[comprimento] = '\0';
    imprimir_no(no->esq, saida, imprimir, novo_prefixo, comprimento,
                sizeof(novo_prefixo), 0);
    imprimir_no(no->dir, saida, imprimir, novo_prefixo, comprimento,
                sizeof(novo_prefixo), 1);
}

void binaria_imprimir(const Binaria *arvore, FILE *saida,
                      BinariaImprimirDado imprimir)
{
    char prefixo[512];
    if (arvore == NULL || saida == NULL || arvore->raiz == NULL) {
        return;
    }
    prefixo[0] = '\0';
    imprimir_no(arvore->raiz, saida, imprimir, prefixo, 0, sizeof(prefixo), 1);
}

/* ------------------------------------------------------------------------- */
/* Percursos                                                                 */
/* ------------------------------------------------------------------------- */

static void pre_rec(const BinariaNo *no, BinariaVisita visita, void *ctx)
{
    if (no == NULL) {
        return;
    }
    visita(no->dado, ctx);
    pre_rec(no->esq, visita, ctx);
    pre_rec(no->dir, visita, ctx);
}

static void em_rec(const BinariaNo *no, BinariaVisita visita, void *ctx)
{
    if (no == NULL) {
        return;
    }
    em_rec(no->esq, visita, ctx);
    visita(no->dado, ctx);
    em_rec(no->dir, visita, ctx);
}

static void pos_rec(const BinariaNo *no, BinariaVisita visita, void *ctx)
{
    if (no == NULL) {
        return;
    }
    pos_rec(no->esq, visita, ctx);
    pos_rec(no->dir, visita, ctx);
    visita(no->dado, ctx);
}

int binaria_pre_ordem_rec(const Binaria *arvore, BinariaVisita visita, void *ctx)
{
    if (arvore == NULL || visita == NULL) {
        return -1;
    }
    pre_rec(arvore->raiz, visita, ctx);
    return 0;
}

int binaria_em_ordem_rec(const Binaria *arvore, BinariaVisita visita, void *ctx)
{
    if (arvore == NULL || visita == NULL) {
        return -1;
    }
    em_rec(arvore->raiz, visita, ctx);
    return 0;
}

int binaria_pos_ordem_rec(const Binaria *arvore, BinariaVisita visita, void *ctx)
{
    if (arvore == NULL || visita == NULL) {
        return -1;
    }
    pos_rec(arvore->raiz, visita, ctx);
    return 0;
}

int binaria_pre_ordem_iter(const Binaria *arvore, BinariaVisita visita,
                           void *ctx)
{
    PilhaNos pilha;
    if (arvore == NULL || visita == NULL) {
        return -1;
    }
    if (arvore->raiz == NULL) {
        return 0;
    }
    if (pilha_iniciar(&pilha, arvore->tamanho) != 0) {
        return -1;
    }
    if (pilha_empurrar(&pilha, arvore->raiz) != 0) {
        pilha_liberar(&pilha);
        return -1;
    }
    while (!pilha_vazia(&pilha)) {
        BinariaNo *no = pilha_retirar(&pilha);
        visita(no->dado, ctx);
        if (no->dir != NULL && pilha_empurrar(&pilha, no->dir) != 0) {
            pilha_liberar(&pilha);
            return -1;
        }
        if (no->esq != NULL && pilha_empurrar(&pilha, no->esq) != 0) {
            pilha_liberar(&pilha);
            return -1;
        }
    }
    pilha_liberar(&pilha);
    return 0;
}

int binaria_em_ordem_iter(const Binaria *arvore, BinariaVisita visita, void *ctx)
{
    PilhaNos pilha;
    BinariaNo *atual;
    if (arvore == NULL || visita == NULL) {
        return -1;
    }
    if (pilha_iniciar(&pilha, arvore->tamanho) != 0) {
        return -1;
    }
    atual = arvore->raiz;
    while (atual != NULL || !pilha_vazia(&pilha)) {
        while (atual != NULL) {
            if (pilha_empurrar(&pilha, atual) != 0) {
                pilha_liberar(&pilha);
                return -1;
            }
            atual = atual->esq;
        }
        atual = pilha_retirar(&pilha);
        visita(atual->dado, ctx);
        atual = atual->dir;
    }
    pilha_liberar(&pilha);
    return 0;
}

int binaria_pos_ordem_iter(const Binaria *arvore, BinariaVisita visita,
                           void *ctx)
{
    PilhaNos s1;
    PilhaNos s2;
    if (arvore == NULL || visita == NULL) {
        return -1;
    }
    if (arvore->raiz == NULL) {
        return 0;
    }
    if (pilha_iniciar(&s1, arvore->tamanho) != 0) {
        return -1;
    }
    if (pilha_iniciar(&s2, arvore->tamanho) != 0) {
        pilha_liberar(&s1);
        return -1;
    }
    if (pilha_empurrar(&s1, arvore->raiz) != 0) {
        pilha_liberar(&s1);
        pilha_liberar(&s2);
        return -1;
    }
    while (!pilha_vazia(&s1)) {
        BinariaNo *no = pilha_retirar(&s1);
        if (pilha_empurrar(&s2, no) != 0) {
            pilha_liberar(&s1);
            pilha_liberar(&s2);
            return -1;
        }
        if (no->esq != NULL && pilha_empurrar(&s1, no->esq) != 0) {
            pilha_liberar(&s1);
            pilha_liberar(&s2);
            return -1;
        }
        if (no->dir != NULL && pilha_empurrar(&s1, no->dir) != 0) {
            pilha_liberar(&s1);
            pilha_liberar(&s2);
            return -1;
        }
    }
    while (!pilha_vazia(&s2)) {
        BinariaNo *no = pilha_retirar(&s2);
        visita(no->dado, ctx);
    }
    pilha_liberar(&s1);
    pilha_liberar(&s2);
    return 0;
}

int binaria_nivel(const Binaria *arvore, BinariaVisita visita, void *ctx)
{
    FilaNos fila;
    if (arvore == NULL || visita == NULL) {
        return -1;
    }
    if (arvore->raiz == NULL) {
        return 0;
    }
    if (fila_iniciar(&fila, arvore->tamanho) != 0) {
        return -1;
    }
    if (fila_empurrar(&fila, arvore->raiz) != 0) {
        fila_liberar(&fila);
        return -1;
    }
    while (!fila_vazia(&fila)) {
        BinariaNo *no = fila_retirar(&fila);
        visita(no->dado, ctx);
        if (no->esq != NULL && fila_empurrar(&fila, no->esq) != 0) {
            fila_liberar(&fila);
            return -1;
        }
        if (no->dir != NULL && fila_empurrar(&fila, no->dir) != 0) {
            fila_liberar(&fila);
            return -1;
        }
    }
    fila_liberar(&fila);
    return 0;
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

static void binaria_dot_no(const BinariaNo *no, FILE *saida,
                           BinariaImprimirDado imprimir, unsigned long *id)
{
    unsigned long meu_id;
    if (no == NULL) {
        return;
    }
    meu_id = (*id)++;
    fprintf(saida, "  n%lu [label=\"", meu_id);
    dot_imprimir_label(saida, (void (*)(const void *, FILE *))imprimir, no->dado);
    fprintf(saida, "\"];\n");

    if (no->esq != NULL) {
        unsigned long id_esq = *id;
        binaria_dot_no(no->esq, saida, imprimir, id);
        fprintf(saida, "  n%lu -> n%lu [label=\"esq\"];\n", meu_id, id_esq);
    } else {
        unsigned long id_nulo = (*id)++;
        fprintf(saida, "  n%lu [shape=point,label=\"\"];\n", id_nulo);
        fprintf(saida, "  n%lu -> n%lu [style=dashed];\n", meu_id, id_nulo);
    }

    if (no->dir != NULL) {
        unsigned long id_dir = *id;
        binaria_dot_no(no->dir, saida, imprimir, id);
        fprintf(saida, "  n%lu -> n%lu [label=\"dir\"];\n", meu_id, id_dir);
    } else {
        unsigned long id_nulo = (*id)++;
        fprintf(saida, "  n%lu [shape=point,label=\"\"];\n", id_nulo);
        fprintf(saida, "  n%lu -> n%lu [style=dashed];\n", meu_id, id_nulo);
    }
}

void binaria_exportar_dot(const Binaria *arvore, FILE *saida,
                          BinariaImprimirDado imprimir)
{
    unsigned long id = 0;
    if (saida == NULL) {
        return;
    }
    fprintf(saida, "digraph Binaria {\n");
    fprintf(saida, "  graph [ordering=out];\n");
    fprintf(saida, "  node [shape=circle, fontname=\"Helvetica\"];\n");
    if (arvore == NULL || arvore->raiz == NULL) {
        fprintf(saida, "  vazio [shape=plaintext, label=\"(arvore vazia)\"];\n");
    } else {
        binaria_dot_no(arvore->raiz, saida, imprimir, &id);
    }
    fprintf(saida, "}\n");
}
