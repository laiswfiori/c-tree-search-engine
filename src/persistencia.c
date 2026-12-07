#include "persistencia.h"
#include "abb.h"
#include "avl.h"
#include "llrb.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdint.h>

#define IDX_MAGIC "PROJ2IDX"
#define IDX_HEADER_BYTES (8u + 3u*sizeof(uint32_t) + IDX_TAM_LEITOR + IDX_TAM_COLUNA + IDX_TAM_CAMINHO + 3u*sizeof(uint64_t) + sizeof(int64_t))

static void erro(char *e, size_t n, const char *m) {
    if (e && n) 
        snprintf(e, n, "%s", m); 
}

static int wr(FILE *f, const void *p, size_t n) { 
    return fwrite(p, 1, n, f) == n ? 0 : -1; 
}

static int rd(FILE *f, void *p, size_t n) { 
    return fread(p, 1, n, f) == n ? 0 : -1; 
}

static int valido(const CabecalhoIndice *c) {
    return c && c->arvore >= IDX_ABB && c->arvore <= IDX_RUBRO_NEGRA &&
        c->tipo_chave >= IDX_CHAVE_INT && c->tipo_chave <= IDX_CHAVE_STRING &&
        memchr(c->leitor, '\0', IDX_TAM_LEITOR) && c->leitor[0] &&
        memchr(c->coluna, '\0', IDX_TAM_COLUNA) && c->coluna[0] &&
        memchr(c->caminho_dados, '\0', IDX_TAM_CAMINHO) && c->caminho_dados[0];
}


int persistencia_criar(const char *p, const CabecalhoIndice *c, char *e, size_t n) {

    if (!p || !valido(c)) {
        erro(e, n, "Parametros/cabecalho invalidos");
        return -1;
    }

    FILE *f = fopen(p, "wb");

    if (!f) {
        erro(e, n, "Nao foi possivel criar .idx");
        return -1;
    }

    uint32_t v = IDX_VERSAO;
    uint32_t a = (uint32_t)c->arvore;
    uint32_t t = (uint32_t)c->tipo_chave;
    int64_t mt = (int64_t)c->metadados.ultima_modificacao;

    int x = 0;

    if (wr(f, IDX_MAGIC, 8) != 0) x = 1;
    if (wr(f, &v, 4) != 0) x = 1;
    if (wr(f, &a, 4) != 0) x = 1;
    if (wr(f, &t, 4) != 0) x = 1;

    if (wr(f, c->leitor, IDX_TAM_LEITOR) != 0) x = 1;
    if (wr(f, c->coluna, IDX_TAM_COLUNA) != 0) x = 1;
    if (wr(f, c->caminho_dados, IDX_TAM_CAMINHO) != 0) x = 1;

    if (wr(f, &c->metadados.tamanho, 8) != 0) x = 1;
    if (wr(f, &mt, 8) != 0) x = 1;
    if (wr(f, &c->metadados.hash, 8) != 0) x = 1;
    if (wr(f, &c->quantidade_nos, 8) != 0) x = 1;

    if (fclose(f) != 0) {
        x = 1;
    }

    if (x) {
        erro(e, n, "Falha ao gravar cabecalho");
        return -1;
    }

    if (e && n) {
        e[0] = '\0';
    }

    return 0;
}


int persistencia_ler_cabecalho(const char *p, CabecalhoIndice *c, char *e, size_t n) {
    
    if (!p || !c) {
        erro(e, n, "Parametros invalidos");
        return -1;
    }

    FILE *f = fopen(p, "rb");
    if (!f) {
        erro(e, n, "Nao foi possivel abrir .idx");
        return -1;
    }


    char m[8];

    uint32_t v;
    uint32_t a;
    uint32_t t;

    int64_t mt;

    int x = 0;

    // Inicializa a estrutura do cabecalho.
    memset(c, 0, sizeof(*c));

    // Le os dados do cabecalho armazenados no arquivo.
    if (rd(f, m, 8) != 0) {
        x = 1;
    }

    if (rd(f, &v, 4) != 0) {
        x = 1;
    }

    if (rd(f, &a, 4) != 0) {
        x = 1;
    }

    if (rd(f, &t, 4) != 0) {
        x = 1;
    }

    if (rd(f, c->leitor, IDX_TAM_LEITOR) != 0) {
        x = 1;
    }

    if (rd(f, c->coluna, IDX_TAM_COLUNA) != 0) {
        x = 1;
    }

    if (rd(f, c->caminho_dados, IDX_TAM_CAMINHO) != 0) {
        x = 1;
    }

    if (rd(f, &c->metadados.tamanho, 8) != 0) {
        x = 1;
    }

    if (rd(f, &mt, 8) != 0) {
        x = 1;
    }

    if (rd(f, &c->metadados.hash, 8) != 0) {
        x = 1;
    }

    if (rd(f, &c->quantidade_nos, 8) != 0) {
        x = 1;
    }

    fclose(f);

    // Verifica se houve erro durante a leitura,
    // se a identificacao do arquivo esta correta
    // e se a versao e compativel.
    if (x || memcmp(m, IDX_MAGIC, 8) || v != IDX_VERSAO) {
        erro(e, n, ".idx incompleto, corrompido ou versao incompativel");
        return -1;
    }

    // Converte os valores lidos para os tipos correspondentes.
    c->arvore = (TipoArvoreIndice)a;
    c->tipo_chave = (TipoChaveIndice)t;

    c->metadados.ultima_modificacao = (time_t)mt;

    // Valida os dados do cabecalho.
    if (!valido(c)) {
        erro(e, n, "Cabecalho invalido");
        return -1;
    }

    // Limpa a mensagem de erro caso a operacao tenha sucesso.
    if (e && n) {
        e[0] = '\0';
    }

    return 0;
}

