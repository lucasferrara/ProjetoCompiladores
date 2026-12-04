/* semantic.c - Analise semantica sobre a AST */
#include "semantic.h"
#include "erros.h"
#include "symtab.h"
#include <stdlib.h>
#include <string.h>

#define NOME_MAIN "main"
#define NOME_INPUT "input"
#define NOME_OUTPUT "output"

/* Funcao que esta sendo analisada (para checar "return" e nomear os blocos) */
static const char *funcao_atual = NULL;
static TipoVar retorno_atual = TYPE_VOID;
static int contador_blocos = 0;

static TipoVar analisar_expressao(TreeNode *e);
static void analisar_comando(TreeNode *t);

/* ===== Utilitarios ===== */

/* Primeiro identificador que aparece na expressao (para a mensagem de erro) */
static const char *primeiro_identificador(const TreeNode *e) {
    int i;

    if (e == NULL) return NULL;
    if (e->name != NULL) return e->name;
    for (i = 0; i < MAXCHILDREN; i++) {
        const char *nome = primeiro_identificador(e->child[i]);
        if (nome != NULL) return nome;
    }
    return NULL;
}

static const char *identificador_ou(const TreeNode *e, const char *padrao) {
    const char *nome = primeiro_identificador(e);
    return nome != NULL ? nome : padrao;
}

static void erro_duplicado(const TreeNode *d) {
    const Simbolo *anterior = st_lookup_current(d->name);

    if (anterior != NULL && anterior->linha > 0) {
        erro_semantico(d->name, d->lineno,
                       "identificador ja declarado no escopo \"%s\" (linha %d)",
                       st_scope_name(), anterior->linha);
    } else {
        erro_semantico(d->name, d->lineno,
                       "identificador ja declarado no escopo \"%s\"", st_scope_name());
    }
}

/* ===== Declaracoes ===== */

static void declarar_variavel(const TreeNode *d) {
    int eh_array = (d->kind.decl == DECL_ARRAY);
    TipoVar tipo = d->type;

    if (d->type == TYPE_VOID) {
        erro_semantico(d->name, d->lineno, "variavel nao pode ser declarada com o tipo void");
    } else if (eh_array) {
        tipo = TYPE_INT_ARRAY;
    }
    if (st_insert(d->name, tipo, eh_array ? KIND_ARRAY : KIND_VAR, d->val, d->lineno) == NULL) {
        erro_duplicado(d);
    }
}

static void declarar_parametro(const TreeNode *p, Simbolo *funcao) {
    TipoVar tipo = (p->kind.decl == DECL_PARAM_ARRAY) ? TYPE_INT_ARRAY : TYPE_INT;

    if (p->type == TYPE_VOID) {
        erro_semantico(p->name, p->lineno, "parametro nao pode ser declarado com o tipo void");
    }
    if (st_insert(p->name, tipo, KIND_PARAM, 0, p->lineno) == NULL) {
        erro_duplicado(p);
    }
    st_add_param(funcao, tipo);
}

/* Bloco { declaracoes comandos }. O corpo de uma funcao compartilha o escopo
 * dos parametros; os demais blocos abrem um escopo proprio. */
static void analisar_bloco(TreeNode *bloco, int novo_escopo) {
    TreeNode *t;

    if (bloco == NULL) return;
    if (novo_escopo) {
        char nome[NOME_ESCOPO_MAX];
        snprintf(nome, sizeof(nome), "%s.bloco%d", funcao_atual, ++contador_blocos);
        st_enter_scope(nome, contador_blocos);
    }
    for (t = bloco->child[0]; t != NULL; t = t->sibling) declarar_variavel(t);
    for (t = bloco->child[1]; t != NULL; t = t->sibling) analisar_comando(t);
    if (novo_escopo) st_leave_scope();
}

static void analisar_funcao(TreeNode *f) {
    Simbolo *simbolo = st_insert(f->name, f->type, KIND_FUNC, 0, f->lineno);
    TreeNode *p;

    if (simbolo == NULL) erro_duplicado(f);

    funcao_atual = f->name;
    retorno_atual = f->type;
    contador_blocos = 0;

    st_enter_scope(f->name, 0);
    for (p = f->child[0]; p != NULL; p = p->sibling) declarar_parametro(p, simbolo);
    analisar_bloco(f->child[1], 0);
    st_leave_scope();

    funcao_atual = NULL;
}

/* ===== Comandos ===== */

