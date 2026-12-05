#include "n_aria.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define N_ARIA_MAX_NOME 255
#define N_ARIA_MAX_CAMINHO 4096

struct NAriaNo {
    unsigned long id;
    char *nome;
    NAriaTipo tipo;
    unsigned long tamanho;
    NAriaNo *pai;
    NAriaNo *primeiro_filho;
    NAriaNo *ultimo_filho;
    NAriaNo *proximo_irmao;
    size_t num_filhos;
};

typedef struct {
    NAriaNo **itens;
    size_t inicio;
    size_t fim;
    size_t capacidade;
} FilaNAria;

const char *n_aria_strerror(NAriaStatus status)
{
    switch (status) {
    case N_ARIA_OK:
        return "operação realizada com sucesso";
    case N_ARIA_ERRO_ARGUMENTO:
        return "argumento inválido";
    case N_ARIA_ERRO_NOME:
        return "nome inválido (vazio, '.'/'..', muito longo ou com '/')";
    case N_ARIA_ERRO_EXISTE:
        return "já existe um elemento com esse nome no diretório";
    case N_ARIA_ERRO_NAO_EXISTE:
        return "caminho inexistente";
    case N_ARIA_ERRO_TIPO:
        return "operação inválida para o tipo do elemento";
    case N_ARIA_ERRO_RAIZ:
        return "a raiz não pode ser removida nem recriada";
    case N_ARIA_ERRO_NAO_VAZIO:
        return "diretório não está vazio (use remoção recursiva)";
    case N_ARIA_ERRO_MEMORIA:
        return "falha de alocação de memória";
    default:
        return "erro desconhecido";
    }
}

static char *duplicar_string(const char *texto)
{
    size_t tamanho;
    char *copia;
    if (texto == NULL) {
        return NULL;
    }
    tamanho = strlen(texto) + 1;
    copia = (char *)malloc(tamanho);
    if (copia == NULL) {
        return NULL;
    }
    memcpy(copia, texto, tamanho);
    return copia;
}

static NAriaNo *criar_no(unsigned long id, const char *nome, NAriaTipo tipo,
                         unsigned long tamanho)
{
    NAriaNo *no = (NAriaNo *)malloc(sizeof(*no));
    if (no == NULL) {
        return NULL;
    }
    no->nome = duplicar_string(nome);
    if (no->nome == NULL) {
        free(no);
        return NULL;
    }
    no->id = id;
    no->tipo = tipo;
    no->tamanho = (tipo == N_ARIA_ARQUIVO) ? tamanho : 0;
    no->pai = NULL;
    no->primeiro_filho = NULL;
    no->ultimo_filho = NULL;
    no->proximo_irmao = NULL;
    no->num_filhos = 0;
    return no;
}

NAria *n_aria_criar(const char *nome_raiz)
{
    NAria *arvore = (NAria *)malloc(sizeof(*arvore));
    NAriaNo *raiz;
    if (arvore == NULL) {
        return NULL;
    }
    raiz = criar_no(0, nome_raiz == NULL ? "raiz" : nome_raiz,
                    N_ARIA_DIRETORIO, 0);
    if (raiz == NULL) {
        free(arvore);
        return NULL;
    }
    arvore->raiz = raiz;
    arvore->quantidade = 1;
    arvore->proximo_id = 1;
    return arvore;
}

static void destruir_subarvore(NAriaNo *no, size_t *removidos)
{
    NAriaNo *filho;
    if (no == NULL) {
        return;
    }
    filho = no->primeiro_filho;
    while (filho != NULL) {
        NAriaNo *proximo = filho->proximo_irmao;
        destruir_subarvore(filho, removidos);
        filho = proximo;
    }
    free(no->nome);
    free(no);
    if (removidos != NULL) {
        (*removidos)++;
    }
}

void n_aria_destruir(NAria *arvore)
{
    if (arvore == NULL) {
        return;
    }
    destruir_subarvore(arvore->raiz, NULL);
    free(arvore);
}

NAriaNo *n_aria_raiz(const NAria *arvore)
{
    return arvore == NULL ? NULL : arvore->raiz;
}

const char *n_aria_nome(const NAriaNo *no)
{
    return no == NULL ? NULL : no->nome;
}

NAriaTipo n_aria_tipo(const NAriaNo *no)
{
    return no == NULL ? N_ARIA_ARQUIVO : no->tipo;
}

