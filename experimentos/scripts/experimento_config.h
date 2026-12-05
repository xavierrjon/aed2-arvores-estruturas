/*
 * experimento_config.h - Configuração centralizada dos experimentos.
 *
 * Os valores abaixo são os padrões usados na metodologia experimental.
 * Eles podem ser sobrescritos, sem recompilar, pelas variáveis de ambiente
 * EXP_REPETICOES e EXP_INTERVALO_S ou pelas opções de linha de comando
 * --repeticoes N e --intervalo S aceitas pelos programas de experimento.
 *
 * O intervalo é sempre aplicado FORA das regiões cronometradas.
 */
#ifndef EXPERIMENTO_CONFIG_H
#define EXPERIMENTO_CONFIG_H

/* Quantidade de execuções independentes de cada cenário. */
#define NUM_REPETICOES 5

/* Intervalo, em segundos, entre execuções do mesmo cenário. */
#define INTERVALO_ENTRE_EXECUCOES_S 10

/* Sementes fixas: documentadas no README e repetíveis. */
#define SEMENTE_ARVORES 20240517u
#define SEMENTE_BTREE 20240518u
#define SEMENTE_APLICACAO 20240519u

#endif /* EXPERIMENTO_CONFIG_H */
