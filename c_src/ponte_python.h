#ifndef PONTE_PYTHON_H
#define PONTE_PYTHON_H

#include "modelos.h"

int exportar_contexto_json(
    const Medico *medico,
    const Paciente *paciente,
    const char *caminho_json
);
int remover_contexto_json(const char *caminho_json);
int iniciar_atendimento_python(
    const Medico *medico,
    const Paciente *paciente,
    const char *sintomas_opcional,
    const char *modo_opcional
);
int publicar_contexto_para_web(const Medico *medico, const Paciente *paciente);

#endif /* PONTE_PYTHON_H */
