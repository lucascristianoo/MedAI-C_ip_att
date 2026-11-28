# MedAI-C — Gestão Clínica em C integrada ao MedAI

Sistema híbrido que une uma camada de **gestão clínica e autenticação em C puro (C11)** à arquitetura de **recomendação e segurança medicamentosa em Python (MedAI)**, baseada em dados oficiais da **ANVISA**, busca semântica (FAISS) e agentes inteligentes (CrewAI + Google Gemini).

Desenvolvido sobre a base original do **MedAI** para a disciplina de **Introdução à Programação (IP)**, permitindo que o médico faça login e gerencie prontuários em C enquanto os agentes de IA recebem automaticamente o perfil clínico do paciente (idade, alergias, medicamentos em uso contínuo e histórico) antes de analisar qualquer sintoma.

---

## Por que integrar C e Python no MedAI?

- **Problema resolvido:** em atendimentos reais, um assistente de IA não deve sugerir medicamentos sem conhecer alergias, uso contínuo e histórico do paciente. Além disso, o sistema precisa evitar alucinações mantendo todas as recomendações ancoradas nos registros oficiais da **ANVISA**.
- **Divisão de responsabilidades:**
  - **C (`./medai_c`):** autenticação de médicos, cadastro/edição/busca de pacientes com structs, ponteiros, alocação dinâmica e persistência binária em disco, além da exportação segura de contexto em JSON.
  - **Python (`MedAI`):** leitura do contexto clínico, bloqueio/alerta automático de alergias, busca na base oficial da ANVISA (em modo offline local ou via API FastAPI + FAISS) e análise completa por agentes CrewAI.

---

## Arquitetura Híbrida (`C -> JSON -> Python`)

```mermaid
flowchart TB
    U["Médico no Terminal"] --> C["Binário C (medai_c)"]
    C --> A["Login e Cadastro (auth.c)"]
    C --> P["CRUD de Pacientes (pacientes.c)"]
    A --> DAT1["c_data/medicos.dat"]
    P --> DAT2["c_data/pacientes.dat"]
    C --> J["Ponte JSON (ponte_python.c)"]
    J --> JSON["runtime/contexto_sessao.json"]
    JSON --> B["bridge_medai.py + contexto_c.py"]

    B -->|"API offline / terminal local"| CSV["anvisa_medicamentos.csv + Alerta de Alergias"]
    B -->|"API ativa (Modo Online)"| API["FastAPI (api.py)"]
    JSON -->|"Sessão Web ativa"| API
    ST["Interface Streamlit (interface.py)"] --> API

    API --> VDB["Banco Vetorial FAISS (vector_database.py)"]
    API --> AG["Agentes CrewAI + Gemini (agentes.py)"]
    AG --> VDB
    AG --> SERP["Busca Web Serper"]
```

---

## Início Rápido (Módulo C + Ponte Python)

Este fluxo funciona imediatamente após o clone, **sem precisar de Docker nem chaves de API externas** (opera em modo local sobre `anvisa_medicamentos.csv` quando a API FastAPI não está rodando):

### 1. Clone o repositório

```bash
git clone https://github.com/lucascristianoo/MedAI-C_ip_att.git
cd MedAI-C_ip_att
```

### 2. Compile e execute o programa em C

Pré-requisitos: `gcc` (suporte a C11), `make` e `python3`.

```bash
# Compila o binário ./medai_c com -std=c11 -Wall -Wextra -Werror -O2
make

# Executa a interface clínica em C
./medai_c
```

No primeiro boot, o módulo em C cria automaticamente os arquivos binários em `c_data/` com uma conta e pacientes de demonstração:

- **Usuário demo:** `dr_lucas`
- **Senha demo:** `1234`
- **Pacientes iniciais:**
  1. `Joao Silva` (45 anos — alergias: `Penicilina; Amoxicilina`; em uso: `Losartana 50mg`)
  2. `Maria Oliveira` (62 anos — alergias: `Dipirona; AAS`; em uso: `Metformina 850mg; Sinvastatina 20mg`)

### 3. Opções do painel do médico no `./medai_c`

1. **Listar meus pacientes** — exibe todas as fichas ativas vinculadas ao médico logado.
2. **Cadastrar novo paciente** — cria novo registro com alocação dinâmica e salva em `c_data/pacientes.dat`.
3. **Buscar paciente por nome** — filtro case-insensitive.
4. **Editar ficha de paciente** — atualiza apenas os campos informados (Enter mantém o valor atual).
5. **Remover paciente** — exclusão lógica com persistência em disco.
6. **Iniciar atendimento MedAI no terminal (`C -> Python`)** — exporta `runtime/contexto_sessao.json`, aciona `bridge_medai.py`, injeta médico + paciente + alertas de alergia e apaga o JSON temporário ao encerrar.
7. **Ativar paciente na Interface Web / API MedAI** — publica `runtime/contexto_sessao.json` para a API FastAPI e o Streamlit exibirem e aplicarem o contexto clínico na sessão web.
8. **Encerrar sessão Web** — remove `runtime/contexto_sessao.json`.

