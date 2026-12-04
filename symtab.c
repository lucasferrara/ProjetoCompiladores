/* symtab.c - Implementacao da Tabela de Simbolos */
#include "symtab.h"
#include <stdlib.h>
#include <string.h>

static Escopo *escopo_atual = NULL;     /* topo da pilha de escopos */
static Escopo *primeiro_escopo = NULL;  /* lista de todos os escopos (ordem de criacao) */
static Escopo *ultimo_escopo = NULL;

static void *alocar(size_t tamanho) {
    void *p = calloc(1, tamanho);
    if (p == NULL) {
        fprintf(stderr, "ERRO: falha ao alocar memoria para a tabela de simbolos\n");
        exit(EXIT_FAILURE);
    }
    return p;
}

void st_enter_scope(const char *nome, int bloco) {
    Escopo *novo = (Escopo *) alocar(sizeof(Escopo));

    strncpy(novo->nome, nome, NOME_ESCOPO_MAX - 1);
    novo->bloco = bloco;
    novo->pai = escopo_atual;
    if (ultimo_escopo == NULL) {
        primeiro_escopo = novo;
    } else {
        ultimo_escopo->next_all = novo;
    }
    ultimo_escopo = novo;
    escopo_atual = novo;
}

void st_leave_scope(void) {
    if (escopo_atual != NULL) escopo_atual = escopo_atual->pai;
}

void st_init(void) {
    st_free();
    st_enter_scope(ESCOPO_GLOBAL, 0);
}

const char *st_scope_name(void) {
    return escopo_atual != NULL ? escopo_atual->nome : "";
}

static Simbolo *buscar_no_escopo(const Escopo *e, const char *nome) {
    Simbolo *s;

    for (s = e->simbolos; s != NULL; s = s->prox) {
        if (strcmp(s->nome, nome) == 0) return s;
    }
    return NULL;
}

Simbolo *st_lookup_current(const char *nome) {
    if (escopo_atual == NULL) return NULL;
    return buscar_no_escopo(escopo_atual, nome);
}

Simbolo *st_lookup(const char *nome) {
    Escopo *e;

    for (e = escopo_atual; e != NULL; e = e->pai) {
        Simbolo *s = buscar_no_escopo(e, nome);
        if (s != NULL) return s;
    }
    return NULL;
}

Simbolo *st_insert(const char *nome, TipoVar tipo, TipoSimbolo kind, int tamanho, int linha) {
    Simbolo *s;

    if (escopo_atual == NULL || st_lookup_current(nome) != NULL) return NULL;

    s = (Simbolo *) alocar(sizeof(Simbolo));
    s->nome = (char *) alocar(strlen(nome) + 1);
    strcpy(s->nome, nome);
    s->tipo = tipo;
    s->kind = kind;
    s->tamanho = tamanho;
    s->linha = linha;
    s->bloco = escopo_atual->bloco;

    if (escopo_atual->ultimo == NULL) {
        escopo_atual->simbolos = s;
    } else {
        escopo_atual->ultimo->prox = s;
    }
    escopo_atual->ultimo = s;
    return s;
}

void st_add_param(Simbolo *func, TipoVar tipo) {
    TipoVar *novos;

    if (func == NULL) return;
    novos = (TipoVar *) realloc(func->param_types, (func->num_params + 1) * sizeof(TipoVar));
    if (novos == NULL) {
        fprintf(stderr, "ERRO: falha ao alocar memoria para a tabela de simbolos\n");
        exit(EXIT_FAILURE);
    }
    func->param_types = novos;
    func->param_types[func->num_params++] = tipo;
}

static const char *nome_categoria(TipoSimbolo kind) {
    switch (kind) {
        case KIND_VAR:   return "variavel";
        case KIND_ARRAY: return "array";
        case KIND_FUNC:  return "funcao";
        case KIND_PARAM: return "parametro";
    }
    return "?";
}

static void imprimir_simbolo(const Simbolo *s, const char *escopo) {
    printf("%-14s | %-6s | %-9s | %-18s | ", s->nome, typeName(s->tipo),
           nome_categoria(s->kind), escopo);
    if (s->linha > 0) {
        printf("%-5d | ", s->linha);
    } else {
        printf("%-5s | ", "-");
    }
    if (s->kind == KIND_FUNC) {
        printf("%d parametro(s)%s", s->num_params, s->linha > 0 ? "" : ", pre-definida");
    } else if (s->kind == KIND_ARRAY && s->tamanho > 0) {
        printf("tamanho %d", s->tamanho);
    } else {
        printf("-");
    }
    printf("\n");
}

void st_print(void) {
    const Escopo *e;
    const Simbolo *s;

    printf("%-14s | %-6s | %-9s | %-18s | %-5s | %s\n",
           "NOME", "TIPO", "CATEGORIA", "ESCOPO", "LINHA", "DETALHES");
    printf("---------------+--------+-----------+--------------------+-------+----------------\n");
    for (e = primeiro_escopo; e != NULL; e = e->next_all) {
        for (s = e->simbolos; s != NULL; s = s->prox) {
            imprimir_simbolo(s, e->nome);
        }
    }
}

void st_free(void) {
    Escopo *e = primeiro_escopo;

    while (e != NULL) {
        Escopo *prox_escopo = e->next_all;
        Simbolo *s = e->simbolos;
        while (s != NULL) {
            Simbolo *prox = s->prox;
            free(s->nome);
            free(s->param_types);
            free(s);
            s = prox;
        }
        free(e);
        e = prox_escopo;
    }
    escopo_atual = NULL;
    primeiro_escopo = NULL;
    ultimo_escopo = NULL;
}
