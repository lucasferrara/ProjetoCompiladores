/* erros.c - Emissao e contagem das mensagens de erro */
#include "erros.h"
#include <stdarg.h>
#include <stdio.h>

static int n_lexicos = 0;
static int n_sintaticos = 0;
static int n_semanticos = 0;

void erro_lexico(const char *lexema, int linha) {
    printf("ERRO LEXICO: \"%s\" - LINHA: %d\n", lexema, linha);
    n_lexicos++;
}

void erro_sintatico(const char *inesperado, const char *esperado, int linha) {
    printf("ERRO SINTATICO: token inesperado \"%s\", esperado %s - LINHA: %d\n",
           inesperado, esperado, linha);
    n_sintaticos++;
}

void erro_semantico(const char *id, int linha, const char *motivo, ...) {
    va_list args;

    printf("ERRO SEMANTICO: identificador \"%s\" - LINHA: %d\n", id, linha);
    printf("    motivo: ");
    va_start(args, motivo);
    vprintf(motivo, args);
    va_end(args);
    printf("\n");
    n_semanticos++;
}

int erros_lexicos(void)    { return n_lexicos; }
int erros_sintaticos(void) { return n_sintaticos; }
int erros_semanticos(void) { return n_semanticos; }
