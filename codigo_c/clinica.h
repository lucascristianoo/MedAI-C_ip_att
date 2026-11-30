#ifndef CLINICA_H
#define CLINICA_H

#include "estruturas.h"
#include <stddef.h>

#define MAX_ITENS_ALERGIA 16
#define MAX_TAM_ALERGIA 64

void normalizar_texto(const char *origem, char *destino, size_t tamanho);
void imprimir_cabecalho_sessao(const Medico *medico, const Paciente *paciente);
size_t extrair_alergias(const char *texto, char saida[][MAX_TAM_ALERGIA], size_t max_itens);
size_t verificar_conflito_alergia(
    const char *medicamento,
    const Paciente *paciente,
    char conflitos[][MAX_TAM_ALERGIA],
    size_t max_itens
);
void imprimir_contexto_para_prompt(const Medico *medico, const Paciente *paciente);

#endif // CLINICA_H
