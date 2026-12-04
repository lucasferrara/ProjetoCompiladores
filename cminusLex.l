%option noyywrap
%option yylineno

%{
    /* cminusLex.l - Analisador lexico (scanner) da linguagem C-Minus */
    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>
    #include "ast.h"
    #include "erros.h"
    #include "scanner.h"
    #include "cminus.tab.h"

    int token_anterior = 0;
    int linha_token_anterior = 1;

    static int token_atual = 0;
    static int linha_token_atual = 1;
    static int linha_inicio_comentario = 0;

    /* Toda regra casada atualiza a linha do token para o parser */
    #define YY_USER_ACTION yylloc.first_line = yylloc.last_line = yylineno;

    /* Guarda o historico (token atual e anterior) e devolve o token */
    static int registrar(int token) {
        token_anterior = token_atual;
        linha_token_anterior = linha_token_atual;
        token_atual = token;
        linha_token_atual = yylineno;
        return token;
    }

    static char *copiar_lexema(const char *texto) {
        char *copia = (char *) malloc(strlen(texto) + 1);
        if (copia == NULL) {
            fprintf(stderr, "ERRO: falha ao alocar memoria no scanner\n");
            exit(EXIT_FAILURE);
        }
        strcpy(copia, texto);
        return copia;
    }
%}

%x COMMENT

%%

^\xEF\xBB\xBF      ; /* marca BOM de arquivos UTF-8 */
[ \t\r]+           ; /* espacos e tabulacoes */
\n                 ; /* quebras de linha (contadas por yylineno) */

"/*"               { linha_inicio_comentario = yylineno; BEGIN(COMMENT); }
<COMMENT>"*/"      { BEGIN(INITIAL); }
<COMMENT>\n        ;
<COMMENT>.         ;
<COMMENT><<EOF>>   {
    /* comentario aberto e nunca fechado */
    BEGIN(INITIAL);
    erro_lexico("/*", linha_inicio_comentario);
    return registrar(ERRO_LEXICO);
}

"//".*             ; /* comentario de linha (extensao do grupo) */

"else"             { return registrar(ELSE); }
"if"               { return registrar(IF); }
"int"              { return registrar(INT); }
"return"           { return registrar(RETURN); }
"void"             { return registrar(VOID); }
"while"            { return registrar(WHILE); }

[a-zA-Z][a-zA-Z0-9]* {
    yylval.id = copiar_lexema(yytext);
    return registrar(ID);
}

[0-9]+             {
    yylval.ival = atoi(yytext);
    return registrar(NUM);
}

"<="               { return registrar(LE); }
"<"                { return registrar(LT); }
">="               { return registrar(GE); }
">"                { return registrar(GT); }
"=="               { return registrar(EQ); }
"!="               { return registrar(NE); }

"="                { return registrar(ASSIGN); }
";"                { return registrar(SEMI); }
","                { return registrar(COMMA); }

"("                { return registrar(LPAREN); }
")"                { return registrar(RPAREN); }
"["                { return registrar(LBRACK); }
"]"                { return registrar(RBRACK); }
"{"                { return registrar(LBRACE); }
"}"                { return registrar(RBRACE); }

"+"                { return registrar(PLUS); }
"-"                { return registrar(MINUS); }
"*"                { return registrar(TIMES); }
"/"                { return registrar(DIVIDE); }

<<EOF>>            { return registrar(0); }

[\xC0-\xFF][\x80-\xBF]* {
    /* caractere acentuado (UTF-8, varios bytes) fora de comentario */
    erro_lexico(yytext, yylineno);
    return registrar(ERRO_LEXICO);
}

.                  {
    /* qualquer outro caractere nao pertence a linguagem */
    erro_lexico(yytext, yylineno);
    return registrar(ERRO_LEXICO);
}

%%

const char *nome_token(int token) {
    switch (token) {
        case ID:     return "ID";
        case NUM:    return "NUM";
        case ELSE:   return "ELSE";
        case IF:     return "IF";
        case INT:    return "INT";
        case RETURN: return "RETURN";
        case VOID:   return "VOID";
        case WHILE:  return "WHILE";
        case LE:     return "LE";
        case LT:     return "LT";
        case GT:     return "GT";
        case GE:     return "GE";
        case EQ:     return "EQ";
        case NE:     return "NE";
        case ASSIGN: return "ASSIGN";
        case SEMI:   return "SEMI";
        case COMMA:  return "COMMA";
        case LPAREN: return "LPAREN";
        case RPAREN: return "RPAREN";
        case LBRACK: return "LBRACK";
        case RBRACK: return "RBRACK";
        case LBRACE: return "LBRACE";
        case RBRACE: return "RBRACE";
        case PLUS:   return "PLUS";
        case MINUS:  return "MINUS";
        case TIMES:  return "TIMES";
        case DIVIDE: return "DIVIDE";
        case 0:      return "EOF";
    }
    return "?";
}

int listar_tokens(void) {
    int token;

    printf("%-5s | %-7s | %s\n", "LINHA", "TOKEN", "LEXEMA");
    printf("------+---------+----------------\n");
    while ((token = yylex()) != 0) {
        if (token == ERRO_LEXICO) return 0;
        printf("%-5d | %-7s | %s\n", yylineno, nome_token(token), yytext);
        if (token == ID) free(yylval.id);
    }
    return 1;
}

void reiniciar_scanner(FILE *arquivo) {
    yyrestart(arquivo);
    BEGIN(INITIAL);
    yylineno = 1;
    token_anterior = 0;
    token_atual = 0;
    linha_token_anterior = 1;
    linha_token_atual = 1;
}
