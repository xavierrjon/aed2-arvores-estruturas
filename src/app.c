#include "app.h"

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "btree.h"
#include "bst.h"
#include "conversor.h"
#include "rb.h"

#define APP_CAMINHO_MAX 4096
#define APP_LINHA_MAX 4096

static int comparar_strings(const void *a, const void *b)
{
    return strcmp((const char *)a, (const char *)b);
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

static int caminho_do_no(const NAriaNo *no, char *buffer, size_t tamanho)
{
    return n_aria_caminho(no, buffer, tamanho);
}

static int inserir_indice(App *app, NAriaNo *no)
{
    char caminho[APP_CAMINHO_MAX];
    char *copia;
    int resultado;
    if (!caminho_do_no(no, caminho, sizeof(caminho))) {
        return -1;
    }
    copia = duplicar_string(caminho);
    if (copia == NULL) {
        return -1;
    }
    resultado = avl_inserir(app->indice, copia, no);
    if (resultado != 1) {
        free(copia);
        return -1;
    }
    return 0;
}

static int remover_indice_no(App *app, NAriaNo *no)
{
    char caminho[APP_CAMINHO_MAX];
    if (!caminho_do_no(no, caminho, sizeof(caminho))) {
        return 0;
    }
    return avl_remover(app->indice, caminho);
}

App *app_criar(void)
{
    App *app = (App *)malloc(sizeof(*app));
    if (app == NULL) {
        return NULL;
    }
    app->fs = n_aria_criar("/");
    app->indice = avl_criar(comparar_strings, free, NULL);
    if (app->fs == NULL || app->indice == NULL) {
        n_aria_destruir(app->fs);
        avl_destruir(app->indice);
        free(app);
        return NULL;
    }
    if (inserir_indice(app, n_aria_raiz(app->fs)) != 0) {
        avl_destruir(app->indice);
        n_aria_destruir(app->fs);
        free(app);
        return NULL;
    }
    return app;
}

void app_destruir(App *app)
{
    if (app == NULL) {
        return;
    }
    avl_destruir(app->indice);
    n_aria_destruir(app->fs);
    free(app);
}

NAriaNo *app_resolver(App *app, const char *caminho)
{
    if (app == NULL || caminho == NULL) {
        return NULL;
    }
    return n_aria_buscar_caminho(app->fs, caminho, NULL, NULL);
}

NAriaStatus app_criar_diretorio(App *app, const char *caminho)
{
    NAriaNo *no = NULL;
    NAriaStatus status;
    size_t removidos = 0;
    if (app == NULL || caminho == NULL) {
        return N_ARIA_ERRO_ARGUMENTO;
    }
    status = n_aria_criar_diretorio(app->fs, caminho, &no);
    if (status != N_ARIA_OK) {
        return status;
    }
    if (inserir_indice(app, no) != 0) {
        n_aria_remover_caminho(app->fs, caminho, 1, &removidos);
        return N_ARIA_ERRO_MEMORIA;
    }
    return N_ARIA_OK;
}

NAriaStatus app_criar_arquivo(App *app, const char *caminho,
                              unsigned long tamanho)
{
    NAriaNo *no = NULL;
    NAriaStatus status;
    size_t removidos = 0;
    if (app == NULL || caminho == NULL) {
        return N_ARIA_ERRO_ARGUMENTO;
    }
    status = n_aria_criar_arquivo(app->fs, caminho, tamanho, &no);
    if (status != N_ARIA_OK) {
        return status;
    }
    if (inserir_indice(app, no) != 0) {
        n_aria_remover_caminho(app->fs, caminho, 1, &removidos);
        return N_ARIA_ERRO_MEMORIA;
    }
    return N_ARIA_OK;
}

NAriaStatus app_remover_arquivo(App *app, const char *caminho)
{
    NAriaNo *no;
    NAriaStatus status;
    if (app == NULL || caminho == NULL) {
        return N_ARIA_ERRO_ARGUMENTO;
    }
    no = app_resolver(app, caminho);
    if (no == NULL) {
        return N_ARIA_ERRO_NAO_EXISTE;
    }
    if (n_aria_tipo(no) != N_ARIA_ARQUIVO) {
        return N_ARIA_ERRO_TIPO;
    }
    (void)remover_indice_no(app, no);
    status = n_aria_remover_caminho(app->fs, caminho, 0, NULL);
    if (status != N_ARIA_OK) {
        (void)inserir_indice(app, no);
    }
    return status;
}

typedef struct {
    App *app;
    size_t removidos;
    size_t ausentes;
} ContextoIndice;

static void remover_indice_subarvore_cb(NAriaNo *no, void *ctx)
{
    ContextoIndice *contexto = (ContextoIndice *)ctx;
    char caminho[APP_CAMINHO_MAX];
    if (!caminho_do_no(no, caminho, sizeof(caminho))) {
        contexto->ausentes++;
        return;
    }
    if (avl_remover(contexto->app->indice, caminho)) {
        contexto->removidos++;
    } else {
        contexto->ausentes++;
    }
}

static void reindexar_subarvore_cb(NAriaNo *no, void *ctx)
{
    App *app = (App *)ctx;
    (void)inserir_indice(app, no);
}

NAriaStatus app_remover_diretorio(App *app, const char *caminho,
                                  int recursivo, size_t *removidos)
{
    NAriaNo *no;
    NAriaStatus status;
    ContextoIndice contexto;

    if (removidos != NULL) {
        *removidos = 0;
    }
    if (app == NULL || caminho == NULL) {
        return N_ARIA_ERRO_ARGUMENTO;
    }
    no = app_resolver(app, caminho);
    if (no == NULL) {
        return N_ARIA_ERRO_NAO_EXISTE;
    }
    if (n_aria_tipo(no) != N_ARIA_DIRETORIO) {
        return N_ARIA_ERRO_TIPO;
    }
    if (no == n_aria_raiz(app->fs)) {
        return N_ARIA_ERRO_RAIZ;
    }
    if (n_aria_num_filhos(no) > 0 && !recursivo) {
        return N_ARIA_ERRO_NAO_VAZIO;
    }

    contexto.app = app;
    contexto.removidos = 0;
    contexto.ausentes = 0;
    n_aria_dfs(no, remover_indice_subarvore_cb, &contexto);

    status = n_aria_remover_caminho(app->fs, caminho, recursivo, removidos);
    if (status != N_ARIA_OK) {
        /* Restaura o índice, pois a árvore n-ária não foi alterada. */
        n_aria_dfs(no, reindexar_subarvore_cb, app);
    }
    return status;
}

NAriaNo *app_buscar_caminho_tradicional(App *app, const char *caminho,
                                        size_t *comparacoes,
                                        size_t *elementos_analisados)
{
    if (app == NULL || caminho == NULL) {
        return NULL;
    }
    return n_aria_buscar_caminho(app->fs, caminho, comparacoes,
                                 elementos_analisados);
}

NAriaNo *app_buscar_caminho_avl(App *app, const char *caminho,
                                size_t *comparacoes)
{
    void *valor = NULL;
    int achou;
    if (app == NULL || caminho == NULL) {
        return NULL;
    }
    avl_resetar_comparacoes(app->indice);
    achou = avl_buscar(app->indice, caminho, &valor);
    if (comparacoes != NULL) {
        *comparacoes = avl_comparacoes(app->indice);
    }
    return achou ? (NAriaNo *)valor : NULL;
}

typedef struct {
    const char *nome;
    FILE *saida;
    size_t achados;
} ContextoBuscaNome;

static void buscar_nome_cb(NAriaNo *no, void *ctx)
{
    ContextoBuscaNome *contexto = (ContextoBuscaNome *)ctx;
    char caminho[APP_CAMINHO_MAX];
    if (strcmp(n_aria_nome(no), contexto->nome) != 0) {
        return;
    }
    if (!caminho_do_no(no, caminho, sizeof(caminho))) {
        return;
    }
    if (n_aria_tipo(no) == N_ARIA_DIRETORIO) {
        fprintf(contexto->saida, "[dir] %s\n", caminho);
    } else {
        fprintf(contexto->saida, "[arq] %s (%lu bytes)\n", caminho,
                n_aria_tamanho_arquivo(no));
    }
    contexto->achados++;
}

size_t app_buscar_nome(App *app, const char *nome, FILE *saida)
{
    ContextoBuscaNome contexto;
    if (app == NULL || nome == NULL || saida == NULL) {
        return 0;
    }
    contexto.nome = nome;
    contexto.saida = saida;
    contexto.achados = 0;
    n_aria_dfs(n_aria_raiz(app->fs), buscar_nome_cb, &contexto);
    return contexto.achados;
}

size_t app_contar_arquivos(App *app)
{
    size_t arquivos = 0;
    size_t diretorios = 0;
    if (app == NULL) {
        return 0;
    }
    n_aria_contar(n_aria_raiz(app->fs), &arquivos, &diretorios);
    return arquivos;
}

size_t app_contar_diretorios(App *app)
{
    size_t arquivos = 0;
    size_t diretorios = 0;
    if (app == NULL) {
        return 0;
    }
    n_aria_contar(n_aria_raiz(app->fs), &arquivos, &diretorios);
    return diretorios > 0 ? diretorios - 1 : 0; /* exclui a raiz */
}

unsigned long app_tamanho(App *app, const char *caminho)
{
    NAriaNo *no;
    if (app == NULL || caminho == NULL) {
        return 0;
    }
    no = app_resolver(app, caminho);
    return no == NULL ? 0 : n_aria_tamanho_total(no);
}

typedef struct {
    App *app;
    int ok;
    char *erro;
    size_t tamanho_erro;
} ContextoValidacao;

static void validar_indice_cb(NAriaNo *no, void *ctx)
{
    ContextoValidacao *contexto = (ContextoValidacao *)ctx;
    char caminho[APP_CAMINHO_MAX];
    void *valor = NULL;
    if (!contexto->ok) {
        return;
    }
    if (!caminho_do_no(no, caminho, sizeof(caminho))) {
        snprintf(contexto->erro, contexto->tamanho_erro,
                 "caminho longo demais ao validar o índice");
        contexto->ok = 0;
        return;
    }
    if (!avl_buscar(contexto->app->indice, caminho, &valor) ||
        valor != (void *)no) {
        snprintf(contexto->erro, contexto->tamanho_erro,
                 "nó ausente ou incorreto no índice: %s", caminho);
        contexto->ok = 0;
    }
}

int app_validar_indice(App *app, char *erro, size_t tamanho_erro)
{
    ContextoValidacao contexto;
    char msg[128];
    if (erro == NULL || tamanho_erro == 0) {
        erro = msg;
        tamanho_erro = sizeof(msg);
    }
    if (app == NULL) {
        snprintf(erro, tamanho_erro, "aplicação nula");
        return 0;
    }
    if (avl_tamanho(app->indice) != n_aria_quantidade(app->fs)) {
        snprintf(erro, tamanho_erro,
                 "tamanho do índice (%zu) difere da árvore n-ária (%zu)",
                 avl_tamanho(app->indice), n_aria_quantidade(app->fs));
        return 0;
    }
    contexto.app = app;
    contexto.ok = 1;
    contexto.erro = erro;
    contexto.tamanho_erro = tamanho_erro;
    n_aria_dfs(n_aria_raiz(app->fs), validar_indice_cb, &contexto);
    return contexto.ok;
}

const NAria *app_fs(const App *app)
{
    return app == NULL ? NULL : app->fs;
}

const AVL *app_indice(const App *app)
{
    return app == NULL ? NULL : app->indice;
}

/* ------------------------------------------------------------------------- */
/* Impressão e comandos                                                      */
/* ------------------------------------------------------------------------- */

static void imprimir_arvore_rec(NAriaNo *no, FILE *saida, int nivel)
{
    int i;
    NAriaNo *filho;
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
        imprimir_arvore_rec(filho, saida, nivel + 1);
    }
}

