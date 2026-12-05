/*
 * test_runner.c - Testes automatizados das estruturas e da aplicação.
 *
 * Uso: ./build/test_runner [diretório_de_testes]
 * O diretório padrão é "tests".
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../src/app.h"
#include "../src/avl.h"
#include "../src/binaria.h"
#include "../src/btree.h"
#include "../src/bst.h"
#include "../src/conversor.h"
#include "../src/n_aria.h"
#include "../src/rb.h"

static int total_testes = 0;
static int total_falhas = 0;

static void verificar(int condicao, const char *descricao)
{
    total_testes++;
    if (condicao) {
        printf("  [OK]   %s\n", descricao);
    } else {
        total_falhas++;
        printf("  [FALHA] %s\n", descricao);
    }
}

#define CHECK(cond) verificar((cond) != 0, #cond)
#define CHECK_MSG(cond, msg) verificar((cond) != 0, msg)

static int comparar_int(const void *a, const void *b)
{
    int x = *(const int *)a;
    int y = *(const int *)b;
    return (x > y) - (x < y);
}

typedef struct {
    int dados[512];
    size_t quantidade;
} VetorInt;

static void coletar_int(const void *dado, void *ctx)
{
    VetorInt *vetor = (VetorInt *)ctx;
    if (vetor->quantidade < sizeof(vetor->dados) / sizeof(vetor->dados[0])) {
        vetor->dados[vetor->quantidade++] = *(const int *)dado;
    }
}

static void coletar_int_bst(const void *chave, const void *valor, void *ctx)
{
    (void)valor;
    coletar_int(chave, ctx);
}

static void coletar_long_em_int(long chave, void *ctx)
{
    int valor = (int)chave;
    coletar_int(&valor, ctx);
}

static int vetores_iguais(const VetorInt *a, const VetorInt *b)
{
    size_t i;
    if (a->quantidade != b->quantidade) {
        return 0;
    }
    for (i = 0; i < a->quantidade; i++) {
        if (a->dados[i] != b->dados[i]) {
            return 0;
        }
    }
    return 1;
}

static void imprimir_int(const void *chave, FILE *saida)
{
    fprintf(saida, "%d\n", *(const int *)chave);
}

static void imprimir_int_rb(const void *chave, FILE *saida)
{
    imprimir_int(chave, saida);
}

/* ------------------------------------------------------------------------- */
/* Árvore binária genérica                                                   */
/* ------------------------------------------------------------------------- */

static void testar_binaria(void)
{
    int valores[] = {1, 2, 3, 4, 5, 6, 7};
    Binaria *arvore;
    VetorInt rec;
    VetorInt iter;
    VetorInt esperado;
    FILE *saida;

    printf("\n[Binária genérica]\n");
    arvore = binaria_criar(comparar_int, NULL);
    CHECK(arvore != NULL);
    if (arvore == NULL) {
        return;
    }
    CHECK(binaria_tamanho(arvore) == 0);
    CHECK(binaria_altura(arvore) == 0);
    CHECK(binaria_buscar(arvore, &valores[0]) == NULL);

    for (size_t i = 0; i < sizeof(valores) / sizeof(valores[0]); i++) {
        CHECK(binaria_inserir(arvore, &valores[i]) == 1);
    }
    CHECK(binaria_tamanho(arvore) == 7);
    CHECK(binaria_altura(arvore) == 3);
    CHECK(binaria_buscar(arvore, &valores[3]) != NULL);
    CHECK(binaria_buscar(arvore, &valores[0]) != NULL);
    {
        int ausente = 99;
        CHECK(binaria_buscar(arvore, &ausente) == NULL);
    }
    CHECK(binaria_obter(arvore, 0) == &valores[0]);
    CHECK(binaria_obter(arvore, 6) == &valores[6]);
    CHECK(binaria_obter(arvore, 7) == NULL);

    memset(&rec, 0, sizeof(rec));
    memset(&iter, 0, sizeof(iter));
    memset(&esperado, 0, sizeof(esperado));
    esperado.dados[0] = 1; esperado.dados[1] = 2; esperado.dados[2] = 4;
    esperado.dados[3] = 5; esperado.dados[4] = 3; esperado.dados[5] = 6;
    esperado.dados[6] = 7; esperado.quantidade = 7;
    binaria_pre_ordem_rec(arvore, coletar_int, &rec);
    binaria_pre_ordem_iter(arvore, coletar_int, &iter);
    CHECK(vetores_iguais(&rec, &esperado));
    CHECK(vetores_iguais(&rec, &iter));

    memset(&rec, 0, sizeof(rec));
    memset(&iter, 0, sizeof(iter));
    esperado.dados[0] = 4; esperado.dados[1] = 2; esperado.dados[2] = 5;
    esperado.dados[3] = 1; esperado.dados[4] = 6; esperado.dados[5] = 3;
    esperado.dados[6] = 7;
    binaria_em_ordem_rec(arvore, coletar_int, &rec);
    binaria_em_ordem_iter(arvore, coletar_int, &iter);
    CHECK(vetores_iguais(&rec, &esperado));
    CHECK(vetores_iguais(&rec, &iter));

    memset(&rec, 0, sizeof(rec));
    memset(&iter, 0, sizeof(iter));
    esperado.dados[0] = 4; esperado.dados[1] = 5; esperado.dados[2] = 2;
    esperado.dados[3] = 6; esperado.dados[4] = 7; esperado.dados[5] = 3;
    esperado.dados[6] = 1;
    binaria_pos_ordem_rec(arvore, coletar_int, &rec);
    binaria_pos_ordem_iter(arvore, coletar_int, &iter);
    CHECK(vetores_iguais(&rec, &esperado));
    CHECK(vetores_iguais(&rec, &iter));

    memset(&rec, 0, sizeof(rec));
    esperado.dados[0] = 1; esperado.dados[1] = 2; esperado.dados[2] = 3;
    esperado.dados[3] = 4; esperado.dados[4] = 5; esperado.dados[5] = 6;
    esperado.dados[6] = 7;
    binaria_nivel(arvore, coletar_int, &rec);
    CHECK(vetores_iguais(&rec, &esperado));

    saida = tmpfile();
    CHECK(saida != NULL);
    if (saida != NULL) {
        binaria_imprimir(arvore, saida, imprimir_int);
        CHECK(ftell(saida) > 0);
        fclose(saida);
    }

    CHECK(binaria_remover(arvore, &valores[3]) == 1); /* nó 4 (folha) */
    CHECK(binaria_tamanho(arvore) == 6);
    CHECK(binaria_buscar(arvore, &valores[3]) == NULL);
    CHECK(binaria_remover(arvore, &valores[0]) == 1); /* raiz */
    CHECK(binaria_tamanho(arvore) == 5);
    CHECK(binaria_remover(arvore, &valores[0]) == 0);
    binaria_destruir(arvore);

    arvore = binaria_criar(comparar_int, NULL);
    CHECK(arvore != NULL);
    if (arvore != NULL) {
        memset(&rec, 0, sizeof(rec));
        binaria_pre_ordem_rec(arvore, coletar_int, &rec);
        CHECK(rec.quantidade == 0);
        CHECK(binaria_altura(arvore) == 0);
        binaria_destruir(arvore);
    }
}

