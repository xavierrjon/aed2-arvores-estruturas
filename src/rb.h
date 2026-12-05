/*
 * rb.h - Árvore Rubro-Negra genérica com nó sentinela NIL.
 *
 * Convenções:
 *   - NIL é sempre preto e representa todas as folhas externas.
 *   - A raiz é preta (ou NIL em árvore vazia).
 *   - Inserções duplicadas são rejeitadas.
 */
#ifndef RB_H
#define RB_H

#include <stddef.h>
#include <stdio.h>

#include "binaria.h"

typedef struct RBNo RBNo;

typedef struct RB {
    RBNo *raiz;
    RBNo *nil;
    size_t tamanho;
    BinariaComparar comparar;
    BinariaLiberar liberar_chave;
    BinariaLiberar liberar_valor;
    size_t comparacoes;
} RB;

typedef void (*RBVisita)(const void *chave, const void *valor, void *ctx);
typedef void (*RBImprimirChave)(const void *chave, FILE *saida);

RB *rb_criar(BinariaComparar comparar, BinariaLiberar liberar_chave,
             BinariaLiberar liberar_valor);
void rb_destruir(RB *arvore);

/* 1 = inseriu; 0 = duplicada; -1 = falha de alocação. */
int rb_inserir(RB *arvore, void *chave, void *valor);

/* 1 = encontrou; 0 = não existe. */
int rb_buscar(const RB *arvore, const void *chave, void **valor);

/* 1 = removeu; 0 = inexistente. */
int rb_remover(RB *arvore, const void *chave);

int rb_minimo(const RB *arvore, void **chave, void **valor);
int rb_maximo(const RB *arvore, void **chave, void **valor);

size_t rb_altura(const RB *arvore);
size_t rb_tamanho(const RB *arvore);

void rb_resetar_comparacoes(RB *arvore);
size_t rb_comparacoes(const RB *arvore);

void rb_em_ordem(const RB *arvore, RBVisita visita, void *ctx);
void rb_imprimir(const RB *arvore, FILE *saida, RBImprimirChave imprimir);

/*
 * Valida as cinco propriedades rubro-negras, a ordenação BST e a
 * consistência de tamanho/parentes. Retorna 1 se válida.
 */
int rb_validar(const RB *arvore, char *erro, size_t tamanho_erro);


/* Exporta a árvore Rubro-Negra em formato DOT (Graphviz), colorindo os nós. */
void rb_exportar_dot(const RB *arvore, FILE *saida, RBImprimirChave imprimir);

#endif /* RB_H */
