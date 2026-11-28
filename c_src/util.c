#include "util.h"

#include <ctype.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <direct.h>
#else
#include <sys/stat.h>
#include <sys/types.h>
#endif

static void drenar_linha_stdin(void) {
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF) {
    }
}

int ler_linha(const char *prompt, char *destino, size_t tamanho) {
    size_t len;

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

    len = strlen(destino);
    if (len > 0 && destino[len - 1] == '\n') {
        destino[--len] = '\0';
    } else if (!feof(stdin)) {
        drenar_linha_stdin();
    }

    if (len > 0 && destino[len - 1] == '\r') {
        destino[--len] = '\0';
    }

    return 1;
}

int ler_inteiro(const char *prompt, int min_val, int max_val, int *saida) {
    char buffer[64];
    char *fim;
    long valor;

    if (saida == NULL) {
        return 0;
    }

    for (;;) {
        if (!ler_linha(prompt, buffer, sizeof(buffer))) {
            return 0;
        }
        if (buffer[0] == '\0') {
            printf("Entrada vazia. Digite um numero entre %d e %d.\n", min_val, max_val);
            continue;
        }

        errno = 0;
        valor = strtol(buffer, &fim, 10);
        while (*fim != '\0' && isspace((unsigned char)*fim)) {
            fim++;
        }

        if (errno == ERANGE || *fim != '\0' || valor < min_val || valor > max_val) {
            printf("Valor invalido. Digite um numero inteiro entre %d e %d.\n", min_val, max_val);
            continue;
        }

        *saida = (int)valor;
        return 1;
    }
}

void copiar_string_segura(char *destino, size_t tamanho, const char *origem) {
    if (destino == NULL || tamanho == 0) {
        return;
    }
    snprintf(destino, tamanho, "%s", origem != NULL ? origem : "");
}

unsigned long hash_senha_djb2(const char *str) {
    unsigned long hash = 5381UL;
    unsigned char c;

    if (str == NULL) {
        return hash;
    }
    while ((c = (unsigned char)*str++) != '\0') {
        hash = ((hash << 5) + hash) + c;
    }
    return hash;
}

static int criar_dir_simples(const char *caminho) {
    int res;
#ifdef _WIN32
    res = _mkdir(caminho);
#else
    res = mkdir(caminho, 0700);
#endif
    if (res == 0 || errno == EEXIST) {
        return 1;
    }
    return 0;
}

int garantir_diretorio(const char *caminho) {
    char copia[512];
    size_t len;
    size_t i;

    if (caminho == NULL || caminho[0] == '\0') {
        return 0;
    }

    len = strlen(caminho);
    if (len >= sizeof(copia)) {
        return 0;
    }
    memcpy(copia, caminho, len + 1);

    for (i = 1; i < len; i++) {
        if (copia[i] == '/' || copia[i] == '\\') {
            char sep = copia[i];
            copia[i] = '\0';
            if (!criar_dir_simples(copia)) {
                return 0;
            }
            copia[i] = sep;
        }
    }

    return criar_dir_simples(copia);
}

void escrever_json_escapado(FILE *f, const char *texto) {
    const unsigned char *p;

    if (f == NULL) {
        return;
    }
    if (texto == NULL) {
        return;
    }

    for (p = (const unsigned char *)texto; *p != '\0'; p++) {
        switch (*p) {
            case '"':
                fputs("\\\"", f);
                break;
            case '\\':
                fputs("\\\\", f);
                break;
            case '\b':
                fputs("\\b", f);
                break;
            case '\f':
                fputs("\\f", f);
                break;
            case '\n':
                fputs("\\n", f);
                break;
            case '\r':
                fputs("\\r", f);
                break;
            case '\t':
                fputs("\\t", f);
                break;
            default:
                if (*p < 0x20) {
                    fprintf(f, "\\u%04x", (unsigned int)*p);
                } else {
                    fputc(*p, f);
                }
                break;
        }
    }
}

int contem_substring_ci(const char *texto, const char *busca) {
    size_t i;
    size_t j;

    if (texto == NULL || busca == NULL) {
        return 0;
    }
    if (busca[0] == '\0') {
        return 1;
    }

    for (i = 0; texto[i] != '\0'; i++) {
        j = 0;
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
