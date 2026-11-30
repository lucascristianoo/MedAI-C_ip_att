"""Atendimento no terminal entre o programa em C (MedAI-C) e o ecossistema Python do MedAI."""

from __future__ import annotations

import argparse
import csv
import json
import os
import re
import sys
import urllib.error
import urllib.request
from pathlib import Path
from typing import Any

from sessao_clinica import (
    carregar_contexto,
    extrair_alergias,
    formatar_contexto_para_prompt,
    normalizar_texto,
    verificar_conflito_alergia,
)

BASE_DIR = Path(__file__).resolve().parent
CSV_ANVISA_PADRAO = BASE_DIR / "anvisa_medicamentos.csv"

_MAPA_SINTOMAS_CATEGORIAS: dict[str, tuple[str, ...]] = {
    "analgesico": ("dor", "cabeca", "enxaqueca", "febre", "colica", "inflamacao", "muscular"),
    "antibiotico": ("infeccao", "bacteria", "bacteriana", "garganta", "amigdalite", "sinusite", "urina"),
    "cardiovascular": ("pressao", "hipertensao", "coracao", "cardiaco", "arritmia"),
    "gastrointestinal": ("estomago", "azia", "gastrite", "nausea", "vomito", "diarreia", "refluxo"),
    "respiratorio": ("tosse", "asma", "bronquite", "falta de ar", "gripe", "rinite", "alergia"),
    "sistema nervoso": ("ansiedade", "insonia", "depressao", "nervoso", "panico", "convulsao"),
    "endocrino": ("diabetes", "glicose", "tireoide", "hormonio", "insulina"),
    "dermatologico": ("pele", "coceira", "micose", "ferida", "dermatite"),
    "oftalmico": ("olho", "ocular", "conjuntivite", "visao"),
    "vitaminas": ("vitamina", "anemia", "imunidade", "suplemento", "fadiga"),
}


def _tokens_relevantes(texto: str) -> list[str]:
    norm = normalizar_texto(texto)
    tokens = [t for t in re.findall(r"[a-z0-9]{3,}", norm) if t not in {"com", "para", "que", "dos", "das"}]
    return tokens


def buscar_csv_offline(
    sintomas: str,
    top_k: int = 5,
    contexto: dict[str, Any] | None = None,
    csv_path: Path = CSV_ANVISA_PADRAO,
) -> list[dict[str, Any]]:
    """Executa busca local por relevância lexical/categoria no CSV da ANVISA."""
    if not csv_path.is_file():
        return []

    sintomas_norm = normalizar_texto(sintomas)
    tokens = _tokens_relevantes(sintomas)
    categorias_inferidas = {
        cat
        for cat, palavras in _MAPA_SINTOMAS_CATEGORIAS.items()
        if any(p in sintomas_norm for p in palavras)
    }

    candidatos: list[tuple[float, dict[str, Any]]] = []
    with csv_path.open("r", encoding="utf-8", errors="replace", newline="") as f:
        reader = csv.DictReader(f)
        for row in reader:
            principio = str(row.get("principio_ativo_limpo", "")).strip()
            categoria = str(row.get("categoria_terapeutica", "")).strip()
            produtos = str(row.get("produtos_principais", "")).strip()
            empresas = str(row.get("empresas_principais", "")).strip()
            popularidade = str(row.get("popularidade_mercado", "")).strip()
            texto_completo = str(row.get("texto_completo_busca", "")).strip()

            try:
                total_produtos = int(float(row.get("total_produtos_registrados") or 0))
            except ValueError:
                total_produtos = 0

            alvo_norm = normalizar_texto(f"{principio} {categoria} {produtos} {texto_completo}")
            cat_norm = normalizar_texto(categoria)

            score = 0.0
            for tok in tokens:
                if tok in alvo_norm:
                    score += 3.0 if tok in normalizar_texto(principio) else 1.5
            if cat_norm in categorias_inferidas:
                score += 4.0
            if score <= 0.0:
                continue

            if popularidade == "alta":
                score += 0.6
            elif popularidade == "media":
                score += 0.3

            conflitos = verificar_conflito_alergia(
                f"{principio} {produtos} {texto_completo}",
                contexto,
            )
            candidatos.append(
                (
                    score,
                    {
                        "principio_ativo": principio,
                        "categoria_terapeutica": categoria,
                        "popularidade": popularidade,
                        "total_produtos": total_produtos,
                        "produtos_exemplo": produtos,
                        "empresas_exemplo": empresas,
                        "score_offline": round(score, 2),
                        "alerta_alergia": conflitos,
                    },
                )
            )

    candidatos.sort(key=lambda item: (-item[0], -item[1]["total_produtos"], item[1]["principio_ativo"]))
    return [item[1] for item in candidatos[: max(1, top_k)]]


