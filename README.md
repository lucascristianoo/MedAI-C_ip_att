# Sistema MedAI

Sistema inteligente de recomendação de medicamentos baseado em dados oficiais da ANVISA com análise por IA e Agentes Autônomos.

## Resumo (para portfólio/CV)

- **Problema:** LLMs podem "alucinar" e sugerir condutas perigosas; em saúde, isso exige barreiras de segurança.
- **Solução:** arquitetura **RAG + agentes** que recupera evidências em base oficial (ANVISA) e executa uma análise por papéis especializados.
- **Entrega:** **API FastAPI** + **interface Streamlit** + **busca vetorial FAISS**, empacotado com **Docker/Docker Compose**.
- **Diferencial:** respostas priorizam **informação ancorada (grounded)** e sinalização de risco (ex.: necessidade de receita/urgência), direcionando o usuário para assistência profissional.

## Módulo em C + Integração Híbrida (v1)

Esta versão estende o `MedAI` com uma camada clínica escrita em **C puro (C11)** (`c_src/`) integrada ao ecossistema Python por meio de ponte JSON (`runtime/contexto_sessao.json`), permitindo que o médico faça login, gerencie fichas de pacientes e acione os agentes Python já com todo o contexto clínico carregado antecipadamente.

### Fluxo da Integração C -> JSON -> Python

1. **Camada em C (`./medai_c`)**:
   - Login e cadastro de médicos (`c_src/auth.c`) com senha hash (`djb2`) persistida em `c_data/medicos.dat`.
   - CRUD completo de pacientes (`c_src/pacientes.c`) com alocação dinâmica (`malloc`/`realloc`), ponteiros e persistência binária em `c_data/pacientes.dat`.
   - Ponte segura (`c_src/ponte_python.c`) que serializa médico + paciente em `runtime/contexto_sessao.json` com escape JSON completo, dispara o Python e apaga o JSON temporário ao encerrar o atendimento.
2. **Camada de Ponte e Agentes Python**:
   - `contexto_c.py`: lê o JSON, extrai alergias, detecta conflitos em princípios ativos/produtos e formata o bloco de contexto clínico para o System Prompt.
   - `bridge_medai.py`: executa o atendimento no terminal conectado à API FastAPI/CrewAI (quando ativa) ou em **modo offline** diretamente sobre `anvisa_medicamentos.csv`.
   - `agentes.py`, `api.py` (`GET/DELETE /contexto_ativo`) e `interface.py` (painel da sessão C na sidebar do Streamlit) consomem esse contexto de forma retrocompatível.

### Compilação, Uso Rápido e Testes (C + Python)

```bash
# Compilar o binário em C (gcc -std=c11 -Wall -Wextra -Werror -O2)
make

# Executar o sistema clínico em C
./medai_c
# Conta demo inicial criada automaticamente no primeiro boot:
#   Usuário: dr_lucas
#   Senha:   1234

# Executar a suíte de testes automatizados ponta a ponta (C -> JSON -> Python)
make test
```

### Novos Arquivos da Extensão em C

- `c_src/modelos.h`: definição das structs `Medico` e `Paciente` e caminhos de armazenamento.
- `c_src/util.h` / `c_src/util.c`: leitura segura de `stdin`, validação numérica, hash, criação de diretórios e escape JSON.
- `c_src/auth.h` / `c_src/auth.c`: gerenciamento dinâmico e autenticação de médicos.
- `c_src/pacientes.h` / `c_src/pacientes.c`: cadastro, busca, edição, remoção e persistência binária de pacientes.
- `c_src/ponte_python.h` / `c_src/ponte_python.c`: exportação JSON e disparo seguro de `bridge_medai.py`.
- `c_src/main.c`: interface de terminal (tela de login + painel clínico).
- `contexto_c.py`, `bridge_medai.py`, `Makefile` e `tests/test_integracao_c_python.py`.

## Sobre o Projeto

O **Sistema MedAI** surge no contexto de atender uma demanda latente da sociedade brasileira, que ganha novos contornos na era da IA Generativa: **o problema da automedicação impulsionada não só pela falta de informação, mas agora também pelas "alucinações" de modelos de linguagem (o fenômeno "Health GPT") que podem sugerir tratamentos inexistentes ou perigosos**.

