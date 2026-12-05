#!/usr/bin/env python3
"""Gera gráficos a partir dos CSVs consolidados dos experimentos.

Os gráficos representam médias (após o tratamento de outliers) e, quando
disponível, usam o desvio-padrão amostral como barra de erro. O script NÃO
executa benchmarks e NÃO inventa dados: se um CSV consolidado estiver ausente
ou incompleto, a execução termina com erro.
"""
from __future__ import annotations

import csv
import math
import sys
from pathlib import Path

try:
    import matplotlib

    matplotlib.use("Agg")
    import matplotlib.pyplot as plt
except ImportError:
    print(
        "matplotlib não instalado. Instale com: python3 -m pip install matplotlib",
        file=sys.stderr,
    )
    sys.exit(1)

BASE = Path(__file__).resolve().parent.parent
RESULTADOS = BASE / "resultados"
CONSOLIDADOS = RESULTADOS / "consolidados"
GRAFICOS = RESULTADOS / "graficos"


def ler_csv(nome: str, colunas: list[str]) -> list[dict[str, str]]:
    caminho = CONSOLIDADOS / nome
    if not caminho.exists():
        raise FileNotFoundError(f"CSV consolidado não encontrado: {caminho}")
    with caminho.open(newline="", encoding="utf-8") as arquivo:
        leitor = csv.DictReader(arquivo)
        if leitor.fieldnames is None:
            raise ValueError(f"CSV consolidado vazio: {caminho}")
        faltantes = [c for c in colunas if c not in leitor.fieldnames]
        if faltantes:
            raise ValueError(
                f"{caminho} sem colunas: {', '.join(faltantes)}"
            )
        linhas = [
            linha
            for linha in leitor
            if any((valor or "").strip() for valor in linha.values())
        ]
    if not linhas:
        raise ValueError(f"CSV consolidado sem dados: {caminho}")
    print(f"[ok] {nome}: {len(linhas)} cenário(s)")
    return linhas


def float_col(linha: dict[str, str], coluna: str) -> float:
    try:
        return float(linha[coluna])
    except (KeyError, TypeError, ValueError):
        return float("nan")


def erros_col(linhas: list[dict[str, str]], coluna: str) -> list[float]:
    erros = [float_col(linha, coluna) for linha in linhas]
    return [0.0 if math.isnan(valor) else valor for valor in erros]


def salvar(figura: plt.Figure, arquivo: str) -> None:
    figura.tight_layout()
    figura.savefig(GRAFICOS / arquivo, dpi=150)
    plt.close(figura)
    print(f"[gerado] {arquivo}")


def grafico_arvores(linhas: list[dict[str, str]]) -> None:
    estruturas = sorted({linha["estrutura"] for linha in linhas})
    cenarios = ["crescente", "aleatoria"]
    metricas = [
        ("altura", "Altura da árvore", "Altura (nós)", "grafico_altura.png"),
        (
            "comparacoes_medias",
            "Comparações médias por busca",
            "Comparações por busca",
            "grafico_comparacoes.png",
        ),
        (
            "tempo_insercao_s",
            "Tempo de inserção",
            "Tempo médio (s)",
            "grafico_tempo_insercao.png",
        ),
        (
            "tempo_busca_s",
            "Tempo de busca",
            "Tempo médio (s)",
            "grafico_tempo_busca.png",
        ),
    ]
    for coluna, titulo, rotulo_y, arquivo in metricas:
        figura, eixos = plt.subplots(1, 2, figsize=(12, 5), sharey=False)
        for eixo, cenario in zip(eixos, cenarios):
            for estrutura in estruturas:
                pontos = sorted(
                    (
                        int(linha["N"]),
                        float_col(linha, f"{coluna}_media"),
                        float_col(linha, f"{coluna}_dp"),
                    )
                    for linha in linhas
                    if linha["estrutura"] == estrutura
                    and linha["ordem_insercao"] == cenario
                )
                if not pontos:
                    continue
                xs = [p[0] for p in pontos]
                ys = [p[1] for p in pontos]
                es = [0.0 if math.isnan(p[2]) else p[2] for p in pontos]
                eixo.errorbar(
                    xs,
                    ys,
                    yerr=es,
                    marker="o",
                    capsize=3,
                    label=estrutura,
                )
            eixo.set_title(f"Inserção {cenario}")
            eixo.set_xlabel("N (chaves)")
            eixo.set_ylabel(rotulo_y)
            eixo.set_xscale("log")
            eixo.grid(True, alpha=0.3)
            eixo.legend()
        figura.suptitle(f"BST × AVL × Rubro-Negra — {titulo} (média ± DP)")
        salvar(figura, arquivo)


