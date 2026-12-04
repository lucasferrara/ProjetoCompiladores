#!/bin/sh
# rodar_testes.sh - Roda o compilador em todos os programas de um diretorio.
#
# Uso (a partir da raiz do projeto):
#   sh tests/rodar_testes.sh [dir_dos_testes] [dir_dos_resultados]
#
# Para cada programa X.c ou X.cm sao gravados:
#   <resultados>/X.txt   saida completa (tabela de simbolos, AST, codigo de 3 enderecos)
#   <resultados>/X.dot   AST em Graphviz (quando a AST chega a ser construida)
# e, ao final, <resultados>/RESUMO.txt com uma linha por teste.

TESTES_DIR=${1:-tests/exemplos}
RESULTADOS_DIR=${2:-tests/resultados}
ARQUIVO_DOT=ast.dot

# No Linux/WSL usa ./cminus; no Windows (MinGW) usa cminus.exe
if [ -x ./cminus ]; then
    COMPILADOR=./cminus
elif [ -x ./cminus.exe ]; then
    COMPILADOR=./cminus.exe
else
    echo "ERRO: compilador nao encontrado; rode 'make' antes." >&2
    exit 1
fi
if [ ! -d "$TESTES_DIR" ]; then
    echo "ERRO: diretorio de testes '$TESTES_DIR' nao existe." >&2
    exit 1
fi

mkdir -p "$RESULTADOS_DIR" || exit 1
RESUMO="$RESULTADOS_DIR/RESUMO.txt"
printf '%-16s | %-5s | %s\n' "TESTE" "SAIDA" "RESULTADO" > "$RESUMO"
printf '%s\n' "-----------------+-------+------------------------------------------------" >> "$RESUMO"

total=0
for fonte in "$TESTES_DIR"/*.c "$TESTES_DIR"/*.cm; do
    [ -f "$fonte" ] || continue
    nome=$(basename "$fonte")
    nome=${nome%.*}
    saida="$RESULTADOS_DIR/$nome.txt"

    rm -f "$ARQUIVO_DOT"
    "$COMPILADOR" "$fonte" > "$saida" 2>&1
    codigo=$?
    if [ -f "$ARQUIVO_DOT" ]; then
        mv "$ARQUIVO_DOT" "$RESULTADOS_DIR/$nome.dot"
    fi

    # primeira mensagem de erro, ou "compilado sem erros"
    resultado=$(grep -m 1 '^ERRO' "$saida")
    if [ -z "$resultado" ]; then
        resultado="compilado sem erros"
    fi
    printf '%-16s | %-5s | %s\n' "$nome" "$codigo" "$resultado" >> "$RESUMO"
    total=$((total + 1))
done

if [ "$total" -eq 0 ]; then
    echo "ERRO: nenhum programa .c ou .cm em '$TESTES_DIR'." >&2
    exit 1
fi

cat "$RESUMO"
echo ""
echo "$total teste(s) executado(s); resultados em $RESULTADOS_DIR/"
