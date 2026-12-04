/* scanner.h - Interface do analisador lexico (cminusLex.l) e do parser (cminusSint.y) */
#ifndef SCANNER_H
#define SCANNER_H

#include "ast.h"
#include <stdio.h>

extern FILE *yyin;
extern char *yytext;

/* Token lido imediatamente antes do token corrente, e a linha dele.
 * O parser usa esses dados para montar a mensagem de erro sintatico. */
extern int token_anterior;
extern int linha_token_anterior;

int yylex(void);

/* Nome do token (ID, NUM, IF, SEMI, ...) */
const char *nome_token(int token);

/* Varre o arquivo inteiro imprimindo "linha | token | lexema".
 * Devolve 0 se encontrou erro lexico (a varredura para no primeiro erro). */
int listar_tokens(void);

/* Volta o scanner ao inicio de "arquivo" para a analise sintatica */
void reiniciar_scanner(FILE *arquivo);

/* Parser: devolve 0 se nao houve erro que impeca a construcao da AST */
int yyparse(void);
extern TreeNode *ast_raiz;

#endif /* SCANNER_H */
