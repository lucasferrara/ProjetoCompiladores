/* semantic.h - Analisador semantico: percorre a AST e preenche a Tabela de Simbolos */
#ifndef SEMANTIC_H
#define SEMANTIC_H

#include "ast.h"

/* Percorre a AST verificando declaracoes, escopos e tipos.
 * Os erros sao emitidos por erro_semantico(); consulte erros_semanticos(). */
void analisar(TreeNode *raiz);

#endif /* SEMANTIC_H */