static void verificar_condicao(TreeNode *condicao, const char *comando, int linha) {
    TipoVar tipo = analisar_expressao(condicao);

    if (tipo != TYPE_INT && tipo != TYPE_ERROR) {
        erro_semantico(identificador_ou(condicao, comando), linha,
                       "condicao do %s deve ser do tipo int (encontrado %s)",
                       comando, typeName(tipo));
    }
}

static void analisar_return(TreeNode *t) {
    if (t->child[0] == NULL) {
        if (retorno_atual == TYPE_INT) {
            erro_semantico(funcao_atual, t->lineno, "funcao do tipo int deve retornar um valor");
        }
        return;
    }
    {
        TipoVar tipo = analisar_expressao(t->child[0]);
        if (retorno_atual == TYPE_VOID) {
            erro_semantico(funcao_atual, t->lineno, "funcao do tipo void nao pode retornar valor");
        } else if (tipo != TYPE_INT && tipo != TYPE_ERROR) {
            erro_semantico(funcao_atual, t->lineno,
                           "valor de retorno deve ser int (encontrado %s)", typeName(tipo));
        }
    }
}

static void analisar_comando(TreeNode *t) {
    if (t == NULL) return;
    if (t->nodekind == NODE_EXP) {
        analisar_expressao(t);
        return;
    }
    if (t->nodekind != NODE_STMT) return;

    switch (t->kind.stmt) {
        case STMT_COMPOUND:
            analisar_bloco(t, 1);
            break;
        case STMT_IF:
            verificar_condicao(t->child[0], "if", t->lineno);
            analisar_comando(t->child[1]);
            analisar_comando(t->child[2]);
            break;
        case STMT_WHILE:
            verificar_condicao(t->child[0], "while", t->lineno);
            analisar_comando(t->child[1]);
            break;
        case STMT_RETURN:
            analisar_return(t);
            break;
    }
}

/* ===== Expressoes ===== */

static TipoVar tipo_identificador(TreeNode *e) {
    const Simbolo *s = st_lookup(e->name);

    if (s == NULL) {
        erro_semantico(e->name, e->lineno, "identificador nao declarado");
        return TYPE_ERROR;
    }
    if (s->kind == KIND_FUNC) {
        erro_semantico(e->name, e->lineno, "funcao usada como variavel");
        return TYPE_ERROR;
    }
    e->bloco = s->bloco;
    /* variavel void ja foi reportada na declaracao */
    return s->tipo == TYPE_VOID ? TYPE_ERROR : s->tipo;
}

static TipoVar tipo_indexacao(TreeNode *e) {
    TipoVar tipo_indice = analisar_expressao(e->child[0]);
    const Simbolo *s = st_lookup(e->name);

    if (s == NULL) {
        erro_semantico(e->name, e->lineno, "identificador nao declarado");
        return TYPE_ERROR;
    }
    if (s->tipo != TYPE_INT_ARRAY) {
        erro_semantico(e->name, e->lineno, "identificador nao e um array e nao pode ser indexado");
        return TYPE_ERROR;
    }
    e->bloco = s->bloco;
    if (tipo_indice != TYPE_INT && tipo_indice != TYPE_ERROR) {
        erro_semantico(e->name, e->lineno,
                       "indice de array deve ser int (encontrado %s)", typeName(tipo_indice));
        return TYPE_ERROR;
    }
    return TYPE_INT;
}

static TipoVar tipo_operacao(TreeNode *e) {
    TipoVar esq = analisar_expressao(e->child[0]);
    TipoVar dir = analisar_expressao(e->child[1]);
    const TreeNode *culpado;

    if (esq == TYPE_ERROR || dir == TYPE_ERROR) return TYPE_ERROR;
    if (esq == TYPE_INT && dir == TYPE_INT) return TYPE_INT;

    culpado = (esq != TYPE_INT) ? e->child[0] : e->child[1];
    erro_semantico(identificador_ou(culpado, opSymbol(e->op)), e->lineno,
                   "operador \"%s\" exige operandos int (encontrado %s e %s)",
                   opSymbol(e->op), typeName(esq), typeName(dir));
    return TYPE_ERROR;
}

