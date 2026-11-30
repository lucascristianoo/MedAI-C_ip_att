#include "clinica.h"
#include "auxiliar.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

static const char *TERMOS_SEM_ALERGIA[] = {
    "", "nenhum", "nenhuma", "nao", "nao possui", "n/a", "na", "sem alergias",
};

#define QTD_TERMOS_SEM_ALERGIA (sizeof(TERMOS_SEM_ALERGIA) / sizeof(TERMOS_SEM_ALERGIA[0]))

static const char TABELA_SEM_ACENTO[] =
    "aaaaaa.ceeeeiiiidnooooo.ouuuuy.."
    "aaaaaa.ceeeeiiiidnooooo.ouuuuy.y";

// Ex: "  Ácido   ACETILSALICÍLICO " -> "acido acetilsalicilico"
void normalizar_texto(const char *origem, char *destino, size_t tamanho) {
    if (destino == NULL || tamanho == 0) {
        return;
    }
    if (origem == NULL) {
        destino[0] = '\0';
        return;
    }

    const unsigned char *atual = (const unsigned char *)origem;
    size_t usados = 0;

    for (; *atual != '\0' && usados + 1 < tamanho; atual++) {
        if (isspace(*atual)) {
            // um espaco so, e nunca no inicio
            if (usados > 0 && destino[usados - 1] != ' ') {
                destino[usados++] = ' ';
            }
        } else if (*atual == 0xC3 && atual[1] >= 0x80 && atual[1] <= 0xBF &&
                   TABELA_SEM_ACENTO[atual[1] - 0x80] != '.') {
            destino[usados++] = TABELA_SEM_ACENTO[atual[1] - 0x80];
            atual++; // pula o segundo byte da letra
        } else {
            destino[usados++] = (char)tolower(*atual);
        }
    }

    if (usados > 0 && destino[usados - 1] == ' ') {
        usados--; // tira o espaco do final
    }

    destino[usados] = '\0';
}

// Remove espacos do inicio e do fim da string
static char *remover_espacos(char *s) {
    while (isspace((unsigned char)*s)) {
        s++;
    }

    size_t tamanho = strlen(s);
    while (tamanho > 0 && isspace((unsigned char)s[tamanho - 1])) {
        s[--tamanho] = '\0';
    }

    return s;
}

static int eh_termo_sem_alergia(const char *termo) {
    char termo_sem_acento[MAX_TAM_ALERGIA];
    normalizar_texto(termo, termo_sem_acento, sizeof(termo_sem_acento)); // "NÃO" -> "nao"

    for (size_t i = 0; i < QTD_TERMOS_SEM_ALERGIA; i++) {
        if (strcmp(termo_sem_acento, TERMOS_SEM_ALERGIA[i]) == 0) {
            return 1;
        }
    }
    return 0;
}

// Acha a palavra inteira, sem letra ou numero grudado
// Ex: "aas" esta em "aas 100mg", mas nao em "caasd"
static int contem_palavra(const char *texto, const char *palavra) {
    size_t tam = strlen(palavra);
    if (tam == 0) {
        return 0;
    }

    const char *posicao_palavra = strstr(texto, palavra); // primeira vez que aparece
    while (posicao_palavra != NULL) {
        int livre_antes = (posicao_palavra == texto) || !isalnum((unsigned char)posicao_palavra[-1]);
        int livre_depois = !isalnum((unsigned char)posicao_palavra[tam]);

        if (livre_antes && livre_depois) {
            return 1;
        }

        posicao_palavra = strstr(posicao_palavra + 1, palavra); // proxima vez que aparece
    }
    return 0;
}

// Imprime as alergias separadas por ", " (ou texto_vazio se nao houver)
// Retorna quantas imprimiu
static size_t imprimir_alergias(const Paciente *paciente, const char *texto_vazio) {
    char alergias[MAX_ITENS_ALERGIA][MAX_TAM_ALERGIA];
    size_t qtd = extrair_alergias(paciente->alergias, alergias, MAX_ITENS_ALERGIA);

    if (qtd == 0) {
        printf("%s", texto_vazio);
    }

    for (size_t i = 0; i < qtd; i++) {
        printf("%s%s", i > 0 ? ", " : "", alergias[i]);
    }

    return qtd;
}

// (1) Resumo do medico e do paciente
void imprimir_cabecalho_sessao(const Medico *medico, const Paciente *paciente) {
    printf("============================================================\n");
    printf("MEDAI-C | RESUMO DA SESSAO CLINICA\n");
    printf("============================================================\n");
    printf("Medico   : %s (%s)\n", medico->nome, medico->crm);
    printf("Paciente : %s | %d anos | %s\n", paciente->nome, paciente->idade, paciente->sexo);
    printf("Alergias : ");
    imprimir_alergias(paciente, "Nenhuma declarada");
    printf("\n");
    printf("Em uso   : %s\n", paciente->medicamentos_em_uso[0] ? paciente->medicamentos_em_uso : "Nenhum");
    printf("Historico: %s\n", paciente->historico[0] ? paciente->historico : "Sem registros");
    printf("------------------------------------------------------------\n");
}

