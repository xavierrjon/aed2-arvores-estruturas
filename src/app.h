/*
 * app.h - Gerenciador de arquivos e diretórios (Cenário A).
 *
 * A árvore n-ária mantém a hierarquia. Uma AVL indexa os caminhos completos
 * e armazena referências (não proprietárias) aos nós da árvore n-ária.
 */
#ifndef APP_H
#define APP_H

#include <stddef.h>
#include <stdio.h>

#include "avl.h"
#include "n_aria.h"

typedef struct App {
    NAria *fs;
    AVL *indice;
} App;

/* Cria a aplicação e inicializa a raiz "/" no índice AVL. */
App *app_criar(void);
void app_destruir(App *app);

/* Menu interativo no terminal. */
void app_menu(void);

/*
 * Executa comandos textuais (usados pelos testes e scripts):
 *   mkdir, touch, ls, find, path, rm, rmdir, rm -r, size, tree, count,
 *   info, dfs, bfs, convert, demo, help, quit.
 * Retorna 1 para continuar, 0 para sair, -1 para argumentos inválidos.
 */
int app_processar_comando(App *app, const char *linha, FILE *saida);

/* Executa um arquivo de comandos. Retorna 0 em sucesso, -1 em erro de E/S. */
int app_executar_script(App *app, const char *caminho_arquivo, FILE *saida);

/* Operações de domínio (retornam status da árvore n-ária). */
NAriaStatus app_criar_diretorio(App *app, const char *caminho);
NAriaStatus app_criar_arquivo(App *app, const char *caminho,
                              unsigned long tamanho);
NAriaStatus app_remover_arquivo(App *app, const char *caminho);
NAriaStatus app_remover_diretorio(App *app, const char *caminho,
                                  int recursivo, size_t *removidos);

NAriaNo *app_resolver(App *app, const char *caminho);
unsigned long app_tamanho(App *app, const char *caminho);

/* Busca tradicional (percorrendo a n-ária) e busca pelo índice AVL. */
NAriaNo *app_buscar_caminho_tradicional(App *app, const char *caminho,
                                        size_t *comparacoes,
                                        size_t *elementos_analisados);
NAriaNo *app_buscar_caminho_avl(App *app, const char *caminho,
                                size_t *comparacoes);

size_t app_buscar_nome(App *app, const char *nome, FILE *saida);
size_t app_contar_arquivos(App *app);
size_t app_contar_diretorios(App *app);

/* Verifica se todos os nós estão indexados e se o índice não tem extras. */
int app_validar_indice(App *app, char *erro, size_t tamanho_erro);

/* Acesso somente leitura para testes/experimentos. */
const NAria *app_fs(const App *app);
const AVL *app_indice(const App *app);

#endif /* APP_H */