unsigned long n_aria_tamanho_arquivo(const NAriaNo *no)
{
    if (no == NULL || no->tipo != N_ARIA_ARQUIVO) {
        return 0;
    }
    return no->tamanho;
}

unsigned long n_aria_tamanho_total(const NAriaNo *no)
{
    unsigned long total;
    NAriaNo *filho;
    if (no == NULL) {
        return 0;
    }
    if (no->tipo == N_ARIA_ARQUIVO) {
        return no->tamanho;
    }
    total = 0;
    for (filho = no->primeiro_filho; filho != NULL; filho = filho->proximo_irmao) {
        total += n_aria_tamanho_total(filho);
    }
    return total;
}

size_t n_aria_num_filhos(const NAriaNo *no)
{
    return no == NULL ? 0 : no->num_filhos;
}

unsigned long n_aria_id(const NAriaNo *no)
{
    return no == NULL ? 0 : no->id;
}

NAriaNo *n_aria_pai(const NAriaNo *no)
{
    return no == NULL ? NULL : no->pai;
}

NAriaNo *n_aria_primeiro_filho(const NAriaNo *no)
{
    return no == NULL ? NULL : no->primeiro_filho;
}

NAriaNo *n_aria_proximo_irmao(const NAriaNo *no)
{
    return no == NULL ? NULL : no->proximo_irmao;
}

size_t n_aria_quantidade(const NAria *arvore)
{
    return arvore == NULL ? 0 : arvore->quantidade;
}

size_t n_aria_altura(const NAriaNo *no)
{
    size_t maior = 0;
    NAriaNo *filho;
    if (no == NULL) {
        return 0;
    }
    for (filho = no->primeiro_filho; filho != NULL; filho = filho->proximo_irmao) {
        size_t h = n_aria_altura(filho);
        if (h > maior) {
            maior = h;
        }
    }
    return 1 + maior;
}

static NAriaNo *buscar_filho_len(const NAriaNo *pai, const char *nome,
                                 size_t tamanho_nome, size_t *comparacoes,
                                 size_t *elementos)
{
    NAriaNo *filho;
    if (pai == NULL || nome == NULL || pai->tipo != N_ARIA_DIRETORIO) {
        return NULL;
    }
    for (filho = pai->primeiro_filho; filho != NULL;
         filho = filho->proximo_irmao) {
        if (comparacoes != NULL) {
            (*comparacoes)++;
        }
        if (elementos != NULL) {
            (*elementos)++;
        }
        if (strlen(filho->nome) == tamanho_nome &&
            memcmp(filho->nome, nome, tamanho_nome) == 0) {
            return filho;
        }
    }
    return NULL;
}

NAriaNo *n_aria_buscar_filho(const NAriaNo *pai, const char *nome,
                             size_t *comparacoes)
{
    if (nome == NULL) {
        return NULL;
    }
    return buscar_filho_len(pai, nome, strlen(nome), comparacoes, NULL);
}

NAriaNo *n_aria_buscar_caminho(const NAria *arvore, const char *caminho,
                               size_t *comparacoes,
                               size_t *elementos_analisados)
{
    const char *p;
    NAriaNo *atual;
    if (comparacoes != NULL) {
        *comparacoes = 0;
    }
    if (elementos_analisados != NULL) {
        *elementos_analisados = 0;
    }
    if (arvore == NULL || caminho == NULL || caminho[0] != '/') {
        return NULL;
    }
    atual = arvore->raiz;
    p = caminho;
    while (*p != '\0') {
        const char *fim;
        size_t tamanho;
        while (*p == '/') {
            p++;
        }
        if (*p == '\0') {
            break;
        }
        if (atual->tipo != N_ARIA_DIRETORIO) {
            return NULL;
        }
        fim = p;
        while (*fim != '\0' && *fim != '/') {
            fim++;
        }
        tamanho = (size_t)(fim - p);
        atual = buscar_filho_len(atual, p, tamanho, comparacoes,
                                 elementos_analisados);
        if (atual == NULL) {
            return NULL;
        }
        p = fim;
    }
    return atual;
}