/* ------------------------------------------------------------------------- */
/* BST                                                                       */
/* ------------------------------------------------------------------------- */

static void testar_bst(void)
{
    int chaves[] = {50, 30, 70, 20, 40, 60, 80};
    BST *arvore;
    char erro[256];
    void *valor = NULL;
    void *chave = NULL;
    int busca = 40;

    printf("\n[BST]\n");
    arvore = bst_criar(comparar_int, NULL, NULL);
    CHECK(arvore != NULL);
    if (arvore == NULL) {
        return;
    }
    for (size_t i = 0; i < sizeof(chaves) / sizeof(chaves[0]); i++) {
        CHECK(bst_inserir(arvore, &chaves[i], NULL) == 1);
    }
    CHECK(bst_tamanho(arvore) == 7);
    CHECK(bst_altura(arvore) == 3);
    CHECK(bst_inserir(arvore, &busca, NULL) == 0); /* duplicata */
    CHECK(bst_tamanho(arvore) == 7);
    CHECK(bst_buscar(arvore, &busca, &valor) == 1);
    busca = 99;
    CHECK(bst_buscar(arvore, &busca, &valor) == 0);
    CHECK(bst_minimo(arvore, &chave, NULL) == 1 && *(int *)chave == 20);
    CHECK(bst_maximo(arvore, &chave, NULL) == 1 && *(int *)chave == 80);
    busca = 50;
    CHECK(bst_sucessor(arvore, &busca, &chave, NULL) == 1 && *(int *)chave == 60);
    CHECK(bst_predecessor(arvore, &busca, &chave, NULL) == 1 && *(int *)chave == 40);
    busca = 80;
    CHECK(bst_sucessor(arvore, &busca, &chave, NULL) == 0);
    CHECK(bst_validar(arvore, erro, sizeof(erro)) == 1);

    CHECK(bst_remover(arvore, &chaves[3]) == 1); /* folha: 20 */
    CHECK(bst_tamanho(arvore) == 6);
    CHECK(bst_buscar(arvore, &chaves[3], NULL) == 0);
    CHECK(bst_validar(arvore, erro, sizeof(erro)) == 1);

    CHECK(bst_remover(arvore, &chaves[1]) == 1); /* um filho: 30 */
    CHECK(bst_tamanho(arvore) == 5);
    CHECK(bst_buscar(arvore, &chaves[1], NULL) == 0);
    CHECK(bst_buscar(arvore, &chaves[4], NULL) == 1);
    CHECK(bst_validar(arvore, erro, sizeof(erro)) == 1);

    CHECK(bst_remover(arvore, &chaves[0]) == 1); /* dois filhos: 50 */
    CHECK(bst_tamanho(arvore) == 4);
    CHECK(bst_buscar(arvore, &chaves[0], NULL) == 0);
    CHECK(bst_validar(arvore, erro, sizeof(erro)) == 1);
    CHECK(bst_minimo(arvore, &chave, NULL) == 1 && *(int *)chave == 40);
    busca = 12345;
    CHECK(bst_remover(arvore, &busca) == 0);

    {
        VetorInt vetor;
        memset(&vetor, 0, sizeof(vetor));
        bst_em_ordem(arvore, coletar_int_bst, &vetor);
        CHECK(vetor.quantidade == 4);
        CHECK(vetor.dados[0] == 40 && vetor.dados[1] == 60 &&
              vetor.dados[2] == 70 && vetor.dados[3] == 80);
    }
    CHECK(bst_comparacoes(arvore) > 0);
    bst_resetar_comparacoes(arvore);
    CHECK(bst_comparacoes(arvore) == 0);
    {
        FILE *saida = tmpfile();
        if (saida != NULL) {
            bst_imprimir(arvore, saida, imprimir_int);
            CHECK(ftell(saida) > 0);
            fclose(saida);
        }
    }
    bst_destruir(arvore);

    arvore = bst_criar(comparar_int, NULL, NULL);
    CHECK(arvore != NULL);
    if (arvore != NULL) {
        CHECK(bst_minimo(arvore, NULL, NULL) == 0);
        CHECK(bst_maximo(arvore, NULL, NULL) == 0);
        CHECK(bst_validar(arvore, erro, sizeof(erro)) == 1);
        bst_destruir(arvore);
    }
}

