/*
 * avl.h - Árvore AVL genérica (BST balanceada).
 *
 * Política de chaves duplicadas: inserções duplicadas são rejeitadas.
 * A árvore só libera chaves/valores se os callbacks forem fornecidos.
 */
#ifndef AVL_H
#define AVL_H

#include <stddef.h>
#include <stdio.h>

#include "binaria.h"

typedef struct AVLNo AVLNo;

typedef struct AVL {
    AVLNo *raiz;
    size_t tamanho;
    BinariaComparar comparar;
    BinariaLiberar liberar_chave;
    BinariaLiberar liberar_valor;
    size_t comparacoes;
    size_t rotacoes_esquerda;
    size_t rotacoes_direita;
    size_t rotacoes_duplas;
} AVL;

typedef void (*AVLVisita)(const void *chave, const void *valor, void *ctx);
typedef void (*AVLImprimirChave)(const void *chave, FILE *saida);

AVL *avl_criar(BinariaComparar comparar, BinariaLiberar liberar_chave,
               BinariaLiberar liberar_valor);
void avl_destruir(AVL *arvore);

/* 1 = inseriu; 0 = duplicada; -1 = falha de alocação. */
int avl_inserir(AVL *arvore, void *chave, void *valor);

/* 1 = encontrou; 0 = não existe. */
int avl_buscar(const AVL *arvore, const void *chave, void **valor);

/* 1 = removeu; 0 = inexistente. */
int avl_remover(AVL *arvore, const void *chave);

int avl_minimo(const AVL *arvore, void **chave, void **valor);
int avl_maximo(const AVL *arvore, void **chave, void **valor);

size_t avl_altura(const AVL *arvore);
size_t avl_tamanho(const AVL *arvore);

void avl_resetar_comparacoes(AVL *arvore);
size_t avl_comparacoes(const AVL *arvore);
size_t avl_rotacoes_esquerda(const AVL *arvore);
size_t avl_rotacoes_direita(const AVL *arvore);
size_t avl_rotacoes_duplas(const AVL *arvore);

void avl_em_ordem(const AVL *arvore, AVLVisita visita, void *ctx);
void avl_imprimir(const AVL *arvore, FILE *saida, AVLImprimirChave imprimir);

/*
 * Valida: ordenação BST estrita, fator de balanceamento em [-1,1] e alturas
 * armazenadas. Retorna 1 se válida; em caso de erro, escreve em `erro`.
 */
int avl_validar(const AVL *arvore, char *erro, size_t tamanho_erro);


/* Exporta a AVL em formato DOT (Graphviz), exibindo altura/fator de balanceamento. */
void avl_exportar_dot(const AVL *arvore, FILE *saida, AVLImprimirChave imprimir);

#endif /* AVL_H */
