/* main.c - Programa principal do compilador C-Minus
 *
 * Fases, na ordem:
 *   1. analise lexica     (lista os tokens; erro lexico interrompe a compilacao)
 *   2. analise sintatica  (constroi a AST; tenta se recuperar dos erros)
 *   3. analise semantica  (percorre a AST e monta a Tabela de Simbolos)
 *   4. codigo intermediario de tres enderecos
 */
#include <stdio.h>
#include <stdlib.h>
#include "ast.h"
#include "code_generator.h"
#include "erros.h"
#include "scanner.h"
#include "semantic.h"
#include "symtab.h"

#define ARQUIVO_DOT "ast.dot"
#define TAMANHO_BLOCO 4096

static void titulo(const char *texto) {
    printf("\n==================================================================\n");
    printf("  %s\n", texto);
    printf("==================================================================\n");
}

/* A entrada padrao nao pode ser relida; copiamos para um arquivo temporario */
static FILE *copiar_entrada_padrao(void) {
    FILE *temporario = tmpfile();
    char bloco[TAMANHO_BLOCO];
    size_t lidos;

    if (temporario == NULL) return NULL;
    while ((lidos = fread(bloco, 1, sizeof(bloco), stdin)) > 0) {
        if (fwrite(bloco, 1, lidos, temporario) != lidos) {
            fclose(temporario);
            return NULL;
        }
    }
    rewind(temporario);
    return temporario;
}

static FILE *abrir_fonte(int argc, char **argv) {
    FILE *fonte;

    if (argc > 2) {
        fprintf(stderr, "Uso: %s [arquivo.cm]\n", argv[0]);
        return NULL;
    }
    fonte = (argc == 2) ? fopen(argv[1], "r") : copiar_entrada_padrao();
    if (fonte == NULL) {
        fprintf(stderr, "ERRO: nao foi possivel abrir '%s'\n", argc == 2 ? argv[1] : "entrada padrao");
    }
    return fonte;
}

/* Devolve 1 se a fase terminou sem erros */
static int fase_lexica(FILE *fonte) {
    titulo("1. ANALISE LEXICA - TOKENS");
    yyin = fonte;
    if (!listar_tokens()) {
        printf("\nCompilacao interrompida: erro lexico.\n");
        return 0;
    }
    return 1;
}

static int fase_sintatica(FILE *fonte) {
    titulo("2. ANALISE SINTATICA");
    rewind(fonte);
    reiniciar_scanner(fonte);
    yyparse();
    if (erros_sintaticos() > 0) {
        printf("\nCompilacao interrompida: %d erro(s) sintatico(s).\n", erros_sintaticos());
        return 0;
    }
    printf("Nenhum erro sintatico.\n");
    return 1;
}

static int fase_semantica(void) {
    titulo("3. ANALISE SEMANTICA");
    analisar(ast_raiz);
    if (erros_semanticos() == 0) printf("Nenhum erro semantico.\n");

    titulo("TABELA DE SIMBOLOS");
    st_print();

    titulo("ARVORE SINTATICA ABSTRATA (AST)");
    printTree(ast_raiz);
    if (printTreeDOT(ast_raiz, ARQUIVO_DOT)) {
        printf("\nAST em Graphviz gravada em %s (dot -Tpng %s -o ast.png)\n",
               ARQUIVO_DOT, ARQUIVO_DOT);
    }

    if (erros_semanticos() > 0) {
        printf("\nCompilacao interrompida: %d erro(s) semantico(s).\n", erros_semanticos());
        return 0;
    }
    return 1;
}

int main(int argc, char **argv) {
    FILE *fonte = abrir_fonte(argc, argv);
    int sucesso;

    if (fonte == NULL) return EXIT_FAILURE;

    sucesso = fase_lexica(fonte) && fase_sintatica(fonte) && fase_semantica();
    if (sucesso) {
        titulo("CODIGO INTERMEDIARIO (TRES ENDERECOS)");
        codeGen(ast_raiz);
    }

    freeTree(ast_raiz);
    st_free();
    fclose(fonte);
    return sucesso ? EXIT_SUCCESS : EXIT_FAILURE;
}
