# Compilador C-Minus

**Projeto Final da UC de Compiladores - 2026.2**  
**Alunos:** Daniel Kruguer, Lucas Cauã, Shogo Miyazaki.

Compilador para a linguagem C-Minus (Apêndice A do livro de Kenneth C. Louden): análise léxica, tabela de símbolos, análise sintática com construção da AST, análise semântica e geração de código intermediário de três endereços.

## Requisitos

- GCC (compilador C)
- Flex (analisador léxico)
- Bison (analisador sintático)
- Make (automatiza a compilação)

### Instalação no Windows

Há duas opções: **WSL** ou **MinGW (via MSYS2)**. Escolha **uma**.

> As linhas de instalação são diferentes porque cada ambiente tem seu próprio gerenciador de pacotes: `apt-get` no WSL (Ubuntu) e `pacman` no MSYS2. As ferramentas instaladas são as mesmas. No MSYS2, o gcc se chama `mingw-w64-ucrt-x86_64-gcc` porque existem várias versões dele, e essa é a que gera programas Windows. Depois de instalar, os comandos de compilação e de teste são **os mesmos** nos dois ambientes.

**WSL (recomendado):**

1. Se o WSL ainda não estiver instalado, abra o PowerShell **como administrador**, rode `wsl --install`, reinicie o computador e crie o usuário e a senha do Ubuntu quando ele pedir.
2. No menu Iniciar, digite `Ubuntu` e abra o terminal.
3. Instale as ferramentas. A senha pedida é a do Ubuntu e não aparece enquanto você digita.

```bash
sudo apt-get update
sudo apt-get install gcc flex bison make
```

Quando aparecer `Deseja continuar? [S/n]`, digite `S` e aperte Enter.

**MinGW (via MSYS2):**

1. Baixe o instalador em https://www.msys2.org (arquivo `msys2-x86_64-AAAAMMDD.exe`).
2. Execute-o, **mantenha a pasta `C:\msys64`**, clique em **Next** e **Install**. No final, desmarque "Run MSYS2 now" e clique em **Finish**.
3. No menu Iniciar, digite `UCRT64` e abra **"MSYS2 UCRT64"**. O prompt precisa mostrar a palavra `UCRT64`. Os terminais "MSYS2 MSYS" e "MSYS2 MINGW64" **não** servem. Nesse terminal, `Ctrl+V` não cola texto: use `Shift+Insert` ou o botão direito do mouse → **Paste**.
4. Atualize o MSYS2. Responda `Y`. Se o terminal fechar sozinho, abra-o de novo e repita o comando até aparecer `there is nothing to do`.

```bash
pacman -Syu
```

5. Instale as ferramentas. Aperte Enter em `Enter a selection (default=all)` e responda `Y`.

```bash
pacman -S --needed mingw-w64-ucrt-x86_64-gcc make flex bison
```

### Conferindo a instalação

Nos dois ambientes, cada comando abaixo deve mostrar uma versão:

```bash
gcc --version
flex --version
bison --version
make --version
```

## Compilação

**1. Abra o terminal** do ambiente escolhido: **Ubuntu** (WSL) ou **MSYS2 UCRT64** (MinGW).

**2. Entre na pasta do projeto.** Cada terminal escreve o `C:\` de um jeito:

```bash
# WSL
cd /mnt/c/Users/SAMSUNG/Documents/GitHub/ProjetoCompiladores