/* ------------------------------------------------------------------------- */
/* AVL                                                                       */
/* ------------------------------------------------------------------------- */

static void testar_avl(void)
{
    int ll[] = {30, 20, 10};
    int rr[] = {10, 20, 30};
    int lr[] = {30, 10, 20};
    int rl[] = {10, 30, 20};
    AVL *arvore;
    char erro[256];
    void *chave = NULL;
    int i;

    printf("\n[AVL]\n");
    arvore = avl_criar(comparar_int, NULL, NULL);
    CHECK(arvore != NULL);
    if (arvore == NULL) {
        return;
    }
    for (i = 0; i < 3; i++) CHECK(avl_inserir(arvore, &ll[i], NULL) == 1);
    CHECK(avl_rotacoes_direita(arvore) == 1);
    CHECK(avl_altura(arvore) == 2);
    CHECK(avl_validar(arvore, erro, sizeof(erro)) == 1);
    avl_destruir(arvore);

    arvore = avl_criar(comparar_int, NULL, NULL);
    for (i = 0; i < 3; i++) CHECK(avl_inserir(arvore, &rr[i], NULL) == 1);
    CHECK(avl_rotacoes_esquerda(arvore) == 1);
    CHECK(avl_validar(arvore, erro, sizeof(erro)) == 1);
    avl_destruir(arvore);

    arvore = avl_criar(comparar_int, NULL, NULL);
    for (i = 0; i < 3; i++) CHECK(avl_inserir(arvore, &lr[i], NULL) == 1);
    CHECK(avl_rotacoes_duplas(arvore) == 1);
    CHECK(avl_validar(arvore, erro, sizeof(erro)) == 1);
    avl_destruir(arvore);

    arvore = avl_criar(comparar_int, NULL, NULL);
    for (i = 0; i < 3; i++) CHECK(avl_inserir(arvore, &rl[i], NULL) == 1);
    CHECK(avl_rotacoes_duplas(arvore) == 1);
    CHECK(avl_validar(arvore, erro, sizeof(erro)) == 1);
    avl_destruir(arvore);

    arvore = avl_criar(comparar_int, free, NULL);
    CHECK(arvore != NULL);
    if (arvore == NULL) {
        return;
    }
    for (i = 1; i <= 100; i++) {
        int *k = (int *)malloc(sizeof(*k));
        CHECK(k != NULL);
        if (k == NULL) break;
        *k = i;
        CHECK(avl_inserir(arvore, k, NULL) == 1);
    }
    CHECK(avl_tamanho(arvore) == 100);
    CHECK(avl_validar(arvore, erro, sizeof(erro)) == 1);
    CHECK(avl_altura(arvore) <= 8);
    CHECK(avl_minimo(arvore, &chave, NULL) == 1 && *(int *)chave == 1);
    CHECK(avl_maximo(arvore, &chave, NULL) == 1 && *(int *)chave == 100);
    CHECK(avl_buscar(arvore, &(int){50}, NULL) == 1);
    CHECK(avl_inserir(arvore, &(int){50}, NULL) == 0);
    for (i = 2; i <= 100; i += 2) {
        CHECK(avl_remover(arvore, &i) == 1);
    }
    CHECK(avl_tamanho(arvore) == 50);
    CHECK(avl_validar(arvore, erro, sizeof(erro)) == 1);
    CHECK(avl_buscar(arvore, &(int){2}, NULL) == 0);
    CHECK(avl_buscar(arvore, &(int){99}, NULL) == 1);
    for (i = 1; i <= 100; i += 2) {
        CHECK(avl_remover(arvore, &i) == 1);
    }
    CHECK(avl_tamanho(arvore) == 0);
    CHECK(avl_altura(arvore) == 0);
    CHECK(avl_validar(arvore, erro, sizeof(erro)) == 1);
    CHECK(avl_remover(arvore, &(int){1}) == 0);
    CHECK(avl_comparacoes(arvore) > 0);
    avl_resetar_comparacoes(arvore);
    CHECK(avl_comparacoes(arvore) == 0);
    avl_destruir(arvore);
}

/* ------------------------------------------------------------------------- */
/* Rubro-Negra                                                               */
/* ------------------------------------------------------------------------- */

