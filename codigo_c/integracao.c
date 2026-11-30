#include "integracao.h"
#include "auxiliar.h"

#include <stdio.h>
#include <stdlib.h>

static void escrever_campo_json(FILE *f, const char *chave, const char *valor, int virgula) {
    fprintf(f, "    \"%s\": \"", chave);
    escrever_json_escapado(f, valor);
    fprintf(f, "\"%s\n", virgula ? "," : "");
}

// Serializa medico, paciente e sintomas para o JSON consumido pelo Python
int exportar_contexto_json(const Medico *medico, const Paciente *paciente, const char *sintomas) {
    if (!garantir_diretorio(DIR_SESSAO)) {
        return 0;
    }

    FILE *f = fopen(ARQ_CONTEXTO_JSON, "w");
    if (f == NULL) {
        return 0;
    }

    fputs("{\n", f);
    fputs("  \"origem\": \"MedAI-C\",\n", f);
    fputs("  \"versao_schema\": \"1.0\",\n", f);
    fputs("  \"sintomas_iniciais\": \"", f);
    escrever_json_escapado(f, sintomas != NULL ? sintomas : "");
    fputs("\",\n", f);

    fputs("  \"medico\": {\n", f);
    fprintf(f, "    \"id\": %d,\n", medico->id);
    escrever_campo_json(f, "usuario", medico->usuario, 1);
    escrever_campo_json(f, "nome", medico->nome, 1);
    escrever_campo_json(f, "crm", medico->crm, 1);
    escrever_campo_json(f, "especialidade", medico->especialidade, 0);
    fputs("  },\n", f);

    fputs("  \"paciente\": {\n", f);
    fprintf(f, "    \"id\": %d,\n", paciente->id);
    escrever_campo_json(f, "nome", paciente->nome, 1);
    escrever_campo_json(f, "cpf", paciente->cpf, 1);
    fprintf(f, "    \"idade\": %d,\n", paciente->idade);
    escrever_campo_json(f, "sexo", paciente->sexo, 1);
    escrever_campo_json(f, "alergias", paciente->alergias, 1);
    escrever_campo_json(f, "medicamentos_em_uso", paciente->medicamentos_em_uso, 1);
    escrever_campo_json(f, "historico", paciente->historico, 0);
    fputs("  }\n", f);
    fputs("}\n", f);

    return fclose(f) == 0;
}

int remover_contexto_json(void) {
    return remove(ARQ_CONTEXTO_JSON) == 0;
}

// Exporta o contexto temporario, chama atendimento.py e apaga o arquivo ao sair
int iniciar_atendimento_python(const Medico *medico, const Paciente *paciente, const char *sintomas) {
    if (!exportar_contexto_json(medico, paciente, sintomas)) {
        printf("Erro ao gerar arquivo de contexto JSON.\n");
        return 0;
    }

    printf("\nIniciando MedAI Python para %s (paciente: %s)...\n\n",
           medico->nome,
           paciente->nome);
    fflush(stdout);

    int status = system("python3 atendimento.py --contexto sessao/contexto.json --modo auto");
    remover_contexto_json();

    return status == 0;
}

int publicar_contexto_para_web(const Medico *medico, const Paciente *paciente) {
    return exportar_contexto_json(medico, paciente, "");
}