static NAriaStatus validar_nome(const char *nome)
{
    size_t tamanho;
    size_t i;
    if (nome == NULL) {
        return N_ARIA_ERRO_NOME;
    }
    tamanho = strlen(nome);
    if (tamanho == 0 || tamanho > N_ARIA_MAX_NOME) {
        return N_ARIA_ERRO_NOME;
    }
    if (strcmp(nome, ".") == 0 || strcmp(nome, "..") == 0) {
        return N_ARIA_ERRO_NOME;
    }
    for (i = 0; i < tamanho; i++) {
        unsigned char c = (unsigned char)nome[i];
        if (c == '/' || c < 32) {
            return N_ARIA_ERRO_NOME;
        }
    }
    return N_ARIA_OK;
}

/*
 * Separa um caminho absoluto em diretório pai e nome do último componente.
 * Ex.: "/docs/a.txt" -> pai "/docs", nome "a.txt".
 */
static NAriaStatus dividir_caminho(const char *caminho, char *pai,
                                   size_t tamanho_pai, char *nome,
                                   size_t tamanho_nome)
{
    size_t len;
    size_t ultima_barra;
    size_t inicio_nome;
    size_t tamanho_nome_real;
    NAriaStatus status;

    if (caminho == NULL || caminho[0] != '/' || pai == NULL || nome == NULL) {
        return N_ARIA_ERRO_ARGUMENTO;
    }
    len = strlen(caminho);
    while (len > 1 && caminho[len - 1] == '/') {
        len--;
    }
    if (len == 1) {
        return N_ARIA_ERRO_RAIZ;
    }
    ultima_barra = len;
    while (ultima_barra > 0 && caminho[ultima_barra - 1] != '/') {
        ultima_barra--;
    }
    if (ultima_barra == 0) {
        return N_ARIA_ERRO_ARGUMENTO;
    }
    inicio_nome = ultima_barra;
    tamanho_nome_real = len - inicio_nome;
    if (tamanho_nome_real + 1 > tamanho_nome) {
        return N_ARIA_ERRO_NOME;
    }

    if (ultima_barra == 1) {
        if (tamanho_pai < 2) {
            return N_ARIA_ERRO_ARGUMENTO;
        }
        pai[0] = '/';
        pai[1] = '\0';
    } else {
        size_t tamanho_pai_real = ultima_barra;
        if (tamanho_pai_real + 1 > tamanho_pai) {
            return N_ARIA_ERRO_ARGUMENTO;
        }
        memcpy(pai, caminho, tamanho_pai_real);
        pai[tamanho_pai_real] = '\0';
    }

    memcpy(nome, caminho + inicio_nome, tamanho_nome_real);
    nome[tamanho_nome_real] = '\0';
    status = validar_nome(nome);
    if (status != N_ARIA_OK) {
        return status;
    }
    return N_ARIA_OK;
}

static NAriaStatus criar_elemento(NAria *arvore, const char *caminho,
                                  NAriaTipo tipo, unsigned long tamanho,
                                  NAriaNo **saida)
{
    char caminho_pai[N_ARIA_MAX_CAMINHO];
    char nome[N_ARIA_MAX_NOME + 1];
    NAriaStatus status;
    NAriaNo *pai;
    NAriaNo *novo;

    if (saida != NULL) {
        *saida = NULL;
    }
    if (arvore == NULL || caminho == NULL) {
        return N_ARIA_ERRO_ARGUMENTO;
    }
    status = dividir_caminho(caminho, caminho_pai, sizeof(caminho_pai), nome,
                             sizeof(nome));
    if (status != N_ARIA_OK) {
        return status;
    }
    pai = n_aria_buscar_caminho(arvore, caminho_pai, NULL, NULL);
    if (pai == NULL) {
        return N_ARIA_ERRO_NAO_EXISTE;
    }
    if (pai->tipo != N_ARIA_DIRETORIO) {
        return N_ARIA_ERRO_TIPO;
    }
    if (n_aria_buscar_filho(pai, nome, NULL) != NULL) {
        return N_ARIA_ERRO_EXISTE;
    }
    novo = criar_no(arvore->proximo_id, nome, tipo, tamanho);
    if (novo == NULL) {
        return N_ARIA_ERRO_MEMORIA;
    }
    novo->pai = pai;
    if (pai->ultimo_filho == NULL) {
        pai->primeiro_filho = novo;
    } else {
        pai->ultimo_filho->proximo_irmao = novo;
    }
    pai->ultimo_filho = novo;
    pai->num_filhos++;
    arvore->proximo_id++;
    arvore->quantidade++;
    if (saida != NULL) {
        *saida = novo;
    }
    return N_ARIA_OK;
}