static TipoVar tipo_atribuicao(TreeNode *e) {
    TreeNode *destino = e->child[0];
    TipoVar tipo_destino = analisar_expressao(destino);
    TipoVar tipo_valor = analisar_expressao(e->child[1]);

    if (tipo_destino == TYPE_ERROR || tipo_valor == TYPE_ERROR) return TYPE_ERROR;
    if (tipo_destino == TYPE_INT_ARRAY) {
        erro_semantico(destino->name, e->lineno,
                       "nao e possivel atribuir a um array inteiro (use um indice)");
        return TYPE_ERROR;
    }
    if (tipo_valor != TYPE_INT) {
        erro_semantico(destino->name, e->lineno,
                       "tipos incompativeis na atribuicao (int recebe %s)", typeName(tipo_valor));
        return TYPE_ERROR;
    }
    return TYPE_INT;
}

static void verificar_argumentos(const TreeNode *chamada, const Simbolo *funcao) {
    const TreeNode *arg;
    int n = 0;

    for (arg = chamada->child[0]; arg != NULL; arg = arg->sibling) {
        if (n < funcao->num_params && arg->type != TYPE_ERROR &&
            arg->type != funcao->param_types[n]) {
            erro_semantico(chamada->name, chamada->lineno,
                           "argumento %d incompativel (esperado %s, encontrado %s)",
                           n + 1, typeName(funcao->param_types[n]), typeName(arg->type));
        }
        n++;
    }
    if (n != funcao->num_params) {
        erro_semantico(chamada->name, chamada->lineno,
                       "funcao espera %d argumento(s), mas recebeu %d", funcao->num_params, n);
    }
}

static TipoVar tipo_chamada(TreeNode *e) {
    const Simbolo *s;
    TreeNode *arg;

    for (arg = e->child[0]; arg != NULL; arg = arg->sibling) analisar_expressao(arg);

    s = st_lookup(e->name);
    if (s == NULL) {
        erro_semantico(e->name, e->lineno, "funcao nao declarada");
        return TYPE_ERROR;
    }
    if (s->kind != KIND_FUNC) {
        erro_semantico(e->name, e->lineno, "identificador nao e uma funcao");
        return TYPE_ERROR;
    }
    verificar_argumentos(e, s);
    return s->tipo;
}

/* Calcula o tipo da expressao e o anota no no (usado depois pelo gerador) */
static TipoVar analisar_expressao(TreeNode *e) {
    TipoVar tipo = TYPE_ERROR;

    if (e == NULL || e->nodekind != NODE_EXP) return TYPE_ERROR;
    switch (e->kind.exp) {
        case EXP_CONST:  tipo = TYPE_INT;               break;
        case EXP_ID:     tipo = tipo_identificador(e);  break;
        case EXP_INDEX:  tipo = tipo_indexacao(e);      break;
        case EXP_OP:     tipo = tipo_operacao(e);       break;
        case EXP_ASSIGN: tipo = tipo_atribuicao(e);     break;
        case EXP_CALL:   tipo = tipo_chamada(e);        break;
    }
    e->type = tipo;
    return tipo;
}

/* ===== Regras de main(), input() e output() ===== */

static void declarar_predefinidas(void) {
    Simbolo *saida;

    st_insert(NOME_INPUT, TYPE_INT, KIND_FUNC, 0, 0);       /* int input(void)   */
    saida = st_insert(NOME_OUTPUT, TYPE_VOID, KIND_FUNC, 0, 0); /* void output(int) */
    st_add_param(saida, TYPE_INT);
}

/* O programa deve terminar com a declaracao "void main(void)" */
static void verificar_main(const TreeNode *raiz) {
    const TreeNode *ultima = raiz;
    const Simbolo *principal = st_lookup(NOME_MAIN);

    if (ultima == NULL) return;
    while (ultima->sibling != NULL) ultima = ultima->sibling;

    if (principal == NULL || principal->kind != KIND_FUNC) {
        erro_semantico(NOME_MAIN, ultima->lineno, "funcao main nao declarada");
        return;
    }
    if (principal->tipo != TYPE_VOID || principal->num_params != 0) {
        erro_semantico(NOME_MAIN, principal->linha, "main deve ser declarada como void main(void)");
    }
    if (ultima->kind.decl != DECL_FUNC || strcmp(ultima->name, NOME_MAIN) != 0) {
        erro_semantico(NOME_MAIN, principal->linha, "main deve ser a ultima declaracao do programa");
    }
}

void analisar(TreeNode *raiz) {
    TreeNode *d;

    st_init();
    declarar_predefinidas();

    for (d = raiz; d != NULL; d = d->sibling) {
        if (d->nodekind != NODE_DECL) continue;
        if (d->kind.decl == DECL_FUNC) {
            analisar_funcao(d);
        } else {
            declarar_variavel(d);
        }
    }
    verificar_main(raiz);
}