# MinGW (MSYS2 UCRT64)
cd /c/Users/SAMSUNG/Documents/GitHub/ProjetoCompiladores
```

Se o projeto estiver em outra pasta, troque o caminho: `C:\` vira `/mnt/c/` (WSL) ou `/c/` (MSYS2), e `\` vira `/`. Se o caminho tiver espaços, coloque-o entre aspas. Rode `ls` para conferir: devem aparecer `Makefile`, `src` e `tests`.

**3. Compile:**

```bash
make clean
make
```

Isso irá gerar o executável `cminus` (ou `cminus.exe` no Windows) na raiz do projeto. Os arquivos intermediários (código gerado pelo Flex e pelo Bison e os `.o`) ficam em `build/`.

- `make clean` apaga o que foi gerado antes. **Rode sempre que trocar de ambiente** (WSL ↔ MinGW): os arquivos de `build/` de um ambiente não funcionam no outro.
- A compilação deu certo se a última linha for `gcc ... -o cminus build/main.o ...` e nenhuma linha contiver `error`.
- No MinGW, o `make` sempre refaz essa última linha, porque procura `cminus` e encontra `cminus.exe`. Isso é normal.

## Uso

### Analisar um arquivo

```bash
./cminus arquivo.cm
```

ou no Windows, pelo PowerShell (o `cminus.exe` roda sem o MSYS2):

```powershell
.\cminus.exe arquivo.cm
```

### Testar com entrada padrão

```bash
./cminus < arquivo.cm
```

ou interativamente:

```bash
./cminus
# Digite o código e pressione Ctrl+D (WSL) ou Ctrl+Z e Enter (PowerShell)
```

## Testes

### Teste com arquivo de exemplo

```bash
make test
```

Este comando testa o compilador com o arquivo `tests/exemplos/gcd.cm` e mostra a saída completa.

### Todos os testes

```bash
make testes                  # roda todos os programas de tests/exemplos/
make testes TESTES=<dir>     # roda os programas .c ou .cm de outro diretório
```

Saída esperada:

```
TESTE            | SAIDA | RESULTADO
-----------------+-------+------------------------------------------------
erro_lexico      | 1     | ERRO LEXICO: "#" - LINHA: 4
erro_sintatico   | 1     | ERRO SINTATICO: token inesperado "x", esperado ";" ou "[" - LINHA: 4
erros_semanticos | 1     | ERRO SEMANTICO: identificador "y" - LINHA: 5
gcd              | 0     | compilado sem erros

4 teste(s) executado(s); resultados em tests/resultados/
```

- **SAIDA** é o código de saída do compilador: `0` significa que compilou sem erros e `1` que encontrou erro. Os três primeiros programas têm erros de propósito, então `1` é o resultado correto para eles.
- **RESULTADO** é a primeira mensagem de erro, ou "compilado sem erros".
- Em `tests/resultados/` ficam a saída completa de cada programa (`X.txt`) e a tabela acima (`RESUMO.txt`).

## Arquivos de Teste Incluídos

| Arquivo em `tests/exemplos/` | O que mostra |
|---------|--------------|
| `gcd.cm` | Programa correto (MDC): Tabela de Símbolos, AST e código de três endereços |
| `erro_lexico.cm` | Caractere inválido: a compilação é interrompida |
| `erro_sintatico.cm` | Dois erros sintáticos: o parser se recupera e relata os dois |
| `erros_semanticos.cm` | Erros semânticos: void, duplicação, não declarado, tipos, `output` e `main` |

### Testar com arquivo de erros

```bash
./cminus tests/exemplos/erros_semanticos.cm
```

Este comando mostra os 7 erros semânticos detectados, cada um com o motivo.

## Limpeza

Para remover os arquivos gerados (`build/`, `cminus` e `cminus.exe`):

```bash
make clean
```

Para remover também os resultados dos testes:

```bash
make clean
rm -rf tests/resultados
```

## Saídas do compilador

Impressas na saída padrão, uma seção por fase:

1. **Análise léxica**: sequência de tokens com a linha de cada um.
2. **Análise sintática**: erros sintáticos, ou aviso de que não houve nenhum.
3. **Análise semântica**: erros semânticos, ou aviso de que não houve nenhum.
4. **Tabela de Símbolos**: nome, tipo, categoria, escopo e linha de cada identificador.
5. **AST** em formato textual.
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

## Estrutura do Projeto

```
ProjetoCompiladores/
├── Makefile
├── README.md
├── src/                  código-fonte do compilador
├── tests/
│   ├── rodar_testes.sh   roda o compilador em todos os programas de um diretório
│   ├── exemplos/         programas C-Minus de exemplo
│   └── resultados/       saídas geradas por "make testes"
├── relatorio/            relatório do trabalho (LaTeX)
└── build/                arquivos gerados pela compilação
```

| Arquivo em `src/` | Módulo |
|---------|--------|
| `cminusLex.l` | Scanner (Flex): tokens, comentários e erros léxicos |
| `cminusSint.y` | Parser (Bison): gramática do C-Minus, construção da AST e recuperação de erros |
| `ast.h`, `ast.c` | Nós da AST e impressão em texto |
| `symtab.h`, `symtab.c` | Tabela de Símbolos: pilha de escopos com listas encadeadas |
| `semantic.h`, `semantic.c` | Analisador semântico: percorre a AST e preenche a Tabela de Símbolos |
| `code_generator.h`, `code_generator.c` | Gerador do código de três endereços |
| `erros.h`, `erros.c` | Formato e contagem das mensagens de erro |
| `scanner.h` | Interface entre scanner, parser e programa principal |
| `main.c` | Programa principal: encadeia as fases |

## Análises Implementadas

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

## Exemplos de Uso

### Programa Correto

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

Saída (trecho; a lista de tokens foi omitida):

```
==================================================================
  2. ANALISE SINTATICA
