#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <errno.h>

#include "avl.h"
#include "binaria.h"
#include "bst.h"
#include "btree.h"
#include "conversor.h"
#include "n_aria.h"
#include "rb.h"

static int comparar_int(const void *a, const void *b)
{
    int x = *(const int *)a;
    int y = *(const int *)b;
    return (x > y) - (x < y);
}

static void imprimir_int(const void *dado, FILE *saida)
{
    fprintf(saida, "%d", *(const int *)dado);
}

static int garantir_diretorio(const char *caminho)
{
    if (mkdir(caminho, 0755) == 0) {
        return 1;
    }
    return errno == EEXIST;
}

static void juntar_caminho(char *destino, size_t tamanho, const char *dir,
                           const char *nome)
{
    snprintf(destino, tamanho, "%s/%s", dir, nome);
}

static int exportar_arquivo(const char *dir, const char *nome, void (*gerar)(FILE *))
{
    char caminho[1024];
    FILE *f;
    juntar_caminho(caminho, sizeof(caminho), dir, nome);
    f = fopen(caminho, "w");
    if (f == NULL) {
        fprintf(stderr, "Erro ao criar %s: %s\n", caminho, strerror(errno));
        return 0;
    }
    gerar(f);
    fclose(f);
    printf("  [DOT] %s\n", caminho);
    return 1;
}

static void tentar_gerar_png(const char *dir, const char *nome_dot)
{
    char dot[1024];
    char png[1024];
    char cmd[2200];
    size_t n;
    juntar_caminho(dot, sizeof(dot), dir, nome_dot);
    juntar_caminho(png, sizeof(png), dir, nome_dot);
    n = strlen(png);
    if (n > 4 && strcmp(png + n - 4, ".dot") == 0) {
        strcpy(png + n - 4, ".png");
    } else {
        strncat(png, ".png", sizeof(png) - strlen(png) - 1);
    }
    snprintf(cmd, sizeof(cmd), "dot -Tpng \"%s\" -o \"%s\" 2>/dev/null", dot, png);
    if (system(cmd) == 0) {
        printf("  [PNG] %s\n", png);
    } else {
        printf("  [PNG] (ignorado) Graphviz 'dot' não disponível para %s\n", nome_dot);
    }
}

/* ---------- geradores ---------- */

static Binaria *g_binaria;
static BST *g_bst;
static AVL *g_avl;
static RB *g_rb;
static BTree *g_btree;
static NAria *g_naria;
static ConversorNo *g_conv;
static int g_ints[] = {50, 30, 70, 20, 40, 60, 80, 10, 25, 35, 45};

static void gerar_binaria(FILE *saida) { binaria_exportar_dot(g_binaria, saida, imprimir_int); }
static void gerar_bst(FILE *saida) { bst_exportar_dot(g_bst, saida, imprimir_int); }
static void gerar_avl(FILE *saida) { avl_exportar_dot(g_avl, saida, imprimir_int); }
static void gerar_rb(FILE *saida) { rb_exportar_dot(g_rb, saida, imprimir_int); }
static void gerar_btree(FILE *saida) { btree_exportar_dot(g_btree, saida); }
static void gerar_naria(FILE *saida) { n_aria_exportar_dot(g_naria, saida); }
static void gerar_conversor(FILE *saida) { conversor_exportar_dot(g_conv, saida); }

