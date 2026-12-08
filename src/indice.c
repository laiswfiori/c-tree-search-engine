#include "indice.h"
#include "indexacao.h"
#include "metadados.h"
#include "abb.h"
#include "avl.h"
#include "llrb.h"
#include "def.h"
#include "tempo.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>

struct indice_ {
    CabecalhoIndice cabecalho;
    void *arvore;
    const Dataset *dataset;
    ContadoresArvore base_contadores;
};

static ITEM *ler_nasa(FILE *f, const char *c, char delim){
    (void) c;
    return item_ler_nasa_delim(f, delim);
}

static ITEM *ler_ancine(FILE *f, const char *c, char delim){
    (void) c;
    return item_ler_ancine_delim(f, delim);
}

static const char *campo_nasa(const char *c, TipoChave *t){
    int n = item_campo_numerico_nasa(c);
    if(n<0) return NULL;
    *t = n ? CHAVE_NUM : CHAVE_TXT;
    return c;
}

static const char *campo_ancine(const char*c,TipoChave*t){
    int n = item_campo_numerico_ancine(c);
    if(n<0) return NULL;
    *t = n ? CHAVE_NUM : CHAVE_TXT;
    return c;
}

static const Dataset NASA = {"nasa", ler_nasa,campo_nasa};
static const Dataset ANCINE = {"ancine", ler_ancine,campo_ancine};

typedef struct {
    void *tree; 
    TipoArvoreIndice arv; 
    TipoChave tipo; 
    TipoChaveIndice tipo_pedido;
} Ctx;

static int inserir(TipoChave t, double num, const char *txt, long off, void *v){

    Ctx *c = (Ctx*) v; 
    void *k = NULL;
    
    if(t == CHAVE_NUM){

        if(c->tipo_pedido == IDX_CHAVE_INT && floor(num) != num) 
            return -1;

        double *d = (double*) malloc(sizeof *d);
        if(!d) return -1;
        *d = num;
        k = d;
    } 
    else { 

        if(!txt)return -1; 
        char *s = (char*) malloc(strlen(txt)+1);
        if(!s) return -1;
        strcpy(s,txt);
        k=s; 
    }

    int ok = -1;
    if(c->arv==IDX_ABB)
        ok = abb_insert((ABB_TREE*)c->tree,k,t,off);

    else if(c->arv==IDX_AVL)
        ok = avl_insert((AVL_TREE*)c->tree,k,t,off) ? 0 : -1;

    else ok=llrb_insert((LLRB_TREE*)c->tree,k,t,off) ? 0 : -1;
    /* As árvores assumem a propriedade da chave: armazenam a chave nova e
       liberam a cópia recebida quando a chave já existe. */
    return ok;
}

static void destruir_arvore(void **p, TipoArvoreIndice a){

    if(!p || !*p) return;

    if(a==IDX_ABB)
        abb_delete((ABB_TREE**)p);

    else if(a==IDX_AVL)
        avl_delete((AVL_TREE**)p);

    else 
        llrb_delete((LLRB_TREE**)p);
}

static ContadoresArvore contadores_brutos(const Indice *i){

    ContadoresArvore c = {0,0,0};

    if(!i || !i->arvore) return c;

    if(i->cabecalho.arvore==IDX_ABB){
        c.comparacoes = (uint64_t) (abb_insert_cmp((ABB_TREE*)i->arvore) + abb_search_cmp((ABB_TREE*)i->arvore));
    }

    else if(i->cabecalho.arvore==IDX_AVL){
        c.comparacoes = (uint64_t) (avl_insert_cmp((AVL_TREE*)i->arvore) + avl_search_cmp((AVL_TREE*)i->arvore));
        c.rotacoes = (uint64_t) avl_rotations((AVL_TREE*)i->arvore);
    }

    else {
        c.comparacoes = (uint64_t)(llrb_insert_cmp((LLRB_TREE*)i->arvore) + llrb_search_cmp((LLRB_TREE*)i->arvore));
        c.rotacoes=(uint64_t)llrb_rotations((LLRB_TREE*)i->arvore);
        c.recolorizacoes=(uint64_t)llrb_recolors((LLRB_TREE*)i->arvore);
    }

    return c;
}

