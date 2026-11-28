#include "auth.h"
#include "util.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int garantir_capacidade_medicos(ListaMedicos *lista) {
    size_t nova_cap;
    Medico *novo_bloco;

    if (lista->quantidade < lista->capacidade) {
        return 1;
    }
    nova_cap = (lista->capacidade == 0) ? 8 : lista->capacidade * 2;
    novo_bloco = (Medico *)realloc(lista->itens, nova_cap * sizeof(Medico));
    if (novo_bloco == NULL) {
        return 0;
    }
    lista->itens = novo_bloco;
    lista->capacidade = nova_cap;
    return 1;
}

static int adicionar_medico_memoria(ListaMedicos *lista, const Medico *medico) {
    if (!garantir_capacidade_medicos(lista)) {
        return 0;
    }
    lista->itens[lista->quantidade++] = *medico;
    return 1;
}

void lista_medicos_inicializar(ListaMedicos *lista) {
    if (lista == NULL) {
        return;
    }
    lista->itens = NULL;
    lista->quantidade = 0;
    lista->capacidade = 0;
}

void lista_medicos_liberar(ListaMedicos *lista) {
    if (lista == NULL) {
        return;
    }
    free(lista->itens);
    lista->itens = NULL;
    lista->quantidade = 0;
    lista->capacidade = 0;
}

int salvar_medicos(const ListaMedicos *lista) {
    FILE *f;
    size_t escritos;

    if (lista == NULL) {
        return 0;
    }
    if (!garantir_diretorio(DIR_DADOS)) {
        return 0;
    }

    f = fopen(ARQ_MEDICOS, "wb");
    if (f == NULL) {
        return 0;
    }

    if (lista->quantidade > 0) {
        escritos = fwrite(lista->itens, sizeof(Medico), lista->quantidade, f);
        if (escritos != lista->quantidade) {
            fclose(f);
            return 0;
        }
    }

    fclose(f);
    return 1;
}

int carregar_medicos(ListaMedicos *lista) {
    FILE *f;
    Medico temp;

    if (lista == NULL) {
        return 0;
    }
    lista_medicos_liberar(lista);

    f = fopen(ARQ_MEDICOS, "rb");
    if (f == NULL) {
        Medico seed;
        memset(&seed, 0, sizeof(seed));
        seed.id = 1;
        copiar_string_segura(seed.usuario, sizeof(seed.usuario), "dr_lucas");
        seed.senha_hash = hash_senha_djb2("1234");
        copiar_string_segura(seed.nome, sizeof(seed.nome), "Dr. Lucas Cristiano");
        copiar_string_segura(seed.crm, sizeof(seed.crm), "CRM-GO 12345");
        copiar_string_segura(seed.especialidade, sizeof(seed.especialidade), "Clinica Medica");
        seed.ativo = 1;

        if (!adicionar_medico_memoria(lista, &seed)) {
            return 0;
        }
        return salvar_medicos(lista);
    }

    while (fread(&temp, sizeof(Medico), 1, f) == 1) {
        if (!adicionar_medico_memoria(lista, &temp)) {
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
    Medico *out_medico
) {
    size_t i;
    int maior_id = 0;
    Medico novo;

    if (lista == NULL || usuario == NULL || senha == NULL || nome == NULL) {
        return 0;
    }
    if (usuario[0] == '\0' || senha[0] == '\0' || nome[0] == '\0') {
        return 0;
    }

    for (i = 0; i < lista->quantidade; i++) {
        if (lista->itens[i].id > maior_id) {
            maior_id = lista->itens[i].id;
        }
        if (lista->itens[i].ativo && strcmp(lista->itens[i].usuario, usuario) == 0) {
            return -1; /* usuario ja existe */
        }
    }

    memset(&novo, 0, sizeof(novo));
    novo.id = maior_id + 1;
    copiar_string_segura(novo.usuario, sizeof(novo.usuario), usuario);
    novo.senha_hash = hash_senha_djb2(senha);
    copiar_string_segura(novo.nome, sizeof(novo.nome), nome);
    copiar_string_segura(novo.crm, sizeof(novo.crm), crm);
    copiar_string_segura(novo.especialidade, sizeof(novo.especialidade), especialidade);
    novo.ativo = 1;

    if (!adicionar_medico_memoria(lista, &novo)) {
        return 0;
    }
    if (!salvar_medicos(lista)) {
        lista->quantidade--;
        return 0;
    }

    if (out_medico != NULL) {
        *out_medico = novo;
    }
    return 1;
}

int autenticar_medico(
    const ListaMedicos *lista,
    const char *usuario,
    const char *senha,
    Medico *out_medico
) {
    size_t i;
    unsigned long hash;

    if (lista == NULL || usuario == NULL || senha == NULL) {
        return 0;
    }

    hash = hash_senha_djb2(senha);
    for (i = 0; i < lista->quantidade; i++) {
        const Medico *m = &lista->itens[i];
        if (m->ativo && strcmp(m->usuario, usuario) == 0 && m->senha_hash == hash) {
            if (out_medico != NULL) {
                *out_medico = *m;
            }
            return 1;
        }
    }
    return 0;
}