Nesse contexto, o objetivo do presente sistema é atuar como uma barreira de segurança, garantindo um acesso direto a informações sobre medicamentos que sejam **100% ancoradas (grounded)** em dados oficiais da **ANVISA**. O sistema realiza um diagnóstico preliminar a partir dos sintomas relatados, mas seu foco central é a segurança: ao apresentar a seriedade dos medicamentos e seus graus de risco reais, buscamos **induzir o usuário a entrar em contato com um médico**, disponibilizando links diretos para especialistas logo abaixo das recomendações. O MedAI funciona, portanto, como uma ferramenta de triagem que converte a intenção de automedicação em assistência profissional qualificada.

Tecnicamente, o **Sistema MedAI** utiliza uma arquitetura RAG (Retrieval-Augmented Generation) capaz de realizar uma busca vetorial por similaridade semântica para encontrar medicamentos compatíveis com a descrição dos sintomas. Diferente de um chat comum, a análise é feita por **Agentes de IA especializados** que cruzam os dados com os registros oficiais para validar a segurança, verificar a necessidade de receita e determinar a urgência do caso.

## Como o MedAI reduz alucinações (validação por agentes)

O MedAI foi desenhado para evitar respostas "criativas" sem lastro. Em vez de depender apenas do LLM, o fluxo combina:

- **Recuperação (RAG):** busca semântica (FAISS + embeddings) para recuperar candidatos relevantes.
- **Evidência oficial:** as recomendações e detalhes são confrontados com **dados oficiais da ANVISA** (base de medicamentos).
- **Agentes especializados (CrewAI):** agentes com papéis distintos (ex.: análise de medicamento e segurança) para checagens complementares.
- **Ferramentas externas (quando necessário):** busca web (Serper) para orientar o usuário a procurar assistência, sem substituir consulta médica.

Na prática, isso transforma o LLM em uma camada de raciocínio/orquestração, enquanto a resposta é guiada por evidências recuperadas e validações explícitas.

Além disso, o projeto conta com uma dashboard intuitiva com visualizações interativas, onde o usuário pode realizar avaliações automáticas de risco, pesquisar detalhes de medicamentos específicos que já conhece ou analisar estatísticas dos medicamentos mais relevantes da base de dados.

## Tecnologias Utilizadas

### Backend & IA
| Tecnologia | Versão | Função |
|------------|--------|---------|
| **Python** | 3.12 | Linguagem principal |
| **FastAPI** | 0.100+ | API REST moderna e rápida |
| **FAISS** | 1.11+ | Banco vetorial para busca semântica |
| **Sentence Transformers** | 4.1+ | Geração de embeddings de texto |
| **CrewAI** | 0.95+ | Orquestração de agentes IA |
| **Google Gemini** | 2.0-flash | Modelo de linguagem |
| **Pandas** | 2.0+ | Processamento de dados |

### Frontend & Interface
| Tecnologia | Versão | Função |
|------------|--------|---------|
| **Streamlit** | 1.30+ | Interface web interativa |
| **Plotly** | 5.15+ | Visualizações de dados |

### Infraestrutura
| Tecnologia | Versão | Função |
|------------|--------|---------|
| **Docker** | - | Containerização |
| **Docker Compose** | - | Orquestração de containers |
| **Uvicorn** | 0.18+ | Servidor ASGI |

### APIs Externas
| Serviço | Função |
|---------|---------|
| **Google Gemini API** | LLM dos agentes |
| **Serper API** | Busca web para orientações médicas |


## Instalação e Configuração

### Pré-requisitos

- **Docker** e **Docker Compose** (Recomendado)
- **Python 3.12+** (Para execução local)
- **Git** (para clonar o repositório)

### Instalação com Docker (Recomendada)

#### 1. Clone o repositório
```bash
git clone https://github.com/lucascristianoo/MedAI.git
cd MedAI
```

#### 2. Configure as variáveis de ambiente
```bash
# Copie o arquivo de exemplo
cp .env.exemplo .env

# Edite com suas chaves de API
nano .env
```