def _requisicao_json(url: str, payload: dict[str, Any] | None = None, timeout: int = 5) -> dict[str, Any] | None:
    dados_bytes = None
    headers: dict[str, str] = {}
    if payload is not None:
        dados_bytes = json.dumps(payload, ensure_ascii=False).encode("utf-8")
        headers["Content-Type"] = "application/json"

    req = urllib.request.Request(url, data=dados_bytes, headers=headers, method="POST" if payload else "GET")
    try:
        with urllib.request.urlopen(req, timeout=timeout) as resp:
            if 200 <= resp.status < 300:
                return json.loads(resp.read().decode("utf-8"))
    except (urllib.error.URLError, urllib.error.HTTPError, TimeoutError, json.JSONDecodeError, OSError):
        return None
    return None


def consultar_api_medai(
    api_url: str,
    sintomas: str,
    contexto: dict[str, Any],
    top_k: int = 5,
) -> dict[str, Any] | None:
    """Tenta consultar a API FastAPI do MedAI (análise completa com agentes ou busca simples)."""
    base = api_url.rstrip("/")
    cfg = _requisicao_json(f"{base}/configuracao", timeout=2)
    if not isinstance(cfg, dict):
        return None

    if cfg.get("ia_disponivel") and len(sintomas.strip()) >= 10:
        res_ia = _requisicao_json(
            f"{base}/analisar_sintomas",
            payload={"descricao": sintomas, "contexto_clinico": contexto},
            timeout=180,
        )
        if isinstance(res_ia, dict) and res_ia.get("status") == "sucesso":
            return {"origem_resposta": "api_ia", "dados": res_ia}

    if len(sintomas.strip()) >= 5:
        res_simples = _requisicao_json(
            f"{base}/busca_simples",
            payload={"sintomas": sintomas, "top_k": top_k},
            timeout=15,
        )
        if isinstance(res_simples, dict) and "medicamentos" in res_simples:
            for med in res_simples.get("medicamentos") or []:
                texto_med = " ".join(
                    str(med.get(k, ""))
                    for k in ("principio_ativo", "categoria_terapeutica", "produtos_exemplo", "texto_busca")
                )
                med["alerta_alergia"] = verificar_conflito_alergia(texto_med, contexto)
            return {"origem_resposta": "api_busca_simples", "dados": res_simples}

    return None


def _imprimir_cabecalho_sessao(contexto: dict[str, Any]) -> None:
    medico = contexto.get("medico") or {}
    paciente = contexto.get("paciente") or {}
    alergias = extrair_alergias(contexto)

    print("============================================================")
    print("MEDAI PYTHON | CONTEXTO RECEBIDO DO PROGRAMA EM C")
    print("============================================================")
    print(f"Medico   : {medico.get('nome', 'N/I')} ({medico.get('crm', 'N/I')})")
    print(f"Paciente : {paciente.get('nome', 'N/I')} | {paciente.get('idade', 'N/I')} anos | {paciente.get('sexo', 'N/I')}")
    print(f"Alergias : {', '.join(alergias) if alergias else 'Nenhuma declarada'}")
    print(f"Em uso   : {paciente.get('medicamentos_em_uso') or 'Nenhum'}")
    print(f"Historico: {paciente.get('historico') or 'Sem registros'}")
    print("------------------------------------------------------------")


