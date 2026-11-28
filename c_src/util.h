#ifndef UTIL_H
#define UTIL_H

#include <stddef.h>
#include <stdio.h>

int ler_linha(const char *prompt, char *destino, size_t tamanho);
int ler_inteiro(const char *prompt, int min_val, int max_val, int *saida);
void copiar_string_segura(char *destino, size_t tamanho, const char *origem);
unsigned long hash_senha_djb2(const char *str);
int garantir_diretorio(const char *caminho);
void escrever_json_escapado(FILE *f, const char *texto);
int contem_substring_ci(const char *texto, const char *busca);

#endif /* UTIL_H */
