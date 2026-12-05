/*
 * btree.h - Árvore B com ordem configurável.
 *
 * Definição adotada: a ordem m é o número MÁXIMO de filhos de um nó.
 * Portanto, cada nó tem no máximo m-1 chaves e, exceto a raiz, no mínimo
 * ceil(m/2)-1 chaves. A implementação aceita ordens pares >= 4 (4, 8, 16,
 * ...), o que garante que o merge de dois nós mínimos nunca exceda a
 * capacidade máxima.
 *
 * Chaves duplicadas são rejeitadas.
 */
#ifndef BTREE_H
#define BTREE_H

#include <stddef.h>
#include <stdio.h>

typedef struct BTree BTree;
typedef void (*BTreeVisita)(long chave, void *ctx);

BTree *btree_criar(int ordem);
void btree_destruir(BTree *arvore);

/* 1 = inseriu; 0 = duplicada; -1 = falha de alocação/ordem inválida. */
int btree_inserir(BTree *arvore, long chave);

/* 1 = encontrou; 0 = não encontrou. Contabiliza nós visitados. */
int btree_buscar(BTree *arvore, long chave);

/* 1 = removeu; 0 = inexistente. */
int btree_remover(BTree *arvore, long chave);

void btree_percurso(const BTree *arvore, FILE *saida);
void btree_em_ordem(const BTree *arvore, BTreeVisita visita, void *ctx);

size_t btree_altura(const BTree *arvore);
size_t btree_quantidade(const BTree *arvore);
size_t btree_nos(const BTree *arvore);
int btree_ordem(const BTree *arvore);

void btree_resetar_visitados(BTree *arvore);
size_t btree_visitados(const BTree *arvore);

/* Valida ocupação, ordenação, filhos, profundidade e contadores. */
int btree_validar(const BTree *arvore, char *erro, size_t tamanho_erro);


/* Exporta a Árvore B em formato DOT (Graphviz). */
void btree_exportar_dot(const BTree *arvore, FILE *saida);

#endif /* BTREE_H */