==================================================================
Nenhum erro sintatico.

==================================================================
  3. ANALISE SEMANTICA
==================================================================
Nenhum erro semantico.

==================================================================
  TABELA DE SIMBOLOS
==================================================================
NOME           | TIPO   | CATEGORIA | ESCOPO             | LINHA | DETALHES
---------------+--------+-----------+--------------------+-------+----------------
input          | int    | funcao    | global             | -     | 0 parametro(s), pre-definida
output         | void   | funcao    | global             | -     | 1 parametro(s), pre-definida
gcd            | int    | funcao    | global             | 1     | 2 parametro(s)
main           | void   | funcao    | global             | 8     | 0 parametro(s)
u              | int    | parametro | gcd                | 1     | -
v              | int    | parametro | gcd                | 1     | -
x              | int    | variavel  | main               | 9     | -
y              | int    | variavel  | main               | 9     | -

...

==================================================================
  CODIGO INTERMEDIARIO (TRES ENDERECOS)
==================================================================
func gcd
    getparam u
    getparam v
    t1 = v == 0
    if_false t1 goto L1
    return u
    goto L2
L1:
    t2 = u / v
    t3 = t2 * v
    t4 = u - t3
    param v
    param t4
    t5 = call gcd, 2
    return t5
L2:
endfunc

func main
    t6 = input
    x = t6
    t7 = input
    y = t7
    param x
    param y
    t8 = call gcd, 2
    output t8
endfunc
```

### Programa com Erros

Saída de `./cminus tests/exemplos/erros_semanticos.cm` (só as mensagens de erro):

```
ERRO SEMANTICO: identificador "y" - LINHA: 5
    motivo: variavel nao pode ser declarada com o tipo void
ERRO SEMANTICO: identificador "x" - LINHA: 7
    motivo: identificador ja declarado no escopo "main" (linha 4)
ERRO SEMANTICO: identificador "arr" - LINHA: 10
    motivo: nao e possivel atribuir a um array inteiro (use um indice)
ERRO SEMANTICO: identificador "z" - LINHA: 11
    motivo: identificador nao declarado
ERRO SEMANTICO: identificador "arr" - LINHA: 12
    motivo: operador "+" exige operandos int (encontrado int[] e int)
ERRO SEMANTICO: identificador "output" - LINHA: 13
    motivo: funcao espera 1 argumento(s), mas recebeu 2
ERRO SEMANTICO: identificador "main" - LINHA: 3
    motivo: main deve ser declarada como void main(void)
```

## Problemas comuns

| Mensagem | Causa | Solução |
|----------|-------|---------|
| `gcc: command not found` | No MinGW, o terminal aberto não é o MSYS2 UCRT64 | Abra o **MSYS2 UCRT64** |
| `make: command not found` | Ferramentas não instaladas | Refaça a instalação do seu ambiente |
| `Nenhum alvo indicado e nenhum arquivo make encontrado` / `No targets specified and no makefile found` | Terminal fora da pasta do projeto | Refaça o passo 2 da Compilação |
| `file format not recognized` ao juntar os `.o` | `build/` tem restos de uma compilação em outro ambiente | `make clean` e depois `make` |
| `ERRO: compilador nao encontrado; rode 'make' antes.` | `make testes` sem o compilador compilado | Rode `make` e veja se apareceu algum erro |
| `/bin/sh^M: bad interpreter` | O `.sh` foi salvo com quebra de linha do Windows | Rode `sed -i 's/\r$//' tests/rodar_testes.sh` |
