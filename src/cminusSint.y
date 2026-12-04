%{
    /* cminusSint.y - Analisador sintatico (parser) da linguagem C-Minus.
     * Reconhece a gramatica do Apendice A do Louden e constroi a AST.
     * A analise semantica e feita depois, em semantic.c, percorrendo a AST. */
    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>
    #include "ast.h"
    #include "erros.h"
    #include "scanner.h"

    #define ESPERADO_MAX 256

    void yyerror(const char *mensagem);
    static TreeNode *newOpNode(int op, TreeNode *esquerda, TreeNode *direita, int linha);

    /* Raiz da AST, preenchida ao final da analise sintatica */
    TreeNode *ast_raiz = NULL;
%}

%code requires {
    #include "ast.h"
}

%expect 1           /* conflito classico do "else" pendente (resolvido com shift) */
%define parse.error verbose
%locations

%union {
    int ival;
    char *id;
    TipoVar tipo;
    TreeNode *node;
}

/* ===== TOKENS ===== */
%token<id> ID
%token<ival> NUM
%token ELSE IF INT RETURN VOID WHILE
%token LE LT GT GE EQ NE
%token ASSIGN SEMI COMMA
%token LPAREN RPAREN LBRACK RBRACK LBRACE RBRACE
%token PLUS MINUS TIMES DIVIDE
%token ERRO_LEXICO  /* devolvido pelo scanner; nunca aparece na gramatica */

%destructor { free($$); } <id>

/* ===== TIPOS DOS NAO-TERMINAIS ===== */
%type<tipo> type_specifier
%type<ival> relop addop mulop
%type<node> declaration_list declaration var_declaration fun_declaration
%type<node> params param_list param
%type<node> compound_stmt local_declarations statement_list
%type<node> statement expression_stmt selection_stmt iteration_stmt return_stmt
%type<node> expression var simple_expression additive_expression term factor
%type<node> call args arg_list

%start program

%%

/* 1. program -> declaration-list */
program :
    declaration_list { ast_raiz = $1; }
    ;

/* 2. declaration-list -> declaration-list declaration | declaration */
declaration_list :
    declaration_list declaration { $$ = appendSibling($1, $2); }
    | declaration { $$ = $1; }
    ;

/* 3. declaration -> var-declaration | fun-declaration */
declaration :
    var_declaration { $$ = $1; }
    | fun_declaration { $$ = $1; }
    | error RBRACE { $$ = NULL; }   /* recuperacao: descarta ate o proximo '}' */
    ;

/* 4. var-declaration -> type-specifier ID ; | type-specifier ID [ NUM ] ; */
var_declaration :
    type_specifier ID SEMI
    {
        $$ = newDeclNode(DECL_VAR, $1, $2, @2.first_line);
        free($2);
    }
    | type_specifier ID LBRACK NUM RBRACK SEMI
    {
        $$ = newDeclNode(DECL_ARRAY, $1, $2, @2.first_line);
        $$->val = $4;
        free($2);
    }
    | type_specifier ID error
    {
        /* recuperacao: ';' ausente; a declaracao e mantida e a analise continua */
        $$ = newDeclNode(DECL_VAR, $1, $2, @2.first_line);
        free($2);
    }
    ;

/* 5. type-specifier -> int | void */
type_specifier :
    INT { $$ = TYPE_INT; }
    | VOID { $$ = TYPE_VOID; }
    ;

/* 6. fun-declaration -> type-specifier ID ( params ) compound-stmt */
fun_declaration :
    type_specifier ID LPAREN params RPAREN compound_stmt
    {
        $$ = newDeclNode(DECL_FUNC, $1, $2, @2.first_line);
        $$->child[0] = $4;  /* parametros */
        $$->child[1] = $6;  /* corpo */
        free($2);
    }
    ;

/* 7. params -> param-list | void   (lista vazia tambem e aceita) */
params :
    param_list { $$ = $1; }
    | VOID { $$ = NULL; }
    | /* vazio */ { $$ = NULL; }
    ;

/* 8. param-list -> param-list , param | param */
param_list :
    param_list COMMA param { $$ = appendSibling($1, $3); }
    | param { $$ = $1; }
    ;

/* 9. param -> type-specifier ID | type-specifier ID [ ] */
param :
    type_specifier ID
    {
        $$ = newDeclNode(DECL_PARAM, $1, $2, @2.first_line);
        free($2);
    }
    | type_specifier ID LBRACK RBRACK
    {
        $$ = newDeclNode(DECL_PARAM_ARRAY, $1, $2, @2.first_line);
        free($2);
    }
    ;