def _imprimir_medicamentos(medicamentos: list[dict[str, Any]]) -> None:
    if not medicamentos:
        print("Nenhum medicamento encontrado na base local para essa descricao.")
        return

    for idx, med in enumerate(medicamentos, 1):
        conflitos = med.get("alerta_alergia") or []
        flag = f" [ALERTA DE ALERGIA: {', '.join(conflitos)}]" if conflitos else ""
        print(f"{idx}. {med.get('principio_ativo', 'N/I')} ({med.get('categoria_terapeutica', 'N/I')}){flag}")
        if med.get("produtos_exemplo"):
            print(f"   Exemplos: {med['produtos_exemplo']}")
        if "similaridade" in med:
            print(f"   Similaridade vetorial: {med['similaridade'] * 100:.1f}%")
        elif "score_offline" in med:
            print(f"   Relevancia local: {med['score_offline']}")
        if conflitos:
            print("   >>> CONTRAINDICADO PARA ESTE PACIENTE: risco de reacao alergica!")


def processar_consulta(
    sintomas: str,
    contexto: dict[str, Any],
    modo: str,
    api_url: str,
    top_k: int,
) -> None:
    """Executa uma consulta usando API FastAPI (quando disponível) ou CSV local da ANVISA."""
    print(f"\nAnalisando sintomas: \"{sintomas}\" (modo: {modo})\n")

    if modo in {"auto", "api"}:
        resposta_api = consultar_api_medai(api_url, sintomas, contexto, top_k=top_k)
        if resposta_api is not None:
            origem = resposta_api["origem_resposta"]
            dados = resposta_api["dados"]
            if origem == "api_ia":
                print("--- ANALISE COMPLETA DOS AGENTES MEDAI (COM CONTEXTO C) ---")
                print(dados.get("analise", ""))
                return
            print("--- BUSCA VETORIAL VIA API MEDAI (COM CHECAGEM DE ALERGIAS) ---")
            _imprimir_medicamentos(dados.get("medicamentos") or [])
            return
        if modo == "api":
            print(f"Erro: API MedAI indisponivel em {api_url}.")
            return
        print("API MedAI offline/indisponivel -> usando motor local sobre anvisa_medicamentos.csv.\n")

    resultados = buscar_csv_offline(sintomas, top_k=top_k, contexto=contexto)
    print("--- RESULTADOS ANVISA (MODO LOCAL OFFLINE) ---")
    _imprimir_medicamentos(resultados)
    print("\n--- SYSTEM PROMPT ENRIQUECIDO PREPARADO PARA OS AGENTES ---")
    print(formatar_contexto_para_prompt(contexto))


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="Atendimento no terminal integrado ao programa em C do MedAI")
    parser.add_argument("--contexto", required=True, help="Caminho do arquivo JSON de sessao gerado pelo C")
    parser.add_argument("--sintomas", default="", help="Descricao de sintomas em modo nao-interativo")
    parser.add_argument("--modo", choices=["auto", "api", "offline"], default="auto")
    parser.add_argument("--api-url", default=os.getenv("API_URL", "http://localhost:8000"))
    parser.add_argument("--top-k", type=int, default=5)
    args = parser.parse_args(argv)

    contexto = carregar_contexto(args.contexto)
    if contexto is None:
        print(f"Erro: nao foi possivel carregar contexto valido em '{args.contexto}'.", file=sys.stderr)
        return 1

    _imprimir_cabecalho_sessao(contexto)

    sintomas_iniciais = (args.sintomas or str(contexto.get("sintomas_iniciais") or "")).strip()
    if sintomas_iniciais:
        processar_consulta(sintomas_iniciais, contexto, args.modo, args.api_url, args.top_k)
        return 0

    print("Digite os sintomas do paciente (ou 'prompt' para ver o System Prompt, 'sair' para voltar ao C).")
    while True:
        try:
            entrada = input("\nSintomas> ").strip()
        except (EOFError, KeyboardInterrupt):
            print("\nEncerrando ponte Python...")
            break

        if not entrada:
            continue
        if entrada.lower() in {"sair", "exit", "quit", "0"}:
            break
        if entrada.lower() == "prompt":
            print("\n" + formatar_contexto_para_prompt(contexto))
            continue

        processar_consulta(entrada, contexto, args.modo, args.api_url, args.top_k)

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
