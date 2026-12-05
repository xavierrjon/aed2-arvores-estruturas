/*
 * bst.h - Árvore Binária de Busca (BST) genérica.
 *
 * Política de chaves duplicadas: a inserção de uma chave já existente é
 * rejeitada (retorna 0) e a árvore permanece inalterada.
 *
 * A árvore é proprietária das chaves/valores apenas se as funções de
 * liberação correspondentes forem informadas em bst_criar().
 */
#ifndef BST_H
#define BST_H

#include <stddef.h>
#include <stdio.h>

#include "binaria.h"

typedef struct BSTNo BSTNo;

typedef struct BST {
    BSTNo *raiz;
    size_t tamanho;
    BinariaComparar comparar;
    BinariaLiberar liberar_chave;
    BinariaLiberar liberar_valor;
    size_t comparacoes;
} BST;

typedef void (*BSTVisita)(const void *chave, const void *valor, void *ctx);
typedef void (*BSTImprimirChave)(const void *chave, FILE *saida);

BST *bst_criar(BinariaComparar comparar, BinariaLiberar liberar_chave,
               BinariaLiberar liberar_valor);
void bst_destruir(BST *arvore);

/* 1 = inseriu; 0 = chave duplicada; -1 = erro de alocação. */
int bst_inserir(BST *arvore, void *chave, void *valor);

/* 1 = encontrou (valor em *valor, se o ponteiro for válido); 0 = não existe. */
int bst_buscar(const BST *arvore, const void *chave, void **valor);

/* 1 = removeu; 0 = chave inexistente. */
int bst_remover(BST *arvore, const void *chave);

int bst_minimo(const BST *arvore, void **chave, void **valor);
int bst_maximo(const BST *arvore, void **chave, void **valor);
int bst_sucessor(const BST *arvore, const void *chave, void **chave_succ,
                 void **valor_succ);
int bst_predecessor(const BST *arvore, const void *chave, void **chave_pred,
                    void **valor_pred);

size_t bst_altura(const BST *arvore);
size_t bst_tamanho(const BST *arvore);

void bst_resetar_comparacoes(BST *arvore);
size_t bst_comparacoes(const BST *arvore);

/* Percorre em ordem crescente. */
void bst_em_ordem(const BST *arvore, BSTVisita visita, void *ctx);
void bst_imprimir(const BST *arvore, FILE *saida, BSTImprimirChave imprimir);

/* Valida ordenação estrita e consistência estrutural. 1 = válida. */
int bst_validar(const BST *arvore, char *erro, size_t tamanho_erro);


/* Exporta a BST em formato DOT (Graphviz). */
void bst_exportar_dot(const BST *arvore, FILE *saida, BSTImprimirChave imprimir);

#endif /* BST_H */
