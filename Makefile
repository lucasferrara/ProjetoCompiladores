# Makefile do compilador C-Minus
#
#   make            compila o compilador (gera ./cminus ou cminus.exe)
#   make test       roda o exemplo test.cm
#   make testes     roda os programas de testes/professor e grava em resultados/
#   make clean      remove os arquivos gerados
#
# No Windows com WinFlexBison:  make LEX=win_flex YACC=win_bison

CC = gcc
CFLAGS = -Wall -Wno-unused-function -g
LEX = flex
YACC = bison

TARGET = cminus
TESTES_DIR = testes/professor
RESULTADOS_DIR = resultados

LEX_SRC = cminusLex.l
YACC_SRC = cminusSint.y
LEX_GEN = lex.yy.c
YACC_GEN_C = cminus.tab.c
YACC_GEN_H = cminus.tab.h

HEADERS = ast.h erros.h scanner.h symtab.h semantic.h code_generator.h
OBJS = main.o ast.o erros.o symtab.o semantic.o code_generator.o lex.yy.o cminus.tab.o

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJS)

# Analisador sintatico (gera tambem o cabecalho com os tokens)
$(YACC_GEN_C) $(YACC_GEN_H): $(YACC_SRC)
	$(YACC) -d -o $(YACC_GEN_C) $(YACC_SRC)

# Analisador lexico
$(LEX_GEN): $(LEX_SRC) $(YACC_GEN_H)
	$(LEX) $(LEX_SRC)

%.o: %.c $(HEADERS) $(YACC_GEN_H)
	$(CC) $(CFLAGS) -c $< -o $@

test: $(TARGET)
	./$(TARGET) test.cm

testes: $(TARGET)
	sh rodar_testes.sh $(TESTES_DIR) $(RESULTADOS_DIR)

clean:
	rm -f $(OBJS) $(LEX_GEN) $(YACC_GEN_C) $(YACC_GEN_H) $(TARGET) $(TARGET).exe

rebuild: clean all

.PHONY: all test testes clean rebuild