static void imprimir_caminho_cb(NAriaNo *no, void *ctx)
{
    FILE *saida = (FILE *)ctx;
    char caminho[APP_CAMINHO_MAX];
    if (!caminho_do_no(no, caminho, sizeof(caminho))) {
        return;
    }
    if (n_aria_tipo(no) == N_ARIA_DIRETORIO) {
        fprintf(saida, "[dir] %s\n", caminho);
    } else {
        fprintf(saida, "[arq] %s (%lu bytes)\n", caminho,
                n_aria_tamanho_arquivo(no));
    }
}

static int comparar_int(const void *a, const void *b)
{
    int x = *(const int *)a;
    int y = *(const int *)b;
    return (x > y) - (x < y);
}

static void visita_int(const void *chave, const void *valor, void *ctx)
{
    (void)valor;
    fprintf((FILE *)ctx, "%d ", *(const int *)chave);
}

static void demonstracao_estruturas(FILE *saida)
{
    int chaves_bst[] = {50, 30, 70, 20, 40, 60, 80};
    int chaves_avl[] = {1, 2, 3, 4, 5, 6, 7};
    int chaves_rb[] = {1, 2, 3, 4, 5, 6, 7};
    int i;
    char erro[256];
    BST *bst;
    AVL *avl;
    RB *rb;
    BTree *bt;

    fprintf(saida, "--- Demonstração das estruturas ---\n");

    bst = bst_criar(comparar_int, NULL, NULL);
    if (bst != NULL) {
        for (i = 0; i < (int)(sizeof(chaves_bst) / sizeof(chaves_bst[0])); i++) {
            (void)bst_inserir(bst, &chaves_bst[i], NULL);
        }
        fprintf(saida, "BST: altura=%zu, nós=%zu, duplicata(40)=%d\n",
                bst_altura(bst), bst_tamanho(bst),
                bst_inserir(bst, &chaves_bst[4], NULL));
        fprintf(saida, "BST em ordem: ");
        bst_em_ordem(bst, visita_int, saida);
        fputc('\n', saida);
        (void)bst_remover(bst, &chaves_bst[3]); /* folha: 20 */
        (void)bst_remover(bst, &chaves_bst[1]); /* um filho: 30 */
        (void)bst_remover(bst, &chaves_bst[0]); /* dois filhos: 50 */
        fprintf(saida, "BST após três remoções: altura=%zu, nós=%zu\n",
                bst_altura(bst), bst_tamanho(bst));
        fprintf(saida, "BST válida: %s\n",
                bst_validar(bst, erro, sizeof(erro)) ? "sim" : erro);
        bst_destruir(bst);
    }

    avl = avl_criar(comparar_int, NULL, NULL);
    if (avl != NULL) {
        for (i = 0; i < (int)(sizeof(chaves_avl) / sizeof(chaves_avl[0])); i++) {
            (void)avl_inserir(avl, &chaves_avl[i], NULL);
        }
        fprintf(saida,
                "AVL: altura=%zu, nós=%zu, rotações(E/D/duplas)=%zu/%zu/%zu\n",
                avl_altura(avl), avl_tamanho(avl),
                avl_rotacoes_esquerda(avl), avl_rotacoes_direita(avl),
                avl_rotacoes_duplas(avl));
        (void)avl_remover(avl, &chaves_avl[3]);
        fprintf(saida, "AVL após remover 4: altura=%zu, válida=%s\n",
                avl_altura(avl),
                avl_validar(avl, erro, sizeof(erro)) ? "sim" : erro);
        avl_destruir(avl);
    }

    rb = rb_criar(comparar_int, NULL, NULL);
    if (rb != NULL) {
        for (i = 0; i < (int)(sizeof(chaves_rb) / sizeof(chaves_rb[0])); i++) {
            (void)rb_inserir(rb, &chaves_rb[i], NULL);
        }
        fprintf(saida, "Rubro-Negra: altura=%zu, nós=%zu, válida=%s\n",
                rb_altura(rb), rb_tamanho(rb),
                rb_validar(rb, erro, sizeof(erro)) ? "sim" : erro);
        (void)rb_remover(rb, &chaves_rb[2]);
        (void)rb_remover(rb, &chaves_rb[5]);
        fprintf(saida,
                "Rubro-Negra após remover 3 e 6: altura=%zu, nós=%zu, válida=%s\n",
                rb_altura(rb), rb_tamanho(rb),
                rb_validar(rb, erro, sizeof(erro)) ? "sim" : erro);
        rb_destruir(rb);
    }

    bt = btree_criar(4);
    if (bt != NULL) {
        for (i = 1; i <= 20; i++) {
            (void)btree_inserir(bt, i);
        }
        fprintf(saida, "Árvore B(4): altura=%zu, nós=%zu, chaves=%zu\n",
                btree_altura(bt), btree_nos(bt), btree_quantidade(bt));
        (void)btree_remover(bt, 5);
        (void)btree_remover(bt, 10);
        (void)btree_remover(bt, 15);
        fprintf(saida,
                "Árvore B(4) após remover 5, 10, 15: altura=%zu, chaves=%zu, válida=%s\n",
                btree_altura(bt), btree_quantidade(bt),
                btree_validar(bt, erro, sizeof(erro)) ? "sim" : erro);
        btree_destruir(bt);
    }
}