static void testar_rb(void)
{
    RB *arvore;
    char erro[256];
    void *chave = NULL;
    int *chaves;
    int i;

    printf("\n[Rubro-Negra]\n");
    arvore = rb_criar(comparar_int, NULL, NULL);
    CHECK(arvore != NULL);
    if (arvore == NULL) {
        return;
    }
    chaves = (int *)malloc(500 * sizeof(*chaves));
    CHECK(chaves != NULL);
    if (chaves == NULL) {
        rb_destruir(arvore);
        return;
    }
    for (i = 0; i < 500; i++) {
        chaves[i] = i + 1;
        CHECK(rb_inserir(arvore, &chaves[i], NULL) == 1);
        if ((i + 1) % 50 == 0) {
            CHECK_MSG(rb_validar(arvore, erro, sizeof(erro)),
                      "propriedades rubro-negras após inserções");
        }
    }
    CHECK(rb_tamanho(arvore) == 500);
    CHECK(rb_altura(arvore) <= 18);
    CHECK(rb_minimo(arvore, &chave, NULL) == 1 && *(int *)chave == 1);
    CHECK(rb_maximo(arvore, &chave, NULL) == 1 && *(int *)chave == 500);
    CHECK(rb_buscar(arvore, &chaves[249], NULL) == 1);
    CHECK(rb_inserir(arvore, &chaves[249], NULL) == 0);
    for (i = 0; i < 500; i += 3) {
        CHECK(rb_remover(arvore, &chaves[i]) == 1);
        if ((i / 3) % 25 == 0) {
            CHECK_MSG(rb_validar(arvore, erro, sizeof(erro)),
                      "propriedades rubro-negras após remoções");
        }
    }
    CHECK_MSG(rb_validar(arvore, erro, sizeof(erro)),
              "propriedades após bloco de remoções");
    for (i = 0; i < 500; i++) {
        if (i % 3 != 0) {
            CHECK(rb_remover(arvore, &chaves[i]) == 1);
        }
    }
    CHECK(rb_tamanho(arvore) == 0);
    CHECK(rb_altura(arvore) == 0);
    CHECK(rb_validar(arvore, erro, sizeof(erro)) == 1);
    CHECK(rb_remover(arvore, &chaves[0]) == 0);
    CHECK(rb_comparacoes(arvore) > 0);
    rb_resetar_comparacoes(arvore);
    CHECK(rb_comparacoes(arvore) == 0);
    {
        FILE *saida = tmpfile();
        if (saida != NULL) {
            rb_imprimir(arvore, saida, imprimir_int_rb);
            fclose(saida);
        }
    }
    free(chaves);
    rb_destruir(arvore);
}

/* ------------------------------------------------------------------------- */
/* Árvore B                                                                  */
/* ------------------------------------------------------------------------- */

static void testar_btree(void)
{
    int ordens[] = {4, 8, 16};
    char erro[256];

    printf("\n[Árvore B]\n");
    CHECK(btree_criar(3) == NULL);
    CHECK(btree_criar(5) == NULL);

    for (size_t o = 0; o < sizeof(ordens) / sizeof(ordens[0]); o++) {
        BTree *arvore = btree_criar(ordens[o]);
        CHECK(arvore != NULL);
        if (arvore == NULL) {
            continue;
        }
        CHECK(btree_altura(arvore) == 0);
        CHECK(btree_validar(arvore, erro, sizeof(erro)) == 1);
        for (int i = 1; i <= 500; i++) {
            CHECK(btree_inserir(arvore, i) == 1);
        }
        CHECK(btree_quantidade(arvore) == 500);
        CHECK(btree_inserir(arvore, 250) == 0);
        CHECK(btree_quantidade(arvore) == 500);
        CHECK(btree_validar(arvore, erro, sizeof(erro)) == 1);
        CHECK(btree_nos(arvore) > 1);
        CHECK(btree_altura(arvore) >= 2);
        CHECK(btree_buscar(arvore, 1) == 1);
        CHECK(btree_buscar(arvore, 500) == 1);
        CHECK(btree_buscar(arvore, 501) == 0);
        btree_resetar_visitados(arvore);
        CHECK(btree_buscar(arvore, 250) == 1);
        CHECK(btree_visitados(arvore) > 0);

        for (int i = 1; i <= 250; i++) {
            CHECK(btree_remover(arvore, i) == 1);
            if (i % 25 == 0) {
                CHECK_MSG(btree_validar(arvore, erro, sizeof(erro)),
                          "invariantes da Árvore B após remoções");
            }
        }
        CHECK(btree_quantidade(arvore) == 250);
        CHECK(btree_validar(arvore, erro, sizeof(erro)) == 1);
        CHECK(btree_buscar(arvore, 1) == 0);
        CHECK(btree_buscar(arvore, 500) == 1);
        for (int i = 251; i <= 500; i++) {
            CHECK(btree_remover(arvore, i) == 1);
        }
        CHECK(btree_quantidade(arvore) == 0);
        CHECK(btree_altura(arvore) == 0);
        CHECK(btree_validar(arvore, erro, sizeof(erro)) == 1);
        CHECK(btree_remover(arvore, 1) == 0);
        btree_destruir(arvore);
    }

    {
        BTree *arvore = btree_criar(4);
        VetorInt vetor;
        if (arvore != NULL) {
            for (int i = 100; i >= 1; i--) {
                (void)btree_inserir(arvore, i);
            }
            memset(&vetor, 0, sizeof(vetor));
            btree_em_ordem(arvore, coletar_long_em_int, &vetor);
            CHECK(vetor.quantidade == 100);
            CHECK(vetor.dados[0] == 1 && vetor.dados[99] == 100);
            btree_destruir(arvore);
        }
    }
}

/* ------------------------------------------------------------------------- */
/* Árvore n-ária                                                             */
/* ------------------------------------------------------------------------- */