NAriaStatus n_aria_criar_diretorio(NAria *arvore, const char *caminho,
                                   NAriaNo **saida)
{
    return criar_elemento(arvore, caminho, N_ARIA_DIRETORIO, 0, saida);
}

NAriaStatus n_aria_criar_arquivo(NAria *arvore, const char *caminho,
                                 unsigned long tamanho, NAriaNo **saida)
{
    return criar_elemento(arvore, caminho, N_ARIA_ARQUIVO, tamanho, saida);
}

NAriaStatus n_aria_remover_caminho(NAria *arvore, const char *caminho,
                                   int recursivo, size_t *removidos)
{
    NAriaNo *no;
    NAriaNo *pai;
    NAriaNo **link;
    NAriaNo *anterior = NULL;
    size_t contador = 0;

    if (removidos != NULL) {
        *removidos = 0;
    }
    if (arvore == NULL || caminho == NULL) {
        return N_ARIA_ERRO_ARGUMENTO;
    }
    no = n_aria_buscar_caminho(arvore, caminho, NULL, NULL);
    if (no == NULL) {
        return N_ARIA_ERRO_NAO_EXISTE;
    }
    if (no == arvore->raiz) {
        return N_ARIA_ERRO_RAIZ;
    }
    if (no->tipo == N_ARIA_DIRETORIO && no->num_filhos > 0 && !recursivo) {
        return N_ARIA_ERRO_NAO_VAZIO;
    }

    pai = no->pai;
    link = &pai->primeiro_filho;
    while (*link != NULL && *link != no) {
        anterior = *link;
        link = &(*link)->proximo_irmao;
    }
    if (*link == no) {
        *link = no->proximo_irmao;
        if (pai->ultimo_filho == no) {
            pai->ultimo_filho = anterior;
        }
        if (pai->num_filhos > 0) {
            pai->num_filhos--;
        }
    }

    destruir_subarvore(no, &contador);
    if (arvore->quantidade >= contador) {
        arvore->quantidade -= contador;
    } else {
        arvore->quantidade = 0;
    }
    if (removidos != NULL) {
        *removidos = contador;
    }
    return N_ARIA_OK;
}

size_t n_aria_listar(const NAriaNo *diretorio, FILE *saida)
{
    size_t quantidade = 0;
    NAriaNo *filho;
    if (diretorio == NULL || saida == NULL ||
        diretorio->tipo != N_ARIA_DIRETORIO) {
        return 0;
    }
    for (filho = diretorio->primeiro_filho; filho != NULL;
         filho = filho->proximo_irmao) {
        if (filho->tipo == N_ARIA_DIRETORIO) {
            fprintf(saida, "[dir]  %s/\n", filho->nome);
        } else {
            fprintf(saida, "[arq]  %s (%lu bytes)\n", filho->nome,
                    filho->tamanho);
        }
        quantidade++;
    }
    return quantidade;
}

static void dfs_no(const NAriaNo *no, NAriaVisita visita, void *ctx)
{
    NAriaNo *filho;
    if (no == NULL) {
        return;
    }
    visita((NAriaNo *)no, ctx);
    for (filho = no->primeiro_filho; filho != NULL;
         filho = filho->proximo_irmao) {
        dfs_no(filho, visita, ctx);
    }
}

void n_aria_dfs(const NAriaNo *no, NAriaVisita visita, void *ctx)
{
    if (visita == NULL) {
        return;
    }
    dfs_no(no, visita, ctx);
}

static int fila_iniciar(FilaNAria *fila, size_t capacidade)
{
    if (capacidade < 8) {
        capacidade = 8;
    }
    fila->itens = (NAriaNo **)malloc(capacidade * sizeof(*fila->itens));
    if (fila->itens == NULL) {
        return -1;
    }
    fila->inicio = 0;
    fila->fim = 0;
    fila->capacidade = capacidade;
    return 0;
}

static void fila_liberar(FilaNAria *fila)
{
    free(fila->itens);
    fila->itens = NULL;
}

static int fila_empurrar(FilaNAria *fila, NAriaNo *no)
{
    if (fila->fim == fila->capacidade) {
        size_t nova = fila->capacidade * 2;
        NAriaNo **tmp = (NAriaNo **)realloc(
            fila->itens, nova * sizeof(*fila->itens));
        if (tmp == NULL) {
            return -1;
        }
        fila->itens = tmp;
        fila->capacidade = nova;
    }
    fila->itens[fila->fim++] = no;
    return 0;
}

