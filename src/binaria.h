/*
 * binaria.h - Árvore binária genérica.
 *
 * A árvore armazena ponteiros genéricos (void *). O usuário informa uma
 * função de comparação (para busca/remoção por chave) e uma função de
 * liberação (opcional) para os dados armazenados.
 *
 * A inserção genérica monta uma árvore completa em ordem de nível, pois
 * uma árvore binária sem critério de ordenação não define outra posição
 * canônica de inserção.
 */
#ifndef BINARIA_H
#define BINARIA_H

#include <stddef.h>
#include <stdio.h>

typedef struct BinariaNo {
    void *dado;
    struct BinariaNo *esq;
    struct BinariaNo *dir;
} BinariaNo;

typedef void (*BinariaVisita)(const void *dado, void *contexto);
typedef void (*BinariaLiberar)(void *dado);
typedef int (*BinariaComparar)(const void *a, const void *b);
typedef void (*BinariaImprimirDado)(const void *dado, FILE *saida);

typedef struct Binaria {
    BinariaNo *raiz;
    size_t tamanho;
    BinariaComparar comparar;
    BinariaLiberar liberar;
} Binaria;

/* Criação/destruição. Retorna NULL em falha de alocação. */
Binaria *binaria_criar(BinariaComparar comparar, BinariaLiberar liberar);
void binaria_destruir(Binaria *arvore);

/* Inserção em árvore completa (ordem de nível). 1 = sucesso, -1 = erro. */
int binaria_inserir(Binaria *arvore, void *dado);

/* Busca por chave usando a função de comparação. */
BinariaNo *binaria_buscar(const Binaria *arvore, const void *chave);

/* Acesso por índice em pré-ordem (0 é a raiz). NULL se índice inválido. */
void *binaria_obter(const Binaria *arvore, size_t indice_pre_ordem);

/*
 * Remoção genérica por chave.
 * O nó encontrado recebe o dado do nó mais profundo à direita e este é
 * desligado, preservando a forma de árvore completa. O dado do nó
 * removido é liberado pela função de liberação, se informada.
 * Retorna 1 se removeu, 0 se a chave não existe.
 */
int binaria_remover(Binaria *arvore, const void *chave);

/* Métricas. Altura em número de nós (árvore vazia = 0). */
size_t binaria_altura(const Binaria *arvore);
size_t binaria_tamanho(const Binaria *arvore);

/* Impressão hierárquica (com ramos) usando callback de impressão. */
void binaria_imprimir(const Binaria *arvore, FILE *saida,
                      BinariaImprimirDado imprimir);

/* Percursos recursivos. Retornam 0 em sucesso e -1 em falha de alocação. */
int binaria_pre_ordem_rec(const Binaria *arvore, BinariaVisita visita, void *ctx);
int binaria_em_ordem_rec(const Binaria *arvore, BinariaVisita visita, void *ctx);
int binaria_pos_ordem_rec(const Binaria *arvore, BinariaVisita visita, void *ctx);

/* Percursos iterativos (pilha explícita encapsulada). */
int binaria_pre_ordem_iter(const Binaria *arvore, BinariaVisita visita, void *ctx);
int binaria_em_ordem_iter(const Binaria *arvore, BinariaVisita visita, void *ctx);
int binaria_pos_ordem_iter(const Binaria *arvore, BinariaVisita visita, void *ctx);

/* Percurso em nível (BFS) usando fila interna. */
int binaria_nivel(const Binaria *arvore, BinariaVisita visita, void *ctx);


/* Exporta a árvore em formato DOT (Graphviz). */
void binaria_exportar_dot(const Binaria *arvore, FILE *saida,
                          BinariaImprimirDado imprimir);

#endif /* BINARIA_H */