typedef struct {
    const char *nomes[64];
    size_t quantidade;
} VetorNomes;

static void coletar_nome(NAriaNo *no, void *ctx)
{
    VetorNomes *vetor = (VetorNomes *)ctx;
    if (vetor->quantidade < sizeof(vetor->nomes) / sizeof(vetor->nomes[0])) {
        vetor->nomes[vetor->quantidade++] = n_aria_nome(no);
    }
}

static void testar_n_aria(void)
{
    NAria *arvore = n_aria_criar("/");
    NAriaNo *no = NULL;
    size_t arquivos = 0;
    size_t diretorios = 0;
    size_t removidos = 0;
    char caminho[256];

    printf("\n[Árvore n-ária]\n");
    CHECK(arvore != NULL);
    if (arvore == NULL) {
        return;
    }
    CHECK(n_aria_quantidade(arvore) == 1);
    CHECK(n_aria_altura(n_aria_raiz(arvore)) == 1);
    CHECK(n_aria_tipo(n_aria_raiz(arvore)) == N_ARIA_DIRETORIO);

    CHECK(n_aria_criar_diretorio(arvore, "/docs", &no) == N_ARIA_OK);
    CHECK(no != NULL);
    CHECK(n_aria_criar_diretorio(arvore, "/fotos", NULL) == N_ARIA_OK);
    CHECK(n_aria_criar_arquivo(arvore, "/docs/leia.txt", 120, NULL) == N_ARIA_OK);
    CHECK(n_aria_criar_diretorio(arvore, "/docs/aed", NULL) == N_ARIA_OK);
    CHECK(n_aria_criar_arquivo(arvore, "/docs/aed/arvores.c", 1000, NULL) == N_ARIA_OK);
    CHECK(n_aria_criar_arquivo(arvore, "/fotos/praia.jpg", 5000, NULL) == N_ARIA_OK);
    CHECK(n_aria_quantidade(arvore) == 7);

    CHECK(n_aria_criar_diretorio(arvore, "/docs", NULL) == N_ARIA_ERRO_EXISTE);
    CHECK(n_aria_criar_arquivo(arvore, "/docs/leia.txt/x", 1, NULL) == N_ARIA_ERRO_TIPO);
    CHECK(n_aria_criar_diretorio(arvore, "/nao/doc", NULL) == N_ARIA_ERRO_NAO_EXISTE);
    CHECK(n_aria_criar_diretorio(arvore, "/docs/..", NULL) == N_ARIA_ERRO_NOME);
    CHECK(n_aria_criar_diretorio(arvore, "/", NULL) == N_ARIA_ERRO_RAIZ);

    CHECK(n_aria_buscar_caminho(arvore, "/", NULL, NULL) == n_aria_raiz(arvore));
    CHECK(n_aria_buscar_caminho(arvore, "/docs/aed/arvores.c", NULL, NULL) != NULL);
    CHECK(n_aria_buscar_caminho(arvore, "/docs/inexistente", NULL, NULL) == NULL);
    CHECK(n_aria_buscar_caminho(arvore, "docs", NULL, NULL) == NULL);

    no = n_aria_buscar_caminho(arvore, "/docs/aed/arvores.c", NULL, NULL);
    CHECK(no != NULL);
    if (no != NULL) {
        CHECK(n_aria_caminho(no, caminho, sizeof(caminho)) == 1);
        CHECK(strcmp(caminho, "/docs/aed/arvores.c") == 0);
    }
    CHECK(n_aria_tamanho_total(n_aria_raiz(arvore)) == 6120);
    CHECK(n_aria_tamanho_total(n_aria_buscar_caminho(arvore, "/docs", NULL, NULL)) == 1120);

    n_aria_contar(n_aria_raiz(arvore), &arquivos, &diretorios);
    CHECK(arquivos == 3);
    CHECK(diretorios == 4);
    CHECK(n_aria_num_filhos(n_aria_raiz(arvore)) == 2);
    CHECK(n_aria_num_filhos(n_aria_buscar_caminho(arvore, "/docs", NULL, NULL)) == 2);
    CHECK(n_aria_altura(n_aria_raiz(arvore)) == 4);

    {
        VetorNomes dfs;
        VetorNomes bfs;
        memset(&dfs, 0, sizeof(dfs));
        memset(&bfs, 0, sizeof(bfs));
        n_aria_dfs(n_aria_raiz(arvore), coletar_nome, &dfs);
        n_aria_bfs(n_aria_raiz(arvore), coletar_nome, &bfs);
        CHECK(dfs.quantidade == 7);
        CHECK(bfs.quantidade == 7);
        CHECK(strcmp(dfs.nomes[0], "/") == 0);
        CHECK(strcmp(dfs.nomes[1], "docs") == 0);
        CHECK(strcmp(dfs.nomes[2], "leia.txt") == 0);
        CHECK(strcmp(dfs.nomes[3], "aed") == 0);
        CHECK(strcmp(bfs.nomes[0], "/") == 0);
        CHECK(strcmp(bfs.nomes[1], "docs") == 0);
        CHECK(strcmp(bfs.nomes[2], "fotos") == 0);
    }

    CHECK(n_aria_remover_caminho(arvore, "/docs", 0, &removidos) == N_ARIA_ERRO_NAO_VAZIO);
    CHECK(n_aria_remover_caminho(arvore, "/", 1, &removidos) == N_ARIA_ERRO_RAIZ);
    CHECK(n_aria_remover_caminho(arvore, "/docs/leia.txt", 0, &removidos) == N_ARIA_OK);
    CHECK(removidos == 1);
    CHECK(n_aria_buscar_caminho(arvore, "/docs/leia.txt", NULL, NULL) == NULL);
    CHECK(n_aria_remover_caminho(arvore, "/docs", 1, &removidos) == N_ARIA_OK);
    CHECK(removidos == 3); /* docs, aed e arvores.c */
    CHECK(n_aria_quantidade(arvore) == 3); /* raiz, fotos, praia.jpg */
    CHECK(n_aria_buscar_caminho(arvore, "/docs", NULL, NULL) == NULL);
    CHECK(n_aria_remover_caminho(arvore, "/inexistente", 1, &removidos) == N_ARIA_ERRO_NAO_EXISTE);

    n_aria_destruir(arvore);
    arvore = n_aria_criar(NULL);
    CHECK(arvore != NULL);
    if (arvore != NULL) {
        CHECK(n_aria_quantidade(arvore) == 1);
        CHECK(n_aria_altura(n_aria_raiz(arvore)) == 1);
        n_aria_destruir(arvore);
    }
}

