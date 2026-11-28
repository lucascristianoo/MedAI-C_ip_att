#ifndef AUTH_H
#define AUTH_H

#include "modelos.h"
#include <stddef.h>

typedef struct {
    Medico *itens;
    size_t quantidade;
    size_t capacidade;
} ListaMedicos;

void lista_medicos_inicializar(ListaMedicos *lista);
void lista_medicos_liberar(ListaMedicos *lista);
int carregar_medicos(ListaMedicos *lista);
int salvar_medicos(const ListaMedicos *lista);
int cadastrar_medico(
    ListaMedicos *lista,
    const char *usuario,
    const char *senha,
    const char *nome,
    const char *crm,
    const char *especialidade,
    Medico *out_medico
);
int autenticar_medico(
    const ListaMedicos *lista,
    const char *usuario,
    const char *senha,
    Medico *out_medico
);

#endif /* AUTH_H */
