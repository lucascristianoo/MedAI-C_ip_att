# MedAI-C —> Sistema Clínico em C com Integração ao MedAI (Agentes + Python)

Projeto desenvolvido para o **3º Miniprojeto de Introdução à Programação (IP)**, unindo um sistema de cadastro médico e gestão clínica em **C** ao assistente medicamentoso em **Python (MedAI)** com base oficial da **ANVISA**.

O módulo em C gerencia o login de médicos, o prontuário dos pacientes com persistência binária e a verificação automática de alergias antes de acionar a busca na base da ANVISA ou os agentes de IA (FastAPI + FAISS + CrewAI).

---

## Integrantes do Grupo

- **Lucas Cristiano Soares Lino** — [@lucascristianoo](https://github.com/lucascristianoo)
- **João Vitor dos Santos e Sousa** — [@JoaoVitorSTSS](https://github.com/JoaoVitorSTSS)

---

## Vídeo de Apresentação

Link do vídeo: https://youtu.be/dM1wLJemJ7s

---

## Funcionalidades Principais

Ao iniciar o `./medai`, o médico faz login ou cria uma nova conta. Na primeira execução, o programa cria automaticamente a conta e os pacientes de demonstração:

- **Usuário demo:** `dr_lucas`
- **Senha demo:** `1234`

No painel do médico, estão disponíveis 10 opções:

1. **Listar pacientes** cadastrados para o médico logado.
2. **Cadastrar paciente** (com alerta automático se algum medicamento em uso contínuo conflitar com uma alergia declarada).
3. **Buscar paciente por nome** (sem diferenciar maiúsculas e minúsculas).
4. **Editar ficha do paciente** (Enter mantém o campo atual e reavalia conflitos de alergia).
5. **Remover paciente** (exclusão lógica gravada em disco).
6. **Iniciar atendimento no terminal (`C -> Python`)**: exporta a sessão clínica em JSON, abre o `atendimento.py` e remove o JSON temporário ao encerrar.
7. **Ativar paciente na Interface Web / API**: grava `sessao/contexto.json` para o FastAPI e o Streamlit carregarem o paciente ativo.
8. **Encerrar sessão Web**: apaga `sessao/contexto.json`.
9. **Verificar medicamento contra alergias do paciente**: checagem direta em C ignorando acentos, maiúsculas e separadores.
10. **Visualizar o System Prompt clínico gerado em C**: exibe o bloco formatado com dados e contraindicações do paciente.

---

## Persistência em C e Integração com Python

### Como os dados são salvos em C
- Toda a persistência clínica roda em C puro na pasta `codigo_c/`, usando `fopen`, `fclose`, `fread` e `fwrite`:
  - `dados_c/medicos.dat`: armazena structs `Medico` (login, senha, nome, CRM e especialidade).
  - `dados_c/pacientes.dat`: armazena structs `Paciente` (dados pessoais, alergias, medicamentos em uso contínuo e histórico).
- As structs ficam definidas em `codigo_c/estruturas.h` e são manipuladas em memória por ponteiros e vetores dinâmicos redimensionados com `realloc` e liberados com `free`.
- A validação de alergias e normalização de texto UTF-8 (acentos e palavra inteira) acontece diretamente em `codigo_c/clinica.c`.

### Como ocorre a integração `C -> JSON -> Python`
1. Quando o médico escolhe iniciar o atendimento no terminal (opção 6) ou ativar a sessão Web (opção 7), `codigo_c/integracao.c` grava o arquivo `sessao/contexto.json` com escape de caracteres especiais.
2. No atendimento pelo terminal, o binário C executa `atendimento.py`, que consulta a API FastAPI (se estiver no ar) ou realiza busca local diretamente sobre `anvisa_medicamentos.csv`.
3. Ao retornar do atendimento no terminal, o programa em C apaga automaticamente `sessao/contexto.json`.
4. Quando a API FastAPI (`api.py`) e a interface Streamlit (`interface.py`) estão ativas, `sessao_clinica.py` lê `sessao/contexto.json` e `agentes.py` injeta as alergias e o histórico clínico no prompt dos agentes.

---

## Estrutura de Arquivos

```text
MedAI-C_ip_att/
├── codigo_c/
│   ├── estruturas.h         # Structs Medico e Paciente e caminhos de arquivos
│   ├── auxiliar.h / .c      # Leitura de entrada, criação de pasta e escape JSON
│   ├── medicos.h / .c       # Login, cadastro e persistência em dados_c/medicos.dat
│   ├── pacientes.h / .c     # CRUD com alocação dinâmica em dados_c/pacientes.dat
│   ├── clinica.h / .c       # Normalização de acentos, alerta de alergias e prompt clínico
│   ├── integracao.h / .c    # Exportação JSON (sessao/contexto.json) e chamada ao Python
│   └── main.c               # Menus de login e painel do médico
├── Makefile                 # Compilação do programa em C com gcc
├── atendimento.py           # CLI Python integrada ao C (API ou busca offline no CSV)
├── sessao_clinica.py        # Leitura de sessao/contexto.json, alergias e formatação de prompt
├── api.py                   # API REST FastAPI (endpoints /status, /contexto_ativo, /analisar_sintomas)
├── interface.py             # Interface Web Streamlit
├── agentes.py               # Agentes CrewAI + Google Gemini
├── vector_database.py       # Índice vetorial FAISS + embeddings
├── limpeza.py               # Pré-processamento da base bruta da ANVISA
├── anvisa_medicamentos.csv  # Base oficial da ANVISA tratada
├── data/                    # Base bruta original da ANVISA
├── docs/                    # Relatório original do projeto MedAI
├── imagens/                 # Capturas de tela da interface Streamlit
├── Dockerfile
├── docker-compose.yml
├── requirements.txt
└── .env.exemplo
```

---

## Tecnologias Utilizadas

| Camada | Tecnologias | Papel no Sistema |
|---|---|---|
| **Gestão Clínica** | C, GCC, Make | Autenticação, cadastro de pacientes, checagem de alergias e arquivos binários |
| **Integração** | Python | `atendimento.py` e `sessao_clinica.py` (JSON + fallback offline no CSV da ANVISA) |
| **API e Agentes IA** | FastAPI, Uvicorn, FAISS, CrewAI, Gemini | Busca semântica e análise medicamentosa via API REST |
| **Interface Web** | Streamlit, Plotly, Pandas | Painel visual conectado à sessão gerada pelo módulo C |
| **Containerização** | Docker, Docker Compose | Execução isolada da API e da interface web |

---

## Como Compilar e Executar

### 1. Módulo em C + Atendimento Local (sem precisar de chaves de API)

Pré-requisitos: `gcc`, `make` e `python3`.

```bash
git clone https://github.com/lucascristianoo/MedAI-C_ip_att.git
cd MedAI-C_ip_att

make
./medai
```

> Arquivos gerados em execução (`dados_c/*.dat`, `sessao/contexto.json` e o binário `medai`) já estão no `.gitignore`.

### 2. Stack Completa com IA (API + Streamlit) — Opcional

Configure as variáveis de ambiente:

```bash
cp .env.exemplo .env
# Preencha GEMINI_API_KEY e SERPER_API_KEY no arquivo .env
```

Executando localmente com Python:

```bash
python3 -m venv .venv
source .venv/bin/activate
pip install -r requirements.txt

# Terminal 1 (API na porta 8000)
python3 api.py

# Terminal 2 (Streamlit na porta 8501)
streamlit run interface.py
```

Ou com Docker Compose:

```bash
docker compose up --build -d
```

---

## Capturas de Tela da Interface Web

![Tela Principal](imagens/imagem_principal.jpg)
![Busca por Sintomas](imagens/exemplo_busca_rapida_expandida.jpg)
![Análise com Agentes de IA](imagens/exemplo_analise_agentes.jpg)