/* ------------------------------------------------------------------------- */
/* Conversor                                                                 */
/* ------------------------------------------------------------------------- */

static void testar_conversor(void)
{
    NAria *arvore = n_aria_criar("/");
    ConversorNo *binaria;
    char erro[256];

    printf("\n[Conversor n-ária/binária]\n");
    CHECK(arvore != NULL);
    if (arvore == NULL) {
        return;
    }
    CHECK(n_aria_criar_diretorio(arvore, "/a", NULL) == N_ARIA_OK);
    CHECK(n_aria_criar_diretorio(arvore, "/b", NULL) == N_ARIA_OK);
    CHECK(n_aria_criar_arquivo(arvore, "/a/x", 10, NULL) == N_ARIA_OK);
    CHECK(n_aria_criar_arquivo(arvore, "/a/y", 20, NULL) == N_ARIA_OK);

    CHECK_MSG(conversor_validar_equivalencia(n_aria_raiz(arvore), erro, sizeof(erro)),
              "equivalência dos percursos");
    binaria = conversor_de_n_aria(n_aria_raiz(arvore));
    CHECK(binaria != NULL);
    if (binaria != NULL) {
        CHECK(conversor_tamanho(binaria) == 5);
        {
            FILE *saida = tmpfile();
            if (saida != NULL) {
                conversor_imprimir_n_aria(n_aria_raiz(arvore), saida);
                conversor_imprimir(binaria, saida);
                fclose(saida);
            }
        }
        conversor_destruir(binaria);
    }
    n_aria_destruir(arvore);

    arvore = n_aria_criar("/");
    CHECK(arvore != NULL);
    if (arvore != NULL) {
        CHECK(conversor_validar_equivalencia(n_aria_raiz(arvore), erro, sizeof(erro)) == 1);
        binaria = conversor_de_n_aria(n_aria_raiz(arvore));
        CHECK(binaria != NULL && binaria->esq == NULL && binaria->dir == NULL);
        conversor_destruir(binaria);
        n_aria_destruir(arvore);
    }
}

/* ------------------------------------------------------------------------- */
/* Aplicação                                                                 */
/* ------------------------------------------------------------------------- */

