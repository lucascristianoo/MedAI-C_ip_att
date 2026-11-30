#include "auxiliar.h"
#include "clinica.h"
#include "estruturas.h"
#include "integracao.h"
#include "medicos.h"
#include "pacientes.h"

#include <stdio.h>

static void avisar_conflitos_em_uso(const Paciente *p) {
    char conflitos[MAX_ITENS_ALERGIA][MAX_TAM_ALERGIA];
    size_t qtd = verificar_conflito_alergia(
        p->medicamentos_em_uso, p, conflitos, MAX_ITENS_ALERGIA);

    for (size_t i = 0; i < qtd; i++) {
        printf(">>> ATENCAO: medicamento em uso contem \"%s\", "
               "que esta na lista de alergias!\n", conflitos[i]);
    }
}

static int editar_campo_texto(const char *rotulo, char *campo, size_t tam) {
    char buf[MAX_HISTORICO];
    printf("%s [%s]: ", rotulo, campo);
    if (!ler_linha("", buf, sizeof(buf))) {
        return 0;
    }
    if (buf[0] != '\0') {
        copiar_string_segura(campo, tam, buf);
    }
    return 1;
}

static void fluxo_cadastrar_medico(ListaMedicos *medicos) {
    char usuario[MAX_USUARIO];
    char senha[MAX_SENHA];
    char nome[MAX_NOME];
    char crm[MAX_CRM];
    char especialidade[MAX_ESPECIALIDADE];
    Medico criado;

    printf("\n=== CADASTRO DE MEDICO ===\n");
    if (!ler_linha("Usuario de login: ", usuario, sizeof(usuario)) ||
        !ler_linha("Senha: ", senha, sizeof(senha)) ||
        !ler_linha("Nome completo: ", nome, sizeof(nome)) ||
        !ler_linha("CRM (ex: CRM-GO 12345): ", crm, sizeof(crm)) ||
        !ler_linha("Especialidade: ", especialidade, sizeof(especialidade))) {
        return;
    }

    int res = cadastrar_medico(medicos, usuario, senha, nome, crm, especialidade, &criado);
    if (res == 1) {
        printf("Medico cadastrado com sucesso! ID: %d (%s)\n", criado.id, criado.nome);
    } else if (res == -1) {
        printf("Erro: usuario \"%s\" ja existe.\n", usuario);
    } else {
        printf("Erro: preencha usuario, senha e nome corretamente.\n");
    }
}

static void fluxo_cadastrar_paciente(ListaPacientes *pacientes, int medico_id) {
    Paciente novo = {0};
    Paciente criado;
    novo.medico_id = medico_id;

    printf("\n=== CADASTRO DE PACIENTE ===\n");
    if (!ler_linha("Nome completo: ", novo.nome, sizeof(novo.nome)) ||
        !ler_linha("CPF: ", novo.cpf, sizeof(novo.cpf)) ||
        !ler_inteiro("Idade (0-150): ", 0, 150, &novo.idade) ||
        !ler_linha("Sexo: ", novo.sexo, sizeof(novo.sexo)) ||
        !ler_linha("Alergias conhecidas (separe por ';'): ", novo.alergias, sizeof(novo.alergias)) ||
        !ler_linha("Medicamentos em uso continuo: ",
                   novo.medicamentos_em_uso,
                   sizeof(novo.medicamentos_em_uso)) ||
        !ler_linha("Historico clinico: ", novo.historico, sizeof(novo.historico))) {
        return;
    }

    if (adicionar_paciente(pacientes, novo, &criado)) {
        printf("Paciente \"%s\" cadastrado com ID %d.\n", criado.nome, criado.id);
        avisar_conflitos_em_uso(&criado);
    } else {
        printf("Erro ao cadastrar paciente (verifique se o nome foi informado).\n");
    }
}

static void fluxo_editar_paciente(ListaPacientes *pacientes, int medico_id) {
    int id;
    printf("\n=== EDITAR PACIENTE ===\n");
    if (!ler_inteiro("ID do paciente: ", 1, 1000000, &id)) {
        return;
    }

    Paciente *atual = buscar_paciente_por_id(pacientes, id, medico_id);
    if (atual == NULL) {
        printf("Paciente ID %d nao encontrado para este medico.\n", id);
        return;
    }

    Paciente editado = *atual;
    printf("Deixe em branco para manter o valor atual.\n");

    if (!editar_campo_texto("Nome atual", editado.nome, sizeof(editado.nome)) ||
        !editar_campo_texto("CPF atual", editado.cpf, sizeof(editado.cpf))) {
        return;
    }

    char buf_idade[32];
    printf("Idade atual [%d]: ", atual->idade);
    if (!ler_linha("", buf_idade, sizeof(buf_idade))) {
        return;
    }
    if (buf_idade[0] != '\0') {
        int idade;
        char extra;
        if (sscanf(buf_idade, "%d %c", &idade, &extra) == 1 && idade >= 0 && idade <= 150) {
            editado.idade = idade;
        } else {
            printf("Idade invalida mantida como %d.\n", atual->idade);
        }
    }

    if (!editar_campo_texto("Sexo atual", editado.sexo, sizeof(editado.sexo)) ||
        !editar_campo_texto("Alergias atuais", editado.alergias, sizeof(editado.alergias)) ||
        !editar_campo_texto("Uso continuo atual",
                            editado.medicamentos_em_uso,
                            sizeof(editado.medicamentos_em_uso)) ||
        !editar_campo_texto("Historico atual", editado.historico, sizeof(editado.historico))) {
        return;
    }

    if (atualizar_paciente(pacientes, id, medico_id, &editado)) {
        printf("Ficha do paciente ID %d atualizada.\n", id);
        avisar_conflitos_em_uso(&editado);
    } else {
        printf("Erro ao atualizar ficha.\n");
    }
}

