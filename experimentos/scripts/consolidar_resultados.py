#!/usr/bin/env python3
"""Consolida os CSVs brutos dos experimentos com tratamento de outliers.

Metodologia estatística:
  - os valores de cada métrica são ordenados;
  - Q1 e Q3 usam interpolação linear na posição (n - 1) * p, com p = 0,25
    e p = 0,75 (com 5 valores, Q1 é o 2º e Q3 é o 4º valor ordenado);
  - IQR = Q3 - Q1;
  - limites: Q1 - 1,5 * IQR e Q3 + 1,5 * IQR;
  - valores fora dos limites são registrados como possíveis outliers e
    excluídos somente das estatísticas finais;
  - média aritmética e desvio-padrão amostral são calculados sobre os valores
    mantidos;
  - os dados brutos nunca são alterados.

O script lê somente CSVs existentes e não inventa dados. Se um arquivo bruto
estiver ausente, vazio ou incompleto, a execução termina com erro.
"""
from __future__ import annotations

import argparse
import csv
import math
import os
import sys
from pathlib import Path

BASE = Path(__file__).resolve().parent.parent
RESULTADOS = BASE / "resultados"
BRUTOS = RESULTADOS / "brutos"
CONSOLIDADOS = RESULTADOS / "consolidados"

EXPERIMENTOS = {
    "arvores": {
        "rotulo": "Experimento 1 (BST × AVL × Rubro-Negra)",
        "bruto": "resultados_arvores_brutos.csv",
        "consolidado": "resultados_arvores.csv",
        "chaves": ["estrutura", "N", "ordem_insercao"],
        "metricas": [
            "altura",
            "comparacoes_medias",
            "tempo_insercao_s",
            "tempo_busca_s",
        ],
        "validade": "valido",
    },
    "btree": {
        "rotulo": "Experimento 2 (Árvore B)",
        "bruto": "resultados_btree_brutos.csv",
        "consolidado": "resultados_btree.csv",
        "chaves": ["ordem", "N"],
        "metricas": [
            "altura",
            "nos_visitados_medios",
            "tempo_busca_s",
            "nos_totais",
        ],
        "validade": "valido",
    },
    "conversao": {
        "rotulo": "Experimento 3 (conversão LCRS)",
        "bruto": "resultados_conversao_brutos.csv",
        "consolidado": "resultados_conversao.csv",
        "chaves": [],
        "metricas": ["tempo_conversao_s", "nos_convertidos"],
        "validade": "validado",
    },
    "aplicacao": {
        "rotulo": "Experimento 4 (busca tradicional × índice AVL)",
        "bruto": "resultados_aplicacao_brutos.csv",
        "consolidado": "resultados_aplicacao.csv",
        "chaves": ["abordagem", "elementos_cadastrados", "consultas"],
        "metricas": [
            "tempo_construcao_s",
            "tempo_total_s",
            "tempo_medio_s",
            "comparacoes_medias",
            "elementos_analisados_medios",
        ],
        "validade": "valido",
    },
}


def ler_csv(caminho: Path, colunas_obrigatorias: list[str]) -> list[dict[str, str]]:
    if not caminho.exists():
        raise FileNotFoundError(f"CSV bruto não encontrado: {caminho}")
    with caminho.open(newline="", encoding="utf-8") as arquivo:
        leitor = csv.DictReader(arquivo)
        if leitor.fieldnames is None:
            raise ValueError(f"CSV bruto vazio: {caminho}")
        faltantes = [c for c in colunas_obrigatorias if c not in leitor.fieldnames]
        if faltantes:
            raise ValueError(
                f"CSV bruto {caminho} sem colunas: {', '.join(faltantes)}"
            )
        linhas = [
            linha
            for linha in leitor
            if any((valor or "").strip() for valor in linha.values())
        ]
    if not linhas:
        raise ValueError(f"CSV bruto sem dados: {caminho}")
    return linhas


