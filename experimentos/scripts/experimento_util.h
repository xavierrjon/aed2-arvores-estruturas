/*
 * experimento_util.h - Utilitários comuns aos programas de experimento.
 *
 * Este cabeçalho é "header-only" (funções static inline) para que cada
 * experimento continue sendo compilado como um único arquivo .c, sem alterar
 * a regra genérica do Makefile.
 */
#ifndef EXPERIMENTO_UTIL_H
#define EXPERIMENTO_UTIL_H

#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <time.h>

#include "experimento_config.h"

typedef struct ExpOpcoes {
    unsigned int repeticoes;
    unsigned int intervalo_s;
    const char *csv;
} ExpOpcoes;

/* Relógio monotônico: não sofre ajustes de horário do sistema. */
static inline double exp_agora(void)
{
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0) {
        return 0.0;
    }
    return (double)ts.tv_sec + (double)ts.tv_nsec / 1000000000.0;
}

/* Espera inteira, fora de qualquer região cronometrada. */
static inline void exp_dormir(unsigned int segundos)
{
    struct timespec restante;
    if (segundos == 0) {
        return;
    }
    restante.tv_sec = (time_t)segundos;
    restante.tv_nsec = 0;
    while (nanosleep(&restante, &restante) != 0) {
        if (errno != EINTR) {
            break;
        }
    }
}

static inline int exp_parse_uint(const char *texto, unsigned int *saida)
{
    char *fim = NULL;
    unsigned long valor;
    if (texto == NULL || saida == NULL || *texto == '\0') {
        return 0;
    }
    errno = 0;
    valor = strtoul(texto, &fim, 10);
    if (errno != 0 || fim == texto || *fim != '\0' || valor > UINT_MAX) {
        return 0;
    }
    *saida = (unsigned int)valor;
    return 1;
}

static inline unsigned int exp_env_uint(const char *nome,
                                        unsigned int padrao)
{
    const char *texto = getenv(nome);
    unsigned int valor;
    if (texto != NULL && exp_parse_uint(texto, &valor)) {
        return valor;
    }
    return padrao;
}

static inline void exp_opcoes_iniciar(ExpOpcoes *opcoes,
                                      const char *csv_padrao)
{
    opcoes->repeticoes = exp_env_uint("EXP_REPETICOES", NUM_REPETICOES);
    opcoes->intervalo_s =
        exp_env_uint("EXP_INTERVALO_S", INTERVALO_ENTRE_EXECUCOES_S);
    opcoes->csv = csv_padrao;
}

/*
 * Processa opções comuns. Retorna:
 *   0  = argumentos válidos;
 *   1  = --help foi pedido;
 *  -1  = argumento inválido.
 * Argumentos posicionais são tratados como caminho do CSV (compatibilidade
 * com a invocação antiga dos experimentos).
 */
static inline int exp_processar_args(ExpOpcoes *opcoes, int argc, char **argv)
{
    int i;
    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--help") == 0) {
            return 1;
        } else if (strcmp(argv[i], "--repeticoes") == 0) {
            if (i + 1 >= argc ||
                !exp_parse_uint(argv[i + 1], &opcoes->repeticoes)) {
                return -1;
            }
            i++;
        } else if (strcmp(argv[i], "--intervalo") == 0) {
            if (i + 1 >= argc ||
                !exp_parse_uint(argv[i + 1], &opcoes->intervalo_s)) {
                return -1;
            }
            i++;
        } else if (strcmp(argv[i], "--csv") == 0) {
            if (i + 1 >= argc) {
                return -1;
            }
            opcoes->csv = argv[i + 1];
            i++;
        } else if (argv[i][0] == '-') {
            return -1;
        } else {
            opcoes->csv = argv[i];
        }
    }
    if (opcoes->repeticoes == 0) {
        return -1;
    }
    return 0;
}

/*
 * Cria, se necessário, os diretórios que antecedem o arquivo indicado.
 * Evita depender de `mkdir -p` quando um binário é executado manualmente.
 */
static inline int exp_criar_pastas_do_arquivo(const char *caminho_arquivo)
{
    char copia[1024];
    char *barra;
    char *p;
    size_t tamanho;

    if (caminho_arquivo == NULL) {
        return 0;
    }
    tamanho = strlen(caminho_arquivo);
    if (tamanho == 0 || tamanho >= sizeof(copia)) {
        return 0;
    }
    memcpy(copia, caminho_arquivo, tamanho + 1);
    barra = strrchr(copia, '/');
    if (barra == NULL) {
        return 1;
    }
    *barra = '\0';
    if (copia[0] == '\0') {
        return 1; /* o arquivo está na raiz */
    }
    for (p = copia + 1;; p++) {
        if (*p == '/' || *p == '\0') {
            char salvo = *p;
            *p = '\0';
            if (mkdir(copia, 0777) != 0 && errno != EEXIST) {
                return 0;
            }
            *p = salvo;
            if (salvo == '\0') {
                break;
            }
        }
    }
    return 1;
}

static inline void exp_imprimir_config(const char *nome,
                                       const ExpOpcoes *opcoes)
{
    printf("%s\n", nome);
    printf("  repetições por cenário: %u\n", opcoes->repeticoes);
    printf("  intervalo entre repetições: %u s\n", opcoes->intervalo_s);
    printf("  CSV bruto: %s\n", opcoes->csv);
    fflush(stdout);
}

/* Valor inteiro simples (aceita apenas 0/1) usado nas colunas de validade. */
static inline int exp_parse_bool(const char *texto)
{
    return texto != NULL && strcmp(texto, "1") == 0;
}

#endif /* EXPERIMENTO_UTIL_H */
