#include "pacientes.h"
#include "auxiliar.h"

#include <stdio.h>
#include <stdlib.h>

// Insere um paciente na lista dinamica, realocando com realloc quando encher
static int inserir_paciente(ListaPacientes *lista, const Paciente *p) {
    if (lista->quantidade == lista->capacidade) {
        int nova_cap = (lista->capacidade == 0) ? 16 : lista->capacidade * 2;
        Paciente *novo_bloco = (Paciente *)realloc(lista->itens, nova_cap * sizeof(Paciente));
        if (novo_bloco == NULL) {
            return 0;
        }
        lista->itens = novo_bloco;
        lista->capacidade = nova_cap;
    }

    lista->itens[lista->quantidade++] = *p;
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
    lista->itens = NULL;
    lista->quantidade = 0;
    lista->capacidade = 0;
}

void lista_pacientes_liberar(ListaPacientes *lista) {
    free(lista->itens);
    lista->itens = NULL;
    lista->quantidade = 0;
    lista->capacidade = 0;
}

// Grava o vetor completo de pacientes em formato binario (dados_c/pacientes.dat)
int salvar_pacientes(const ListaPacientes *lista) {
    if (!garantir_diretorio(DIR_DADOS)) {
        return 0;
    }

    FILE *f = fopen(ARQ_PACIENTES, "wb");
    if (f == NULL) {
        return 0;
    }

    if (lista->quantidade > 0) {
        size_t escritos = fwrite(lista->itens, sizeof(Paciente), (size_t)lista->quantidade, f);
        if ((int)escritos != lista->quantidade) {
            fclose(f);
            return 0;
        }
    }

    fclose(f);
    return 1;
}

int carregar_pacientes(ListaPacientes *lista) {
    lista_pacientes_liberar(lista);

    FILE *f = fopen(ARQ_PACIENTES, "rb");
    if (f == NULL) {
        // Primeira execucao: cria dois pacientes de exemplo para teste imediato
        Paciente p1 = {0};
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

        Paciente p2 = {0};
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

        if (!inserir_paciente(lista, &p1) || !inserir_paciente(lista, &p2)) {
            return 0;
        }
        return salvar_pacientes(lista);
    }

    Paciente temp;
    while (fread(&temp, sizeof(Paciente), 1, f) == 1) {
        if (!inserir_paciente(lista, &temp)) {
            fclose(f);
            return 0;
        }
    }

    fclose(f);
    return 1;
}

int adicionar_paciente(ListaPacientes *lista, Paciente novo, Paciente *criado) {
    if (novo.nome[0] == '\0') {
        return 0;
    }

    int maior_id = 0;
    for (int i = 0; i < lista->quantidade; i++) {
        if (lista->itens[i].id > maior_id) {
            maior_id = lista->itens[i].id;
        }
    }

    novo.id = maior_id + 1;
    novo.ativo = 1;

    if (!inserir_paciente(lista, &novo)) {
        return 0;
    }
    if (!salvar_pacientes(lista)) {
        lista->quantidade--;
        return 0;
    }

    if (criado != NULL) {
        *criado = novo;
    }
    return 1;
}

Paciente *buscar_paciente_por_id(ListaPacientes *lista, int id, int medico_id) {
    for (int i = 0; i < lista->quantidade; i++) {
        Paciente *p = &lista->itens[i];
        if (p->ativo && p->id == id && p->medico_id == medico_id) {
            return p;
        }
    }
    return NULL;
}

void listar_pacientes_do_medico(const ListaPacientes *lista, int medico_id) {
    int encontrados = 0;
    printf("\n=== PACIENTES CADASTRADOS ===\n");
    for (int i = 0; i < lista->quantidade; i++) {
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
    int encontrados = 0;
    printf("\n=== RESULTADO DA BUSCA POR \"%s\" ===\n", termo);
    for (int i = 0; i < lista->quantidade; i++) {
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
    Paciente *alvo = buscar_paciente_por_id(lista, id, medico_id);
    if (alvo == NULL) {
        return 0;
    }

    // Atualiza os campos clinicos mantendo o vinculo e status originais
    int id_orig = alvo->id;
    int medico_orig = alvo->medico_id;
    int ativo_orig = alvo->ativo;
    *alvo = *dados_novos;
    alvo->id = id_orig;
    alvo->medico_id = medico_orig;
    alvo->ativo = ativo_orig;

    return salvar_pacientes(lista);
}

// Exclusao logica para preservar IDs e gravar a remocao no arquivo binario
int remover_paciente(ListaPacientes *lista, int id, int medico_id) {
    Paciente *alvo = buscar_paciente_por_id(lista, id, medico_id);
    if (alvo == NULL) {
        return 0;
    }
    alvo->ativo = 0;
    return salvar_pacientes(lista);
}