> Observação: o arquivo `.env` contém segredos (chaves de API) e não deve ser versionado. Use o `.env.exemplo` como base.

**Configuração do .env:**
```env
# Obrigatório - Chave do Google Gemini
# Observação: dependendo do projeto/plano, o Gemini pode exigir billing/quota ativa.
GEMINI_API_KEY=sua_chave_gemini_aqui

# Obrigatório - Chave do Serper para busca web (GRATUITA até 2500 consultas)
SERPER_API_KEY=sua_chave_serper_aqui

# Opcional - Modelo de IA
# Se você receber erro 429/RESOURCE_EXHAUSTED com "limit: 0", normalmente é quota/billing.
# Como alternativa, você pode testar um modelo diferente (ex.: gemini/gemini-1.5-flash).
MODEL_NAME=gemini/gemini-2.0-flash
```

#### 3. Baixe os dados da ANVISA
```bash
# Criar diretório de dados
mkdir -p data

# Baixar dados oficiais da ANVISA (última atualização)
wget -O data/DADOS_ABERTOS_MEDICAMENTOS.csv \
  "https://dados.anvisa.gov.br/dados/DADOS_ABERTOS_MEDICAMENTOS.csv"
```

#### 4. Execute o sistema
```bash
# Subir todos os serviços
docker-compose up --build -d

# (Alternativa) Se você usa o plugin, pode usar:
# docker compose up --build -d

# Verificar se subiu corretamente
docker-compose ps

# (Alternativa)
# docker compose ps
```

#### 5. Acesse as aplicações
- **Interface Web**: http://localhost:8501
- **API REST**: http://localhost:8000
- **Documentação API**: http://localhost:8000/docs

### Instalação sem Docker

#### 1. Clone e configure
```bash
git clone https://github.com/lucascristianoo/MedAI.git
cd MedAI
cp .env.exemplo .env
# Configure o .env conforme acima
```

#### 2. Instale dependências
```bash
# Usando UV (mais rápido)
pip install uv
uv pip install -r requirements.txt

# OU usando pip tradicional
pip install -r requirements.txt
```

#### 3. Processe os dados
```bash
# Baixar dados da ANVISA
mkdir -p data
wget -O data/DADOS_ABERTOS_MEDICAMENTOS.csv \
  "https://dados.anvisa.gov.br/dados/DADOS_ABERTOS_MEDICAMENTOS.csv"

# Processar dados para banco vetorial
python limpeza.py
```

#### 4. Execute os serviços
```bash
# Terminal 1 - API
python api.py

# Terminal 2 - Interface (novo terminal)
streamlit run interface.py
```

## Como Executar e Usar

### Comandos Docker

```bash
# Iniciar sistema
docker-compose up -d

# (Alternativa)
# docker compose up -d

# Ver logs em tempo real
docker-compose logs -f

# (Alternativa)
# docker compose logs -f

# Parar sistema
docker-compose down

# (Alternativa)
# docker compose down

# Rebuild completo (após mudanças)
docker-compose down
docker-compose up --build -d

# (Alternativa)
# docker compose down
# docker compose up --build -d

# Limpar cache Docker
docker system prune -f
```

### Testando a API

```bash
# Verificar status
curl http://localhost:8000/status

# Busca simples de medicamentos
curl -X POST http://localhost:8000/busca_simples \
  -H "Content-Type: application/json" \
  -d '{"sintomas": "dor de cabeça forte", "top_k": 3}'

# Análise completa com IA
curl -X POST http://localhost:8000/analisar_sintomas \
  -H "Content-Type: application/json" \
  -d '{"descricao": "dor de cabeça intensa com náuseas"}'

# Detalhes de medicamento específico
curl -X POST http://localhost:8000/detalhes_medicamento \
  -H "Content-Type: application/json" \
  -d '{"nome_medicamento": "paracetamol"}'
```

### Usando a Interface Web

#### 1. Acesse http://localhost:8501

