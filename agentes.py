"""
Módulo de agentes CrewAI para recomendação de medicamentos
Usa dados processados do banco vetorial FAISS para análise inteligente
"""
import json # conversão de dicts JSON 
import os # usar os para usar o .env
import random
import re
import time
from dotenv import load_dotenv # Carregar .env
from crewai import Agent, Task, Crew, Process, LLM # Usado para a criação dos agentes
from crewai.tools import tool # Decorador para criar ferramentas custom para os agentes
from crewai_tools import SerperDevTool # Ferramenta para busca web via API Serper
import vector_database # Importa o banco vetorial do código vector_database
from sessao_clinica import formatar_contexto_para_prompt

# Carrega .env (chaves de API, configurações)
load_dotenv()
llm = LLM(
    model=os.getenv('MODEL_NAME', 'gemini/gemini-2.0-flash'),
    api_key=os.getenv('GEMINI_API_KEY'),
    thinking_config={"thinking_budget": 0},
)


def _extrair_retry_delay_segundos(mensagem: str) -> float | None:
    """Tenta extrair um 'retry delay' (quando a API sugere aguardar Xs)."""
    if not mensagem:
        return None

    # Exemplos vistos:
    # - "Please retry in 3.3787s."
    # - "'retryDelay': '3s'"
    m = re.search(r"retry in\s+([0-9]+(?:\.[0-9]+)?)s", mensagem, re.IGNORECASE)
    if m:
        try:
            return float(m.group(1))
        except Exception:
            return None

    m = re.search(r"retryDelay'\s*:\s*'([0-9]+)s'", mensagem)
    if m:
        try:
            return float(m.group(1))
        except Exception:
            return None

    return None


def _mensagem_quota_gemini(mensagem_original: str) -> str:
    """Mensagem amigável para quando o projeto/conta está sem quota (muitas vezes 'limit: 0')."""
    modelo = os.getenv('MODEL_NAME', 'gemini/gemini-2.0-flash')
    partes = [
        "429 RESOURCE_EXHAUSTED (quota/billing do Gemini)",
        "Seu projeto/chave está sem quota para chamadas do Gemini (muitas vezes aparece como 'limit: 0').",
        "Ações sugeridas:",
        "1) No Google AI Studio / Google Cloud, confirme que a Gemini API está habilitada no projeto da sua API key",
        "2) Verifique se Billing/Plano está ativo (ou solicite aumento de quota)",
        f"3) Se estiver usando um modelo sem free-tier, teste trocar MODEL_NAME (atual: {modelo}) para gemini/gemini-1.5-flash",
        "4) Gere uma nova GEMINI_API_KEY no projeto correto e reinicie a API",
    ]

    if mensagem_original:
        partes.append(f"Detalhe técnico: {mensagem_original}")

    return "\n".join(partes)


def _classificar_erro_llm(exc: Exception) -> dict:
    """Classifica erro do LLM para mensagens e retries."""
    msg = str(exc) if exc is not None else ""
    msg_upper = msg.upper()

    # Erros mais comuns quando estoura cota/limite ou indisponibilidade transitória
    is_429 = ("429" in msg) or ("RESOURCE_EXHAUSTED" in msg_upper)
    is_503 = ("503" in msg) or ("UNAVAILABLE" in msg_upper) or ("HIGH DEMAND" in msg_upper)
    sem_quota = ("LIMIT: 0" in msg_upper) or ("FREE_TIER" in msg_upper)

    return {
        "mensagem": msg,
        "is_429": is_429,
        "is_503": is_503,
        "sem_quota": sem_quota,
        "retry_delay_sugerido": _extrair_retry_delay_segundos(msg),
    }


@tool
def search_medicamentos_anvisa(descricao_sintomas: str, top_k: int = 5) -> str:
    """Busca medicamentos da ANVISA baseado na descrição de sintomas usando busca vetorial"""
    try:
        # Verificar se banco vetorial foi inicializado antes de usar
        if not vector_database.vector_db:
            return json.dumps({"erro": "Banco vetorial não inicializado"})
        
        # Validar entrada: descrição deve ter pelo menos 5 caracteres para busca efetiva
        if not descricao_sintomas or len(descricao_sintomas.strip()) < 5:
            return json.dumps({"erro": "Descrição de sintomas muito curta"})
        
        # Buscar medicamentos usando similaridade semântica no banco vetorial FAISS
        resultados = vector_database.vector_db.search_medicamentos(descricao_sintomas, top_k)
        
        # Verificar se encontrou resultados
        if not resultados:
            return json.dumps({"message": "Nenhum medicamento encontrado"})
        
        # Retornar resultados como JSON string para o agente processar
        return json.dumps(resultados, ensure_ascii=False, indent=2)
        
    except Exception as e:
        # Capturar e retornar erros como JSON 
        return json.dumps({"erro": f"Erro na busca: {str(e)}"})

