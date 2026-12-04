/* ast.h - Arvore Sintatica Abstrata (AST) do compilador C-Minus */
#ifndef AST_H
#define AST_H

#include <stdio.h>

#define MAXCHILDREN 3

/* Tipos de dados da linguagem */
typedef enum {
    TYPE_INT,
    TYPE_VOID,
    TYPE_INT_ARRAY,
    TYPE_ERROR      /* usado para nao repetir erros em cascata */
} TipoVar;

/* Classes de nos */
typedef enum { NODE_DECL, NODE_STMT, NODE_EXP } NodeKind;

/* Declaracoes */
typedef enum {
    DECL_VAR,           /* int x;        */
    DECL_ARRAY,         /* int v[10];    */
    DECL_FUNC,          /* int f(...) {} */
    DECL_PARAM,         /* int a         */
    DECL_PARAM_ARRAY    /* int a[]       */
} DeclKind;

/* Comandos */
typedef enum { STMT_COMPOUND, STMT_IF, STMT_WHILE, STMT_RETURN } StmtKind;

/* Expressoes */
typedef enum {
    EXP_OP,         /* a + b, a < b ... */
    EXP_CONST,      /* 10               */
    EXP_ID,         /* x                */
    EXP_INDEX,      /* v[i]             */
    EXP_ASSIGN,     /* x = ...          */
    EXP_CALL        /* f(...)           */
} ExpKind;

/*
 * Filhos de cada no:
 *   DECL_FUNC      child[0] = parametros   child[1] = corpo (STMT_COMPOUND)
 *   STMT_COMPOUND  child[0] = declaracoes  child[1] = comandos
 *   STMT_IF        child[0] = condicao     child[1] = then     child[2] = else
 *   STMT_WHILE     child[0] = condicao     child[1] = corpo
 *   STMT_RETURN    child[0] = expressao (ou NULL)
 *   EXP_OP         child[0] = esquerda     child[1] = direita
 *   EXP_ASSIGN     child[0] = variavel     child[1] = expressao
 *   EXP_INDEX      child[0] = indice
 *   EXP_CALL       child[0] = argumentos
 * Listas (declaracoes, comandos, parametros, argumentos) usam "sibling".
 */
typedef struct treeNode {
    struct treeNode *child[MAXCHILDREN];
    struct treeNode *sibling;
    int lineno;
    NodeKind nodekind;
    union {
        DeclKind decl;
        StmtKind stmt;
        ExpKind exp;
    } kind;
    int op;         /* token do operador (EXP_OP) */
    int val;        /* valor (EXP_CONST) ou tamanho (DECL_ARRAY) */
    char *name;     /* identificador, quando houver */
    int bloco;      /* numero do bloco interno onde a variavel usada foi declarada
                       (0 = funcao ou global); preenchido pelo semantico */
    TipoVar type;   /* tipo declarado ou tipo calculado pelo semantico */
} TreeNode;

TreeNode *newDeclNode(DeclKind kind, TipoVar type, const char *name, int lineno);
TreeNode *newStmtNode(StmtKind kind, int lineno);
TreeNode *newExpNode(ExpKind kind, int lineno);

/* Acrescenta "novo" ao final da lista de irmaos "lista" e devolve o inicio */
TreeNode *appendSibling(TreeNode *lista, TreeNode *novo);

const char *typeName(TipoVar type);
const char *opSymbol(int op);

/* AST em formato textual (saida padrao) */
void printTree(const TreeNode *tree);

/* AST em formato Graphviz; devolve 1 em caso de sucesso */
int printTreeDOT(const TreeNode *tree, const char *filename);

void freeTree(TreeNode *tree);

#endif /* AST_H */
