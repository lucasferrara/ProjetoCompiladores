/* code_generator.h - Gerador de codigo intermediario de tres enderecos */
#ifndef CODE_GENERATOR_H
#define CODE_GENERATOR_H

#include "ast.h"

/* Lineariza a AST (ja anotada pelo analisador semantico) e imprime o
 * codigo de tres enderecos na saida padrao, sem otimizacoes. */
void codeGen(const TreeNode *arvoreSintatica);

#endif /* CODE_GENERATOR_H */