int executar_indexacao(const char *leitor, const char *entrada, const char *arvore, const char *chave, const char *tipo_chave, long long limite, char delimitador, const char *caminho_idx, ResultadoIndexacao *resultado){

    if(!leitor || !entrada || !arvore || !chave || !tipo_chave || !caminho_idx || limite < 0){
        return 1;
    }

    const Dataset *d = NULL;
    if(strcmp(leitor,"nasa") == 0)
        d = &NASA;

    else if(strcmp(leitor,"ancine") == 0)
        d = &ANCINE;
    
    else return 1;

    TipoArvoreIndice a;
    if(strcmp(arvore,"abb")==0)
        a = IDX_ABB;
        
    else if(strcmp(arvore,"avl")==0)
        a = IDX_AVL;
    
    else if(strcmp(arvore,"rubro_negra") == 0)
        a = IDX_RUBRO_NEGRA;
    
    else return 1;


    TipoChave t;
    const char *oficial = d->campo(chave,&t);
    if(!oficial) return 1;


    TipoChaveIndice tp;
    if(tipo_chave[0]=='\0')
        tp = (t == CHAVE_NUM ? IDX_CHAVE_DOUBLE : IDX_CHAVE_STRING);

    else if(strcmp(tipo_chave, "int") == 0){
        if(t != CHAVE_NUM) return 1;
        tp = IDX_CHAVE_INT;
    }

    else if(strcmp(tipo_chave,"double") == 0){
        if(t != CHAVE_NUM) return 1;
        tp = IDX_CHAVE_DOUBLE;
    }

    else if(strcmp(tipo_chave,"string") == 0){
        if(t != CHAVE_TXT) return 1;
        tp = IDX_CHAVE_STRING;
    }

    else return 1;


    void *tree = NULL;
    if(a == IDX_ABB) tree=abb_create(t);
    else if(a == IDX_AVL) tree=avl_create(t);
    else tree=llrb_create(t);
    if(!tree) return 1;


    Ctx c = {tree,a,t,tp};
    EstatisticasIndexacao st;
    char err[256];
    double inicio_build = tempo_agora_ms();
    if(indexacao_percorrer(entrada, d, oficial, delimitador, limite, inserir, &c, &st, err, sizeof err) != 0){
        destruir_arvore(&tree,a);
        fprintf(stderr, "Falha na leitura/indexação do CSV: %s\n", err);
        return 1;
    }
    double build_ms = tempo_agora_ms() - inicio_build;

    MetadadosArquivo m;
    if(obter_metadados_arquivo(entrada, &m, err, sizeof err) != 0){
        destruir_arvore(&tree,a);
        return 1;
    }

    CabecalhoIndice h;
    memset(&h,0,sizeof h);
    h.arvore=a;
    h.tipo_chave=tp;

    snprintf(h.leitor, sizeof h.leitor, "%s",leitor);
    snprintf(h.coluna, sizeof h.coluna, "%s",oficial);
    snprintf(h.caminho_dados, sizeof h.caminho_dados, "%s",entrada);

    h.metadados = m;
    h.quantidade_nos = (uint64_t) (a == IDX_ABB ? abb_node_count((ABB_TREE*)tree) : (a == IDX_AVL ? avl_node_count((AVL_TREE*)tree) : llrb_node_count((LLRB_TREE*)tree)));

    double inicio_save = tempo_agora_ms();
    if(persistencia_criar(caminho_idx, &h, err, sizeof err) != 0 || persistencia_salvar_nos(caminho_idx, tree, a, tp,err, sizeof err) != 0){
        fprintf(stderr, "Falha ao salvar índice: %s\n", err);
        destruir_arvore(&tree, a);
        remove(caminho_idx);
        return 1;
    }
    double save_ms = tempo_agora_ms() - inicio_save;
    if (resultado) {
        memset(resultado, 0, sizeof *resultado);
        resultado->registros_lidos = (uint64_t)st.registros_lidos;
        resultado->registros_indexados = (uint64_t)st.registros_indexados;
        resultado->chaves_distintas = h.quantidade_nos;
        resultado->altura = a == IDX_ABB ? abb_height((ABB_TREE*)tree) : (a == IDX_AVL ? avl_height((AVL_TREE*)tree) : llrb_height((LLRB_TREE*)tree));
        resultado->comparacoes_insercao = (uint64_t)(a == IDX_ABB ? abb_insert_cmp((ABB_TREE*)tree) : (a == IDX_AVL ? avl_insert_cmp((AVL_TREE*)tree) : llrb_insert_cmp((LLRB_TREE*)tree)));
        resultado->rotacoes = (uint64_t)(a == IDX_AVL ? avl_rotations((AVL_TREE*)tree) : (a == IDX_RUBRO_NEGRA ? llrb_rotations((LLRB_TREE*)tree) : 0));
        resultado->recolorizacoes = (uint64_t)(a == IDX_RUBRO_NEGRA ? llrb_recolors((LLRB_TREE*)tree) : 0);
        resultado->build_ms = build_ms;
        resultado->save_index_ms = save_ms;
    }
    destruir_arvore(&tree, a);
    return 0;
}

