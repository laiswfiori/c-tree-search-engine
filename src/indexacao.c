#include "indexacao.h"

#include <stdio.h>
#include <string.h>

static void definir_erro(char *err, size_t errn, const char *mensagem) {
    if (err != NULL && errn > 0) {
        snprintf(err, errn, "%s", mensagem);
    }
}

/*
 * Pula a primeira linha do CSV, que contém os nomes das colunas.
 */
static int pular_cabecalho(FILE *arquivo) {
    int c;

    while ((c = fgetc(arquivo)) != EOF) {
        if (c == '\n') {
            return 0;
        }
    }

    return ferror(arquivo) ? -1 : 0;
}

int indexacao_percorrer(
    const char *caminho_csv,
    const Dataset *dataset,
    const char *campo,
    char delimitador,
    long long limite,
    PROCESSAR_CHAVE processar,
    void *contexto,
    EstatisticasIndexacao *estatisticas,
    char *err,
    size_t errn
) {
    FILE *arquivo;
    ITEM *item;
    const char *campo_oficial;
    TipoChave tipo;
    long long lidos = 0;
    long long indexados = 0;

    if (estatisticas != NULL) {
        estatisticas->registros_lidos = 0;
        estatisticas->registros_indexados = 0;
    }

    if (caminho_csv == NULL || dataset == NULL ||
        dataset->ler == NULL || dataset->campo == NULL ||
        campo == NULL || processar == NULL || limite < 0) {

        definir_erro(err, errn, "Parametros invalidos.");
        return -1;
    }

    /*
     * Descobre se a coluna existe e qual seu tipo.
     */
    campo_oficial = dataset->campo(campo, &tipo);

    if (campo_oficial == NULL) {
        definir_erro(err, errn, "Coluna inexistente no dataset.");
        return -1;
    }

    if (tipo != CHAVE_NUM && tipo != CHAVE_TXT) {
        definir_erro(err, errn, "Tipo de chave invalido.");
        return -1;
    }

    arquivo = fopen(caminho_csv, "rb");

    if (arquivo == NULL) {
        definir_erro(err, errn, "Nao foi possivel abrir o CSV.");
        return -1;
    }

    /*
     * O cabecalho nao e um registro de dados.
     */
    if (pular_cabecalho(arquivo) != 0) {
        fclose(arquivo);
        definir_erro(err, errn, "Erro ao ler o cabecalho do CSV.");
        return -1;
    }

    /*
     * Limite igual a zero significa ler todos os registros.
     */
    while (limite == 0 || lidos < limite) {
        double valor_num = 0.0;
        const char *valor_texto = NULL;
        long offset;

        item = dataset->ler(arquivo, campo_oficial, delimitador);

        if (item == NULL) {
            if (!feof(arquivo)) {
                int erro_leitura = ferror(arquivo);
                fclose(arquivo);
                definir_erro(err, errn, erro_leitura ? "Erro de leitura do CSV." : "Registro CSV malformado ou memoria insuficiente.");
                return -1;
            }
            break;
        }

        lidos++;

        offset = item_get_offset(item);

        if (offset < 0) {
            item_apagar(&item);
            fclose(arquivo);

            definir_erro(err, errn, "Offset invalido no registro.");
            return -1;
        }

        /*
         * Extrai a chave de acordo com seu tipo.
         */
        if (tipo == CHAVE_NUM) {
            if (!item_get_num(item, campo_oficial, &valor_num)) {
                item_apagar(&item);
                continue;
            }
        } else {
            valor_texto = item_get_str(item, campo_oficial);

            if (valor_texto == NULL) {
                item_apagar(&item);
                continue;
            }
        }

        /*
         * Entrega a chave e o offset para quem vai processar.
         * Futuramente, essa funcao sera conectada a arvore.
         */
        if (processar(
                tipo,
                valor_num,
                valor_texto,
                offset,
                contexto
            ) != 0) {

            item_apagar(&item);
            fclose(arquivo);

            definir_erro(err, errn, "Erro ao processar registro.");
            return -1;
        }

        indexados++;

        item_apagar(&item);
    }

    if (ferror(arquivo)) {
        fclose(arquivo);
        definir_erro(err, errn, "Erro durante a leitura do CSV.");
        return -1;
    }

    fclose(arquivo);

    if (estatisticas != NULL) {
        estatisticas->registros_lidos = lidos;
        estatisticas->registros_indexados = indexados;
    }

    if (err != NULL && errn > 0) {
        err[0] = '\0';
    }

    return 0;
}
