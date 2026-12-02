# Compilador C-Minus

**Projeto Final da UC de Compiladores - 2026.2**  
**Alunos:** Daniel Kruguer, Lucas Cauã, Shogo Miyazaki.

Compilador para a linguagem C-Minus. O trabalho cobre a análise léxica, a análise sintática, a análise semântica e a montagem da árvore sintática.

## Requisitos

- GCC (compilador C)
- Flex (analisador léxico)
- Bison (analisador sintático)
- Make
- Graphviz (opcional, para transformar o `ast.dot` em imagem)

### Instalação no Windows

O caminho recomendado é o MSYS2, que instala o GCC do MinGW-w64 junto com Flex, Bison e Make. O Makefile usa comandos de shell Unix (`test`, `rm`), então rode o `make` no terminal do MSYS2, não no PowerShell.

**MSYS2 + MinGW-w64 (recomendado):**
```powershell
winget install MSYS2.MSYS2
winget install Graphviz.Graphviz
```

Depois, no terminal "MSYS2 UCRT64":
```bash
pacman -S --needed mingw-w64-ucrt-x86_64-gcc flex bison make
```

**WSL:**
```bash
sudo apt-get update
sudo apt-get install gcc flex bison make
```

### Instalação no Linux/Mac

```bash
# Ubuntu/Debian
sudo apt-get install gcc flex bison make

# Fedora
sudo dnf install gcc flex bison make

# Mac
brew install gcc flex bison make
```

## Compilação

Para compilar o compilador C-Minus:

```bash
make
```

Isso irá gerar o executável `cminus` (ou `cminus.exe` no Windows).

## Uso

### Analisar um arquivo

```bash
./cminus arquivo.cm
```

ou no Windows:

```bash
cminus.exe arquivo.cm
```

### Testar com entrada padrão

```bash
./cminus < arquivo.cm
```

ou interativamente:

```bash
./cminus
# Digite o código e pressione Ctrl+D (Linux/Mac) ou Ctrl+Z (Windows)
```

## Testes

### Teste com arquivo de exemplo

```bash
make test
```

Este comando testa o compilador com o arquivo `test.cm`.

### Teste interativo

```bash
make test-stdin
```

## Arquivos de Teste Incluídos

- `test.cm` - Programa correto (cálculo do MDC)
- `test_errors.cm` - Programa com erros semânticos para teste

### Testar com arquivo de erros

```bash
./cminus test_errors.cm
```

Este comando mostrará os erros léxicos e semânticos detectados.

## Saídas do compilador

Para um programa sem erros, o compilador imprime na saída padrão:

1. a Tabela de Símbolos;
2. o aviso de geração do arquivo `ast.dot` (AST em formato Graphviz), gravado na pasta onde o comando foi executado;
3. o código intermediário.

Para gerar a imagem da AST (requer Graphviz):

```bash
dot -Tpng ast.dot -o ast.png
```

Quando há erros sintáticos ou semânticos, as mensagens vão para a saída de erro, a Tabela de Símbolos ainda é impressa e a AST e o código intermediário não são gerados. O código de saída do processo é `1`.

**Limitação conhecida:** um erro léxico isolado (por exemplo, um `@` no meio de uma expressão) é reportado, mas não interrompe a compilação: o caractere é ignorado, a AST e o código intermediário são gerados e o código de saída é `0`.

## Limpeza

Para remover os arquivos gerados:

```bash
make clean
```

## Estrutura do Projeto

- `cminusLex.l` - Especificação do analisador léxico (Flex)
- `cminusSintSem.y` - Especificação do analisador sintático/semântico (Bison)
- `parser_context.h` - Contexto do parser
- `parser_context.c` - Implementação do contexto
- `code_generator.h` - Interface do gerador de código intermediário
- `code_generator.c` - Emissão de quádruplas
- `Makefile` - Script de compilação
- `test.cm` - Arquivo de teste correto
- `test_errors.cm` - Arquivo de teste com erros