static char *pular_espacos(char *texto)
{
    while (*texto != '\0' && isspace((unsigned char)*texto)) {
        texto++;
    }
    return texto;
}

static void remover_fim_espacos(char *texto)
{
    size_t len = strlen(texto);
    while (len > 0 && isspace((unsigned char)texto[len - 1])) {
        texto[--len] = '\0';
    }
}

static char *proximo_token(char **cursor)
{
    char *inicio = pular_espacos(*cursor);
    char *fim;
    if (*inicio == '\0') {
        *cursor = inicio;
        return NULL;
    }
    fim = inicio;
    while (*fim != '\0' && !isspace((unsigned char)*fim)) {
        fim++;
    }
    if (*fim != '\0') {
        *fim = '\0';
        fim++;
    }
    *cursor = fim;
    return inicio;
}

static void imprimir_resultado_criacao(FILE *saida, const char *comando,
                                       const char *caminho, NAriaStatus status)
{
    if (status == N_ARIA_OK) {
        fprintf(saida, "OK: %s %s\n", comando, caminho);
    } else {
        fprintf(saida, "ERRO: %s %s: %s\n", comando, caminho,
                n_aria_strerror(status));
    }
}

static void comando_ls(App *app, const char *caminho, FILE *saida)
{
    NAriaNo *no = app_resolver(app, caminho);
    size_t quantidade;
    if (no == NULL) {
        fprintf(saida, "ERRO: caminho inexistente: %s\n", caminho);
        return;
    }
    if (n_aria_tipo(no) != N_ARIA_DIRETORIO) {
        fprintf(saida, "ERRO: %s não é um diretório\n", caminho);
        return;
    }
    fprintf(saida, "Conteúdo de %s:\n", caminho);
    quantidade = n_aria_listar(no, saida);
    if (quantidade == 0) {
        fprintf(saida, "(vazio)\n");
    }
}