static void testar_app(void)
{
    App *app = app_criar();
    char erro[256];
    NAriaNo *trad;
    NAriaNo *avl;
    size_t comp_trad = 0;
    size_t elem_trad = 0;
    size_t comp_avl = 0;
    size_t removidos = 0;

    printf("\n[Aplicação]\n");
    CHECK(app != NULL);
    if (app == NULL) {
        return;
    }
    CHECK(app_validar_indice(app, erro, sizeof(erro)) == 1);
    CHECK(avl_tamanho(app_indice(app)) == 1);
    CHECK(app_criar_diretorio(app, "/docs") == N_ARIA_OK);
    CHECK(app_criar_arquivo(app, "/docs/a.txt", 100) == N_ARIA_OK);
    CHECK(app_criar_arquivo(app, "/docs/b.txt", 200) == N_ARIA_OK);
    CHECK(app_criar_diretorio(app, "/fotos") == N_ARIA_OK);
    CHECK(app_criar_diretorio(app, "/docs/a.txt/sub") == N_ARIA_ERRO_TIPO);
    CHECK(app_criar_diretorio(app, "/docs") == N_ARIA_ERRO_EXISTE);
    CHECK(app_validar_indice(app, erro, sizeof(erro)) == 1);
    CHECK(avl_tamanho(app_indice(app)) == 5);

    trad = app_buscar_caminho_tradicional(app, "/docs/a.txt", &comp_trad,
                                          &elem_trad);
    avl = app_buscar_caminho_avl(app, "/docs/a.txt", &comp_avl);
    CHECK(trad != NULL && trad == avl);
    CHECK(comp_trad > 0);
    CHECK(comp_avl > 0);
    trad = app_buscar_caminho_tradicional(app, "/nao/existe", &comp_trad,
                                          &elem_trad);
    avl = app_buscar_caminho_avl(app, "/nao/existe", &comp_avl);
    CHECK(trad == NULL && avl == NULL);
    CHECK(app_buscar_caminho_avl(app, "/", NULL) != NULL);

    {
        FILE *saida = tmpfile();
        if (saida != NULL) {
            CHECK(app_buscar_nome(app, "a.txt", saida) == 1);
            fclose(saida);
        }
    }
    CHECK(app_criar_arquivo(app, "/fotos/a.txt", 300) == N_ARIA_OK);
    {
        FILE *saida = tmpfile();
        if (saida != NULL) {
            CHECK(app_buscar_nome(app, "a.txt", saida) == 2);
            fclose(saida);
        }
    }
    CHECK(app_tamanho(app, "/docs") == 300);
    CHECK(app_tamanho(app, "/fotos") == 300);
    CHECK(app_contar_arquivos(app) == 3);
    CHECK(app_contar_diretorios(app) == 2);

    CHECK(app_remover_arquivo(app, "/docs/a.txt") == N_ARIA_OK);
    CHECK(app_buscar_caminho_avl(app, "/docs/a.txt", NULL) == NULL);
    CHECK(app_validar_indice(app, erro, sizeof(erro)) == 1);
    CHECK(app_remover_arquivo(app, "/docs") == N_ARIA_ERRO_TIPO);
    CHECK(app_remover_diretorio(app, "/docs", 0, &removidos) == N_ARIA_ERRO_NAO_VAZIO);
    CHECK(app_remover_arquivo(app, "/docs/b.txt") == N_ARIA_OK);
    CHECK(app_remover_diretorio(app, "/docs", 0, &removidos) == N_ARIA_OK);
    CHECK(removidos == 1);
    CHECK(app_validar_indice(app, erro, sizeof(erro)) == 1);

    CHECK(app_criar_arquivo(app, "/docs/c.txt", 50) == N_ARIA_ERRO_NAO_EXISTE);
    CHECK(app_criar_diretorio(app, "/docs") == N_ARIA_OK);
    CHECK(app_criar_arquivo(app, "/docs/c.txt", 50) == N_ARIA_OK);
    CHECK(app_remover_diretorio(app, "/docs", 0, &removidos) == N_ARIA_ERRO_NAO_VAZIO);
    CHECK(app_remover_diretorio(app, "/docs", 1, &removidos) == N_ARIA_OK);
    CHECK(removidos == 2);
    CHECK(app_buscar_caminho_avl(app, "/docs/c.txt", NULL) == NULL);
    CHECK(app_validar_indice(app, erro, sizeof(erro)) == 1);
    CHECK(app_remover_diretorio(app, "/", 1, &removidos) == N_ARIA_ERRO_RAIZ);

    app_destruir(app);
}

/* ------------------------------------------------------------------------- */
/* Integração por arquivo de comandos                                        */
/* ------------------------------------------------------------------------- */

static int comparar_saidas(FILE *obtido, const char *esperado_caminho)
{
    FILE *esperado = fopen(esperado_caminho, "r");
    char linha_obtida[4096];
    char linha_esperada[4096];
    int linhas = 0;
    if (esperado == NULL) {
        return 0;
    }
    rewind(obtido);
    while (1) {
        char *a = fgets(linha_obtida, sizeof(linha_obtida), obtido);
        char *b = fgets(linha_esperada, sizeof(linha_esperada), esperado);
        if (a == NULL && b == NULL) {
            fclose(esperado);
            return 1;
        }
        linhas++;
        if (a == NULL || b == NULL || strcmp(linha_obtida, linha_esperada) != 0) {
            printf("    divergência na linha %d do script\n", linhas);
            if (a != NULL) printf("    obtido:   %s", a);
            if (b != NULL) printf("    esperado: %s", b);
            fclose(esperado);
            return 0;
        }
    }
}

static void testar_script_app(const char *diretorio_testes)
{
    char entrada[1024];
    char esperado[1024];
    App *app;
    FILE *saida;

    printf("\n[Integração: script da aplicação]\n");
    snprintf(entrada, sizeof(entrada), "%s/casos_entrada/aplicacao_basica.txt",
             diretorio_testes);
    snprintf(esperado, sizeof(esperado),
             "%s/saidas_esperadas/aplicacao_basica.txt", diretorio_testes);
    app = app_criar();
    CHECK(app != NULL);
    if (app == NULL) {
        return;
    }
    saida = tmpfile();
    CHECK(saida != NULL);
    if (saida != NULL) {
        CHECK(app_executar_script(app, entrada, saida) == 0);
        CHECK(comparar_saidas(saida, esperado) == 1);
        fclose(saida);
    }
    app_destruir(app);
}

/* ------------------------------------------------------------------------- */
/* Exportação DOT / visualização                                             */
/* ------------------------------------------------------------------------- */

static int arquivo_contem(FILE *f, const char *agulha)
{
    char buf[4096];
    size_t n;
    long pos;
    if (f == NULL || agulha == NULL) return 0;
    pos = ftell(f);
    rewind(f);
    n = fread(buf, 1, sizeof(buf) - 1, f);
    buf[n] = '\0';
    fseek(f, pos, SEEK_SET);
    return strstr(buf, agulha) != NULL;
}

