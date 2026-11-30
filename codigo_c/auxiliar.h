#ifndef AUXILIAR_H
#define AUXILIAR_H

#include <stddef.h>
#include <stdio.h>

int ler_linha(const char *prompt, char *destino, size_t tamanho);
int ler_inteiro(const char *prompt, int min_val, int max_val, int *saida);
void copiar_string_segura(char *destino, size_t tamanho, const char *origem);
int garantir_diretorio(const char *caminho);
void escrever_json_escapado(FILE *f, const char *texto);
int contem_substring_ci(const char *texto, const char *busca);

#endif /* AUXILIAR_H */
