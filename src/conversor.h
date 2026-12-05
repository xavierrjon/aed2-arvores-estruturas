/*
 * conversor.h - Conversão da árvore n-ária para a representação binária
 * filho-esquerdo / irmão-direito (left-child right-sibling).
 *
 * Regras:
 *   - o primeiro filho de um nó vira seu filho esquerdo;
 *   - os demais irmãos formam a cadeia de filhos direitos;
 *   - o pré-ordem da árvore n-ária coincide com o pré-ordem da binária.
 */
#ifndef CONVERSOR_H
#define CONVERSOR_H

#include <stddef.h>
#include <stdio.h>

#include "n_aria.h"

typedef struct ConversorNo {
    const NAriaNo *origem;
    struct ConversorNo *esq; /* primeiro filho */
    struct ConversorNo *dir; /* próximo irmão */
} ConversorNo;

/* Converte a subárvore. Retorna NULL em falha de alocação. */
ConversorNo *conversor_de_n_aria(const NAriaNo *raiz);

void conversor_destruir(ConversorNo *raiz);
size_t conversor_tamanho(const ConversorNo *raiz);

/* Impressão da estrutura binária convertida (filho esquerdo/irmão direito). */
void conversor_imprimir(const ConversorNo *raiz, FILE *saida);

/* Impressão da árvore n-ária original, para comparação visual. */
void conversor_imprimir_n_aria(const NAriaNo *raiz, FILE *saida);

/*
 * Compara o pré-ordem da árvore n-ária com o pré-ordem da representação
 * binária. Retorna 1 se as sequências forem idênticas.
 */
int conversor_validar_equivalencia(const NAriaNo *raiz, char *erro,
                                   size_t tamanho_erro);


/* Exporta a representação binária convertida em formato DOT (Graphviz). */
void conversor_exportar_dot(const ConversorNo *raiz, FILE *saida);

#endif /* CONVERSOR_H */
