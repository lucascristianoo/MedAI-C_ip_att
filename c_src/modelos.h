#ifndef MODELOS_H
#define MODELOS_H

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

#define DIR_DADOS "c_data"
#define ARQ_MEDICOS "c_data/medicos.dat"
#define ARQ_PACIENTES "c_data/pacientes.dat"
#define DIR_RUNTIME "runtime"
#define ARQ_CONTEXTO_JSON "runtime/contexto_sessao.json"

typedef struct {
    int id;
    char usuario[MAX_USUARIO];
    unsigned long senha_hash;
    char nome[MAX_NOME];
    char crm[MAX_CRM];
    char especialidade[MAX_ESPECIALIDADE];
    int ativo;
} Medico;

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

#endif /* MODELOS_H */
