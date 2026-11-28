"""Utilitários para leitura, validação e formatação de contexto clínico vindo do módulo em C."""

from __future__ import annotations

import json
import os
import re
import unicodedata
from pathlib import Path
from typing import Any

DEFAULT_CONTEXT_PATH = Path("runtime/contexto_sessao.json")
_TERMOS_SEM_ALERGIA = {"", "nenhum", "nenhuma", "nao", "nao possui", "n/a", "na", "sem alergias"}


def normalizar_texto(texto: str | None) -> str:
    """Remove acentos, converte para minúsculas e normaliza espaços."""
    if not texto:
        return ""
    decomposed = unicodedata.normalize("NFD", str(texto))
    sem_acentos = "".join(ch for ch in decomposed if unicodedata.category(ch) != "Mn")
    return re.sub(r"\s+", " ", sem_acentos).strip().lower()


def obter_caminho_contexto(caminho: str | os.PathLike[str] | None = None) -> Path:
    """Resolve o caminho do arquivo JSON de sessão gerado pelo módulo em C."""
    if caminho is not None:
        return Path(caminho)
    env_path = os.getenv("MEDAI_CONTEXT_FILE")
    if env_path:
        return Path(env_path)
    return DEFAULT_CONTEXT_PATH


def carregar_contexto(caminho: str | os.PathLike[str] | None = None) -> dict[str, Any] | None:
    """Carrega o JSON de contexto da sessão clínica, retornando None se ausente ou inválido."""
    path = obter_caminho_contexto(caminho)
    if not path.is_file():
        return None
    try:
        with path.open("r", encoding="utf-8") as f:
            dados = json.load(f)
    except (OSError, json.JSONDecodeError):
        return None

    if not isinstance(dados, dict):
        return None
    if not isinstance(dados.get("medico"), dict) or not isinstance(dados.get("paciente"), dict):
        return None
    return dados


def remover_contexto(caminho: str | os.PathLike[str] | None = None) -> bool:
    """Remove o arquivo de contexto da sessão, retornando True se removido."""
    path = obter_caminho_contexto(caminho)
    if not path.exists():
        return False
    try:
        path.unlink()
        return True
    except OSError:
        return False


def extrair_alergias(contexto: dict[str, Any] | None) -> list[str]:
    """Extrai lista limpa de alergias declaradas no contexto do paciente."""
    if not isinstance(contexto, dict):
        return []
    paciente = contexto.get("paciente")
    if not isinstance(paciente, dict):
        return []

    bruto = str(paciente.get("alergias") or "").strip()
    if not bruto:
        return []

    partes = re.split(r"[;,\n]+", bruto)
    alergias: list[str] = []
    for item in partes:
        limpo = item.strip()
        if normalizar_texto(limpo) in _TERMOS_SEM_ALERGIA:
            continue
        alergias.append(limpo)
    return alergias


def verificar_conflito_alergia(
    texto_medicamento: str | None,
    contexto: dict[str, Any] | None,
) -> list[str]:
    """Retorna os termos de alergia encontrados na descrição/nome de um medicamento."""
    alvo = normalizar_texto(texto_medicamento)
    if not alvo:
        return []

    conflitos: list[str] = []
    for alergia in extrair_alergias(contexto):
        alergia_norm = normalizar_texto(alergia)
        if not alergia_norm:
            continue
        padrao = r"(?<![a-z0-9])" + re.escape(alergia_norm) + r"(?![a-z0-9])"
        if re.search(padrao, alvo) or (len(alergia_norm) >= 4 and alergia_norm in alvo):
            conflitos.append(alergia)
    return conflitos


def formatar_contexto_para_prompt(contexto: dict[str, Any] | None) -> str:
    """Monta bloco de contexto clínico estruturado para injeção no System Prompt dos agentes."""
    if not isinstance(contexto, dict):
        return ""

    medico = contexto.get("medico") or {}
    paciente = contexto.get("paciente") or {}
    alergias = extrair_alergias(contexto)
    alergias_txt = ", ".join(alergias) if alergias else "Nenhuma alergia declarada"

    linhas = [
        "=== CONTEXTO CLINICO CARREGADO PELO MODULO C (MEDAI-C) ===",
        (
            f"Medico responsavel: {medico.get('nome', 'N/I')} | "
            f"CRM: {medico.get('crm', 'N/I')} | "
            f"Especialidade: {medico.get('especialidade', 'N/I')}"
        ),
        (
            f"Paciente: {paciente.get('nome', 'N/I')} | "
            f"Idade: {paciente.get('idade', 'N/I')} anos | "
            f"Sexo: {paciente.get('sexo', 'N/I')}"
        ),
        f"Alergias declaradas: {alergias_txt}",
        f"Medicamentos em uso continuo: {paciente.get('medicamentos_em_uso') or 'Nenhum informado'}",
        f"Historico clinico: {paciente.get('historico') or 'Sem historico registrado'}",
        "",
        "REGRAS CLINICAS OBRIGATORIAS:",
        "- Personalize a analise considerando a idade, sexo, uso continuo e historico do paciente.",
        "- Verifique interacoes medicamentosas com os medicamentos em uso continuo acima.",
    ]

    if alergias:
        linhas.append(
            f"- CONTRAINDICACAO CRITICA: O paciente possui alergia declarada a [{alergias_txt}]. "
            "NAO recomende esses principios ativos ou derivados sem alerta explicito de contraindicacao."
        )

    linhas.append("==========================================================")
    return "\n".join(linhas)