def quartil(valores_ordenados: list[float], probabilidade: float) -> float:
    """Quartil por interpolação linear na posição (n - 1) * p."""
    if not valores_ordenados:
        raise ValueError("não é possível calcular quartil sem valores")
    n = len(valores_ordenados)
    if n == 1:
        return valores_ordenados[0]
    posicao = (n - 1) * probabilidade
    inferior = math.floor(posicao)
    superior = math.ceil(posicao)
    if inferior == superior:
        return valores_ordenados[inferior]
    fracao = posicao - inferior
    return (
        valores_ordenados[inferior] * (1.0 - fracao)
        + valores_ordenados[superior] * fracao
    )


def calcular_estatisticas(valores: list[float]) -> dict[str, object]:
    ordenados = sorted(float(v) for v in valores)
    q1 = quartil(ordenados, 0.25)
    q3 = quartil(ordenados, 0.75)
    iqr = q3 - q1
    limite_inferior = q1 - 1.5 * iqr
    limite_superior = q3 + 1.5 * iqr

    # Tolera pequenos erros de arredondamento dos CSVs.
    escala = max(
        1.0,
        abs(q1),
        abs(q3),
        abs(iqr),
        abs(limite_inferior),
        abs(limite_superior),
    )
    epsilon = 1e-12 * escala

    outliers = [
        v
        for v in ordenados
        if v < limite_inferior - epsilon or v > limite_superior + epsilon
    ]
    validos = [
        v
        for v in ordenados
        if limite_inferior - epsilon <= v <= limite_superior + epsilon
    ]
    if not validos:
        raise ValueError("todas as medições foram classificadas como outliers")

    media = sum(validos) / len(validos)
    if len(validos) >= 2:
        variancia = sum((v - media) ** 2 for v in validos) / (len(validos) - 1)
        desvio_padrao = math.sqrt(variancia)
    else:
        desvio_padrao = 0.0

    return {
        "media": media,
        "dp": desvio_padrao,
        "min": min(validos),
        "max": max(validos),
        "validas": len(validos),
        "outliers": outliers,
        "q1": q1,
        "q3": q3,
        "iqr": iqr,
        "limite_inferior": limite_inferior,
        "limite_superior": limite_superior,
    }


def formatar(valor: float) -> str:
    return f"{valor:.9f}"


def validar_linha(linha: dict[str, str], coluna: str | None) -> bool:
    if coluna is None:
        return True
    valor = (linha.get(coluna) or "").strip()
    return valor == "1"


