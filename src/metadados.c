#include "metadados.h"

#include <stdio.h>
#include <sys/stat.h>

/* FNV-1a 64-bit. O arquivo é lido em blocos, sem carregá-lo inteiro na memória. */
static int calcular_hash(const char *caminho, uint64_t *hash_out) {
    FILE *arquivo = fopen(caminho, "rb");
    unsigned char buffer[65536];
    size_t lidos;
    uint64_t hash = UINT64_C(14695981039346656037);

    if (arquivo == NULL || hash_out == NULL) {
        if (arquivo != NULL) fclose(arquivo);
        return -1;
    }

    while ((lidos = fread(buffer, 1, sizeof(buffer), arquivo)) > 0) {
        for (size_t i = 0; i < lidos; i++) {
            hash ^= (uint64_t)buffer[i];
            hash *= UINT64_C(1099511628211);
        }
    }

    if (ferror(arquivo)) {
        fclose(arquivo);
        return -1;
    }

    if (fclose(arquivo) != 0) return -1;
    *hash_out = hash;
    return 0;
}

int obter_metadados_arquivo(
    const char *caminho,
    MetadadosArquivo *metadados,
    char *err,
    size_t errn
) {
    struct stat info;

    if (caminho == NULL || metadados == NULL) {
        if (err != NULL && errn > 0) snprintf(err, errn, "Parametro invalido.");
        return -1;
    }

    if (stat(caminho, &info) != 0) {
        if (err != NULL && errn > 0)
            snprintf(err, errn, "Nao foi possivel acessar o arquivo: %s", caminho);
        return -1;
    }

    metadados->tamanho = (uint64_t)info.st_size;
    metadados->ultima_modificacao = info.st_mtime;

    if (calcular_hash(caminho, &metadados->hash) != 0) {
        if (err != NULL && errn > 0) snprintf(err, errn, "Erro ao calcular hash do arquivo.");
        return -1;
    }

    if (err != NULL && errn > 0) err[0] = '\0';
    return 0;
}

int metadados_iguais(const MetadadosArquivo *a, const MetadadosArquivo *b) {
    if (a == NULL || b == NULL) return 0;
    return a->tamanho == b->tamanho && a->hash == b->hash;
}