Indice *indice_carregar(const char *p, char *e, size_t n){
    if(!p) return NULL;

    Indice *i = (Indice*) calloc(1, sizeof *i);
    if(!i) return NULL;

    if(persistencia_ler_cabecalho(p, &i->cabecalho, e, n) != 0 || 
       persistencia_carregar_nos(p, &i->arvore, i->cabecalho.arvore, i->cabecalho.tipo_chave, e, n) != 0){

        destruir_arvore(&i->arvore, i->cabecalho.arvore);
        free(i);
        return NULL;
    }

    if(strcmp(i->cabecalho.leitor, "nasa") == 0)
        i->dataset = &NASA;
    else if(strcmp(i->cabecalho.leitor,"ancine") == 0)
        i->dataset = &ANCINE;
    else {
        destruir_arvore(&i->arvore, i->cabecalho.arvore);
        free(i);
        if(e && n)
            snprintf(e, n, "Leitor desconhecido no cabecalho.");
        return NULL;
    }

    i->base_contadores=contadores_brutos(i);
    return i;
}

int indice_validar_dados(const Indice*i, const char *p, char *e, size_t n){

    if(!i || !p) return -1;
    MetadadosArquivo m;
    if(obter_metadados_arquivo(p, &m, e, n) != 0)
        return -1;
    if (!metadados_iguais(&m, &i->cabecalho.metadados)) {
        if (e && n) snprintf(e, n, "O arquivo de dados foi alterado ou não corresponde ao índice.");
        return -1;
    }
    if (e && n) e[0] = '\0';
    return 0;
}

void indice_zerar_contadores(Indice*i){

    if(i)
        i->base_contadores = contadores_brutos(i);
}


ContadoresArvore indice_contadores(const Indice*i){

    ContadoresArvore c = contadores_brutos(i);
    if(!i) return c;

    c.comparacoes -= i->base_contadores.comparacoes;
    c.rotacoes -= i->base_contadores.rotacoes;
    c.recolorizacoes -= i->base_contadores.recolorizacoes;

    return c;
}

void indice_destruir(Indice**i){

    if(!i || !*i) return;
    destruir_arvore(&(*i)->arvore, (*i)->cabecalho.arvore);
    free(*i);
    *i = NULL;
}


int indice_buscar(Indice *i, const char *valor, long **saida, size_t *quantidade) {
    if (!i || !valor || !saida || !quantidade) return -1;
    *saida = NULL; *quantidade = 0;
    LISTA *lista = NULL;
    TipoChave t = i->cabecalho.tipo_chave == IDX_CHAVE_STRING ? CHAVE_TXT : CHAVE_NUM;
    void *chave = NULL;
    if (t == CHAVE_NUM) {
        char *fim = NULL;
        double d = strtod(valor, &fim);
        if (fim == valor || *fim != '\0' || !isfinite(d)) return -1;
        if (i->cabecalho.tipo_chave == IDX_CHAVE_INT && floor(d) != d) return -1;
        double *p = malloc(sizeof *p);
        if (!p) return -1;
        *p = d; chave = p;
    } else {
        char *p = malloc(strlen(valor) + 1);
        if (!p) return -1;
        strcpy(p, valor); chave = p;
    }
    if (i->cabecalho.arvore == IDX_ABB) lista = abb_search((ABB_TREE*)i->arvore, chave, t);
    else if (i->cabecalho.arvore == IDX_AVL) lista = avl_search((AVL_TREE*)i->arvore, chave, t);
    else lista = llrb_search((LLRB_TREE*)i->arvore, chave, t);
    free(chave);
    if (!lista) return 0;
    int n = lista_tamanho(lista);
    if (n <= 0) return 0;
    long *v = lista_get_vetor(lista);
    if (!v) return -1;
    *saida = v; *quantidade = (size_t)n;
    return 0;
}

const char *indice_coluna(const Indice *i) { return i ? i->cabecalho.coluna : NULL; }
const char *indice_leitor(const Indice *i) { return i ? i->cabecalho.leitor : NULL; }
TipoChaveIndice indice_tipo_chave(const Indice *i) { return i ? i->cabecalho.tipo_chave : 0; }
