/* ast.c - Construcao e impressao da Arvore Sintatica Abstrata */
#include "ast.h"
#include "cminus.tab.h"
#include <stdlib.h>
#include <string.h>

#define LABEL_MAX 128
#define INDENT_STEP 2

/* ===== Criacao de nos ===== */

static TreeNode *newNode(NodeKind nodekind, int lineno) {
    TreeNode *t = (TreeNode *) calloc(1, sizeof(TreeNode));
    if (t == NULL) {
        fprintf(stderr, "ERRO: falha ao alocar memoria para a AST\n");
        exit(EXIT_FAILURE);
    }
    t->nodekind = nodekind;
    t->lineno = lineno;
    t->type = TYPE_VOID;
    return t;
}

static char *copyString(const char *s) {
    char *copia;

    if (s == NULL) return NULL;
    copia = (char *) malloc(strlen(s) + 1);
    if (copia == NULL) {
        fprintf(stderr, "ERRO: falha ao alocar memoria para a AST\n");
        exit(EXIT_FAILURE);
    }
    strcpy(copia, s);
    return copia;
}

TreeNode *newDeclNode(DeclKind kind, TipoVar type, const char *name, int lineno) {
    TreeNode *t = newNode(NODE_DECL, lineno);
    t->kind.decl = kind;
    t->type = type;
    t->name = copyString(name);
    return t;
}

TreeNode *newStmtNode(StmtKind kind, int lineno) {
    TreeNode *t = newNode(NODE_STMT, lineno);
    t->kind.stmt = kind;
    return t;
}

TreeNode *newExpNode(ExpKind kind, int lineno) {
    TreeNode *t = newNode(NODE_EXP, lineno);
    t->kind.exp = kind;
    t->type = TYPE_INT;
    return t;
}

TreeNode *appendSibling(TreeNode *lista, TreeNode *novo) {
    TreeNode *t = lista;

    if (lista == NULL) return novo;
    while (t->sibling != NULL) t = t->sibling;
    t->sibling = novo;
    return lista;
}

void freeTree(TreeNode *tree) {
    while (tree != NULL) {
        TreeNode *prox = tree->sibling;
        int i;
        for (i = 0; i < MAXCHILDREN; i++) freeTree(tree->child[i]);
        free(tree->name);
        free(tree);
        tree = prox;
    }
}

/* ===== Nomes auxiliares ===== */

const char *typeName(TipoVar type) {
    switch (type) {
        case TYPE_INT:       return "int";
        case TYPE_VOID:      return "void";
        case TYPE_INT_ARRAY: return "int[]";
        case TYPE_ERROR:     return "erro";
    }
    return "?";
}

const char *opSymbol(int op) {
    switch (op) {
        case PLUS:   return "+";
        case MINUS:  return "-";
        case TIMES:  return "*";
        case DIVIDE: return "/";
        case LT:     return "<";
        case LE:     return "<=";
        case GT:     return ">";
        case GE:     return ">=";
        case EQ:     return "==";
        case NE:     return "!=";
    }
    return "?";
}

