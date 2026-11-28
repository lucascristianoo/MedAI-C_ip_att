#ifndef PACIENTES_H
#define PACIENTES_H

#include "modelos.h"
#include <stddef.h>

typedef struct {
    Paciente *itens;
    size_t quantidade;
    size_t capacidade;
} ListaPacientes;

void lista_pacientes_inicializar(ListaPacientes *lista);
void lista_pacientes_liberar(ListaPacientes *lista);
int carregar_pacientes(ListaPacientes *lista);
int salvar_pacientes(const ListaPacientes *lista);
int adicionar_paciente(ListaPacientes *lista, Paciente novo, Paciente *out_criado);
Paciente *buscar_paciente_por_id(ListaPacientes *lista, int id, int medico_id);
void listar_pacientes_do_medico(const ListaPacientes *lista, int medico_id);
void buscar_pacientes_por_nome(const ListaPacientes *lista, int medico_id, const char *termo);
int atualizar_paciente(
    ListaPacientes *lista,
    int id,
    int medico_id,
    const Paciente *dados_novos
);
int remover_paciente(ListaPacientes *lista, int id, int medico_id);

#endif /* PACIENTES_H */