### 4. Execute os testes automatizados

```bash
make test
```

A suíte em `tests/test_integracao_c_python.py` valida unitariamente o parser/detector de alergias em Python e testa de ponta a ponta a compilação em C, login, persistência binária, escape JSON, alerta de alergias na ponte Python e limpeza do arquivo temporário.

---

## Conceitos de C Aplicados e Estrutura do Projeto

### Recursos da linguagem C utilizados em `c_src/`

- **Registros compostos (`typedef struct`):** modelagem de `Medico` e `Paciente` em `c_src/modelos.h`.
- **Alocação dinâmica e ponteiros:** listas dinâmicas `ListaMedicos` e `ListaPacientes` gerenciadas com `malloc`, `realloc` e `free`, além de retorno por ponteiro em buscas e edição de fichas.
- **Persistência em arquivos binários:** leitura e gravação estruturada com `fopen`, `fread` e `fwrite` em `c_data/*.dat`.
- **Entrada robusta e segurança:** leitura protegida contra overflow e EOF com `fgets` e `strtol`, hash `djb2` para senhas e serialização JSON com escape completo (nenhum dado digitado pelo usuário é interpolado em `system()`).

### Estrutura de arquivos

```text
MedAI-C_ip_att/
├── c_src/
│   ├── modelos.h                        # Structs Medico e Paciente e caminhos de dados
│   ├── util.h / util.c                  # Leitura segura de stdin, hash djb2, mkdir e escape JSON
│   ├── auth.h / auth.c                  # Login, cadastro e persistência de médicos
│   ├── pacientes.h / pacientes.c        # CRUD dinâmico e persistência binária de pacientes
│   ├── ponte_python.h / ponte_python.c  # Exportação JSON e acionamento seguro de bridge_medai.py
│   └── main.c                           # Menus de terminal (login + painel clínico)
├── tests/
│   └── test_integracao_c_python.py      # Testes unitários e ponta a ponta (C -> JSON -> Python)
├── Makefile                             # Build (-std=c11 -Wall -Wextra -Werror -O2), run, test e clean
├── contexto_c.py                        # Leitura de contexto JSON, detecção de alergias e prompt
├── bridge_medai.py                      # Ponte CLI Python (API FastAPI quando ativa ou CSV offline)
├── api.py                               # API REST FastAPI + endpoints /contexto_ativo
├── interface.py                         # Interface web Streamlit com painel da sessão vinda do C
├── agentes.py                           # Agentes CrewAI (Especialista em Medicamentos + Segurança)
├── vector_database.py                   # Banco vetorial FAISS + embeddings Sentence Transformers
├── limpeza.py                           # Pipeline de limpeza do CSV bruto da ANVISA
├── anvisa_medicamentos.csv              # Base ANVISA já processada (2.5k+ princípios ativos)
├── data/
│   ├── DADOS_ABERTOS_MEDICAMENTOS.csv   # Base bruta da ANVISA
│   └── anvisa_medicamentos.csv          # Cópia de referência em data/
├── docs/
│   └── Relatorio_14__Projeto_Final__V__Sistema_MedAI-1.pdf
├── imagens/                             # Capturas de tela da interface Streamlit
├── Dockerfile                           # Container da aplicação Python
├── docker-compose.yml                   # Orquestração dos serviços medai-api e medai-interface
├── requirements.txt                     # Dependências Python da stack completa
├── .env.exemplo                         # Modelo de variáveis de ambiente
├── MedAI_Basico.json                    # Fluxo inicial de referência no Langflow
└── README.md
```

---

## Tecnologias Utilizadas

| Camada | Tecnologias | Função |
|---|---|---|
| **Módulo Clínico** | **C11**, **GCC**, **GNU Make** | Login, gestão de pacientes em memória/disco e ponte JSON |
| **Ponte & Regras** | **Python 3.12** (stdlib) | `contexto_c.py` e `bridge_medai.py` (modo online/offline e checagem de alergias) |
| **API & IA** | **FastAPI**, **Uvicorn**, **FAISS**, **Sentence Transformers**, **CrewAI**, **Google Gemini**, **Serper** | Busca vetorial semântica e análise clínica por agentes |
| **Interface Web** | **Streamlit**, **Plotly**, **Pandas** | Dashboard interativa, busca e visualização de estatísticas |
| **Infraestrutura** | **Docker**, **Docker Compose** | Empacotamento e execução isolada da API e interface |

