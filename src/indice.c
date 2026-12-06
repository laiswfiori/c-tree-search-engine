#include "indice.h"
#include "indexacao.h"
#include "metadados.h"
#include "abb.h"
#include "avl.h"
#include "llrb.h"
#include "def.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

struct indice_ {
    CabecalhoIndice cabecalho;
    void *arvore;
    const Dataset *dataset;
    ITEM *ultimo;
    ContadoresArvore base_contadores;
};

static ITEM *ler_nasa(FILE *f, const char *c){
    (void) c;
    return item_ler_nasa(f);
}

static ITEM *ler_ancine(FILE *f, const char *c){
    (void) c;
    return item_ler_ancine(f);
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
    /* As implementacoes atuais da P1 assumem a propriedade da chave ao criar
       um no. Em duplicatas, elas nao a armazenam; a pequena alocacao excedente
       e mantida para nao depender de uma busca extra que alteraria metricas. */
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

    else { /* A P1 declara contadores de comparacoes LLRB, mas a implementacao
              atual define acidentalmente os getters com nomes avl_*; nao os
              chamamos para manter os arquivos da P1 intactos. */
        c.rotacoes=(uint64_t)llrb_rotations((LLRB_TREE*)i->arvore);
        c.recolorizacoes=(uint64_t)llrb_recolors((LLRB_TREE*)i->arvore);
    }

    return c;
}

int executar_indexacao(const char *leitor, const char *entrada, const char *arvore, const char *chave, const char *tipo_chave, long long limite, char delimitador, const char *caminho_idx){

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
        tp = DX_CHAVE_DOUBLE;
    }

    else if(strcmp(tipo_chave,"string") == 0){
        if(t != CHAVE_TXT) return 1;
        tp = IDX_CHAVE_STRING;
    }

    else return 1;


    char padrao = (strcmp(leitor,"nasa") ==0 ? ',' : ';');
    if(delimitador && delimitador != padrao) return 1; /* P1 nao oferece override do template. */
    /* A ABB da P1 atual nao religa os filhos nem atualiza a raiz na insercao.
       Nao gerar silenciosamente um indice ABB vazio/corrompido. */

    if(a == IDX_ABB) return 1;

    void *tree = NULL;
    if(a == IDX_AVL)
        tree=avl_create(t);
    else 
        tree=llrb_create(t);
    if(!tree) return 1;


    Ctx c = {tree,a,t,tp};
    EstatisticasIndexacao st;
    char err[256];
    if(indexacao_percorrer(entrada, d, oficial, limite, inserir, &c, &st, err, sizeof err) != 0){
        destruir_arvore(&tree,a);
        return 1;
    }
    if(a == IDX_RUBRO_NEGRA && t == CHAVE_NUM && tp == IDX_CHAVE_DOUBLE){
        /* A comparacao numerica da LLRB da P1 retorna int a partir da diferenca
           double; chaves fracionarias podem colidir. */
        destruir_arvore(&tree,a);
        return 1;
    }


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
    h.quantidade_nos = (uint64_t) (a == IDX_AVL ? avl_node_count((AVL_TREE*)tree) : llrb_node_count((LLRB_TREE*)tree));

    if(persistencia_criar(caminho_idx, &h, err, sizeof err) != 0 || persistencia_salvar_nos(caminho_idx, tree, a, tp,err, sizeof err) != 0){
        destruir_arvore(&tree, a);
        remove(caminho_idx);
        return 1;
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
    return metadados_iguais(&m, &i->cabecalho.metadados) ? 0 : -1;
}

void indice_zerar_contadores(Indice*i){

    if(i)
        i->base_contadores = contadores_brutos(i);
}

const ITEM *indice_buscar(Indice *i, const ITEM *procurado){

    if(!i || !procurado || !i->dataset)
        return NULL;

    void *chave = NULL;
    double num;
    const char *txt = NULL;
    LISTA *offsets = NULL;

    TipoChave t = (i->cabecalho.tipo_chave == IDX_CHAVE_STRING ? CHAVE_TXT : CHAVE_NUM);

    if(t==CHAVE_NUM){
        double *q = (double*) malloc(sizeof *q);

        if(!q) return NULL;
        if(!item_get_num((ITEM*)procurado, i->cabecalho.coluna, &num)){
            free(q);
            return NULL;
        }
        *q = num;
        chave = q;
    }
    else {
        txt = item_get_str((ITEM*)procurado, i->cabecalho.coluna);
        if(!txt) return NULL;

        char *q = (char*) malloc(strlen(txt)+1);
        if(!q)return NULL;
        
        strcpy(q,txt);
        chave=q;
    }

    if(i->cabecalho.arvore == IDX_ABB)
        offsets = abb_search((ABB_TREE*)i->arvore, chave, t);

    else if(i->cabecalho.arvore == IDX_AVL)
        offsets = avl_search((AVL_TREE*)i->arvore, chave, t);

    else if(i->cabecalho.arvore == IDX_RUBRO_NEGRA)
        offsets = llrb_search((LLRB_TREE*)i->arvore, chave, t);

    free(chave);
    
    if(!offsets) return NULL;

    long off = lista_get(offsets, 0);
    if(off < 0) return NULL;

    FILE*f = fopen(i->cabecalho.caminho_dados, "rb");
    if(!f) return NULL;
    if(fseek(f, off, SEEK_SET) != 0){
        fclose(f);
        return NULL;
    }

    item_apagar(&i->ultimo);
    i->ultimo = i->dataset->ler(f,i->cabecalho.coluna);
    fclose(f);
    return i->ultimo;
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
    item_apagar(&(*i)->ultimo);
    destruir_arvore(&(*i)->arvore, (*i)->cabecalho.arvore);
    free(*i);
    *i = NULL;
}
