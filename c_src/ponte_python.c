#include "ponte_python.h"
#include "util.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int garantir_diretorio_pai(const char *caminho_arquivo) {
    char dir[512];
    const char *ultima_barra;
    size_t len;

    if (caminho_arquivo == NULL || caminho_arquivo[0] == '\0') {
        return 0;
    }

    ultima_barra = strrchr(caminho_arquivo, '/');
#ifdef _WIN32
    {
        const char *ultima_contra = strrchr(caminho_arquivo, '\\');
        if (ultima_contra != NULL && (ultima_barra == NULL || ultima_contra > ultima_barra)) {
            ultima_barra = ultima_contra;
        }
    }
#endif
    if (ultima_barra == NULL) {
        return 1;
    }

    len = (size_t)(ultima_barra - caminho_arquivo);
    if (len == 0) {
        return 1;
    }
    if (len >= sizeof(dir)) {
        return 0;
    }

    memcpy(dir, caminho_arquivo, len);
    dir[len] = '\0';
    return garantir_diretorio(dir);
}

static int modo_eh_valido(const char *modo) {
    if (modo == NULL || modo[0] == '\0') {
        return 0;
    }
    return strcmp(modo, "auto") == 0 ||
           strcmp(modo, "api") == 0 ||
           strcmp(modo, "offline") == 0;
}

static int exportar_contexto_json_completo(
    const Medico *medico,
    const Paciente *paciente,
    const char *sintomas_opcional,
    const char *caminho_json
) {
    FILE *f;

    if (medico == NULL || paciente == NULL || caminho_json == NULL) {
        return 0;
    }
    if (!garantir_diretorio_pai(caminho_json)) {
        return 0;
    }

    f = fopen(caminho_json, "w");
    if (f == NULL) {
        return 0;
    }

    fputs("{\n", f);
    fputs("  \"origem\": \"MedAI-C\",\n", f);
    fputs("  \"versao_schema\": \"1.0\",\n", f);

    fputs("  \"sintomas_iniciais\": \"", f);
    escrever_json_escapado(f, sintomas_opcional != NULL ? sintomas_opcional : "");
    fputs("\",\n", f);

    fputs("  \"medico\": {\n", f);
    fprintf(f, "    \"id\": %d,\n", medico->id);
    fputs("    \"usuario\": \"", f);
    escrever_json_escapado(f, medico->usuario);
    fputs("\",\n", f);
    fputs("    \"nome\": \"", f);
    escrever_json_escapado(f, medico->nome);
    fputs("\",\n", f);
    fputs("    \"crm\": \"", f);
    escrever_json_escapado(f, medico->crm);
    fputs("\",\n", f);
    fputs("    \"especialidade\": \"", f);
    escrever_json_escapado(f, medico->especialidade);
    fputs("\"\n", f);
    fputs("  },\n", f);

    fputs("  \"paciente\": {\n", f);
    fprintf(f, "    \"id\": %d,\n", paciente->id);
    fputs("    \"nome\": \"", f);
    escrever_json_escapado(f, paciente->nome);
    fputs("\",\n", f);
    fputs("    \"cpf\": \"", f);
    escrever_json_escapado(f, paciente->cpf);
    fputs("\",\n", f);
    fprintf(f, "    \"idade\": %d,\n", paciente->idade);
    fputs("    \"sexo\": \"", f);
    escrever_json_escapado(f, paciente->sexo);
    fputs("\",\n", f);
    fputs("    \"alergias\": \"", f);
    escrever_json_escapado(f, paciente->alergias);
    fputs("\",\n", f);
    fputs("    \"medicamentos_em_uso\": \"", f);
    escrever_json_escapado(f, paciente->medicamentos_em_uso);
    fputs("\",\n", f);
    fputs("    \"historico\": \"", f);
    escrever_json_escapado(f, paciente->historico);
    fputs("\"\n", f);
    fputs("  }\n", f);
    fputs("}\n", f);

    if (fclose(f) != 0) {
        return 0;
    }
    return 1;
}

int exportar_contexto_json(
    const Medico *medico,
    const Paciente *paciente,
    const char *caminho_json
) {
    return exportar_contexto_json_completo(medico, paciente, NULL, caminho_json);
}

int remover_contexto_json(const char *caminho_json) {
    if (caminho_json == NULL || caminho_json[0] == '\0') {
        return 0;
    }
    return remove(caminho_json) == 0 ? 1 : 0;
}

int iniciar_atendimento_python(
    const Medico *medico,
    const Paciente *paciente,
    const char *sintomas_opcional,
    const char *modo_opcional
) {
    const char *python_exec;
    const char *bridge_script;
    const char *modo_efetivo;
    char comando[1024];
    int status;

    if (!exportar_contexto_json_completo(
            medico,
            paciente,
            sintomas_opcional,
            ARQ_CONTEXTO_JSON)) {
        printf("Erro ao gerar arquivo de contexto JSON.\n");
        return 0;
    }

    python_exec = getenv("MEDAI_PYTHON");
    if (python_exec == NULL || python_exec[0] == '\0') {
        python_exec = "python3";
    }

    bridge_script = getenv("MEDAI_BRIDGE_SCRIPT");
    if (bridge_script == NULL || bridge_script[0] == '\0') {
        bridge_script = "bridge_medai.py";
    }

    modo_efetivo = modo_opcional;
    if (!modo_eh_valido(modo_efetivo)) {
        const char *env_modo = getenv("MEDAI_MODO");
        if (modo_eh_valido(env_modo)) {
            modo_efetivo = env_modo;
        } else {
            modo_efetivo = "auto";
        }
    }

    snprintf(
        comando,
        sizeof(comando),
        "\"%s\" \"%s\" --contexto \"%s\" --modo %s",
        python_exec,
        bridge_script,
        ARQ_CONTEXTO_JSON,
        modo_efetivo
    );

    printf("\nIniciando MedAI Python para %s (paciente: %s)...\n\n",
           medico->nome,
           paciente->nome);
    fflush(stdout);

    status = system(comando);
    remover_contexto_json(ARQ_CONTEXTO_JSON);

    return status == 0 ? 1 : 0;
}

int publicar_contexto_para_web(const Medico *medico, const Paciente *paciente) {
    return exportar_contexto_json(medico, paciente, ARQ_CONTEXTO_JSON);
}
