/*
 * Experimento 4: busca tradicional na árvore n-ária versus busca no índice AVL.
 *
 * Metodologia:
 *   - a mesma hierarquia e a mesma sequência de consultas são usadas nas duas
 *     abordagens e em todas as repetições;
 *   - cada repetição constrói uma aplicação nova (dados + índice AVL), mede o
 *     tempo de construção separadamente e destrói tudo ao final;
 *   - o tempo de busca não inclui criação de dados nem construção do índice;
 *   - intervalo de 10 s entre repetições, fora das regiões cronometradas.
 *
 * Uso:
 *   exp_aplicacao [quantidade_de_arquivos] [caminho_csv]
 *   exp_aplicacao [--arquivos N] [--repeticoes N] [--intervalo S]
 *                 [--csv CAMINHO]
 *
 * Padrão: 10.000 arquivos em 100 diretórios, consultando todos os elementos.
 * Saída bruta:
 *   experimentos/resultados/brutos/resultados_aplicacao_brutos.csv
 */
#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../../src/app.h"
#include "experimento_config.h"
#include "experimento_util.h"

#define QTD_DIRETORIOS 100
#define CSV_PADRAO \
    "experimentos/resultados/brutos/resultados_aplicacao_brutos.csv"

static size_t aleatorio(size_t limite)
{
    unsigned long long r;
    if (limite == 0) {
        return 0;
    }
    r = ((unsigned long long)(unsigned)rand() << 30) ^
        ((unsigned long long)(unsigned)rand() << 15) ^
        (unsigned long long)(unsigned)rand();
    return (size_t)(r % limite);
}

static void embaralhar(char **vetor, size_t n)
{
    size_t i;
    for (i = n; i > 1; i--) {
        size_t j = aleatorio(i);
        char *tmp = vetor[i - 1];
        vetor[i - 1] = vetor[j];
        vetor[j] = tmp;
    }
}

static char *duplicar(const char *texto)
{
    size_t n = strlen(texto) + 1;
    char *copia = (char *)malloc(n);
    if (copia != NULL) {
        memcpy(copia, texto, n);
    }
    return copia;
}

static void liberar_caminhos(char **caminhos, size_t total)
{
    size_t i;
    if (caminhos == NULL) {
        return;
    }
    for (i = 0; i < total; i++) {
        free(caminhos[i]);
    }
    free(caminhos);
}

static char **criar_caminhos(size_t arquivos_por_dir, size_t *total_saida)
{
    size_t arquivos = QTD_DIRETORIOS * arquivos_por_dir;
    size_t total = QTD_DIRETORIOS + arquivos;
    char **caminhos = (char **)malloc(total * sizeof(*caminhos));
    char caminho[256];
    size_t d;
    size_t i;
    size_t indice = 0;

    if (caminhos == NULL) {
        return NULL;
    }
    for (i = 0; i < total; i++) {
        caminhos[i] = NULL;
    }
    /* Primeiro os diretórios (os arquivos dependem deles). */
    for (d = 0; d < QTD_DIRETORIOS; d++) {
        snprintf(caminho, sizeof(caminho), "/d%03zu", d);
        caminhos[indice] = duplicar(caminho);
        if (caminhos[indice] == NULL) {
            liberar_caminhos(caminhos, total);
            return NULL;
        }
        indice++;
    }
    for (d = 0; d < QTD_DIRETORIOS; d++) {
        for (i = 0; i < arquivos_por_dir; i++) {
            snprintf(caminho, sizeof(caminho), "/d%03zu/f%05zu.bin", d, i);
            caminhos[indice] = duplicar(caminho);
            if (caminhos[indice] == NULL) {
                liberar_caminhos(caminhos, total);
                return NULL;
            }
            indice++;
        }
    }
    *total_saida = total;
    return caminhos;
}