def grafico_btree(linhas: list[dict[str, str]]) -> None:
    ordenadas = sorted(linhas, key=lambda linha: int(linha["ordem"]))
    ordens = [linha["ordem"] for linha in ordenadas]
    n = ordenadas[0].get("N", "?")
    metricas = [
        (
            "altura",
            "Altura da árvore B",
            "Altura (nós)",
            "grafico_btree_altura.png",
        ),
        (
            "nos_visitados_medios",
            "Nós visitados por busca",
            "Nós visitados (média)",
            "grafico_btree_visitados.png",
        ),
    ]
    for coluna, titulo, rotulo_y, arquivo in metricas:
        medias = [float_col(linha, f"{coluna}_media") for linha in ordenadas]
        erros = erros_col(ordenadas, f"{coluna}_dp")
        figura, eixo = plt.subplots(figsize=(8, 5))
        eixo.bar(
            [f"Ordem {ordem}" for ordem in ordens],
            medias,
            yerr=erros,
            capsize=4,
            color="#4C78A8",
        )
        eixo.set_xlabel("Ordem da Árvore B")
        eixo.set_ylabel(rotulo_y)
        eixo.set_title(f"Árvore B — {titulo} (N={n}, média ± DP)")
        eixo.grid(True, axis="y", alpha=0.3)
        salvar(figura, arquivo)


def grafico_aplicacao(linhas: list[dict[str, str]]) -> None:
    ordenadas = sorted(linhas, key=lambda linha: linha["abordagem"])
    abordagens = [linha["abordagem"] for linha in ordenadas]
    detalhe = (
        f"N={ordenadas[0].get('elementos_cadastrados', '?')}, "
        f"consultas={ordenadas[0].get('consultas', '?')}"
    )
    metricas = [
        (
            "tempo_total_s",
            "Tempo total de busca",
            "Tempo total (s)",
            "grafico_aplicacao_tempo.png",
        ),
        (
            "comparacoes_medias",
            "Comparações médias por consulta",
            "Comparações por consulta",
            "grafico_aplicacao_comparacoes.png",
        ),
    ]
    cores = ["#F58518", "#54A24B"]
    for coluna, titulo, rotulo_y, arquivo in metricas:
        medias = [float_col(linha, f"{coluna}_media") for linha in ordenadas]
        erros = erros_col(ordenadas, f"{coluna}_dp")
        figura, eixo = plt.subplots(figsize=(8, 5))
        eixo.bar(
            abordagens,
            medias,
            yerr=erros,
            capsize=4,
            color=cores[: len(abordagens)],
        )
        eixo.set_xlabel("Abordagem")
        eixo.set_ylabel(rotulo_y)
        eixo.set_title(
            f"Busca tradicional × índice AVL — {titulo} ({detalhe}, média ± DP)"
        )
        eixo.grid(True, axis="y", alpha=0.3)
        salvar(figura, arquivo)


def grafico_conversao(linhas: list[dict[str, str]]) -> None:
    linha = linhas[0]
    media = float_col(linha, "tempo_conversao_s_media")
    desvio = float_col(linha, "tempo_conversao_s_dp")
    if math.isnan(desvio):
        desvio = 0.0
    nos = float_col(linha, "nos_convertidos_media")
    validas = linha.get("execucoes_validas", "?")
    figura, eixo = plt.subplots(figsize=(8, 5))
    eixo.bar(
        ["Conversão N-ária → LCRS"],
        [media],
        yerr=[desvio],
        capsize=4,
        color="#B279A2",
    )
    eixo.set_ylabel("Tempo de conversão (s)")
    eixo.set_title(
        "Conversão N-ária → LCRS — tempo médio ± DP "
        f"({nos:.0f} nós, execuções válidas={validas})"
    )
    eixo.grid(True, axis="y", alpha=0.3)
    salvar(figura, "grafico_conversao_tempo.png")


def main() -> int:
    GRAFICOS.mkdir(parents=True, exist_ok=True)
    try:
        arvores = ler_csv(
            "resultados_arvores.csv",
            [
                "estrutura",
                "N",
                "ordem_insercao",
                "altura_media",
                "altura_dp",
                "comparacoes_medias_media",
                "comparacoes_medias_dp",
                "tempo_insercao_s_media",
                "tempo_insercao_s_dp",
                "tempo_busca_s_media",
                "tempo_busca_s_dp",
            ],
        )
        btree = ler_csv(
            "resultados_btree.csv",
            [
                "ordem",
                "N",
                "altura_media",
                "altura_dp",
                "nos_visitados_medios_media",
                "nos_visitados_medios_dp",
            ],
        )
        aplicacao = ler_csv(
            "resultados_aplicacao.csv",
            [
                "abordagem",
                "elementos_cadastrados",
                "consultas",
                "tempo_total_s_media",
                "tempo_total_s_dp",
                "comparacoes_medias_media",
                "comparacoes_medias_dp",
            ],
        )
        conversao = ler_csv(
            "resultados_conversao.csv",
            [
                "execucoes_validas",
                "tempo_conversao_s_media",
                "tempo_conversao_s_dp",
                "nos_convertidos_media",
            ],
        )
    except (FileNotFoundError, ValueError) as erro:
        print(f"[erro] {erro}", file=sys.stderr)
        return 1

    grafico_arvores(arvores)
    grafico_btree(btree)
    grafico_aplicacao(aplicacao)
    grafico_conversao(conversao)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