static void fluxo_remover_paciente(ListaPacientes *pacientes, int medico_id) {
    int id;
    printf("\n=== REMOVER PACIENTE ===\n");
    if (!ler_inteiro("ID do paciente para remover: ", 1, 1000000, &id)) {
        return;
    }

    if (remover_paciente(pacientes, id, medico_id)) {
        printf("Paciente ID %d removido.\n", id);
    } else {
        printf("Paciente ID %d nao encontrado.\n", id);
    }
}

static void fluxo_atendimento_terminal(ListaPacientes *pacientes, const Medico *medico) {
    int id;
    printf("\n=== ATENDIMENTO MEDAI (C -> PYTHON) ===\n");
    if (!ler_inteiro("ID do paciente para atendimento: ", 1, 1000000, &id)) {
        return;
    }

    Paciente *p = buscar_paciente_por_id(pacientes, id, medico->id);
    if (p == NULL) {
        printf("Paciente ID %d nao encontrado.\n", id);
        return;
    }

    char sintomas[MAX_SINTOMAS];
    if (!ler_linha(
            "Sintomas iniciais (deixe vazio para chat interativo no Python): ",
            sintomas,
            sizeof(sintomas))) {
        return;
    }

    if (!iniciar_atendimento_python(medico, p, sintomas)) {
        printf("Aviso: atendimento Python retornou codigo diferente de zero.\n");
    }
}

static void fluxo_publicar_web(ListaPacientes *pacientes, const Medico *medico) {
    int id;
    printf("\n=== ATIVAR CONTEXTO NA API / STREAMLIT ===\n");
    if (!ler_inteiro("ID do paciente para ativar na sessao Web: ", 1, 1000000, &id)) {
        return;
    }

    Paciente *p = buscar_paciente_por_id(pacientes, id, medico->id);
    if (p == NULL) {
        printf("Paciente ID %d nao encontrado.\n", id);
        return;
    }

    if (publicar_contexto_para_web(medico, p)) {
        printf("Sessao Web ativada em %s!\n", ARQ_CONTEXTO_JSON);
        printf("Medico: %s (%s) | Paciente: %s\n", medico->nome, medico->crm, p->nome);
        printf("Agora a API FastAPI e o Streamlit ja reconhecem este paciente.\n");
    } else {
        printf("Erro ao gravar arquivo de sessao Web.\n");
    }
}

static void fluxo_verificar_medicamento(ListaPacientes *pacientes, const Medico *medico) {
    int id;
    printf("\n=== VERIFICAR MEDICAMENTO x ALERGIAS ===\n");
    if (!ler_inteiro("ID do paciente: ", 1, 1000000, &id)) {
        return;
    }

    Paciente *p = buscar_paciente_por_id(pacientes, id, medico->id);
    if (p == NULL) {
        printf("Paciente ID %d nao encontrado.\n", id);
        return;
    }

    imprimir_cabecalho_sessao(medico, p);

    char medicamento[MAX_NOME];
    if (!ler_linha("Nome do medicamento: ", medicamento, sizeof(medicamento))) {
        return;
    }

    char conflitos[MAX_ITENS_ALERGIA][MAX_TAM_ALERGIA];
    size_t qtd = verificar_conflito_alergia(medicamento, p, conflitos, MAX_ITENS_ALERGIA);
    if (qtd == 0) {
        printf("Nenhum conflito com as alergias declaradas.\n");
        return;
    }

    printf("[ALERTA DE ALERGIA: ");
    for (size_t i = 0; i < qtd; i++) {
        printf("%s%s", i > 0 ? ", " : "", conflitos[i]);
    }
    printf("]\n>>> CONTRAINDICADO PARA ESTE PACIENTE: risco de reacao alergica!\n");
}