// (2) "Penicilina; Amoxicilina" -> {"Penicilina", "Amoxicilina"}
size_t extrair_alergias(const char *texto, char saida[][MAX_TAM_ALERGIA], size_t max_itens) {
    if (texto == NULL || saida == NULL || max_itens == 0) {
        return 0;
    }

    const char *inicio = texto;
    size_t qtd = 0;

    while (*inicio != '\0' && qtd < max_itens) {
        size_t tam = strcspn(inicio, ";,\n"); // quantos caracteres ate o proximo separador
        char pedaco[MAX_ALERGIAS];

        if (tam >= sizeof(pedaco)) {
            tam = sizeof(pedaco) - 1;
        }

        memcpy(pedaco, inicio, tam);
        pedaco[tam] = '\0';

        char *limpo = remover_espacos(pedaco);
        if (!eh_termo_sem_alergia(limpo)) { // "" tambem conta como sem alergia
            copiar_string_segura(saida[qtd++], MAX_TAM_ALERGIA, limpo);
        }

        inicio += tam;
        if (*inicio != '\0') {
            inicio++; // pula o separador
        }
    }
    return qtd;
}

// (3) Quais alergias do paciente aparecem no nome do medicamento?
size_t verificar_conflito_alergia(
    const char *medicamento,
    const Paciente *paciente,
    char conflitos[][MAX_TAM_ALERGIA],
    size_t max_itens
) {
    if (medicamento == NULL || paciente == NULL || conflitos == NULL || max_itens == 0) {
        return 0;
    }

    char medicamento_sem_acento[1024];
    normalizar_texto(medicamento, medicamento_sem_acento, sizeof(medicamento_sem_acento));
    if (medicamento_sem_acento[0] == '\0') {
        return 0;
    }

    char alergias[MAX_ITENS_ALERGIA][MAX_TAM_ALERGIA];
    size_t qtd_alergias = extrair_alergias(paciente->alergias, alergias, MAX_ITENS_ALERGIA);
    size_t qtd = 0;

    for (size_t i = 0; i < qtd_alergias && qtd < max_itens; i++) {
        char alergia_sem_acento[MAX_TAM_ALERGIA];
        normalizar_texto(alergias[i], alergia_sem_acento, sizeof(alergia_sem_acento));
        if (alergia_sem_acento[0] == '\0') {
            continue;
        }

        // Palavra inteira, ou parte de palavra se tiver 4+ letras
        if (contem_palavra(medicamento_sem_acento, alergia_sem_acento) ||
            (strlen(alergia_sem_acento) >= 4 &&
             strstr(medicamento_sem_acento, alergia_sem_acento) != NULL)) {
            copiar_string_segura(conflitos[qtd++], MAX_TAM_ALERGIA, alergias[i]);
        }
    }
    return qtd;
}

// (4) Texto de contexto para os agentes de IA (System Prompt)
void imprimir_contexto_para_prompt(const Medico *medico, const Paciente *paciente) {
    printf("=== CONTEXTO CLINICO CARREGADO PELO MODULO C (MEDAI-C) ===\n");
    printf("Medico responsavel: %s | CRM: %s | Especialidade: %s\n",
           medico->nome, medico->crm, medico->especialidade);
    printf("Paciente: %s | Idade: %d anos | Sexo: %s\n",
           paciente->nome, paciente->idade, paciente->sexo);
    printf("Alergias declaradas: ");
    size_t qtd = imprimir_alergias(paciente, "Nenhuma alergia declarada");
    printf("\n");
    printf("Medicamentos em uso continuo: %s\n",
           paciente->medicamentos_em_uso[0] ? paciente->medicamentos_em_uso : "Nenhum informado");
    printf("Historico clinico: %s\n",
           paciente->historico[0] ? paciente->historico : "Sem historico registrado");
    printf("\n");
    printf("REGRAS CLINICAS OBRIGATORIAS:\n");
    printf("- Personalize a analise considerando a idade, sexo, uso continuo e historico do paciente.\n");
    printf("- Verifique interacoes medicamentosas com os medicamentos em uso continuo acima.\n");
    if (qtd > 0) {
        printf("- CONTRAINDICACAO CRITICA: O paciente possui alergia declarada a [");
        imprimir_alergias(paciente, "");
        printf("]. NAO recomende esses principios ativos ou derivados sem alerta explicito de contraindicacao.\n");
    }
    printf("==========================================================\n");
}