/* Texto que descreve um no (usado na saida textual e no Graphviz) */
static void nodeLabel(const TreeNode *t, char *buf, size_t size) {
    if (t->nodekind == NODE_DECL) {
        switch (t->kind.decl) {
            case DECL_VAR:
                snprintf(buf, size, "Var: %s %s", typeName(t->type), t->name);
                break;
            case DECL_ARRAY:
                snprintf(buf, size, "Array: %s %s[%d]", typeName(t->type), t->name, t->val);
                break;
            case DECL_FUNC:
                snprintf(buf, size, "Funcao: %s %s", typeName(t->type), t->name);
                break;
            case DECL_PARAM:
                snprintf(buf, size, "Param: %s %s", typeName(t->type), t->name);
                break;
            case DECL_PARAM_ARRAY:
                snprintf(buf, size, "Param: int %s[]", t->name);
                break;
        }
    } else if (t->nodekind == NODE_STMT) {
        switch (t->kind.stmt) {
            case STMT_COMPOUND: snprintf(buf, size, "Bloco");  break;
            case STMT_IF:       snprintf(buf, size, "If");     break;
            case STMT_WHILE:    snprintf(buf, size, "While");  break;
            case STMT_RETURN:   snprintf(buf, size, "Return"); break;
        }
    } else {
        switch (t->kind.exp) {
            case EXP_OP:     snprintf(buf, size, "Op: %s", opSymbol(t->op)); break;
            case EXP_CONST:  snprintf(buf, size, "Const: %d", t->val);       break;
            case EXP_ID:     snprintf(buf, size, "Id: %s", t->name);         break;
            case EXP_INDEX:  snprintf(buf, size, "Indice: %s[]", t->name);   break;
            case EXP_ASSIGN: snprintf(buf, size, "Atribuicao: =");           break;
            case EXP_CALL:   snprintf(buf, size, "Chamada: %s()", t->name);  break;
        }
    }
}

/* ===== Saida textual ===== */

static void printTreeIndent(const TreeNode *tree, int indent) {
    char label[LABEL_MAX];
    int i;

    for (; tree != NULL; tree = tree->sibling) {
        nodeLabel(tree, label, sizeof(label));
        printf("%*s%s  (linha %d)\n", indent, "", label, tree->lineno);
        for (i = 0; i < MAXCHILDREN; i++) {
            printTreeIndent(tree->child[i], indent + INDENT_STEP);
        }
    }
}

void printTree(const TreeNode *tree) {
    printTreeIndent(tree, 0);
}

/* ===== Saida Graphviz ===== */

static void dotStyle(const TreeNode *t, const char **shape, const char **color) {
    *shape = "box";
    if (t->nodekind == NODE_DECL) {
        *color = (t->kind.decl == DECL_FUNC) ? "gold" : "lightgreen";
        if (t->kind.decl == DECL_FUNC) *shape = "ellipse";
    } else if (t->nodekind == NODE_STMT) {
        *color = (t->kind.stmt == STMT_RETURN) ? "pink" : "orange";
        if (t->kind.stmt == STMT_IF || t->kind.stmt == STMT_WHILE) *shape = "diamond";
    } else {
        *color = (t->kind.exp == EXP_OP || t->kind.exp == EXP_ASSIGN) ? "lavender" : "lightyellow";
    }
}

static void printDotNodes(FILE *fp, const TreeNode *tree, int parent_id, int *counter) {
    char label[LABEL_MAX];
    const char *shape;
    const char *color;
    int i;

    for (; tree != NULL; tree = tree->sibling) {
        int id = (*counter)++;

        nodeLabel(tree, label, sizeof(label));
        dotStyle(tree, &shape, &color);
        fprintf(fp, "  node%d [label=\"%s\", shape=%s, style=filled, fillcolor=%s];\n",
                id, label, shape, color);
        if (parent_id >= 0) {
            fprintf(fp, "  node%d -> node%d;\n", parent_id, id);
        }
        for (i = 0; i < MAXCHILDREN; i++) {
            printDotNodes(fp, tree->child[i], id, counter);
        }
    }
}

int printTreeDOT(const TreeNode *tree, const char *filename) {
    FILE *fp = fopen(filename, "w");
    int counter = 1;

    if (fp == NULL) {
        fprintf(stderr, "ERRO: nao foi possivel criar o arquivo '%s'\n", filename);
        return 0;
    }
    fprintf(fp, "digraph AST {\n");
    fprintf(fp, "  rankdir=TB;\n");
    fprintf(fp, "  node [fontname=\"Arial\", fontsize=12];\n");
    fprintf(fp, "  node0 [label=\"Programa\", shape=box, style=filled, fillcolor=lightblue];\n");
    printDotNodes(fp, tree, 0, &counter);
    fprintf(fp, "}\n");
    fclose(fp);
    return 1;
}