/* 10. compound-stmt -> { local-declarations statement-list } */
compound_stmt :
    LBRACE local_declarations statement_list RBRACE
    {
        $$ = newStmtNode(STMT_COMPOUND, @1.first_line);
        $$->child[0] = $2;  /* declaracoes locais */
        $$->child[1] = $3;  /* comandos */
    }
    ;

/* 11. local-declarations -> local-declarations var-declaration | empty */
local_declarations :
    local_declarations var_declaration { $$ = appendSibling($1, $2); }
    | /* vazio */ { $$ = NULL; }
    ;

/* 12. statement-list -> statement-list statement | empty */
statement_list :
    statement_list statement { $$ = appendSibling($1, $2); }
    | /* vazio */ { $$ = NULL; }
    ;

/* 13. statement -> expression-stmt | compound-stmt | selection-stmt
 *                | iteration-stmt | return-stmt */
statement :
    expression_stmt { $$ = $1; }
    | compound_stmt { $$ = $1; }
    | selection_stmt { $$ = $1; }
    | iteration_stmt { $$ = $1; }
    | return_stmt { $$ = $1; }
    | error SEMI { $$ = NULL; }     /* recuperacao: descarta ate o proximo ';' */
    ;

/* 14. expression-stmt -> expression ; | ; */
expression_stmt :
    expression SEMI { $$ = $1; }
    | SEMI { $$ = NULL; }
    ;

/* 15. selection-stmt -> if ( expression ) statement
 *                     | if ( expression ) statement else statement */
selection_stmt :
    IF LPAREN expression RPAREN statement
    {
        $$ = newStmtNode(STMT_IF, @1.first_line);
        $$->child[0] = $3;  /* condicao */
        $$->child[1] = $5;  /* then */
    }
    | IF LPAREN expression RPAREN statement ELSE statement
    {
        $$ = newStmtNode(STMT_IF, @1.first_line);
        $$->child[0] = $3;  /* condicao */
        $$->child[1] = $5;  /* then */
        $$->child[2] = $7;  /* else */
    }
    ;

/* 16. iteration-stmt -> while ( expression ) statement */
iteration_stmt :
    WHILE LPAREN expression RPAREN statement
    {
        $$ = newStmtNode(STMT_WHILE, @1.first_line);
        $$->child[0] = $3;  /* condicao */
        $$->child[1] = $5;  /* corpo */
    }
    ;

/* 17. return-stmt -> return ; | return expression ; */
return_stmt :
    RETURN SEMI { $$ = newStmtNode(STMT_RETURN, @1.first_line); }
    | RETURN expression SEMI
    {
        $$ = newStmtNode(STMT_RETURN, @1.first_line);
        $$->child[0] = $2;
    }
    ;

/* 18. expression -> var = expression | simple-expression */
expression :
    var ASSIGN expression
    {
        $$ = newExpNode(EXP_ASSIGN, @2.first_line);
        $$->child[0] = $1;
        $$->child[1] = $3;
    }
    | simple_expression { $$ = $1; }
    ;

/* 19. var -> ID | ID [ expression ] */
var :
    ID
    {
        $$ = newExpNode(EXP_ID, @1.first_line);
        $$->name = $1;      /* a AST passa a ser dona do lexema */
    }
    | ID LBRACK expression RBRACK
    {
        $$ = newExpNode(EXP_INDEX, @1.first_line);
        $$->name = $1;
        $$->child[0] = $3;  /* indice */
    }
    ;

/* 20. simple-expression -> additive-expression relop additive-expression
 *                        | additive-expression */
simple_expression :
    additive_expression relop additive_expression
    { $$ = newOpNode($2, $1, $3, @2.first_line); }
    | additive_expression { $$ = $1; }
    ;

/* 21. relop -> <= | < | > | >= | == | != */
relop : LE { $$ = LE; }
      | LT { $$ = LT; }
      | GT { $$ = GT; }
      | GE { $$ = GE; }
      | EQ { $$ = EQ; }
      | NE { $$ = NE; }
      ;

/* 22. additive-expression -> additive-expression addop term | term
 * A recursao a esquerda garante a associatividade a esquerda de + e -. */
additive_expression :
    additive_expression addop term
    { $$ = newOpNode($2, $1, $3, @2.first_line); }
    | term { $$ = $1; }
    ;

/* 23. addop -> + | - */
addop : PLUS { $$ = PLUS; }
      | MINUS { $$ = MINUS; }
      ;

/* 24. term -> term mulop factor | factor
 * "term" fica abaixo de "additive-expression": * e / tem maior precedencia. */
term :
    term mulop factor
    { $$ = newOpNode($2, $1, $3, @2.first_line); }
    | factor { $$ = $1; }
    ;

/* 25. mulop -> * | / */
mulop : TIMES { $$ = TIMES; }
      | DIVIDE { $$ = DIVIDE; }
      ;