static void comando_info(App *app, const char *caminho, FILE *saida)
{
    NAriaNo *no = app_resolver(app, caminho);
    NAriaNo *pai;
    char caminho_pai[APP_CAMINHO_MAX];
    if (no == NULL) {
        fprintf(saida, "ERRO: caminho inexistente: %s\n", caminho);
        return;
    }
    fprintf(saida, "Informações de %s:\n", caminho);
    fprintf(saida, "  id: %lu\n", n_aria_id(no));
    fprintf(saida, "  nome: %s\n", n_aria_nome(no));
    fprintf(saida, "  tipo: %s\n",
            n_aria_tipo(no) == N_ARIA_DIRETORIO ? "diretório" : "arquivo");
    fprintf(saida, "  tamanho total: %lu bytes\n",
            n_aria_tamanho_total(no));
    fprintf(saida, "  altura da subárvore: %zu\n", n_aria_altura(no));
    pai = n_aria_pai(no);
    if (pai == NULL) {
        fprintf(saida, "  pai: (raiz)\n");
    } else if (caminho_do_no(pai, caminho_pai, sizeof(caminho_pai))) {
        fprintf(saida, "  pai: %s\n", caminho_pai);
    }
    if (n_aria_tipo(no) == N_ARIA_DIRETORIO) {
        fprintf(saida, "  filhos diretos: %zu\n", n_aria_num_filhos(no));
    }
}

