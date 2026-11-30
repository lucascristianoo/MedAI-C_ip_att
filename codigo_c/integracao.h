#ifndef INTEGRACAO_H
#define INTEGRACAO_H

#include "estruturas.h"

int exportar_contexto_json(const Medico *medico, const Paciente *paciente, const char *sintomas);
int remover_contexto_json(void);
int iniciar_atendimento_python(const Medico *medico, const Paciente *paciente, const char *sintomas);
int publicar_contexto_para_web(const Medico *medico, const Paciente *paciente);

#endif /* INTEGRACAO_H */