static void testar_visualizacao(void)
{
    int valores[] = {50, 30, 70, 20, 40, 60, 80};
    Binaria *bin = binaria_criar(comparar_int, NULL);
    BST *bst = bst_criar(comparar_int, NULL, NULL);
    AVL *avl = avl_criar(comparar_int, NULL, NULL);
    RB *rb = rb_criar(comparar_int, NULL, NULL);
    BTree *bt = btree_criar(4);
    NAria *na = n_aria_criar("/");
    ConversorNo *conv;
    FILE *f;
    size_t i;

    printf("\n[Visualização / DOT]\n");
    for (i = 0; i < 7; i++) {
        binaria_inserir(bin, &valores[i]);
        bst_inserir(bst, &valores[i], NULL);
        avl_inserir(avl, &valores[i], NULL);
        rb_inserir(rb, &valores[i], NULL);
        btree_inserir(bt, valores[i]);
    }
    n_aria_criar_diretorio(na, "/docs", NULL);
    n_aria_criar_arquivo(na, "/docs/a.txt", 10, NULL);
    conv = conversor_de_n_aria(n_aria_raiz(na));

    f = tmpfile();
    CHECK(f != NULL);
    if (f != NULL) {
        binaria_exportar_dot(bin, f, imprimir_int);
        CHECK(ftell(f) > 0);
        CHECK(arquivo_contem(f, "digraph Binaria"));
        CHECK(arquivo_contem(f, "->"));
        fclose(f);
    }

    f = tmpfile();
    CHECK(f != NULL);
    if (f != NULL) {
        bst_exportar_dot(bst, f, imprimir_int);
        CHECK(arquivo_contem(f, "digraph BST"));
        CHECK(arquivo_contem(f, "50"));
        fclose(f);
    }

    f = tmpfile();
    CHECK(f != NULL);
    if (f != NULL) {
        avl_exportar_dot(avl, f, imprimir_int);
        CHECK(arquivo_contem(f, "digraph AVL"));
        CHECK(arquivo_contem(f, "fb="));
        CHECK(arquivo_contem(f, "h="));
        fclose(f);
    }

    f = tmpfile();
    CHECK(f != NULL);
    if (f != NULL) {
        rb_exportar_dot(rb, f, imprimir_int);
        CHECK(arquivo_contem(f, "digraph RubroNegra"));
        CHECK(arquivo_contem(f, "#d73a49"));
        CHECK(arquivo_contem(f, "#2f363d"));
        CHECK(arquivo_contem(f, "NIL"));
        fclose(f);
    }

    f = tmpfile();
    CHECK(f != NULL);
    if (f != NULL) {
        btree_exportar_dot(bt, f);
        CHECK(arquivo_contem(f, "digraph BTree"));
        CHECK(arquivo_contem(f, "shape=record"));
        fclose(f);
    }

    f = tmpfile();
    CHECK(f != NULL);
    if (f != NULL) {
        n_aria_exportar_dot(na, f);
        CHECK(arquivo_contem(f, "digraph NAria"));
        CHECK(arquivo_contem(f, "docs"));
        CHECK(arquivo_contem(f, "a.txt"));
        fclose(f);
    }

    f = tmpfile();
    CHECK(f != NULL);
    if (f != NULL) {
        conversor_exportar_dot(conv, f);
        CHECK(arquivo_contem(f, "digraph Conversao"));
        CHECK(arquivo_contem(f, "filho"));
        CHECK(arquivo_contem(f, "irmao"));
        fclose(f);
    }

    /* Casos de árvore vazia/NULL. */
    f = tmpfile();
    if (f != NULL) { binaria_exportar_dot(NULL, f, imprimir_int); CHECK(arquivo_contem(f, "vazia")); fclose(f); }
    f = tmpfile();
    if (f != NULL) { bst_exportar_dot(NULL, f, imprimir_int); CHECK(arquivo_contem(f, "vazia")); fclose(f); }
    f = tmpfile();
    if (f != NULL) { avl_exportar_dot(NULL, f, imprimir_int); CHECK(arquivo_contem(f, "vazia")); fclose(f); }
    f = tmpfile();
    if (f != NULL) { rb_exportar_dot(NULL, f, imprimir_int); CHECK(arquivo_contem(f, "vazia")); fclose(f); }
    f = tmpfile();
    if (f != NULL) { btree_exportar_dot(NULL, f); CHECK(arquivo_contem(f, "vazia")); fclose(f); }
    f = tmpfile();
    if (f != NULL) { n_aria_exportar_dot(NULL, f); CHECK(arquivo_contem(f, "vazia")); fclose(f); }
    f = tmpfile();
    if (f != NULL) { conversor_exportar_dot(NULL, f); CHECK(arquivo_contem(f, "vazia")); fclose(f); }

    conversor_destruir(conv);
    n_aria_destruir(na);
    btree_destruir(bt);
    rb_destruir(rb);
    avl_destruir(avl);
    bst_destruir(bst);
    binaria_destruir(bin);
}

int main(int argc, char **argv)
{
    const char *diretorio_testes = argc > 1 ? argv[1] : "tests";

    printf("=== Testes automatizados ===\n");
    testar_binaria();
    testar_bst();
    testar_avl();
    testar_rb();
    testar_btree();
    testar_n_aria();
    testar_conversor();
    testar_app();
    testar_visualizacao();
    testar_script_app(diretorio_testes);

    printf("\n=== Resumo ===\n");
    printf("Testes executados: %d\n", total_testes);
    printf("Falhas: %d\n", total_falhas);
    printf("Resultado final: %s\n", total_falhas == 0 ? "APROVADO" : "REPROVADO");
    return total_falhas == 0 ? 0 : 1;
}