@tool
def get_detalhes_medicamento(nome_medicamento: str) -> str:
    """Busca informações detalhadas sobre um medicamento específico no banco vetorial"""
    try:
        # Verificar se banco vetorial está disponível
        if not vector_database.vector_db:
            return json.dumps({"erro": "Banco vetorial não inicializado"})
        
        # Buscar detalhes completos no banco vetorial usando busca textual
        detalhes = vector_database.vector_db.get_medicamento_detalhes(nome_medicamento)
        
        # Verificar se medicamento foi encontrado
        if not detalhes:
            return json.dumps({"message": f"Medicamento '{nome_medicamento}' não encontrado"})
        
        # Retornar detalhes como JSON string
        return json.dumps(detalhes, ensure_ascii=False, indent=2)
        
    except Exception as e:
        # Tratamento de erros com retorno estruturado
        return json.dumps({"erro": f"Erro ao buscar detalhes: {str(e)}"})

def verificar_configuracao_agentes():
    """Verifica se todas as configurações necessárias estão disponíveis"""
    config_status = {
        "gemini_api_key": bool(os.getenv('GEMINI_API_KEY')),
        "serper_api_key": bool(os.getenv('SERPER_API_KEY')),
        "banco_vetorial": bool(vector_database.vector_db),
        "model_name": os.getenv('MODEL_NAME', 'gemini/gemini-2.0-flash')
    }
    
    return config_status

"""
O Agente Especialista em Medicamentos é responsável por encontrar medicamentos adequados aos sintomas descritos.
Ele tem acesso às ferramentas de busca vetorial e detalhamento de medicamentos. Sua função é identificar medicamentos registrados na ANVISA que possam ser relevantes para os sintomas apresentados, considerando similaridade semântica, categoria terapêutica e disponibilidade no mercado brasileiro.
"""
agente_medicamentos = Agent(
    role="Especialista em Medicamentos ANVISA",
    goal="Identificar medicamentos adequados baseado em sintomas usando dados oficiais da ANVISA",
    verbose=False,
    memory=False,
    max_iter=3,
    backstory="""Você é um farmacêutico clínico com acesso aos dados oficiais da ANVISA. 
    Analisa medicamentos registrados no Brasil e suas indicações, priorizando sempre a segurança do paciente.
    Você classifica o nível de risco dos medicamentos e determina se requerem receita médica.""",
    tools=[search_medicamentos_anvisa, get_detalhes_medicamento],
    llm=llm
)

"""
O Agente Analista de Segurança é responsável por avaliar os riscos e a segurança dos medicamentos recomendados.
Ele utiliza ferramentas de busca web para pesquisar informações atualizadas sobre contraindicações, efeitos 
colaterais e orientações de segurança.
"""
agente_seguranca = Agent(
    role="Analista de Segurança e Orientação Médica",
    goal="Avaliar segurança das recomendações e fornecer orientações sobre quando consultar médicos",
    verbose=False,
    memory=False,
    max_iter=2,
    backstory="""Você é um especialista em farmacovigilância e telemedicina. Avalia riscos de medicamentos,
    determina quando é essencial buscar orientação médica profissional e conhece plataformas de consulta online.
    Você tem conhecimento sobre as principais plataformas de telemedicina no Brasil e pode recomendar
    especialistas adequados baseado no tipo de medicamento e nível de risco.""",
    tools=[SerperDevTool(api_key=os.getenv('SERPER_API_KEY'))] if os.getenv('SERPER_API_KEY') else [],
    llm=llm
)

