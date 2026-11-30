#ifndef ESTRUTURAS_H
#define ESTRUTURAS_H

// Limites de texto das structs
#define MAX_NOME 100
#define MAX_USUARIO 50
#define MAX_SENHA 64
#define MAX_CRM 30
#define MAX_ESPECIALIDADE 80
#define MAX_CPF 20
#define MAX_SEXO 20
#define MAX_ALERGIAS 256
#define MAX_MEDICAMENTOS_USO 256
#define MAX_HISTORICO 512
#define MAX_SINTOMAS 512

// Caminhos de persistencia em disco e sessao JSON
#define DIR_DADOS "dados_c"
#define ARQ_MEDICOS "dados_c/medicos.dat"
#define ARQ_PACIENTES "dados_c/pacientes.dat"
#define DIR_SESSAO "sessao"
#define ARQ_CONTEXTO_JSON "sessao/contexto.json"

// Dados de acesso e identificacao do medico
typedef struct {
    int id;
    char usuario[MAX_USUARIO];
    char senha[MAX_SENHA];
    char nome[MAX_NOME];
    char crm[MAX_CRM];
    char especialidade[MAX_ESPECIALIDADE];
    int ativo;
} Medico;

// Ficha clinica do paciente vinculada a um medico
typedef struct {
    int id;
    int medico_id;
    char nome[MAX_NOME];
    char cpf[MAX_CPF];
    int idade;
    char sexo[MAX_SEXO];
    char alergias[MAX_ALERGIAS];
    char medicamentos_em_uso[MAX_MEDICAMENTOS_USO];
    char historico[MAX_HISTORICO];
    int ativo;
} Paciente;

#endif // ESTRUTURAS_H