static void comando_path(App *app, const char *caminho, FILE *saida)
{
    size_t comp_trad = 0;
    size_t elem_trad = 0;
    size_t comp_avl = 0;
    NAriaNo *trad;
    NAriaNo *avl;
    if (caminho == NULL || caminho[0] == '\0') {
        fprintf(saida, "ERRO: uso: path <caminho>\n");
        return;
    }
    trad = app_buscar_caminho_tradicional(app, caminho, &comp_trad,
                                          &elem_trad);
    avl = app_buscar_caminho_avl(app, caminho, &comp_avl);
    fprintf(saida, "Busca por caminho: %s\n", caminho);
    if (trad != NULL) {
        fprintf(saida, "  tradicional: encontrado (%zu comparações, %zu elementos analisados)\n",
                comp_trad, elem_trad);
    } else {
        fprintf(saida, "  tradicional: não encontrado (%zu comparações, %zu elementos analisados)\n",
                comp_trad, elem_trad);
    }
    if (avl != NULL) {
        fprintf(saida, "  AVL: encontrado (%zu comparações)\n", comp_avl);
    } else {
        fprintf(saida, "  AVL: não encontrado (%zu comparações)\n", comp_avl);
    }
    if (trad != avl) {
        fprintf(saida, "  AVISO: estruturas divergentes!\n");
    }
}

static void comando_convert(App *app, FILE *saida)
{
    NAriaNo *raiz = n_aria_raiz(app->fs);
    ConversorNo *convertida;
    char erro[256];
    fprintf(saida, "Árvore n-ária original:\n");
    conversor_imprimir_n_aria(raiz, saida);
    convertida = conversor_de_n_aria(raiz);
    if (convertida == NULL) {
        fprintf(saida, "ERRO: falha ao converter a árvore\n");
        return;
    }
    fprintf(saida, "Representação filho-esquerdo/irmão-direito:\n");
    conversor_imprimir(convertida, saida);
    if (conversor_validar_equivalencia(raiz, erro, sizeof(erro))) {
        fprintf(saida, "Equivalência dos percursos: VALIDADA\n");
    } else {
        fprintf(saida, "Equivalência dos percursos: FALHOU (%s)\n", erro);
    }
    conversor_destruir(convertida);
}

