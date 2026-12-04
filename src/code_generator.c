/* code_generator.c - Codigo intermediario de tres enderecos (sem otimizacoes)
 *
 * Instrucoes emitidas:
 *     t1 = a + b              operacao aritmetica ou relacional
 *     x = t1                  copia
 *     t2 = v[i]   v[i] = t2   leitura e escrita em array
 *     if_false t1 goto L1     desvio condicional
 *     goto L2                 desvio incondicional
 *     L1:                     rotulo
 *     param x                 passagem de argumento
 *     t3 = call f, 2          chamada com retorno (2 = numero de argumentos)
 *     call f, 2               chamada de funcao void
 *     t4 = input              leitura          output t4      escrita
 *     return x  /  return     retorno
 *     func f ... endfunc      limites de uma funcao; getparam recebe parametro
 */
#include "code_generator.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define OPERANDO_MAX 64
#define INDENTACAO "    "
#define NOME_INPUT "input"
#define NOME_OUTPUT "output"

/* Um operando e uma constante, uma variavel ou um temporario */
typedef struct {
    char texto[OPERANDO_MAX];
} Operando;

static int contadorTemporarios = 0;
static int contadorLabels = 0;

static Operando gerarExpressao(const TreeNode *no);
static void gerarComando(const TreeNode *no);

static Operando operandoVazio(void) {
    Operando o;
    o.texto[0] = '\0';
    return o;
}

/* Nome da variavel no codigo. Uma variavel declarada em bloco interno ganha o
 * sufixo _bN para nao se confundir com outra de mesmo nome do bloco externo. */
static Operando operandoVariavel(const TreeNode *no) {
    Operando o;
    if (no->bloco > 0) {
        snprintf(o.texto, sizeof(o.texto), "%s_b%d", no->name, no->bloco);
    } else {
        snprintf(o.texto, sizeof(o.texto), "%s", no->name);
    }
    return o;
}

static Operando novoTemporario(void) {
    Operando o;
    snprintf(o.texto, sizeof(o.texto), "t%d", ++contadorTemporarios);
    return o;
}

static int novoLabel(void) {
    return ++contadorLabels;
}

static void emitirLabel(int label) {
    printf("L%d:\n", label);
}

/* ===== Expressoes ===== */

static Operando gerarConstante(const TreeNode *no) {
    Operando o;
    snprintf(o.texto, sizeof(o.texto), "%d", no->val);
    return o;
}

/* t = v[i] */
static Operando gerarLeituraArray(const TreeNode *no) {
    Operando indice = gerarExpressao(no->child[0]);
    Operando array = operandoVariavel(no);
    Operando temp = novoTemporario();

    printf(INDENTACAO "%s = %s[%s]\n", temp.texto, array.texto, indice.texto);
    return temp;
}

/* t = a op b */
static Operando gerarOperacao(const TreeNode *no) {
    Operando esquerda = gerarExpressao(no->child[0]);
    Operando direita = gerarExpressao(no->child[1]);
    Operando temp = novoTemporario();

    printf(INDENTACAO "%s = %s %s %s\n", temp.texto, esquerda.texto,
           opSymbol(no->op), direita.texto);
    return temp;
}

/* x = valor   ou   v[i] = valor */
static Operando gerarAtribuicao(const TreeNode *no) {
    const TreeNode *destino = no->child[0];
    Operando valor = gerarExpressao(no->child[1]);
    Operando nome = operandoVariavel(destino);

    if (destino->kind.exp == EXP_INDEX) {
        Operando indice = gerarExpressao(destino->child[0]);
        printf(INDENTACAO "%s[%s] = %s\n", nome.texto, indice.texto, valor.texto);
        return valor;
    }
    printf(INDENTACAO "%s = %s\n", nome.texto, valor.texto);
    return nome;
}

static int contarArgumentos(const TreeNode *argumento) {
    int n = 0;
    for (; argumento != NULL; argumento = argumento->sibling) n++;
    return n;
}

/* Avalia todos os argumentos e so depois emite os "param", na ordem */
static void gerarArgumentos(const TreeNode *argumento, int quantidade) {
    Operando *valores;
    int i;

    if (quantidade == 0) return;
    valores = (Operando *) malloc(quantidade * sizeof(Operando));
    if (valores == NULL) {
        fprintf(stderr, "ERRO: falha ao alocar memoria no gerador de codigo\n");
        exit(EXIT_FAILURE);
    }
    for (i = 0; i < quantidade; i++, argumento = argumento->sibling) {
        valores[i] = gerarExpressao(argumento);
    }
    for (i = 0; i < quantidade; i++) {
        printf(INDENTACAO "param %s\n", valores[i].texto);
    }
    free(valores);
}