static NAriaNo *fila_retirar(FilaNAria *fila)
{
    if (fila->inicio == fila->fim) {
        return NULL;
    }
    return fila->itens[fila->inicio++];
}

void n_aria_bfs(const NAriaNo *no, NAriaVisita visita, void *ctx)
{
    FilaNAria fila;
    if (no == NULL || visita == NULL) {
        return;
    }
    if (fila_iniciar(&fila, 32) != 0) {
        return;
    }
    if (fila_empurrar(&fila, (NAriaNo *)no) != 0) {
        fila_liberar(&fila);
        return;
    }
    while (fila.inicio != fila.fim) {
        NAriaNo *atual = fila_retirar(&fila);
        NAriaNo *filho;
        visita(atual, ctx);
        for (filho = atual->primeiro_filho; filho != NULL;
             filho = filho->proximo_irmao) {
            if (fila_empurrar(&fila, filho) != 0) {
                fila_liberar(&fila);
                return;
            }
        }
    }
    fila_liberar(&fila);
}

int n_aria_caminho(const NAriaNo *no, char *buffer, size_t tamanho)
{
    size_t pos;
    const NAriaNo *atual;

    if (no == NULL || buffer == NULL || tamanho == 0) {
        return 0;
    }
    if (no->pai == NULL) {
        if (tamanho < 2) {
            return 0;
        }
        buffer[0] = '/';
        buffer[1] = '\0';
        return 1;
    }
    pos = tamanho;
    buffer[--pos] = '\0';
    atual = no;
    while (atual->pai != NULL) {
        size_t len = strlen(atual->nome);
        if (pos < len + 1) {
            return 0;
        }
        pos -= len;
        memcpy(buffer + pos, atual->nome, len);
        buffer[--pos] = '/';
        atual = atual->pai;
    }
    if (pos > 0) {
        memmove(buffer, buffer + pos, strlen(buffer + pos) + 1);
    }
    return 1;
}

void n_aria_contar(const NAriaNo *no, size_t *arquivos, size_t *diretorios)
{
    NAriaNo *filho;
    if (no == NULL) {
        return;
    }
    if (no->tipo == N_ARIA_DIRETORIO) {
        if (diretorios != NULL) {
            (*diretorios)++;
        }
    } else if (arquivos != NULL) {
        (*arquivos)++;
    }
    for (filho = no->primeiro_filho; filho != NULL;
         filho = filho->proximo_irmao) {
        n_aria_contar(filho, arquivos, diretorios);
    }
}


/* ------------------------------------------------------------------------- */
/* Exportação DOT                                                            */
/* ------------------------------------------------------------------------- */

static void n_aria_dot_no(const NAriaNo *no, FILE *saida)
{
    const NAriaNo *filho;
    if (no == NULL) {
        return;
    }
    fprintf(saida, "  n%lu [label=\"%s", no->id, no->nome);
    if (no->tipo == N_ARIA_ARQUIVO) {
        fprintf(saida, "\\n(%lu B)", no->tamanho);
    } else {
        fprintf(saida, "/");
    }
    fprintf(saida, "\", shape=%s, style=filled, fillcolor=\"%s\", fontname=\"Helvetica\"];\n",
            no->tipo == N_ARIA_DIRETORIO ? "folder" : "note",
            no->tipo == N_ARIA_DIRETORIO ? "#f6e7b2" : "#dbeafe");
    for (filho = no->primeiro_filho; filho != NULL; filho = filho->proximo_irmao) {
        fprintf(saida, "  n%lu -> n%lu;\n", no->id, filho->id);
        n_aria_dot_no(filho, saida);
    }
}

void n_aria_exportar_dot(const NAria *arvore, FILE *saida)
{
    if (saida == NULL) {
        return;
    }
    fprintf(saida, "digraph NAria {\n");
    fprintf(saida, "  graph [ordering=out];\n");
    fprintf(saida, "  node [fontname=\"Helvetica\"];\n");
    if (arvore == NULL || arvore->raiz == NULL) {
        fprintf(saida, "  vazio [shape=plaintext, label=\"(arvore vazia)\"];\n");
    } else {
        n_aria_dot_no(arvore->raiz, saida);
    }
    fprintf(saida, "}\n");
}
