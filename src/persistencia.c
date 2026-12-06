#include "persistencia.h"

#include <stdio.h>
#include <string.h>

#define IDX_MAGIC "PROJ2IDX"

static void definir_erro(char *err, size_t errn, const char *mensagem) {
    if (err != NULL && errn > 0) snprintf(err, errn, "%s", mensagem);
}
static int escrever(FILE *f, const void *p, size_t n) {
    return fwrite(p, 1, n, f) == n ? 0 : -1;
}
static int ler(FILE *f, void *p, size_t n) {
    return fread(p, 1, n, f) == n ? 0 : -1;
}
static int cabecalho_valido(const CabecalhoIndice *c) {
    if (!c) return 0;
    if (c->arvore < IDX_ABB || c->arvore > IDX_RUBRO_NEGRA) return 0;
    if (c->tipo_chave < IDX_CHAVE_INT || c->tipo_chave > IDX_CHAVE_STRING) return 0;
    if (!memchr(c->coluna, '\0', IDX_TAM_COLUNA)) return 0;
    if (!memchr(c->caminho_dados, '\0', IDX_TAM_CAMINHO)) return 0;
    return c->coluna[0] != '\0' && c->caminho_dados[0] != '\0';
}

int persistencia_criar(const char *caminho_idx, const CabecalhoIndice *c,
                       char *err, size_t errn) {
    if (!caminho_idx || !cabecalho_valido(c)) {
        definir_erro(err, errn, "Parametros ou cabecalho invalidos.");
        return -1;
    }
    FILE *f = fopen(caminho_idx, "wb");
    if (!f) {
        definir_erro(err, errn, "Nao foi possivel criar o arquivo de indice.");
        return -1;
    }

    const uint32_t versao = IDX_VERSAO;
    const uint32_t arvore = (uint32_t)c->arvore;
    const uint32_t tipo = (uint32_t)c->tipo_chave;
    const int64_t modificacao = (int64_t)c->metadados.ultima_modificacao;
    int erro = 0;

    erro |= escrever(f, IDX_MAGIC, 8);
    erro |= escrever(f, &versao, sizeof versao);
    erro |= escrever(f, &arvore, sizeof arvore);
    erro |= escrever(f, &tipo, sizeof tipo);
    erro |= escrever(f, c->coluna, IDX_TAM_COLUNA);
    erro |= escrever(f, c->caminho_dados, IDX_TAM_CAMINHO);
    erro |= escrever(f, &c->metadados.tamanho, sizeof c->metadados.tamanho);
    erro |= escrever(f, &modificacao, sizeof modificacao);
    erro |= escrever(f, &c->metadados.hash, sizeof c->metadados.hash);
    erro |= escrever(f, &c->quantidade_nos, sizeof c->quantidade_nos);

    if (fclose(f) != 0) erro = -1;
    if (erro) {
        definir_erro(err, errn, "Erro ao gravar o cabecalho do indice.");
        return -1;
    }
    if (err && errn) err[0] = '\0';
    return 0;
}

int persistencia_ler_cabecalho(const char *caminho_idx, CabecalhoIndice *c,
                               char *err, size_t errn) {
    if (!caminho_idx || !c) {
        definir_erro(err, errn, "Parametros invalidos.");
        return -1;
    }
    FILE *f = fopen(caminho_idx, "rb");
    if (!f) {
        definir_erro(err, errn, "Nao foi possivel abrir o indice.");
        return -1;
    }

    char magic[8];
    uint32_t versao, arvore, tipo;
    int64_t modificacao;
    memset(c, 0, sizeof *c);

    int erro = 0;
    erro |= ler(f, magic, sizeof magic);
    erro |= ler(f, &versao, sizeof versao);
    erro |= ler(f, &arvore, sizeof arvore);
    erro |= ler(f, &tipo, sizeof tipo);
    erro |= ler(f, c->coluna, IDX_TAM_COLUNA);
    erro |= ler(f, c->caminho_dados, IDX_TAM_CAMINHO);
    erro |= ler(f, &c->metadados.tamanho, sizeof c->metadados.tamanho);
    erro |= ler(f, &modificacao, sizeof modificacao);
    erro |= ler(f, &c->metadados.hash, sizeof c->metadados.hash);
    erro |= ler(f, &c->quantidade_nos, sizeof c->quantidade_nos);

    /* O formato atual ainda não contém os registros dos nós. */
    fclose(f);
    if (erro) {
        definir_erro(err, errn, "Arquivo de indice incompleto ou corrompido.");
        return -1;
    }
    if (memcmp(magic, IDX_MAGIC, 8) != 0 || versao != IDX_VERSAO) {
        definir_erro(err, errn, "Formato ou versao de indice incompativel.");
        return -1;
    }

    c->arvore = (TipoArvoreIndice)arvore;
    c->tipo_chave = (TipoChaveIndice)tipo;
    c->metadados.ultima_modificacao = (time_t)modificacao;
    if (!cabecalho_valido(c)) {
        definir_erro(err, errn, "Cabecalho do indice invalido.");
        return -1;
    }
    if (err && errn) err[0] = '\0';
    return 0;
}

/* PENDENTE: implementar após a P1 disponibilizar a travessia/serialização dos nós. */
int persistencia_salvar_nos(const char *caminho_idx, const void *arvore,
                            TipoArvoreIndice tipo, TipoChaveIndice tipo_chave,
                            char *err, size_t errn) {
    (void)caminho_idx; (void)arvore; (void)tipo; (void)tipo_chave;
    definir_erro(err, errn, "PENDENTE: serializacao dos nos depende da interface das arvores da P1.");
    return -1;
}

/* PENDENTE: implementar após a P1 disponibilizar criação de nós e ligação de filhos. */
int persistencia_carregar_nos(const char *caminho_idx, void **arvore,
                              TipoArvoreIndice tipo, TipoChaveIndice tipo_chave,
                              char *err, size_t errn) {
    (void)caminho_idx; (void)arvore; (void)tipo; (void)tipo_chave;
    definir_erro(err, errn, "PENDENTE: reconstrução dos nos depende da interface das arvores da P1.");
    return -1;
}