static Operando gerarChamada(const TreeNode *no) {
    int quantidade = contarArgumentos(no->child[0]);
    Operando temp;

    if (strcmp(no->name, NOME_INPUT) == 0) {            /* t = input */
        temp = novoTemporario();
        printf(INDENTACAO "%s = input\n", temp.texto);
        return temp;
    }
    if (strcmp(no->name, NOME_OUTPUT) == 0) {           /* output x */
        Operando valor = gerarExpressao(no->child[0]);
        printf(INDENTACAO "output %s\n", valor.texto);
        return operandoVazio();
    }

    gerarArgumentos(no->child[0], quantidade);
    if (no->type == TYPE_VOID) {                        /* funcao sem retorno */
        printf(INDENTACAO "call %s, %d\n", no->name, quantidade);
        return operandoVazio();
    }
    temp = novoTemporario();
    printf(INDENTACAO "%s = call %s, %d\n", temp.texto, no->name, quantidade);
    return temp;
}

/* Gera o codigo da expressao e devolve o operando que guarda o resultado */
static Operando gerarExpressao(const TreeNode *no) {
    if (no == NULL || no->nodekind != NODE_EXP) return operandoVazio();

    switch (no->kind.exp) {
        case EXP_CONST:  return gerarConstante(no);
        case EXP_ID:     return operandoVariavel(no);
        case EXP_INDEX:  return gerarLeituraArray(no);
        case EXP_OP:     return gerarOperacao(no);
        case EXP_ASSIGN: return gerarAtribuicao(no);
        case EXP_CALL:   return gerarChamada(no);
    }
    return operandoVazio();
}

/* ===== Comandos ===== */

static void gerarLista(const TreeNode *no) {
    for (; no != NULL; no = no->sibling) gerarComando(no);
}

static void gerarIf(const TreeNode *no) {
    Operando teste = gerarExpressao(no->child[0]);
    int labelFalso = novoLabel();

    printf(INDENTACAO "if_false %s goto L%d\n", teste.texto, labelFalso);
    gerarComando(no->child[1]);

    if (no->child[2] != NULL) {
        int labelFim = novoLabel();
        printf(INDENTACAO "goto L%d\n", labelFim);
        emitirLabel(labelFalso);
        gerarComando(no->child[2]);
        emitirLabel(labelFim);
    } else {
        emitirLabel(labelFalso);
    }
}

static void gerarWhile(const TreeNode *no) {
    int labelInicio = novoLabel();
    int labelFim = novoLabel();
    Operando teste;

    emitirLabel(labelInicio);
    teste = gerarExpressao(no->child[0]);
    printf(INDENTACAO "if_false %s goto L%d\n", teste.texto, labelFim);
    gerarComando(no->child[1]);
    printf(INDENTACAO "goto L%d\n", labelInicio);
    emitirLabel(labelFim);
}

static void gerarReturn(const TreeNode *no) {
    if (no->child[0] != NULL) {
        Operando valor = gerarExpressao(no->child[0]);
        printf(INDENTACAO "return %s\n", valor.texto);
    } else {
        printf(INDENTACAO "return\n");
    }
}

static void gerarComando(const TreeNode *no) {
    if (no == NULL) return;
    if (no->nodekind == NODE_EXP) {
        gerarExpressao(no);
        return;
    }
    if (no->nodekind != NODE_STMT) return;

    switch (no->kind.stmt) {
        case STMT_COMPOUND: gerarLista(no->child[1]); break;  /* declaracoes locais nao geram codigo */
        case STMT_IF:       gerarIf(no);              break;
        case STMT_WHILE:    gerarWhile(no);           break;
        case STMT_RETURN:   gerarReturn(no);          break;
    }
}

/* ===== Declaracoes globais ===== */

static void gerarFuncao(const TreeNode *funcao) {
    const TreeNode *parametro;

    printf("func %s\n", funcao->name);
    for (parametro = funcao->child[0]; parametro != NULL; parametro = parametro->sibling) {
        printf(INDENTACAO "getparam %s\n", parametro->name);
    }
    gerarComando(funcao->child[1]);
    printf("endfunc\n\n");
}

void codeGen(const TreeNode *arvoreSintatica) {
    const TreeNode *no;

    contadorTemporarios = 0;
    contadorLabels = 0;

    for (no = arvoreSintatica; no != NULL; no = no->sibling) {
        if (no->nodekind != NODE_DECL) continue;
        switch (no->kind.decl) {
            case DECL_FUNC:  gerarFuncao(no);                               break;
            case DECL_ARRAY: printf("global %s[%d]\n", no->name, no->val);  break;
            case DECL_VAR:   printf("global %s\n", no->name);               break;
            default:                                                        break;
        }
    }
}
