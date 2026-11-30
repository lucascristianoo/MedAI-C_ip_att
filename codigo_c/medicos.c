#include "medicos.h"
#include "auxiliar.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Adiciona um medico ao vetor dinamico, dobrando a capacidade quando necessario
static int inserir_medico(ListaMedicos *lista, const Medico *m) {
    if (lista->quantidade == lista->capacidade) {
        int nova_cap = (lista->capacidade == 0) ? 8 : lista->capacidade * 2;
        Medico *novo_bloco = (Medico *)realloc(lista->itens, nova_cap * sizeof(Medico));
        if (novo_bloco == NULL) {
            return 0;
        }
        lista->itens = novo_bloco;
        lista->capacidade = nova_cap;
    }

    lista->itens[lista->quantidade++] = *m;
    return 1;
}

void lista_medicos_inicializar(ListaMedicos *lista) {
    lista->itens = NULL;
    lista->quantidade = 0;
    lista->capacidade = 0;
}

void lista_medicos_liberar(ListaMedicos *lista) {
    free(lista->itens);
    lista->itens = NULL;
    lista->quantidade = 0;
    lista->capacidade = 0;
}

int salvar_medicos(const ListaMedicos *lista) {
    if (!garantir_diretorio(DIR_DADOS)) {
        return 0;
    }

    FILE *f = fopen(ARQ_MEDICOS, "wb");
    if (f == NULL) {
        return 0;
    }

    if (lista->quantidade > 0) {
        size_t escritos = fwrite(lista->itens, sizeof(Medico), (size_t)lista->quantidade, f);
        if ((int)escritos != lista->quantidade) {
            fclose(f);
            return 0;
        }
    }

    fclose(f);
    return 1;
}

int carregar_medicos(ListaMedicos *lista) {
    lista_medicos_liberar(lista);

    FILE *f = fopen(ARQ_MEDICOS, "rb");
    if (f == NULL) {
        // Primeira execucao: cria a conta demo inicial no arquivo binario
        Medico seed = {0};
        seed.id = 1;
        copiar_string_segura(seed.usuario, sizeof(seed.usuario), "dr_lucas");
        copiar_string_segura(seed.senha, sizeof(seed.senha), "1234");
        copiar_string_segura(seed.nome, sizeof(seed.nome), "Dr. Lucas Cristiano");
        copiar_string_segura(seed.crm, sizeof(seed.crm), "CRM-GO 12345");
        copiar_string_segura(seed.especialidade, sizeof(seed.especialidade), "Clinica Medica");
        seed.ativo = 1;

        if (!inserir_medico(lista, &seed)) {
            return 0;
        }
        return salvar_medicos(lista);
    }

    Medico temp;
    while (fread(&temp, sizeof(Medico), 1, f) == 1) {
        if (!inserir_medico(lista, &temp)) {
            fclose(f);
            return 0;
        }
    }

    fclose(f);
    return 1;
}

int cadastrar_medico(
    ListaMedicos *lista,
    const char *usuario,
    const char *senha,
    const char *nome,
    const char *crm,
    const char *especialidade,
    Medico *resultado
) {
    if (usuario[0] == '\0' || senha[0] == '\0' || nome[0] == '\0') {
        return 0;
    }

    int maior_id = 0;
    for (int i = 0; i < lista->quantidade; i++) {
        if (lista->itens[i].id > maior_id) {
            maior_id = lista->itens[i].id;
        }
        if (lista->itens[i].ativo && strcmp(lista->itens[i].usuario, usuario) == 0) {
            return -1; // usuario ja existe
        }
    }

    Medico novo = {0};
    novo.id = maior_id + 1;
    copiar_string_segura(novo.usuario, sizeof(novo.usuario), usuario);
    copiar_string_segura(novo.senha, sizeof(novo.senha), senha);
    copiar_string_segura(novo.nome, sizeof(novo.nome), nome);
    copiar_string_segura(novo.crm, sizeof(novo.crm), crm);
    copiar_string_segura(novo.especialidade, sizeof(novo.especialidade), especialidade);
    novo.ativo = 1;

    if (!inserir_medico(lista, &novo)) {
        return 0;
    }
    if (!salvar_medicos(lista)) {
        lista->quantidade--;
        return 0;
    }

    if (resultado != NULL) {
        *resultado = novo;
    }
    return 1;
}

int autenticar_medico(
    const ListaMedicos *lista,
    const char *usuario,
    const char *senha,
    Medico *resultado
) {
    for (int i = 0; i < lista->quantidade; i++) {
        const Medico *m = &lista->itens[i];
        if (m->ativo && strcmp(m->usuario, usuario) == 0 && strcmp(m->senha, senha) == 0) {
            if (resultado != NULL) {
                *resultado = *m;
            }
            return 1;
        }
    }
    return 0;
}