def consolidar_experimento(
    nome: str,
    config: dict[str, object],
    min_execucoes: int,
) -> tuple[int, int, int]:
    chaves: list[str] = config["chaves"]  # type: ignore[assignment]
    metricas: list[str] = config["metricas"]  # type: ignore[assignment]
    coluna_validade = config["validade"]  # type: ignore[assignment]

    colunas_obrigatorias = list(chaves) + list(metricas)
    if coluna_validade:
        colunas_obrigatorias.append(coluna_validade)

    caminho_bruto = BRUTOS / str(config["bruto"])
    caminho_consolidado = CONSOLIDADOS / str(config["consolidado"])
    linhas = ler_csv(caminho_bruto, colunas_obrigatorias)

    grupos: dict[tuple[str, ...], list[dict[str, str]]] = {}
    for linha in linhas:
        chave = tuple((linha.get(c) or "").strip() for c in chaves)
        grupos.setdefault(chave, []).append(linha)

    colunas_saida = list(chaves) + ["execucoes", "execucoes_validas"]
    for metrica in metricas:
        colunas_saida.extend(
            [
                f"{metrica}_media",
                f"{metrica}_dp",
                f"{metrica}_min",
                f"{metrica}_max",
                f"{metrica}_validas",
                f"{metrica}_outliers",
                f"{metrica}_valores_outliers",
            ]
        )

    registros: list[dict[str, str]] = []
    total_outliers = 0
    for chave, linhas_grupo in sorted(grupos.items()):
        execucoes = len(linhas_grupo)
        validas_execucoes = [
            linha
            for linha in linhas_grupo
            if validar_linha(linha, coluna_validade)
        ]
        if execucoes < min_execucoes:
            raise ValueError(
                f"{config['rotulo']}: cenário {chave} tem apenas "
                f"{execucoes} execuções (mínimo {min_execucoes})"
            )
        if not validas_execucoes:
            raise ValueError(
                f"{config['rotulo']}: cenário {chave} não possui execuções válidas"
            )

        registro: dict[str, str] = {}
        for indice, coluna in enumerate(chaves):
            registro[coluna] = chave[indice]
        registro["execucoes"] = str(execucoes)
        registro["execucoes_validas"] = str(len(validas_execucoes))

        for metrica in metricas:
            valores = []
            for linha in validas_execucoes:
                texto = (linha.get(metrica) or "").strip()
                if texto == "":
                    raise ValueError(
                        f"{config['rotulo']}: valor ausente de {metrica} "
                        f"no cenário {chave}"
                    )
                valores.append(float(texto))
            estatisticas = calcular_estatisticas(valores)
            outliers = estatisticas["outliers"]
            total_outliers += len(outliers)  # type: ignore[arg-type]
            registro[f"{metrica}_media"] = formatar(
                float(estatisticas["media"])  # type: ignore[arg-type]
            )
            registro[f"{metrica}_dp"] = formatar(
                float(estatisticas["dp"])  # type: ignore[arg-type]
            )
            registro[f"{metrica}_min"] = formatar(
                float(estatisticas["min"])  # type: ignore[arg-type]
            )
            registro[f"{metrica}_max"] = formatar(
                float(estatisticas["max"])  # type: ignore[arg-type]
            )
            registro[f"{metrica}_validas"] = str(estatisticas["validas"])
            registro[f"{metrica}_outliers"] = str(len(outliers))
            registro[f"{metrica}_valores_outliers"] = ";".join(
                formatar(float(v)) for v in outliers  # type: ignore[union-attr]
            )
        registros.append(registro)

    CONSOLIDADOS.mkdir(parents=True, exist_ok=True)
    with caminho_consolidado.open("w", newline="", encoding="utf-8") as arquivo:
        escritor = csv.DictWriter(
            arquivo, fieldnames=colunas_saida, lineterminator="\n"
        )
        escritor.writeheader()
        escritor.writerows(registros)

    print(
        f"[ok] {nome}: {len(registros)} cenário(s), "
        f"{len(linhas)} execução(ões) bruta(s), "
        f"{total_outliers} outlier(s) registrado(s) -> {caminho_consolidado}"
    )
    return len(registros), len(linhas), total_outliers


def main() -> int:
    parser = argparse.ArgumentParser(
        description="Consolida os CSVs brutos e identifica outliers pelo método IQR."
    )
    parser.add_argument(
        "--min-execucoes",
        type=int,
        default=int(os.environ.get("EXP_REPETICOES", "5")),
        help="mínimo de execuções por cenário (padrão: EXP_REPETICOES ou 5)",
    )
    argumentos = parser.parse_args()
    if argumentos.min_execucoes <= 0:
        print("--min-execucoes deve ser maior que zero", file=sys.stderr)
        return 1

    try:
        total_cenarios = 0
        total_execucoes = 0
        total_outliers = 0
        for nome, config in EXPERIMENTOS.items():
            cenarios, execucoes, outliers = consolidar_experimento(
                nome, config, argumentos.min_execucoes
            )
            total_cenarios += cenarios
            total_execucoes += execucoes
            total_outliers += outliers
    except (FileNotFoundError, ValueError) as erro:
        print(f"[erro] {erro}", file=sys.stderr)
        return 1

    print(
        f"\nResumo: {total_cenarios} cenário(s), {total_execucoes} execução(ões), "
        f"{total_outliers} outlier(s) descartado(s) das estatísticas."
    )
    print("Os dados brutos foram preservados em experimentos/resultados/brutos/.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
