# Compilador C-Minus

**Projeto Final da UC de Compiladores - 2026.2**  
**Alunos:** Daniel Kruguer, Lucas Cauã, Shogo Miyazaki.

Compilador para a linguagem C-Minus (Apêndice A do livro de Kenneth C. Louden). O trabalho cobre a análise léxica, a tabela de símbolos, a análise sintática com construção da AST, a análise semântica e a geração de código intermediário de três endereços.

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

Isso irá gerar o executável `cminus` (ou `cminus.exe` no Windows) na raiz do projeto. Os arquivos intermediários (código gerado pelo Flex e pelo Bison e os `.o`) ficam em `build/`.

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

```bash
make test                    # roda o exemplo tests/exemplos/gcd.cm
make testes                  # roda todos os programas de tests/exemplos/
make testes TESTES=<dir>     # roda os programas .c ou .cm de outro diretório
```

`make testes` chama `tests/rodar_testes.sh`, que grava em `tests/resultados/` a saída completa de cada programa (`X.txt`), a AST em Graphviz (`X.dot`, quando a AST chega a ser construída) e o `RESUMO.txt` com uma linha por teste. A pasta `tests/resultados/` é gerada e não faz parte do repositório.

Exemplos incluídos em `tests/exemplos/`:

| Arquivo | O que mostra |
|---------|--------------|
| `gcd.cm` | Programa correto (MDC): Tabela de Símbolos, AST e código de três endereços |
| `erro_lexico.cm` | Caractere inválido: a compilação é interrompida |
| `erro_sintatico.cm` | Dois erros sintáticos: o parser se recupera e relata os dois |
| `erros_semanticos.cm` | Vários erros semânticos (void, duplicação, não declarado, tipos, `output`, `main`) |

## Saídas do compilador

Tudo é impresso na saída padrão, uma seção por fase:

1. **Análise léxica**: a sequência de tokens, com a linha de cada um.
2. **Análise sintática**: os erros sintáticos, ou o aviso de que não houve nenhum.
3. **Análise semântica**: os erros semânticos, ou o aviso de que não houve nenhum.
4. **Tabela de Símbolos**: nome, tipo, categoria, escopo e linha de cada identificador.
5. **AST** em formato textual. A mesma árvore é gravada em `ast.dot` (Graphviz), na pasta onde o comando foi executado.
6. **Código intermediário** de três endereços.

Para gerar a imagem da AST (requer Graphviz):

```bash
dot -Tpng ast.dot -o ast.png
```

### Comportamento em caso de erro

| Erro | O que acontece | Código de saída |
|------|----------------|-----------------|
| Léxico | A compilação é interrompida no primeiro erro. | 1 |
| Sintático | O parser tenta se recuperar e continua procurando outros erros. A Tabela de Símbolos, a AST e o código intermediário não são gerados. | 1 |
| Semântico | Todos os erros são listados. A Tabela de Símbolos e a AST são impressas; o código intermediário não é gerado. | 1 |

### Formato das mensagens

```
ERRO LEXICO: "lexema" - LINHA: X
ERRO SINTATICO: token inesperado "token", esperado "token" - LINHA: X
ERRO SEMANTICO: identificador "id" - LINHA: X
    motivo: <explicação do erro>
```

No erro sintático, quando há mais de uma possibilidade, os tokens esperados são separados por `ou`. O fim de arquivo aparece como `EOF`.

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

Uma variável declarada em bloco interno aparece com o sufixo `_bN` (por exemplo `x_b2`, do escopo `main.bloco2`), para não se confundir com outra de mesmo nome do bloco externo.

## Limpeza

```bash
make clean
```

## Estrutura do Projeto

```
ProjetoCompiladores/
├── Makefile              compilação e atalhos de teste
├── README.md
├── src/                  código-fonte do compilador
├── tests/
│   ├── rodar_testes.sh   roda o compilador em todos os programas de um diretório
│   ├── exemplos/         programas C-Minus de exemplo
│   └── resultados/       saídas geradas por "make testes" (não versionada)
└── build/                arquivos gerados pela compilação (não versionada)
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
- Comentários de bloco (`/* */`, sem aninhamento) e de linha (`//`, extensão do grupo)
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