static void montar_estruturas(void)
{
    size_t i;
    g_binaria = binaria_criar(comparar_int, NULL);
    for (i = 0; i < 7; i++) {
        binaria_inserir(g_binaria, &g_ints[i]);
    }

    g_bst = bst_criar(comparar_int, NULL, NULL);
    for (i = 0; i < 11; i++) {
        bst_inserir(g_bst, &g_ints[i], NULL);
    }

    g_avl = avl_criar(comparar_int, NULL, NULL);
    for (i = 0; i < 11; i++) {
        avl_inserir(g_avl, &g_ints[i], NULL);
    }

    g_rb = rb_criar(comparar_int, NULL, NULL);
    for (i = 0; i < 11; i++) {
        rb_inserir(g_rb, &g_ints[i], NULL);
    }

    g_btree = btree_criar(4);
    for (i = 1; i <= 20; i++) {
        btree_inserir(g_btree, (long)i * 10);
    }

    g_naria = n_aria_criar("/");
    n_aria_criar_diretorio(g_naria, "/docs", NULL);
    n_aria_criar_diretorio(g_naria, "/docs/trabalhos", NULL);
    n_aria_criar_diretorio(g_naria, "/img", NULL);
    n_aria_criar_arquivo(g_naria, "/docs/notas.txt", 120, NULL);
    n_aria_criar_arquivo(g_naria, "/docs/trabalhos/aed2.pdf", 2048, NULL);
    n_aria_criar_arquivo(g_naria, "/img/foto.png", 4096, NULL);
    n_aria_criar_arquivo(g_naria, "/readme.txt", 80, NULL);
    g_conv = conversor_de_n_aria(n_aria_raiz(g_naria));
}

static void destruir_estruturas(void)
{
    conversor_destruir(g_conv);
    n_aria_destruir(g_naria);
    btree_destruir(g_btree);
    rb_destruir(g_rb);
    avl_destruir(g_avl);
    bst_destruir(g_bst);
    binaria_destruir(g_binaria);
}

static int selecionado(const char *alvo, const char *nome)
{
    return strcmp(alvo, "all") == 0 || strcmp(alvo, "todos") == 0 || strcmp(alvo, nome) == 0;
}

int main(int argc, char **argv)
{
    const char *alvo = argc > 1 ? argv[1] : "all";
    const char *dir = argc > 2 ? argv[2] : "visualizacoes";
    int ok = 1;

    if (strcmp(alvo, "--help") == 0 || strcmp(alvo, "-h") == 0) {
        printf("Uso: %s [all|binaria|bst|avl|rb|btree|naria|conversor] [diretorio_saida]\n", argv[0]);
        printf("Gera arquivos .dot e, se o Graphviz estiver instalado, também .png.\n");
        return 0;
    }

    if (!garantir_diretorio(dir)) {
        fprintf(stderr, "Erro ao criar diretório '%s': %s\n", dir, strerror(errno));
        return 1;
    }

    montar_estruturas();
    printf("Gerando visualizações em '%s'...\n", dir);

    if (selecionado(alvo, "binaria")) {
        ok &= exportar_arquivo(dir, "binaria.dot", gerar_binaria);
        tentar_gerar_png(dir, "binaria.dot");
    }
    if (selecionado(alvo, "bst")) {
        ok &= exportar_arquivo(dir, "bst.dot", gerar_bst);
        tentar_gerar_png(dir, "bst.dot");
    }
    if (selecionado(alvo, "avl")) {
        ok &= exportar_arquivo(dir, "avl.dot", gerar_avl);
        tentar_gerar_png(dir, "avl.dot");
    }
    if (selecionado(alvo, "rb")) {
        ok &= exportar_arquivo(dir, "rubro_negra.dot", gerar_rb);
        tentar_gerar_png(dir, "rubro_negra.dot");
    }
    if (selecionado(alvo, "btree")) {
        ok &= exportar_arquivo(dir, "btree.dot", gerar_btree);
        tentar_gerar_png(dir, "btree.dot");
    }
    if (selecionado(alvo, "naria")) {
        ok &= exportar_arquivo(dir, "n_aria.dot", gerar_naria);
        tentar_gerar_png(dir, "n_aria.dot");
    }
    if (selecionado(alvo, "conversor")) {
        ok &= exportar_arquivo(dir, "conversor.dot", gerar_conversor);
        tentar_gerar_png(dir, "conversor.dot");
    }

    destruir_estruturas();

    if (!ok) {
        fprintf(stderr, "Uma ou mais visualizações falharam.\n");
        return 1;
    }
    printf("Concluído.\n");
    return 0;
}
