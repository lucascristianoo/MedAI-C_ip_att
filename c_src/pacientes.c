#include "pacientes.h"
#include "util.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int garantir_capacidade_pacientes(ListaPacientes *lista) {
    size_t nova_cap;
    Paciente *novo_bloco;

    if (lista->quantidade < lista->capacidade) {
        return 1;
    }
    nova_cap = (lista->capacidade == 0) ? 16 : lista->capacidade * 2;
    novo_bloco = (Paciente *)realloc(lista->itens, nova_cap * sizeof(Paciente));
    if (novo_bloco == NULL) {
        return 0;
    }
    lista->itens = novo_bloco;
    lista->capacidade = nova_cap;
    return 1;
}

static int adicionar_paciente_memoria(ListaPacientes *lista, const Paciente *paciente) {
    if (!garantir_capacidade_pacientes(lista)) {
        return 0;
    }
    lista->itens[lista->quantidade++] = *paciente;
    return 1;
}

static void imprimir_ficha_paciente(const Paciente *p) {
    printf("------------------------------------------------------------\n");
    printf("ID: %d | Nome: %s (%d anos, %s)\n", p->id, p->nome, p->idade, p->sexo);
    printf("CPF: %s\n", p->cpf[0] != '\0' ? p->cpf : "Nao informado");
    printf("Alergias: %s\n", p->alergias[0] != '\0' ? p->alergias : "Nenhuma");
    printf("Em uso continuo: %s\n",
           p->medicamentos_em_uso[0] != '\0' ? p->medicamentos_em_uso : "Nenhum");
    printf("Historico: %s\n", p->historico[0] != '\0' ? p->historico : "Sem registros");
}

void lista_pacientes_inicializar(ListaPacientes *lista) {
    if (lista == NULL) {
        return;
    }
    lista->itens = NULL;
    lista->quantidade = 0;
    lista->capacidade = 0;
}

void lista_pacientes_liberar(ListaPacientes *lista) {
    if (lista == NULL) {
        return;
    }
    free(lista->itens);
    lista->itens = NULL;
    lista->quantidade = 0;
    lista->capacidade = 0;
}

int salvar_pacientes(const ListaPacientes *lista) {
    FILE *f;
    size_t escritos;

    if (lista == NULL) {
        return 0;
    }
    if (!garantir_diretorio(DIR_DADOS)) {
        return 0;
    }

    f = fopen(ARQ_PACIENTES, "wb");
    if (f == NULL) {
        return 0;
    }

    if (lista->quantidade > 0) {
        escritos = fwrite(lista->itens, sizeof(Paciente), lista->quantidade, f);
        if (escritos != lista->quantidade) {
            fclose(f);
            return 0;
        }
    }

    fclose(f);
    return 1;
}

int carregar_pacientes(ListaPacientes *lista) {
    FILE *f;
    Paciente temp;

    if (lista == NULL) {
        return 0;
    }
    lista_pacientes_liberar(lista);

    f = fopen(ARQ_PACIENTES, "rb");
    if (f == NULL) {
        Paciente p1;
        Paciente p2;

        memset(&p1, 0, sizeof(p1));
        p1.id = 1;
        p1.medico_id = 1;
        copiar_string_segura(p1.nome, sizeof(p1.nome), "Joao Silva");
        copiar_string_segura(p1.cpf, sizeof(p1.cpf), "111.222.333-44");
        p1.idade = 45;
        copiar_string_segura(p1.sexo, sizeof(p1.sexo), "Masculino");
        copiar_string_segura(p1.alergias, sizeof(p1.alergias), "Penicilina; Amoxicilina");
        copiar_string_segura(p1.medicamentos_em_uso, sizeof(p1.medicamentos_em_uso), "Losartana 50mg");
        copiar_string_segura(
            p1.historico,
            sizeof(p1.historico),
            "Hipertensao controlada, historico de gastrite leve"
        );
        p1.ativo = 1;

        memset(&p2, 0, sizeof(p2));
        p2.id = 2;
        p2.medico_id = 1;
        copiar_string_segura(p2.nome, sizeof(p2.nome), "Maria Oliveira");
        copiar_string_segura(p2.cpf, sizeof(p2.cpf), "555.666.777-88");
        p2.idade = 62;
        copiar_string_segura(p2.sexo, sizeof(p2.sexo), "Feminino");
        copiar_string_segura(p2.alergias, sizeof(p2.alergias), "Dipirona; AAS");
        copiar_string_segura(
            p2.medicamentos_em_uso,
            sizeof(p2.medicamentos_em_uso),
            "Metformina 850mg; Sinvastatina 20mg"
        );
        copiar_string_segura(
            p2.historico,
            sizeof(p2.historico),
            "Diabetes tipo 2 controlada e dislipidemia"
        );
        p2.ativo = 1;

        if (!adicionar_paciente_memoria(lista, &p1) ||
            !adicionar_paciente_memoria(lista, &p2)) {
            return 0;
        }
        return salvar_pacientes(lista);
    }

    while (fread(&temp, sizeof(Paciente), 1, f) == 1) {
        if (!adicionar_paciente_memoria(lista, &temp)) {
            fclose(f);
            return 0;
        }
    }

    fclose(f);
    return 1;
}