static App *construir_app(char **caminhos, size_t arquivos_por_dir,
                          double *tempo_construcao_s, char *erro,
                          size_t tamanho_erro)
{
    App *app = app_criar();
    size_t d;
    size_t i;
    size_t indice = QTD_DIRETORIOS;
    double inicio;

    if (app == NULL) {
        snprintf(erro, tamanho_erro, "falha ao criar a aplicação");
        return NULL;
    }

    inicio = exp_agora();
    for (d = 0; d < QTD_DIRETORIOS; d++) {
        if (app_criar_diretorio(app, caminhos[d]) != N_ARIA_OK) {
            snprintf(erro, tamanho_erro, "falha ao criar diretório %s",
                     caminhos[d]);
            app_destruir(app);
            return NULL;
        }
    }
    for (d = 0; d < QTD_DIRETORIOS; d++) {
        for (i = 0; i < arquivos_por_dir; i++) {
            if (app_criar_arquivo(app, caminhos[indice],
                                  (unsigned long)(i * 37 + 1)) != N_ARIA_OK) {
                snprintf(erro, tamanho_erro, "falha ao criar arquivo %s",
                         caminhos[indice]);
                app_destruir(app);
                return NULL;
            }
            indice++;
        }
    }
    *tempo_construcao_s = exp_agora() - inicio;

    if (!app_validar_indice(app, erro, tamanho_erro)) {
        app_destruir(app);
        return NULL;
    }
    return app;
}

static void buscar_tradicional(App *app, char **consultas,
                               size_t total_consultas, NAriaNo **achados,
                               size_t *comparacoes, size_t *elementos,
                               size_t *encontrados, double *tempo_s)
{
    size_t i;
    size_t total_comparacoes = 0;
    size_t total_elementos = 0;
    size_t total_encontrados = 0;
    double inicio = exp_agora();

    for (i = 0; i < total_consultas; i++) {
        size_t comp = 0;
        size_t elem = 0;
        NAriaNo *no = app_buscar_caminho_tradicional(app, consultas[i], &comp,
                                                     &elem);
        total_comparacoes += comp;
        total_elementos += elem;
        achados[i] = no;
        if (no != NULL) {
            total_encontrados++;
        }
    }
    *tempo_s = exp_agora() - inicio;
    *comparacoes = total_comparacoes;
    *elementos = total_elementos;
    *encontrados = total_encontrados;
}

static void buscar_avl(App *app, char **consultas, NAriaNo **achados_trad,
                       size_t total_consultas, size_t *comparacoes,
                       size_t *elementos, size_t *encontrados,
                       size_t *divergencias, double *tempo_s)
{
    size_t i;
    size_t total_comparacoes = 0;
    size_t total_encontrados = 0;
    size_t total_divergencias = 0;
    double inicio = exp_agora();

    for (i = 0; i < total_consultas; i++) {
        size_t comp = 0;
        NAriaNo *no = app_buscar_caminho_avl(app, consultas[i], &comp);
        total_comparacoes += comp;
        if (no != NULL) {
            total_encontrados++;
        }
        if (no != achados_trad[i]) {
            total_divergencias++;
        }
    }
    *tempo_s = exp_agora() - inicio;
    *comparacoes = total_comparacoes;
    /* Na AVL, cada comparação corresponde a um nó visitado. */
    *elementos = total_comparacoes;
    *encontrados = total_encontrados;
    *divergencias = total_divergencias;
}

static void imprimir_linha(FILE *csv, const char *abordagem,
                           unsigned int execucao, size_t elementos_cadastrados,
                           size_t consultas, double tempo_construcao,
                           double tempo_total, size_t comparacoes,
                           double elementos_analisados, int valido)
{
    fprintf(csv, "%s,%u,%zu,%zu,%.9f,%.9f,%.9f,%.9f,%.9f,%d\n", abordagem,
            execucao, elementos_cadastrados, consultas, tempo_construcao,
            tempo_total, tempo_total / (double)consultas,
            (double)comparacoes / (double)consultas,
            elementos_analisados / (double)consultas, valido ? 1 : 0);
}