static void fluxo_ver_prompt(ListaPacientes *pacientes, const Medico *medico) {
    int id;
    printf("\n=== SYSTEM PROMPT DO PACIENTE (GERADO EM C) ===\n");
    if (!ler_inteiro("ID do paciente: ", 1, 1000000, &id)) {
        return;
    }

    Paciente *p = buscar_paciente_por_id(pacientes, id, medico->id);
    if (p == NULL) {
        printf("Paciente ID %d nao encontrado.\n", id);
        return;
    }
    imprimir_contexto_para_prompt(medico, p);
}

static void menu_medico(const Medico *medico, ListaPacientes *pacientes) {
    int opcao;

    for (;;) {
        printf("\n============================================================\n");
        printf("MEDAI-C | Logado: %s (%s - %s)\n",
               medico->nome, medico->crm, medico->especialidade);
        printf("============================================================\n");
        printf("1 - Listar meus pacientes\n");
        printf("2 - Cadastrar novo paciente\n");
        printf("3 - Buscar paciente por nome\n");
        printf("4 - Editar ficha de paciente\n");
        printf("5 - Remover paciente\n");
        printf("6 - Iniciar atendimento MedAI no terminal (C -> Python)\n");
        printf("7 - Ativar paciente na Interface Web / API MedAI\n");
        printf("8 - Encerrar sessao Web (apagar JSON ativo)\n");
        printf("9 - Verificar medicamento contra alergias do paciente\n");
        printf("10 - Ver System Prompt do paciente (gerado em C)\n");
        printf("0 - Logout\n");

        if (!ler_inteiro("Escolha uma opcao: ", 0, 10, &opcao)) {
            return;
        }

        switch (opcao) {
            case 1:
                listar_pacientes_do_medico(pacientes, medico->id);
                break;
            case 2:
                fluxo_cadastrar_paciente(pacientes, medico->id);
                break;
            case 3: {
                char termo[MAX_NOME];
                if (ler_linha("Digite parte do nome: ", termo, sizeof(termo))) {
                    buscar_pacientes_por_nome(pacientes, medico->id, termo);
                }
                break;
            }
            case 4:
                fluxo_editar_paciente(pacientes, medico->id);
                break;
            case 5:
                fluxo_remover_paciente(pacientes, medico->id);
                break;
            case 6:
                fluxo_atendimento_terminal(pacientes, medico);
                break;
            case 7:
                fluxo_publicar_web(pacientes, medico);
                break;
            case 8:
                if (remover_contexto_json()) {
                    printf("Sessao Web encerrada (%s removido).\n", ARQ_CONTEXTO_JSON);
                } else {
                    printf("Nenhuma sessao Web ativa encontrada.\n");
                }
                break;
            case 9:
                fluxo_verificar_medicamento(pacientes, medico);
                break;
            case 10:
                fluxo_ver_prompt(pacientes, medico);
                break;
            case 0:
                printf("Logout realizado.\n");
                return;
            default:
                break;
        }
    }
}

int main(void) {
    ListaMedicos medicos;
    ListaPacientes pacientes;
    int opcao;

    lista_medicos_inicializar(&medicos);
    lista_pacientes_inicializar(&pacientes);

    if (!carregar_medicos(&medicos) || !carregar_pacientes(&pacientes)) {
        fprintf(stderr, "Erro ao inicializar arquivos de dados em %s.\n", DIR_DADOS);
        lista_medicos_liberar(&medicos);
        lista_pacientes_liberar(&pacientes);
        return 1;
    }

    for (;;) {
        printf("\n============================================================\n");
        printf("SISTEMA MEDAI-C | GESTAO CLINICA E PONTE PARA AGENTES IA\n");
        printf("Conta demo inicial -> Usuario: dr_lucas | Senha: 1234\n");
        printf("============================================================\n");
        printf("1 - Login de medico\n");
        printf("2 - Cadastrar novo medico\n");
        printf("0 - Sair\n");

        if (!ler_inteiro("Escolha uma opcao: ", 0, 2, &opcao)) {
            break;
        }

        if (opcao == 1) {
            char usuario[MAX_USUARIO];
            char senha[MAX_SENHA];
            Medico medico_logado;

            if (!ler_linha("Usuario: ", usuario, sizeof(usuario)) ||
                !ler_linha("Senha: ", senha, sizeof(senha))) {
                break;
            }

            if (autenticar_medico(&medicos, usuario, senha, &medico_logado)) {
                printf("Bem-vindo(a), %s!\n", medico_logado.nome);
                menu_medico(&medico_logado, &pacientes);
            } else {
                printf("Credenciais invalidas.\n");
            }
        } else if (opcao == 2) {
            fluxo_cadastrar_medico(&medicos);
        } else if (opcao == 0) {
            printf("Encerrando MedAI-C...\n");
            break;
        }
    }

    lista_medicos_liberar(&medicos);
    lista_pacientes_liberar(&pacientes);
    return 0;
}
