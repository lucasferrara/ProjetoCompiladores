/* symtab.h - Tabela de Simbolos: pilha de escopos com listas encadeadas */
#ifndef SYMTAB_H
#define SYMTAB_H

#include "ast.h"

#define ESCOPO_GLOBAL "global"
#define NOME_ESCOPO_MAX 96

typedef enum { KIND_VAR, KIND_ARRAY, KIND_FUNC, KIND_PARAM } TipoSimbolo;

typedef struct Simbolo {
    char *nome;
    TipoVar tipo;               /* int, void ou int[]; para funcoes, o tipo de retorno */
    TipoSimbolo kind;
    int tamanho;                /* tamanho do array (0 quando nao se aplica) */
    int num_params;             /* quantidade de parametros (funcoes) */
    TipoVar *param_types;       /* tipo de cada parametro (funcoes) */
    int linha;                  /* linha da declaracao (0 = pre-definido) */
    int bloco;                  /* numero do bloco interno do escopo (0 = funcao ou global) */
    struct Simbolo *prox;
} Simbolo;

typedef struct Escopo {
    char nome[NOME_ESCOPO_MAX]; /* "global", "main", "main.bloco1", ... */
    Simbolo *simbolos;          /* na ordem de declaracao */
    Simbolo *ultimo;
    int bloco;                  /* 0 para global e funcoes; 1, 2, ... para blocos internos */
    struct Escopo *pai;         /* escopo que o envolve (pilha) */
    struct Escopo *next_all;    /* lista de todos os escopos, para a impressao final */
} Escopo;

void st_init(void);                     /* cria o escopo global */
/* Empilha um novo escopo; "bloco" e 0 para funcoes e N para o N-esimo bloco interno */
void st_enter_scope(const char *nome, int bloco);
void st_leave_scope(void);              /* desempilha (o escopo continua na lista para impressao) */
const char *st_scope_name(void);

/* Busca apenas no escopo atual (declaracao duplicada) */
Simbolo *st_lookup_current(const char *nome);
/* Busca do escopo atual ate o global (uso de identificador) */
Simbolo *st_lookup(const char *nome);

/* Insere no escopo atual; devolve NULL se o nome ja existe nesse escopo */
Simbolo *st_insert(const char *nome, TipoVar tipo, TipoSimbolo kind, int tamanho, int linha);

/* Registra o tipo de mais um parametro na funcao "func" */
void st_add_param(Simbolo *func, TipoVar tipo);

void st_print(void);
void st_free(void);

#endif /* SYMTAB_H */