int app_processar_comando(App *app, const char *linha, FILE *saida)
{
    char copia[APP_LINHA_MAX];
    char *cursor;
    char *comando;
    char *resto;

    if (app == NULL || linha == NULL || saida == NULL) {
        return -1;
    }
    if (strlen(linha) >= sizeof(copia)) {
        fprintf(saida, "ERRO: linha longa demais\n");
        return 1;
    }
    memcpy(copia, linha, strlen(linha) + 1);
    remover_fim_espacos(copia);
    cursor = pular_espacos(copia);
    if (*cursor == '\0' || *cursor == '#') {
        return 1;
    }
    comando = cursor;
    while (*cursor != '\0' && !isspace((unsigned char)*cursor)) {
        cursor++;
    }
    if (*cursor != '\0') {
        *cursor = '\0';
        cursor++;
    }
    resto = pular_espacos(cursor);

    if (strcmp(comando, "quit") == 0 || strcmp(comando, "exit") == 0) {
        return 0;
    }
    if (strcmp(comando, "help") == 0) {
        fprintf(saida,
                "Comandos: mkdir <caminho> | touch <caminho> <bytes> | ls <caminho> |\n"
                "find <nome> | path <caminho> | rm <arquivo> | rmdir <diretório> |\n"
                "rm -r <diretório> | size <caminho> | tree | count | info <caminho> |\n"
                "dfs [caminho] | bfs [caminho] | convert | demo | help | quit\n");
        return 1;
    }
    if (strcmp(comando, "mkdir") == 0) {
        if (*resto == '\0') {
            fprintf(saida, "ERRO: uso: mkdir <caminho>\n");
            return 1;
        }
        imprimir_resultado_criacao(saida, "mkdir", resto,
                                   app_criar_diretorio(app, resto));
        return 1;
    }
    if (strcmp(comando, "touch") == 0) {
        char *caminho;
        char *token_tamanho;
        char *fim = NULL;
        unsigned long tamanho;
        if (*resto == '\0') {
            fprintf(saida, "ERRO: uso: touch <caminho> <bytes>\n");
            return 1;
        }
        caminho = proximo_token(&resto);
        token_tamanho = proximo_token(&resto);
        if (caminho == NULL || token_tamanho == NULL) {
            fprintf(saida, "ERRO: uso: touch <caminho> <bytes>\n");
            return 1;
        }
        errno = 0;
        tamanho = strtoul(token_tamanho, &fim, 10);
        if (errno != 0 || fim == token_tamanho || *fim != '\0') {
            fprintf(saida, "ERRO: tamanho inválido: %s\n", token_tamanho);
            return 1;
        }
        imprimir_resultado_criacao(saida, "touch", caminho,
                                   app_criar_arquivo(app, caminho, tamanho));
        return 1;
    }
    if (strcmp(comando, "ls") == 0) {
        if (*resto == '\0') {
            fprintf(saida, "ERRO: uso: ls <caminho>\n");
            return 1;
        }
        comando_ls(app, resto, saida);
        return 1;
    }
    if (strcmp(comando, "find") == 0) {
        size_t achados;
        if (*resto == '\0') {
            fprintf(saida, "ERRO: uso: find <nome>\n");
            return 1;
        }
        fprintf(saida, "Busca por nome '%s':\n", resto);
        achados = app_buscar_nome(app, resto, saida);
        if (achados == 0) {
            fprintf(saida, "(nenhum resultado)\n");
        } else {
            fprintf(saida, "Total: %zu resultado(s)\n", achados);
        }
        return 1;
    }
    if (strcmp(comando, "path") == 0) {
        comando_path(app, resto, saida);
        return 1;
    }
    if (strcmp(comando, "rm") == 0) {
        int recursivo = 0;
        char *primeiro;
        char *caminho;
        if (*resto == '\0') {
            fprintf(saida, "ERRO: uso: rm <arquivo> | rm -r <diretório>\n");
            return 1;
        }
        primeiro = proximo_token(&resto);
        if (primeiro != NULL && strcmp(primeiro, "-r") == 0) {
            recursivo = 1;
            caminho = proximo_token(&resto);
        } else {
            caminho = primeiro;
        }
        if (caminho == NULL) {
            fprintf(saida, "ERRO: uso: rm <arquivo> | rm -r <diretório>\n");
            return 1;
        }
        if (recursivo) {
            size_t removidos = 0;
            NAriaStatus status = app_remover_diretorio(app, caminho, 1,
                                                       &removidos);
            if (status == N_ARIA_OK) {
                fprintf(saida, "OK: rm -r %s (%zu nó(s) removido(s))\n",
                        caminho, removidos);
            } else {
                fprintf(saida, "ERRO: rm -r %s: %s\n", caminho,
                        n_aria_strerror(status));
            }
        } else {
            NAriaStatus status = app_remover_arquivo(app, caminho);
            if (status == N_ARIA_OK) {
                fprintf(saida, "OK: rm %s\n", caminho);
            } else {
                fprintf(saida, "ERRO: rm %s: %s\n", caminho,
                        n_aria_strerror(status));
            }
        }
        return 1;
    }
    if (strcmp(comando, "rmdir") == 0) {
        size_t removidos = 0;
        NAriaStatus status;
        if (*resto == '\0') {
            fprintf(saida, "ERRO: uso: rmdir <diretório>\n");
            return 1;
        }
        status = app_remover_diretorio(app, resto, 0, &removidos);
        if (status == N_ARIA_OK) {
            fprintf(saida, "OK: rmdir %s\n", resto);
        } else {
            fprintf(saida, "ERRO: rmdir %s: %s\n", resto,
                    n_aria_strerror(status));
        }
        return 1;
    }
    if (strcmp(comando, "size") == 0) {
        NAriaNo *no;
        if (*resto == '\0') {
            fprintf(saida, "ERRO: uso: size <caminho>\n");
            return 1;
        }
        no = app_resolver(app, resto);
        if (no == NULL) {
            fprintf(saida, "ERRO: caminho inexistente: %s\n", resto);
            return 1;
        }
        fprintf(saida, "Tamanho de %s: %lu bytes\n", resto,
                n_aria_tamanho_total(no));
        return 1;
    }
    if (strcmp(comando, "tree") == 0) {
        fprintf(saida, "Árvore de diretórios:\n");
        imprimir_arvore_rec(n_aria_raiz(app->fs), saida, 0);
        return 1;
    }
    if (strcmp(comando, "count") == 0) {
        fprintf(saida, "Arquivos: %zu\n", app_contar_arquivos(app));
        fprintf(saida, "Diretórios (sem a raiz): %zu\n",
                app_contar_diretorios(app));
        return 1;
    }
    if (strcmp(comando, "info") == 0) {
        if (*resto == '\0') {
            fprintf(saida, "ERRO: uso: info <caminho>\n");
            return 1;
        }
        comando_info(app, resto, saida);
        return 1;
    }
    if (strcmp(comando, "dfs") == 0 || strcmp(comando, "bfs") == 0) {
        NAriaNo *no;
        const char *caminho = (*resto == '\0') ? "/" : resto;
        no = app_resolver(app, caminho);
        if (no == NULL) {
            fprintf(saida, "ERRO: caminho inexistente: %s\n", caminho);
            return 1;
        }
        fprintf(saida, "%s de %s:\n",
                strcmp(comando, "dfs") == 0 ? "DFS (pré-ordem)" : "BFS",
                caminho);
        if (strcmp(comando, "dfs") == 0) {
            n_aria_dfs(no, imprimir_caminho_cb, saida);
        } else {
            n_aria_bfs(no, imprimir_caminho_cb, saida);
        }
        return 1;
    }
    if (strcmp(comando, "convert") == 0) {
        comando_convert(app, saida);
        return 1;
    }
    if (strcmp(comando, "demo") == 0) {
        demonstracao_estruturas(saida);
        return 1;
    }

    fprintf(saida, "ERRO: comando desconhecido: %s (use help)\n", comando);
    return 1;
}

