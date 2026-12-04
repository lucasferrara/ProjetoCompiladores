# Makefile do compilador C-Minus
#
#   make                       compila o compilador (gera ./cminus)
#   make test                  roda o exemplo tests/exemplos/gcd.cm
#   make testes                roda todos os programas de tests/exemplos/
#   make testes TESTES=<dir>   roda os programas de outro diretorio
#   make clean                 remove os arquivos gerados
#
# No Windows com WinFlexBison:  make LEX=win_flex YACC=win_bison

CC = gcc
CFLAGS = -Wall -Wno-unused-function -g -Isrc -I$(BUILD)
LEX = flex
YACC = bison

SRC = src
BUILD = build
TARGET = cminus
TESTES = tests/exemplos
RESULTADOS = tests/resultados

HEADERS = $(wildcard $(SRC)/*.h)
OBJS = $(addprefix $(BUILD)/, main.o ast.o erros.o symtab.o semantic.o \
                              code_generator.o lex.yy.o cminus.tab.o)

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS)

$(BUILD):
	mkdir -p $(BUILD)

# Analisador sintatico (gera tambem o cabecalho com os tokens)
$(BUILD)/cminus.tab.c $(BUILD)/cminus.tab.h: $(SRC)/cminusSint.y | $(BUILD)
	$(YACC) -d -o $(BUILD)/cminus.tab.c $<

# Analisador lexico
$(BUILD)/lex.yy.c: $(SRC)/cminusLex.l $(BUILD)/cminus.tab.h
	$(LEX) -o $@ $<

$(BUILD)/%.o: $(SRC)/%.c $(HEADERS) $(BUILD)/cminus.tab.h | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/%.o: $(BUILD)/%.c $(HEADERS)
	$(CC) $(CFLAGS) -c $< -o $@

test: $(TARGET)
	./$(TARGET) tests/exemplos/gcd.cm

testes: $(TARGET)
	sh tests/rodar_testes.sh $(TESTES) $(RESULTADOS)

clean:
	rm -rf $(BUILD) $(TARGET) $(TARGET).exe ast.dot

rebuild: clean all

.PHONY: all test testes clean rebuild
