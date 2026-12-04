/* erros.h - Mensagens de erro do compilador (formatos exigidos no enunciado) */
#ifndef ERROS_H
#define ERROS_H

/* ERRO LEXICO: "lexema" - LINHA: X */
void erro_lexico(const char *lexema, int linha);

/* ERRO SINTATICO: token inesperado "token", esperado "token" - LINHA: X
 * "esperado" ja vem formatado (ex.: "\";\" ou \"[\""). */
void erro_sintatico(const char *inesperado, const char *esperado, int linha);

/* ERRO SEMANTICO: identificador "id" - LINHA: X
 * O motivo (formato printf) sai na linha seguinte. */
void erro_semantico(const char *id, int linha, const char *motivo, ...);

int erros_lexicos(void);
int erros_sintaticos(void);
int erros_semanticos(void);

#endif /* ERROS_H */
