/*
 * n_aria.h - Árvore n-ária para o sistema de arquivos e diretórios.
 *
 * Representação: cada nó possui ponteiro para o primeiro filho e para o
 * próximo irmão (lista encadeada de filhos), além do ponteiro para o pai.
 * Nomes são únicos dentro do mesmo diretório (comparação case-sensitive).
 * O nó raiz é sempre um diretório e não pode ser removido.
 */
#ifndef N_ARIA_H
#define N_ARIA_H

#include <stddef.h>
#include <stdio.h>

typedef enum {
    N_ARIA_ARQUIVO = 0,
    N_ARIA_DIRETORIO = 1
} NAriaTipo;

typedef enum {
    N_ARIA_OK = 0,
    N_ARIA_ERRO_ARGUMENTO,
    N_ARIA_ERRO_NOME,
    N_ARIA_ERRO_EXISTE,
    N_ARIA_ERRO_NAO_EXISTE,
    N_ARIA_ERRO_TIPO,
    N_ARIA_ERRO_RAIZ,
    N_ARIA_ERRO_NAO_VAZIO,
    N_ARIA_ERRO_MEMORIA
} NAriaStatus;

typedef struct NAriaNo NAriaNo;

typedef struct NAria {
    NAriaNo *raiz;
    size_t quantidade;
    unsigned long proximo_id;
} NAria;

typedef void (*NAriaVisita)(NAriaNo *no, void *ctx);

const char *n_aria_strerror(NAriaStatus status);

/* Cria a árvore com um diretório raiz. nome_raiz NULL vira "raiz". */
NAria *n_aria_criar(const char *nome_raiz);
void n_aria_destruir(NAria *arvore);

NAriaNo *n_aria_raiz(const NAria *arvore);
const char *n_aria_nome(const NAriaNo *no);
NAriaTipo n_aria_tipo(const NAriaNo *no);
unsigned long n_aria_tamanho_arquivo(const NAriaNo *no);
unsigned long n_aria_tamanho_total(const NAriaNo *no);
size_t n_aria_num_filhos(const NAriaNo *no);
unsigned long n_aria_id(const NAriaNo *no);
NAriaNo *n_aria_pai(const NAriaNo *no);
NAriaNo *n_aria_primeiro_filho(const NAriaNo *no);
NAriaNo *n_aria_proximo_irmao(const NAriaNo *no);
size_t n_aria_quantidade(const NAria *arvore);
size_t n_aria_altura(const NAriaNo *no);

/* Busca um filho direto pelo nome. */
NAriaNo *n_aria_buscar_filho(const NAriaNo *pai, const char *nome,
                             size_t *comparacoes);

/*
 * Resolve um caminho absoluto ("/a/b"). Retorna NULL se não existir.
 * Se os ponteiros forem válidos, contabiliza comparações e elementos
 * analisados (nós/candidatos visitados).
 */
NAriaNo *n_aria_buscar_caminho(const NAria *arvore, const char *caminho,
                               size_t *comparacoes,
                               size_t *elementos_analisados);

/* Cria um diretório/arquivo; o diretório pai precisa existir. */
NAriaStatus n_aria_criar_diretorio(NAria *arvore, const char *caminho,
                                   NAriaNo **saida);
NAriaStatus n_aria_criar_arquivo(NAria *arvore, const char *caminho,
                                 unsigned long tamanho, NAriaNo **saida);

/*
 * Remove o elemento indicado pelo caminho. Diretórios não vazios só são
 * removidos se `recursivo` for diferente de zero. `removidos` recebe a
 * quantidade de nós efetivamente liberados (subárvore inteira).
 */
NAriaStatus n_aria_remover_caminho(NAria *arvore, const char *caminho,
                                   int recursivo, size_t *removidos);

/* Lista os filhos diretos em `saida`. Retorna a quantidade listada. */
size_t n_aria_listar(const NAriaNo *diretorio, FILE *saida);

/* Percursos na subárvore indicada (incluindo o nó inicial). */
void n_aria_dfs(const NAriaNo *no, NAriaVisita visita, void *ctx);
void n_aria_bfs(const NAriaNo *no, NAriaVisita visita, void *ctx);

/* Constrói o caminho absoluto. Retorna 1 em sucesso, 0 se faltar espaço. */
int n_aria_caminho(const NAriaNo *no, char *buffer, size_t tamanho);

/* Conta arquivos e diretórios da subárvore (inclui o nó inicial). */
void n_aria_contar(const NAriaNo *no, size_t *arquivos, size_t *diretorios);


/* Exporta a árvore n-ária em formato DOT (Graphviz). */
void n_aria_exportar_dot(const NAria *arvore, FILE *saida);

#endif /* N_ARIA_H */
