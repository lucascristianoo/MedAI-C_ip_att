#include "auxiliar.h"

#include <ctype.h>
#include <string.h>
#include <sys/stat.h>

// Limpa o restante da linha no stdin quando o usuario digita mais que o buffer
static void limpar_resto_linha(void) {
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF) {
    }
}

int ler_linha(const char *prompt, char *destino, size_t tamanho) {
    if (destino == NULL || tamanho == 0) {
        return 0;
    }
    if (prompt != NULL) {
        printf("%s", prompt);
        fflush(stdout);
    }
    if (fgets(destino, (int)tamanho, stdin) == NULL) {
        destino[0] = '\0';
        return 0;
    }

    size_t len = strlen(destino);
    if (len > 0 && destino[len - 1] == '\n') {
        destino[--len] = '\0';
    } else if (!feof(stdin)) {
        limpar_resto_linha();
    }

    if (len > 0 && destino[len - 1] == '\r') {
        destino[--len] = '\0';
    }

    return 1;
}

int ler_inteiro(const char *prompt, int min_val, int max_val, int *saida) {
    char buffer[64];

    for (;;) {
        if (!ler_linha(prompt, buffer, sizeof(buffer))) {
            return 0;
        }
        if (buffer[0] == '\0') {
            printf("Entrada vazia. Digite um numero entre %d e %d.\n", min_val, max_val);
            continue;
        }

        int valor;
        char extra;
        if (sscanf(buffer, "%d %c", &valor, &extra) != 1 ||
            valor < min_val || valor > max_val) {
            printf("Valor invalido. Digite um numero inteiro entre %d e %d.\n", min_val, max_val);
            continue;
        }

        *saida = valor;
        return 1;
    }
}

void copiar_string_segura(char *destino, size_t tamanho, const char *origem) {
    if (destino == NULL || tamanho == 0) {
        return;
    }
    strncpy(destino, origem != NULL ? origem : "", tamanho - 1);
    destino[tamanho - 1] = '\0';
}

int garantir_diretorio(const char *caminho) {
    if (caminho == NULL || caminho[0] == '\0') {
        return 0;
    }

    struct stat st;
    if (stat(caminho, &st) == 0) {
        return 1;
    }
    return mkdir(caminho, 0755) == 0;
}

// Escapa caracteres especiais para manter o JSON valido
void escrever_json_escapado(FILE *f, const char *texto) {
    if (f == NULL || texto == NULL) {
        return;
    }

    for (int i = 0; texto[i] != '\0'; i++) {
        char c = texto[i];
        if (c == '"' || c == '\\') {
            fprintf(f, "\\%c", c);
        } else if (c == '\n') {
            fputs("\\n", f);
        } else if (c == '\r') {
            fputs("\\r", f);
        } else if (c == '\t') {
            fputs("\\t", f);
        } else if ((unsigned char)c >= 32) {
            fputc(c, f);
        }
    }
}

int contem_substring_ci(const char *texto, const char *busca) {
    if (texto == NULL || busca == NULL) {
        return 0;
    }
    if (busca[0] == '\0') {
        return 1;
    }

    for (int i = 0; texto[i] != '\0'; i++) {
        int j = 0;
        while (texto[i + j] != '\0' && busca[j] != '\0' &&
               tolower((unsigned char)texto[i + j]) == tolower((unsigned char)busca[j])) {
            j++;
        }
        if (busca[j] == '\0') {
            return 1;
        }
    }
    return 0;
}