def executar_analise_sintomas(sintomas, contexto_clinico=None):
    """Análise completa de sintomas com recomendação de medicamentos e consultas médicas"""
    try:
        # Verificar se banco vetorial está inicializado
        if not vector_database.vector_db:
            return {"status": "erro", "erro": "Banco vetorial não inicializado"}

        # Verificar configurações dos agentes
        config = verificar_configuracao_agentes()
        if not config["gemini_api_key"]:
            return {"status": "erro", "erro": "GEMINI_API_KEY não configurada"}

        bloco_contexto = formatar_contexto_para_prompt(contexto_clinico)
        prefixo_contexto = f"{bloco_contexto}\n\n" if bloco_contexto else ""

        task_medicamentos = Task(
            description=f"""
            {prefixo_contexto}Analise os sintomas: "{sintomas}"

            INSTRUÇÕES DETALHADAS:
            1. Use search_medicamentos_anvisa para encontrar medicamentos adequados (top 5)
            2. Para cada medicamento encontrado, avalie:
               - Similaridade com os sintomas (scores > 0.7 são excelentes)
               - Categoria terapêutica e adequação
               - Popularidade no mercado brasileiro
               - Use get_detalhes_medicamento para medicamentos mais promissores
               - Compatibilidade com alergias, idade, uso contínuo e histórico do paciente (se informados)

            3. Classifique o NÍVEL DE RISCO de cada medicamento:
               - BAIXO: Medicamentos OTC, analgésicos simples, vitaminas
               - MÉDIO: Antibióticos, anti-inflamatórios, medicamentos respiratórios
               - ALTO: Cardiovasculares, neurológicos, endócrinos

            4. Determine se REQUER RECEITA MÉDICA:
               - Antibióticos, cardiovasculares, neurológicos, endócrinos = RECEITA OBRIGATÓRIA
               - Analgésicos, antigripais simples = SEM RECEITA
            """,
            expected_output="""
            Lista de 3-5 medicamentos recomendados com:
            - Nome do princípio ativo
            - Categoria terapêutica
            - Score de confiança (% de similaridade)
            - Nível de risco (BAIXO/MÉDIO/ALTO)
            - Requer receita: SIM/NÃO
            - Justificativa baseada nos sintomas e perfil clínico (quando disponível)
            - Alertas de alergia ou interação (se aplicável)
            - Informações de disponibilidade
            """,
            agent=agente_medicamentos,
        )

        task_seguranca = Task(
            description=f"""
            {prefixo_contexto}Com base na análise do Especialista em Medicamentos, conduza análise completa de segurança
            e forneça orientações sobre consultas médicas online.

            ANÁLISE DE SEGURANÇA:
            1. Revise os medicamentos recomendados, seus níveis de risco e eventuais conflitos com alergias/uso contínuo
            2. Determine urgência para consulta médica baseado em:
               - Medicamentos de alto risco recomendados
               - Sintomas descritos: "{sintomas}"
               - Necessidade de receita médica

            BUSCA DE LINKS PARA CONSULTAS MÉDICAS:
            3. Use busca web para encontrar:
               - Plataformas de telemedicina adequadas (Doctoralia, Consulta do Bem, etc.)
               - Especialistas recomendados baseado na categoria dos medicamentos
               - Links diretos para agendamento online

            4. Especialidades a considerar:
               - Medicamentos cardiovasculares → Cardiologista
               - Medicamentos neurológicos → Neurologista
               - Medicamentos gastrointestinais → Gastroenterologista
               - Medicamentos gerais → Clínico Geral

            URGÊNCIA DA CONSULTA:
            - URGENTE: Medicamentos de alto risco, sintomas preocupantes
            - RECOMENDADA: Medicamentos que requerem receita
            - OPCIONAL: Medicamentos de baixo risco
            """,
            expected_output="""
            Análise de segurança completa:
            - Avaliação de risco para cada medicamento
            - Nível de urgência (URGENTE/RECOMENDADA/OPCIONAL)
            - Especialista recomendado
            - Links para consulta médica online (2-3 opções)
            - Orientações de segurança
            - Disclaimers sobre automedicação
            """,
            agent=agente_seguranca,
            context=[task_medicamentos],
        )

        crew = Crew(
            agents=[agente_medicamentos, agente_seguranca],
            tasks=[task_medicamentos, task_seguranca],
            verbose=False,
            process=Process.sequential,
        )

        # Execução com retry leve para 429 transitório.
        # Observação: se o projeto estiver sem quota (limit: 0), retry não resolve.
        tentativas = 3
        base_backoff = 1.0
        ultima_excecao: Exception | None = None
        resultado = None
        for tentativa in range(1, tentativas + 1):
            try:
                resultado = crew.kickoff()
                ultima_excecao = None
                break
            except Exception as e:
                ultima_excecao = e
                info = _classificar_erro_llm(e)

                if ((info["is_429"] and not info["sem_quota"]) or info["is_503"]) and tentativa < tentativas:
                    atraso = info["retry_delay_sugerido"]
                    if atraso is None:
                        atraso = base_backoff * (2 ** (tentativa - 1))
                        atraso = atraso + random.uniform(0, 0.25)
                    time.sleep(min(atraso, 10.0))
                    continue

                raise

        if ultima_excecao is not None:
            raise ultima_excecao

        return {
            "status": "sucesso",
            "sintomas": sintomas,
            "analise": str(resultado),
            "configuracao": config,
            "contexto_clinico_aplicado": bool(bloco_contexto),
        }
    except Exception as e:
        info = _classificar_erro_llm(e)
        if info["is_429"] and info["sem_quota"]:
            # Prefixo "API" é usado pela API para classificar como erro de configuração de IA
            erro_msg = "API Gemini: " + _mensagem_quota_gemini(info["mensagem"])
        else:
            erro_msg = str(e)

        return {
            "status": "erro",
            "erro": erro_msg,
            "tipo_erro": type(e).__name__,
        }