int app_executar_script(App *app, const char *caminho_arquivo, FILE *saida)
{
    FILE *arquivo;
    char linha[APP_LINHA_MAX];
    if (app == NULL || caminho_arquivo == NULL || saida == NULL) {
        return -1;
    }
    arquivo = fopen(caminho_arquivo, "r");
    if (arquivo == NULL) {
        return -1;
    }
    while (fgets(linha, sizeof(linha), arquivo) != NULL) {
        size_t len = strlen(linha);
        if (len > 0 && linha[len - 1] != '\n') {
            int c;
            while ((c = fgetc(arquivo)) != '\n' && c != EOF) {
                /* descarta o restante da linha */
            }
        }
        if (app_processar_comando(app, linha, saida) == 0) {
            break;
        }
    }
    fclose(arquivo);
    return 0;
}

/* ------------------------------------------------------------------------- */
/* Menu interativo                                                           */
/* ------------------------------------------------------------------------- */

static int ler_linha(char *buffer, size_t tamanho)
{
    if (fgets(buffer, (int)tamanho, stdin) == NULL) {
        return 0;
    }
    {
        size_t len = strlen(buffer);
        if (len > 0 && buffer[len - 1] != '\n') {
            int c;
            while ((c = getchar()) != '\n' && c != EOF) {
                /* descarta o restante */
            }
        }
    }
    remover_fim_espacos(buffer);
    return 1;
}

