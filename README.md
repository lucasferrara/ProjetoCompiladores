# Compilador C-Minus

**Projeto Final da UC de Compiladores - 2026.2**  
**Alunos:** Daniel Kruguer, Lucas Cauã, Shogo Miyazaki.

Compilador para a linguagem C-Minus (Apêndice A do livro de Kenneth C. Louden): análise léxica, tabela de símbolos, análise sintática com construção da AST, análise semântica e geração de código intermediário de três endereços.

## Requisitos

GCC, Flex, Bison e Make. No WSL (Ubuntu):

```bash
sudo apt-get install gcc flex bison make
```

## Compilação e uso

```bash
make                     # gera o executável ./cminus
./cminus programa.cm     # compila um programa C-Minus
make clean               # remove os arquivos gerados
```

## Testes

```bash
make test                    # roda tests/exemplos/gcd.cm
make testes                  # roda todos os programas de tests/exemplos/
make testes TESTES=<dir>     # roda os programas .c ou .cm de outro diretório
```

`make testes` grava em `tests/resultados/` a saída de cada programa (`X.txt`), a AST em Graphviz (`X.dot`) e um `RESUMO.txt` com uma linha por teste.

| Exemplo em `tests/exemplos/` | O que mostra |
|---------|--------------|
| `gcd.cm` | Programa correto (MDC): Tabela de Símbolos, AST e código de três endereços |
| `erro_lexico.cm` | Caractere inválido: a compilação é interrompida |
| `erro_sintatico.cm` | Dois erros sintáticos: o parser se recupera e relata os dois |
| `erros_semanticos.cm` | Erros semânticos: void, duplicação, não declarado, tipos, `output` e `main` |

## Saídas do compilador

Impressas na saída padrão, uma seção por fase:

1. **Análise léxica**: sequência de tokens com a linha de cada um.
2. **Análise sintática**: erros sintáticos, ou aviso de que não houve nenhum.
3. **Análise semântica**: erros semânticos, ou aviso de que não houve nenhum.
4. **Tabela de Símbolos**: nome, tipo, categoria, escopo e linha de cada identificador.
5. **AST** em formato textual (também gravada em `ast.dot`).
6. **Código intermediário** de três endereços.

### Comportamento em caso de erro

| Erro | O que acontece |
|------|----------------|
| Léxico | A compilação é interrompida no primeiro erro. |
| Sintático | O parser se recupera e continua procurando outros erros; Tabela de Símbolos, AST e código intermediário não são gerados. |
| Semântico | Todos os erros são listados; Tabela de Símbolos e AST são impressas, o código intermediário não é gerado. |

Em qualquer erro o compilador termina com código de saída 1.

### Formato das mensagens

```
ERRO LEXICO: "lexema" - LINHA: X
ERRO SINTATICO: token inesperado "token", esperado "token" - LINHA: X
ERRO SEMANTICO: identificador "id" - LINHA: X
    motivo: <explicação do erro>
```

### Formato do código intermediário

```
t1 = a + b              operação aritmética ou relacional
x = t1                  cópia
t2 = v[i]               leitura de array
v[i] = t2               escrita em array
if_false t1 goto L1     desvio condicional
goto L2                 desvio incondicional
L1:                     rótulo
param x                 passagem de argumento
t3 = call f, 2          chamada com retorno (2 = número de argumentos)
call f, 2               chamada de função void
t4 = input              leitura
output t4               escrita
return x                retorno (ou apenas "return")
func f ... endfunc      início e fim de uma função
getparam a              recebimento de parâmetro
global x                variável global
```

Uma variável declarada em bloco interno recebe o sufixo `_bN` (por exemplo `x_b2`, do escopo `main.bloco2`) para não se confundir com outra de mesmo nome do bloco externo.

## Estrutura do projeto

```
ProjetoCompiladores/
├── Makefile
├── README.md
├── src/                  código-fonte do compilador
├── tests/
│   ├── rodar_testes.sh   roda o compilador em todos os programas de um diretório
│   ├── exemplos/         programas C-Minus de exemplo
│   └── resultados/       saídas geradas por "make testes"
└── build/                arquivos gerados pela compilação
```

| Arquivo em `src/` | Módulo |
|---------|--------|
| `cminusLex.l` | Scanner (Flex): tokens, comentários e erros léxicos |
| `cminusSint.y` | Parser (Bison): gramática do C-Minus, construção da AST e recuperação de erros |
| `ast.h`, `ast.c` | Nós da AST e impressão em texto e em Graphviz |
| `symtab.h`, `symtab.c` | Tabela de Símbolos: pilha de escopos com listas encadeadas |
| `semantic.h`, `semantic.c` | Analisador semântico: percorre a AST e preenche a Tabela de Símbolos |
| `code_generator.h`, `code_generator.c` | Gerador do código de três endereços |
| `erros.h`, `erros.c` | Formato e contagem das mensagens de erro |
| `scanner.h` | Interface entre scanner, parser e programa principal |
| `main.c` | Programa principal: encadeia as fases |

## O que o compilador verifica

### Análise Léxica
- Palavras-chave (`else`, `if`, `int`, `return`, `void`, `while`), identificadores e números
- Operadores e delimitadores do C-Minus
- Comentários `/* */` (sem aninhamento)
- Caractere inválido ou comentário não fechado: erro léxico

### Análise Sintática
- Gramática do Apêndice A do Louden (as 29 regras estão numeradas em `src/cminusSint.y`)
- Precedência e associatividade vêm da própria gramática: `*` e `/` acima de `+` e `-`, todos associativos à esquerda
- Recuperação de erros: `;` ausente depois de uma declaração, comando inválido (descarta até o próximo `;`) e declaração inválida (descarta até o próximo `}`)

### Análise Semântica
- Identificador não declarado e declaração duplicada no mesmo escopo
- Cada função e cada bloco `{ }` interno têm escopo próprio (`main`, `main.bloco1`, ...); um bloco interno pode redeclarar um nome do bloco externo
- Variável ou parâmetro do tipo `void`
- Tipos em expressões, atribuições, índices de array e condições de `if`/`while`
- Chamadas: função declarada, quantidade e tipo dos argumentos
- `return` compatível com o tipo da função
- `main`: precisa existir, ser a última declaração e ter a forma `void main(void)`
- `input()` (sem argumentos, retorna `int`) e `output(int)` (retorna `void`) são pré-definidas e aparecem na Tabela de Símbolos sem linha
