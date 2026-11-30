#ifndef MEDICOS_H
#define MEDICOS_H

#include "estruturas.h"

typedef struct {
    Medico *itens;
    int quantidade;
    int capacidade;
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
    Medico *resultado
);
int autenticar_medico(
    const ListaMedicos *lista,
    const char *usuario,
    const char *senha,
    Medico *resultado
);

#endif /* MEDICOS_H */