int main(int argc, char **argv)
{
    size_t arquivos = 10000;
    ExpOpcoes opcoes;
    const char *caminho_csv = CSV_PADRAO;
    size_t arquivos_por_dir;
    size_t total_consultas = 0;
    char **caminhos = NULL;
    char **consultas = NULL;
    NAriaNo **achados_trad = NULL;
    FILE *csv;
    unsigned int repeticao;
    int posicionais = 0;
    int i;
    int falhou = 0;

    exp_opcoes_iniciar(&opcoes, CSV_PADRAO);
    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--help") == 0) {
            printf("Uso: %s [quantidade_de_arquivos] [caminho_csv]\n", argv[0]);
            printf("     %s [--arquivos N] [--repeticoes N] [--intervalo S] "
                   "[--csv CAMINHO]\n",
                   argv[0]);
            return 0;
        } else if (strcmp(argv[i], "--arquivos") == 0) {
            unsigned int valor;
            if (i + 1 >= argc || !exp_parse_uint(argv[i + 1], &valor)) {
                fprintf(stderr, "Quantidade de arquivos inválida\n");
                return 1;
            }
            arquivos = (size_t)valor;
            i++;
        } else if (strcmp(argv[i], "--repeticoes") == 0) {
            if (i + 1 >= argc ||
                !exp_parse_uint(argv[i + 1], &opcoes.repeticoes)) {
                fprintf(stderr, "Número de repetições inválido\n");
                return 1;
            }
            i++;
        } else if (strcmp(argv[i], "--intervalo") == 0) {
            if (i + 1 >= argc ||
                !exp_parse_uint(argv[i + 1], &opcoes.intervalo_s)) {
                fprintf(stderr, "Intervalo inválido\n");
                return 1;
            }
            i++;
        } else if (strcmp(argv[i], "--csv") == 0) {
            if (i + 1 >= argc) {
                fprintf(stderr, "Caminho do CSV ausente\n");
                return 1;
            }
            caminho_csv = argv[i + 1];
            i++;
        } else if (argv[i][0] == '-') {
            fprintf(stderr, "Argumento inválido: %s\n", argv[i]);
            return 1;
        } else if (posicionais == 0) {
            unsigned int valor;
            if (!exp_parse_uint(argv[i], &valor)) {
                fprintf(stderr, "Quantidade de arquivos inválida\n");
                return 1;
            }
            arquivos = (size_t)valor;
            posicionais++;
        } else if (posicionais == 1) {
            caminho_csv = argv[i];
            posicionais++;
        } else {
            fprintf(stderr, "Argumento posicional extra: %s\n", argv[i]);
            return 1;
        }
    }
    if (opcoes.repeticoes == 0) {
        fprintf(stderr, "O número de repetições deve ser maior que zero\n");
        return 1;
    }
    if (arquivos < QTD_DIRETORIOS) {
        fprintf(stderr, "Quantidade inválida (mínimo %d)\n", QTD_DIRETORIOS);
        return 1;
    }
    opcoes.csv = caminho_csv;
    if (!exp_criar_pastas_do_arquivo(opcoes.csv)) {
        fprintf(stderr, "Não foi possível criar as pastas de %s\n", opcoes.csv);
        return 1;
    }
    exp_imprimir_config("Experimento 4: busca tradicional × índice AVL",
                        &opcoes);

    arquivos_por_dir = arquivos / QTD_DIRETORIOS;
    if (arquivos_por_dir == 0) {
        arquivos_por_dir = 1;
    }
    caminhos = criar_caminhos(arquivos_por_dir, &total_consultas);
    if (caminhos == NULL) {
        fprintf(stderr, "Memória insuficiente ao criar os caminhos\n");
        return 1;
    }
    consultas = (char **)malloc(total_consultas * sizeof(*consultas));
    achados_trad = (NAriaNo **)malloc(total_consultas * sizeof(*achados_trad));
    if (consultas == NULL || achados_trad == NULL) {
        fprintf(stderr, "Memória insuficiente ao preparar as consultas\n");
        free(consultas);
        free(achados_trad);
        liberar_caminhos(caminhos, total_consultas);
        return 1;
    }
    for (i = 0; (size_t)i < total_consultas; i++) {
        consultas[i] = caminhos[i];
    }
    srand(SEMENTE_APLICACAO);
    embaralhar(consultas, total_consultas);

    csv = fopen(opcoes.csv, "w");
    if (csv == NULL) {
        fprintf(stderr, "Não foi possível abrir %s\n", opcoes.csv);
        free(consultas);
        free(achados_trad);
        liberar_caminhos(caminhos, total_consultas);
        return 1;
    }
    fprintf(csv,
            "abordagem,execucao,elementos_cadastrados,consultas,"
            "tempo_construcao_s,tempo_total_s,tempo_medio_s,"
            "comparacoes_medias,elementos_analisados_medios,valido\n");

    for (repeticao = 1; repeticao <= opcoes.repeticoes; repeticao++) {
        char erro[256];
        double tempo_construcao = 0.0;
        double tempo_trad = 0.0;
        double tempo_avl = 0.0;
        size_t comp_trad = 0;
        size_t elem_trad = 0;
        size_t encontrados_trad = 0;
        size_t comp_avl = 0;
        size_t elem_avl = 0;
        size_t encontrados_avl = 0;
        size_t divergencias = 0;
        size_t elementos_cadastrados;
        App *app = construir_app(caminhos, arquivos_por_dir, &tempo_construcao,
                                 erro, sizeof(erro));
        int valido;

        if (app == NULL) {
            fprintf(stderr, "Repetição %u inválida: %s\n", repeticao, erro);
            fprintf(csv, "tradicional,%u,0,%zu,%.9f,0.000000000,0.000000000,"
                         "0.000000000,0.000000000,0\n",
                    repeticao, total_consultas, tempo_construcao);
            fprintf(csv, "AVL,%u,0,%zu,%.9f,0.000000000,0.000000000,"
                         "0.000000000,0.000000000,0\n",
                    repeticao, total_consultas, tempo_construcao);
            fclose(csv);
            free(consultas);
            free(achados_trad);
            liberar_caminhos(caminhos, total_consultas);
            return 1;
        }

        elementos_cadastrados = n_aria_quantidade(app_fs(app));
        buscar_tradicional(app, consultas, total_consultas, achados_trad,
                           &comp_trad, &elem_trad, &encontrados_trad,
                           &tempo_trad);
        buscar_avl(app, consultas, achados_trad, total_consultas, &comp_avl,
                   &elem_avl, &encontrados_avl, &divergencias, &tempo_avl);

        valido = encontrados_trad == total_consultas &&
                 encontrados_avl == total_consultas && divergencias == 0;
        imprimir_linha(csv, "tradicional", repeticao, elementos_cadastrados,
                       total_consultas, tempo_construcao, tempo_trad, comp_trad,
                       (double)elem_trad, valido);
        imprimir_linha(csv, "AVL", repeticao, elementos_cadastrados,
                       total_consultas, tempo_construcao, tempo_avl, comp_avl,
                       (double)elem_avl, valido);
        fflush(csv);

        printf("  execução %u: elementos=%zu, consultas=%zu, "
               "construção=%.9f s\n",
               repeticao, elementos_cadastrados, total_consultas,
               tempo_construcao);
        printf("    tradicional: encontrados=%zu, tempo=%.9f s, "
               "comparações médias=%.6f, elementos médios=%.6f\n",
               encontrados_trad, tempo_trad,
               (double)comp_trad / (double)total_consultas,
               (double)elem_trad / (double)total_consultas);
        printf("    AVL: encontrados=%zu, tempo=%.9f s, comparações médias=%.6f, "
               "elementos médios=%.6f, divergências=%zu\n",
               encontrados_avl, tempo_avl,
               (double)comp_avl / (double)total_consultas,
               (double)elem_avl / (double)total_consultas, divergencias);
        fflush(stdout);

        if (!valido) {
            fprintf(stderr,
                    "Repetição %u inválida: buscas divergentes ou incompletas\n",
                    repeticao);
            falhou = 1;
        }

        app_destruir(app);
        if (falhou) {
            break;
        }
        if (repeticao < opcoes.repeticoes) {
            printf("  aguardando %u s antes da próxima execução\n",
                   opcoes.intervalo_s);
            fflush(stdout);
            exp_dormir(opcoes.intervalo_s);
        }
    }

    fclose(csv);
    free(consultas);
    free(achados_trad);
    liberar_caminhos(caminhos, total_consultas);
    if (falhou) {
        fprintf(stderr, "Experimento 4 falhou.\n");
        return 1;
    }
    printf("\nResultados brutos salvos em %s\n", opcoes.csv);
    return 0;
}