static void exibir_menu(void)
{
    printf("\n=== Gerenciador de Arquivos (Árvore N-ária + índice AVL) ===\n"
           " 1. Criar diretório\n"
           " 2. Criar arquivo\n"
           " 3. Listar conteúdo de diretório\n"
           " 4. Buscar por nome\n"
           " 5. Buscar por caminho (tradicional e AVL)\n"
           " 6. Remover arquivo\n"
           " 7. Remover diretório vazio\n"
           " 8. Remover diretório recursivamente\n"
           " 9. Calcular tamanho de diretório\n"
           "10. Exibir árvore completa\n"
           "11. Mostrar quantidade de arquivos e diretórios\n"
           "12. Mostrar informações de um diretório\n"
           "13. Demonstrar percursos DFS e BFS\n"
           "14. Demonstrar conversão n-ária para binária\n"
           "15. Demonstrar operações das estruturas\n"
           " 0. Sair\n");
}

void app_menu(void)
{
    App *app = app_criar();
    if (app == NULL) {
        fprintf(stderr, "Erro: não foi possível inicializar a aplicação.\n");
        return;
    }
    printf("Aplicação inicializada com a raiz \"/\".\n");
    while (1) {
        char opcao[32];
        char argumento[APP_CAMINHO_MAX];
        char comando[APP_LINHA_MAX * 2];
        int numero;

        exibir_menu();
        printf("Opção: ");
        fflush(stdout);
        if (!ler_linha(opcao, sizeof(opcao))) {
            break;
        }
        if (opcao[0] == '\0') {
            continue;
        }
        numero = atoi(opcao);
        if (numero == 0) {
            break;
        }
        switch (numero) {
        case 1:
        case 3:
        case 5:
        case 6:
        case 7:
        case 8:
        case 9:
        case 12:
            printf("Caminho: ");
            fflush(stdout);
            if (!ler_linha(argumento, sizeof(argumento))) {
                goto fim;
            }
            if (numero == 1) {
                snprintf(comando, sizeof(comando), "mkdir %s", argumento);
            } else if (numero == 3) {
                snprintf(comando, sizeof(comando), "ls %s", argumento);
            } else if (numero == 5) {
                snprintf(comando, sizeof(comando), "path %s", argumento);
            } else if (numero == 6) {
                snprintf(comando, sizeof(comando), "rm %s", argumento);
            } else if (numero == 7) {
                snprintf(comando, sizeof(comando), "rmdir %s", argumento);
            } else if (numero == 8) {
                snprintf(comando, sizeof(comando), "rm -r %s", argumento);
            } else if (numero == 9) {
                snprintf(comando, sizeof(comando), "size %s", argumento);
            } else {
                snprintf(comando, sizeof(comando), "info %s", argumento);
            }
            (void)app_processar_comando(app, comando, stdout);
            break;
        case 2: {
            unsigned long tamanho;
            char *fim = NULL;
            printf("Caminho: ");
            fflush(stdout);
            if (!ler_linha(argumento, sizeof(argumento))) {
                goto fim;
            }
            printf("Tamanho em bytes: ");
            fflush(stdout);
            if (!ler_linha(opcao, sizeof(opcao))) {
                goto fim;
            }
            errno = 0;
            tamanho = strtoul(opcao, &fim, 10);
            if (errno != 0 || fim == opcao || *fim != '\0') {
                printf("ERRO: tamanho inválido\n");
                break;
            }
            snprintf(comando, sizeof(comando), "touch %s %lu", argumento,
                     tamanho);
            (void)app_processar_comando(app, comando, stdout);
            break;
        }
        case 4:
            printf("Nome: ");
            fflush(stdout);
            if (!ler_linha(argumento, sizeof(argumento))) {
                goto fim;
            }
            snprintf(comando, sizeof(comando), "find %s", argumento);
            (void)app_processar_comando(app, comando, stdout);
            break;
        case 10:
            (void)app_processar_comando(app, "tree", stdout);
            break;
        case 11:
            (void)app_processar_comando(app, "count", stdout);
            break;
        case 13:
            (void)app_processar_comando(app, "dfs", stdout);
            (void)app_processar_comando(app, "bfs", stdout);
            break;
        case 14:
            (void)app_processar_comando(app, "convert", stdout);
            break;
        case 15:
            (void)app_processar_comando(app, "demo", stdout);
            break;
        default:
            printf("Opção inválida.\n");
            break;
        }
    }
fim:
    app_destruir(app);
    printf("Aplicação encerrada.\n");
}