#### 2. **Busca por Sintomas**
- Digite sintomas detalhados: "dor de cabeça intensa com náuseas"
- Escolha entre:
  - **Buscar**: Busca rápida por similaridade
  - **Análise com IA**: Análise completa com agentes especializados

#### 3. **Busca por Medicamento**
- Digite nome do medicamento: "paracetamol"
- Veja informações detalhadas do registro na ANVISA

#### 4. **Estatísticas**
- Visualize dados do sistema
- Gráficos de categorias terapêuticas
- Métricas de popularidade

## Capturas de Tela

### Tela Principal
![Imagem Principal da interface](imagens/imagem_principal.jpg)
*Interface principal com busca por sintomas e status do sistema*

### Busca por Sintomas
![Informações adicionais retornadas pela busca](imagens/exemplo_busca_rapida_expandida.jpg)
*Resultado da busca mostrando medicamentos similares aos sintomas*

### Análise com IA
![Exemplo de análise dos agentes do problema](imagens/exemplo_analise_agentes.jpg)
*Análise completa dos agentes especializados com recomendações*

### Detalhes do Medicamento
![Exemplo de detalhes sobre determinado medicamento](imagens/funcao_detalhes_medicamento.jpg)
*Informações detalhadas de medicamento específico*

### Estatísticas da base
![Estatísticas do top 10 medicamentos](imagens/estatisticas_top_10.jpg)
*Top 10 medicamentos segundo a base*

## Configuração de APIs

### Google Gemini API (Obrigatória)
1. Acesse: [Google AI Studio](https://makersuite.google.com/app/apikey)
2. Faça login com conta Google
3. Clique "Create API Key"
4. Copie a chave e cole no `.env`

### Serper API (Obrigatória)
1. Acesse: [Serper.dev](https://serper.dev/)
2. Registre-se gratuitamente
3. Pegue sua API key no dashboard
4. Copie e cole no `.env`
## Arquitetura do Sistema

```mermaid
graph TB
    A[ Usuário] --> B[ Interface Streamlit]
    A --> C[ API FastAPI]
    
    B --> C
    C --> D[ Banco Vetorial FAISS]
    C --> E[ Agentes CrewAI]
    
    E --> F[ Especialista Medicamentos]
    E --> G[ Analista Segurança]
    
    F --> D
    F --> H[ Dados ANVISA]
    G --> I[ Busca Web Serper]
    
    D --> H
    
    subgraph " Dados"
        H[ CSV ANVISA <br/> medicamentos]
        J[ Embeddings <br/> Sentence Transformers]
    end
    
    subgraph " IA"
        K[ Google Gemini<br/>Modelo de linguagem usado pelos agentes]
        L[ Busca Vetorial<br/>Similaridade Semântica]
    end
```

## Estrutura do Projeto

```
sistema-medai/
├──  data/                              # Dados da ANVISA
│   └── DADOS_ABERTOS_MEDICAMENTOS.csv  # CSV original (50k+ registros)
├──  anvisa_medicamentos.csv            # Dados processados (2.5k medicamentos)
├──  api.py                             # API FastAPI principal
├──  interface.py                       # Interface Streamlit
├──  agentes.py                         # Agentes CrewAI especializados
├──  vector_database.py                 # Banco vetorial FAISS
├──  limpeza.py                         # Processamento de dados
├──  Dockerfile                         # Container Docker
├──  docker-compose.yml                 # Orquestração containers
├──  requirements.txt                   # Dependências Python
├──  .env.exemplo                       # Exemplo de configuração
├──  MedAI_Basico.json                  # Fluxo no Langflow que é uma versão bem mais simples do projeto final
├──  README.md                          # Documentação (este arquivo)
└──  imagens                            # Capturas de tela
```

## Avisos Importantes

- **Sistema apenas informativo** - não substitui consulta médica
- **Não pratique automedicação** - sempre consulte profissional
- **Configure chaves de API adequadamente** - necessário para IA funcionar
- **Dados da ANVISA podem não contemplar o medicamento procurado** - No momento, não são atualizados periodicamente

> *Sistema desenvolvido como projeto final Fastcamp de Agentes Inteligentes, oferecido pelo Ceia em parceria com o LAMIA.*