/* 26. factor -> ( expression ) | var | call | NUM */
factor :
    LPAREN expression RPAREN { $$ = $2; }
    | var { $$ = $1; }
    | call { $$ = $1; }
    | NUM
    {
        $$ = newExpNode(EXP_CONST, @1.first_line);
        $$->val = $1;
    }
    ;

/* 27. call -> ID ( args ) */
call :
    ID LPAREN args RPAREN
    {
        $$ = newExpNode(EXP_CALL, @1.first_line);
        $$->name = $1;
        $$->child[0] = $3;  /* argumentos */
    }
    ;

/* 28. args -> arg-list | empty */
args :
    arg_list { $$ = $1; }
    | /* vazio */ { $$ = NULL; }
    ;

/* 29. arg-list -> arg-list , expression | expression */
arg_list :
    arg_list COMMA expression { $$ = appendSibling($1, $3); }
    | expression { $$ = $1; }
    ;

%%

static TreeNode *newOpNode(int op, TreeNode *esquerda, TreeNode *direita, int linha) {
    TreeNode *t = newExpNode(EXP_OP, linha);
    t->op = op;
    t->child[0] = esquerda;
    t->child[1] = direita;
    return t;
}

/* ===== Mensagens de erro sintatico ===== */

/* Converte o nome interno do token (como o Bison escreve) no texto do fonte */
static const char *traduzir_token(const char *token) {
    static const char *tabela[][2] = {
        {"SEMI", ";"},     {"COMMA", ","},   {"ASSIGN", "="},
        {"LPAREN", "("},   {"RPAREN", ")"},  {"LBRACK", "["},
        {"RBRACK", "]"},   {"LBRACE", "{"},  {"RBRACE", "}"},
        {"PLUS", "+"},     {"MINUS", "-"},   {"TIMES", "*"},
        {"DIVIDE", "/"},   {"LT", "<"},      {"LE", "<="},
        {"GT", ">"},       {"GE", ">="},     {"EQ", "=="},
        {"NE", "!="},      {"IF", "if"},     {"ELSE", "else"},
        {"WHILE", "while"}, {"RETURN", "return"}, {"INT", "int"},
        {"VOID", "void"},  {"$end", "EOF"},  {"end of file", "EOF"}
    };
    size_t i;

    for (i = 0; i < sizeof(tabela) / sizeof(tabela[0]); i++) {
        if (strcmp(token, tabela[i][0]) == 0) return tabela[i][1];
    }
    return token;   /* ID e NUM ficam como estao */
}

/* Acrescenta mais um token (entre aspas) a lista "esperado" */
static void acrescentar_esperado(char *esperado, const char *token) {
    size_t usado = strlen(esperado);

    snprintf(esperado + usado, ESPERADO_MAX - usado, "%s\"%s\"",
             usado > 0 ? " ou " : "", traduzir_token(token));
}

/* Extrai de "..., expecting A or B or C" a lista: "A" ou "B" ou "C" */
static void listar_esperados(const char *mensagem, char *esperado) {
    static const char marcador[] = "expecting ";
    static const char separador[] = " or ";
    const char *inicio = strstr(mensagem, marcador);
    char token[64];

    esperado[0] = '\0';
    if (inicio == NULL) return;
    inicio += strlen(marcador);

    while (*inicio != '\0') {
        const char *fim = strstr(inicio, separador);
        size_t tamanho = (fim != NULL) ? (size_t) (fim - inicio) : strlen(inicio);

        if (tamanho >= sizeof(token)) tamanho = sizeof(token) - 1;
        memcpy(token, inicio, tamanho);
        token[tamanho] = '\0';
        acrescentar_esperado(esperado, token);

        if (fim == NULL) break;
        inicio = fim + strlen(separador);
    }
}

/* Quando ha muitas alternativas o Bison nao as lista: deduzimos pelo contexto */
static const char *esperado_pelo_contexto(int fim_de_arquivo) {
    switch (token_anterior) {
        case ID:
        case NUM:
        case RPAREN:
        case RBRACK:
            return "\";\" ou operador";     /* o token anterior encerrava um operando */
    }
    return fim_de_arquivo ? "\"}\"" : "inicio de comando ou \"}\"";
}

void yyerror(const char *mensagem) {
    char esperado[ESPERADO_MAX];
    int fim_de_arquivo = (yychar == 0);     /* yychar: token que causou o erro */
    const char *inesperado = fim_de_arquivo ? "EOF" : yytext;
    int linha = fim_de_arquivo ? linha_token_anterior : yylloc.first_line;

    listar_esperados(mensagem, esperado);
    if (esperado[0] == '\0') {
        snprintf(esperado, sizeof(esperado), "%s", esperado_pelo_contexto(fim_de_arquivo));
    }
    erro_sintatico(inesperado, esperado, linha);
}