---

## Executando a Stack Completa com IA (API + Interface Web)

Se quiser rodar também a **API FastAPI** (busca vetorial FAISS + agentes CrewAI/Gemini) e a **interface Streamlit**, configure o arquivo `.env`:

```bash
cp .env.exemplo .env
```

Preencha suas chaves no `.env`:

```env
GEMINI_API_KEY=sua_chave_gemini_aqui
SERPER_API_KEY=sua_chave_serper_aqui
MODEL_NAME=gemini/gemini-2.0-flash
```

> **Observação:** o arquivo `anvisa_medicamentos.csv` já vem processado no repositório. Você só precisa executar `python3 limpeza.py` caso baixe uma versão nova de `data/DADOS_ABERTOS_MEDICAMENTOS.csv`.

### Opção A — Localmente com Python

```bash
# 1. Instalar dependências (recomendado usar virtualenv)
python3 -m venv .venv
source .venv/bin/activate
pip install -r requirements.txt

# 2. Terminal 1 — Subir a API FastAPI (porta 8000)
python3 api.py

# 3. Terminal 2 — Subir a interface Streamlit (porta 8501)
streamlit run interface.py
```

### Opção B — Com Docker Compose

```bash
docker compose up --build -d
docker compose ps
```

Acessos disponíveis:
- **Interface Web (Streamlit):** http://localhost:8501
- **API REST (FastAPI):** http://localhost:8000
- **Documentação Swagger:** http://localhost:8000/docs

### Integrando o `./medai_c` com a Interface Web / API

1. Com a API e o Streamlit rodando, execute `./medai_c` e escolha a **opção 7** para ativar um paciente na sessão Web (isso grava `runtime/contexto_sessao.json`).
2. Na sidebar do Streamlit, aparecerá o painel **"Sessão Clínica (Módulo C)"** com médico, paciente, alertas de alergia, medicamentos em uso e histórico — e toda chamada em **"Análise com IA"** enviará esse contexto automaticamente para os agentes.
3. Para encerrar a sessão compartilhada, use a **opção 8** no `./medai_c` ou o botão **"Encerrar Sessão C"** no Streamlit.

### Endpoints principais da API

```bash
# Status e saúde do sistema
curl http://localhost:8000/status

# Consultar sessão clínica ativa vinda do C
curl http://localhost:8000/contexto_ativo

# Encerrar sessão clínica ativa
curl -X DELETE http://localhost:8000/contexto_ativo

# Busca vetorial rápida por sintomas
curl -X POST http://localhost:8000/busca_simples \
  -H "Content-Type: application/json" \
  -d '{"sintomas": "dor de cabeça forte", "top_k": 3}'

# Análise completa com agentes de IA (usa contexto_clinico do body ou sessão C ativa)
curl -X POST http://localhost:8000/analisar_sintomas \
  -H "Content-Type: application/json" \
  -d '{"descricao": "dor de cabeça intensa com náuseas"}'

# Detalhes de medicamento específico
curl -X POST http://localhost:8000/detalhes_medicamento \
  -H "Content-Type: application/json" \
  -d '{"nome_medicamento": "paracetamol"}'
```

---

## Capturas de Tela da Interface Web

### Tela Principal
![Imagem Principal da interface](imagens/imagem_principal.jpg)

### Busca por Sintomas
![Informações adicionais retornadas pela busca](imagens/exemplo_busca_rapida_expandida.jpg)

### Análise com Agentes de IA
![Exemplo de análise dos agentes do problema](imagens/exemplo_analise_agentes.jpg)

### Detalhes do Medicamento
![Exemplo de detalhes sobre determinado medicamento](imagens/funcao_detalhes_medicamento.jpg)

### Estatísticas da Base
![Estatísticas do top 10 medicamentos](imagens/estatisticas_top_10.jpg)

---

## Segurança, Privacidade e Avisos

- **Dados sensíveis fora do Git:** `.env`, `c_data/*.dat`, `runtime/contexto_sessao.json` e o binário `medai_c` são ignorados pelo `.gitignore`.
- **Limpeza automática:** no atendimento via terminal (opção 6 do `./medai_c`), o arquivo JSON temporário de contexto é removido automaticamente assim que o processo Python termina.
- **Uso estritamente informativo e acadêmico:** este sistema **não substitui consulta médica** e não deve ser utilizado para automedicação.

> *Base Python originalmente desenvolvida como projeto final do Fastcamp de Agentes Inteligentes (CEIA/LAMIA), estendida no **MedAI-C** com módulos clínicos e ponte de integração em C11.*