static void tmpname(const char*p,char*out,size_t n){
    snprintf(out, n, "%s.tree.tmp", p);
}

int persistencia_salvar_nos(const char *p, const void *tree, TipoArvoreIndice a, TipoChaveIndice t, char *e, size_t n) {

    (void)t;

    if (!p || !tree) {
        erro(e, n, "Arvore/caminho invalidos");
        return -1;
    }

    char tmp[1024];

    tmpname(p, tmp, sizeof tmp);

    int ok = 0;

    if (a == IDX_ABB) {
        ok = abb_write_index((ABB_TREE *)tree, tmp);
    }
    else if (a == IDX_AVL) {
        ok = avl_write_index((AVL_TREE *)tree, tmp);
    }
    else if (a == IDX_RUBRO_NEGRA) {
        ok = llrb_write_index((LLRB_TREE *)tree, tmp);
    }

    if (!ok) {
        remove(tmp);
        erro(e, n, "Falha ao serializar arvore");
        return -1;
    }

    FILE *src = fopen(tmp, "rb");
    FILE *dst = fopen(p, "ab");

    if (!src || !dst) {
        if (src) {
            fclose(src);
        }

        if (dst) {
            fclose(dst);
        }

        remove(tmp);
        erro(e, n, "Falha ao anexar arvore ao .idx");
        return -1;
    }

    char b[65536];

    size_t k;
    int fail = 0;

    while ((k = fread(b, 1, sizeof b, src)) > 0) {
        if (fwrite(b, 1, k, dst) != k) {
            fail = 1;
            break;
        }
    }

    if (ferror(src)) {
        fail = 1;
    }

    fclose(src);

    if (fclose(dst)) {
        fail = 1;
    }

    remove(tmp);

    if (fail) {
        erro(e, n, "Erro ao anexar arvore");
        return -1;
    }

    if (e && n) {
        e[0] = '\0';
    }

    return 0;
}

int persistencia_carregar_nos(const char *p, void **tree, TipoArvoreIndice a, TipoChaveIndice t, char *e, size_t n) { 
    
    (void)t;

    if (!p || !tree) {
        erro(e, n, "Parametros invalidos");
        return -1;
    }

    *tree = NULL;

    char tmp[1024];

    tmpname(p, tmp, sizeof tmp);

    FILE *src = fopen(p, "rb");

    if (!src) {
        erro(e, n, "Nao foi possivel abrir .idx");
        return -1;
    }

    if (fseek(src, (long)IDX_HEADER_BYTES, SEEK_SET)) {
        fclose(src);
        erro(e, n, "Falha ao localizar dados da arvore");
        return -1;
    }

    FILE *dst = fopen(tmp, "wb");

    if (!dst) {
        fclose(src);
        erro(e, n, "Falha ao criar temporario");
        return -1;
    }

    char b[65536];

    size_t k;
    int fail = 0;

    while ((k = fread(b, 1, sizeof b, src)) > 0) {
        if (fwrite(b, 1, k, dst) != k) {
            fail = 1;
            break;
        }
    }

    if (ferror(src)) {
        fail = 1;
    }

    fclose(src);

    if (fclose(dst)) {
        fail = 1;
    }

    if (fail) {
        remove(tmp);
        erro(e, n, "Falha ao extrair arvore");
        return -1;
    }

    if (a == IDX_ABB) {
        *tree = abb_read_index(tmp);
    }
    else if (a == IDX_AVL) {
        *tree = avl_read_index(tmp);
    }
    else if (a == IDX_RUBRO_NEGRA) {
        *tree = llrb_read_index(tmp);
    }

    remove(tmp);

    if (!*tree) {
        erro(e, n, "Falha ao reconstruir arvore");
        return -1;
    }

    if (e && n) {
        e[0] = '\0';
    }

    return 0;
}