int adicionar_paciente(ListaPacientes *lista, Paciente novo, Paciente *out_criado) {
    size_t i;
    int maior_id = 0;

    if (lista == NULL || novo.nome[0] == '\0') {
        return 0;
    }

    for (i = 0; i < lista->quantidade; i++) {
        if (lista->itens[i].id > maior_id) {
            maior_id = lista->itens[i].id;
        }
    }

    novo.id = maior_id + 1;
    novo.ativo = 1;

    if (!adicionar_paciente_memoria(lista, &novo)) {
        return 0;
    }
    if (!salvar_pacientes(lista)) {
        lista->quantidade--;
        return 0;
    }

    if (out_criado != NULL) {
        *out_criado = novo;
    }
    return 1;
}

Paciente *buscar_paciente_por_id(ListaPacientes *lista, int id, int medico_id) {
    size_t i;

    if (lista == NULL) {
        return NULL;
    }

    for (i = 0; i < lista->quantidade; i++) {
        Paciente *p = &lista->itens[i];
        if (p->ativo && p->id == id && p->medico_id == medico_id) {
            return p;
        }
    }
    return NULL;
}

void listar_pacientes_do_medico(const ListaPacientes *lista, int medico_id) {
    size_t i;
    int encontrados = 0;

    if (lista == NULL) {
        return;
    }

    printf("\n=== PACIENTES CADASTRADOS ===\n");
    for (i = 0; i < lista->quantidade; i++) {
        const Paciente *p = &lista->itens[i];
        if (p->ativo && p->medico_id == medico_id) {
            imprimir_ficha_paciente(p);
            encontrados++;
        }
    }

    if (encontrados == 0) {
        printf("Nenhum paciente ativo cadastrado para este medico.\n");
    } else {
        printf("------------------------------------------------------------\n");
        printf("Total: %d paciente(s)\n", encontrados);
    }
}

void buscar_pacientes_por_nome(const ListaPacientes *lista, int medico_id, const char *termo) {
    size_t i;
    int encontrados = 0;

    if (lista == NULL || termo == NULL) {
        return;
    }

    printf("\n=== RESULTADO DA BUSCA POR \"%s\" ===\n", termo);
    for (i = 0; i < lista->quantidade; i++) {
        const Paciente *p = &lista->itens[i];
        if (p->ativo && p->medico_id == medico_id && contem_substring_ci(p->nome, termo)) {
            imprimir_ficha_paciente(p);
            encontrados++;
        }
    }

    if (encontrados == 0) {
        printf("Nenhum paciente encontrado com esse termo.\n");
    } else {
        printf("------------------------------------------------------------\n");
    }
}

int atualizar_paciente(
    ListaPacientes *lista,
    int id,
    int medico_id,
    const Paciente *dados_novos
) {
    Paciente *alvo;

    if (lista == NULL || dados_novos == NULL) {
        return 0;
    }

    alvo = buscar_paciente_por_id(lista, id, medico_id);
    if (alvo == NULL) {
        return 0;
    }

    copiar_string_segura(alvo->nome, sizeof(alvo->nome), dados_novos->nome);
    copiar_string_segura(alvo->cpf, sizeof(alvo->cpf), dados_novos->cpf);
    alvo->idade = dados_novos->idade;
    copiar_string_segura(alvo->sexo, sizeof(alvo->sexo), dados_novos->sexo);
    copiar_string_segura(alvo->alergias, sizeof(alvo->alergias), dados_novos->alergias);
    copiar_string_segura(
        alvo->medicamentos_em_uso,
        sizeof(alvo->medicamentos_em_uso),
        dados_novos->medicamentos_em_uso
    );
    copiar_string_segura(alvo->historico, sizeof(alvo->historico), dados_novos->historico);

    return salvar_pacientes(lista);
}

int remover_paciente(ListaPacientes *lista, int id, int medico_id) {
    Paciente *alvo = buscar_paciente_por_id(lista, id, medico_id);
    if (alvo == NULL) {
        return 0;
    }
    alvo->ativo = 0;
    return salvar_pacientes(lista);
}