## O que já entra no fluxo

A frente de análise é a base do compilador. Quando um programa passa sem erros, o fluxo também emite código intermediário em quádruplas. A tradução desse código para código objeto e as otimizações ainda estão pela frente.

### Análise Léxica
- Reconhecimento de palavras-chave (if, else, while, return, int, void)
- Identificadores e números
- Operadores relacionais, aritméticos e de atribuição
- Comentários de linha (`//`) e bloco (`/* */`)

### Análise Sintática
- Declarações de variáveis e funções
- Expressões aritméticas e relacionais
- Estruturas de controle (if, if-else, while)
- Arrays e chamadas de função

### Análise Semântica
- Verificação de declaração de variáveis
- Verificação de tipos
- Detecção de redeclaração
- Verificação de uso correto de arrays
- Verificação de tipos em expressões e atribuições
- Escopo de variáveis (global e local)

### Geração de AST
- Árvore Sintática Abstrata simplificada, exportada em `ast.dot` (Graphviz)
- Remoção de nós intermediários redundantes

### Geração de código intermediário
- Emissão de quádruplas a partir da AST
- Temporários e rótulos para expressões, comandos e chamadas

### A seguir
- Tradução das quádruplas para código objeto
- Otimização do código intermediário
- Ampliar o conjunto de programas de teste 

## Exemplos de Uso

### Programa Correto

Arquivo `test.cm`:

```c
int gcd(int u, int v) {
    if (v == 0)
        return u;
    else
        return gcd(v, u - (u/v) * v);
}

void main(void) {
    int x; int y;
    x = input();
    y = input();
    output(gcd(x, y));
}
```

Saída de `./cminus test.cm` (até a AST; o código intermediário vem em seguida):
```
Analise sintatica concluida com sucesso!
Analise semantica: Nenhum erro encontrado.

--------------------------------------------------------------------------------------
|                      TABELA DE SIMBOLOS DO COMPILADOR C-MINUS                      |
--------------------------------------------------------------------------------------

NOME                 | TIPO       | CATEGORIA | ESCOPO     | TAMANHO  | PARAMS | LINHA
----------------------------------------------------------------------------
main                 | void       | FUNC     | 0          | -        | 0      | 8
gcd                  | int        | FUNC     | 0          | -        | 2      | 1
output               | void       | FUNC     | 0          | -        | 0      | 0
input                | int        | FUNC     | 0          | -        | 0      | 0
v                    | int        | VAR      | 1          | -        | -      | 1
u                    | int        | VAR      | 1          | -        | -      | 1
y                    | int        | VAR      | 2          | -        | -      | 9
x                    | int        | VAR      | 2          | -        | -      | 9


================================================================================
                      ARVORE SINTATICA ABSTRATA (AST)
================================================================================

Arquivo GraphViz gerado: ast.dot
```

Na coluna ESCOPO, `0` é o escopo global e cada função ou bloco recebe o número seguinte, na ordem em que aparece no código. As funções `input` e `output` são pré-definidas e aparecem com linha `0`.

### Programa com Erros

Saída de `./cminus test_errors.cm` (mensagens de erro):
```
ERRO LEXICO:    caractere nao reconhecido: '@' - LINHA: 5
ERRO SEMANTICO: tipos incompativeis na atribuicao - LINHA: 9
ERRO SEMANTICO: nao e possivel atribuir a array completo - LINHA: 10
ERRO SEMANTICO: variavel 'z' nao declarada - LINHA: 12
ERRO SEMANTICO: tipos incompativeis na atribuicao - LINHA: 15
ERRO SEMANTICO: condicao do IF deve ser inteira - LINHA: 18
```

Erros sintáticos seguem o formato:
```
ERRO SINTATICO: token inesperado <token>, esperado <token> - LINHA: X
```

## Ajuda

Para ver as opções do Makefile:

```bash
make help
```
