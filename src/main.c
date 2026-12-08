#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <time.h>
#include <errno.h>
#include <inttypes.h>
#include "indice.h"
#include "tempo.h"

#define MAX_INDICES 64

typedef struct { const char *mode, *reader, *input, *tree, *key, *index, *query, *output, *type; long long limit; char delimiter; const char *indices[MAX_INDICES]; size_t nindices; } Args;

static void uso(const char *p) {
    fprintf(stderr,
      "Uso:\n"
      "  %s --mode index --reader nasa|ancine --input CSV --tree abb|avl|rubro_negra --key COLUNA --index ARQUIVO.idx [--type int|double|string] [--delimiter C] [--limit N]\n"
      "  %s --mode search --reader nasa|ancine --input CSV --index ARQUIVO.idx [--index OUTRO.idx ...] --query CONSULTAS --output SAIDA.csv\n", p, p);
}

static int argumentos(int argc, char **argv, Args *a) {
    memset(a, 0, sizeof *a); a->limit = 0;
    for (int i=1; i<argc; i++) {
        if (!strcmp(argv[i], "--mode") && i+1<argc) a->mode=argv[++i];
        else if (!strcmp(argv[i], "--reader") && i+1<argc) a->reader=argv[++i];
        else if (!strcmp(argv[i], "--input") && i+1<argc) a->input=argv[++i];
        else if (!strcmp(argv[i], "--tree") && i+1<argc) a->tree=argv[++i];
        else if (!strcmp(argv[i], "--key") && i+1<argc) a->key=argv[++i];
        else if (!strcmp(argv[i], "--index") && i+1<argc) { if(a->nindices>=MAX_INDICES) return -1; a->indices[a->nindices++]=argv[++i]; a->index=a->indices[0]; }
        else if (!strcmp(argv[i], "--query") && i+1<argc) a->query=argv[++i];
        else if (!strcmp(argv[i], "--output") && i+1<argc) a->output=argv[++i];
        else if (!strcmp(argv[i], "--type") && i+1<argc) a->type=argv[++i];
        else if (!strcmp(argv[i], "--delimiter") && i+1<argc) { if(strlen(argv[i+1])!=1) return -1; a->delimiter=argv[++i][0]; }
        else if (!strcmp(argv[i], "--limit") && i+1<argc) { char *e; errno=0; a->limit=strtoll(argv[++i],&e,10); if(errno || *e || a->limit<0) return -1; }
        else return -1;
    }
    return 0;
}

static int indexar(const Args *a) {
    if (!a->reader || !a->input || !a->tree || !a->key || !a->index) return 1;
    ResultadoIndexacao r;
    if(executar_indexacao(a->reader,a->input,a->tree,a->key,a->type?a->type:"",a->limit,a->delimiter,a->index,&r)) { fprintf(stderr,"STATUS=ERROR\nErro ao construir o indice. Verifique leitor, coluna, tipo, delimitador e arquivo de entrada.\n"); return 1; }
    printf("STATUS=OK\nTREE=%s\nKEY=%s\nINPUT_RECORDS=%" PRIu64 "\nINDEXED_RECORDS=%" PRIu64 "\nDISTINCT_KEYS=%" PRIu64 "\nTREE_HEIGHT=%d\nINSERT_COMPARISONS=%" PRIu64 "\nROTATIONS=%" PRIu64 "\nRECOLORS=%" PRIu64 "\nBUILD_MS=%.3f\nSAVE_INDEX_MS=%.3f\n",a->tree,a->key,r.registros_lidos,r.registros_indexados,r.chaves_distintas,r.altura,r.comparacoes_insercao,r.rotacoes,r.recolorizacoes,r.build_ms,r.save_index_ms);
    return 0;
}

static char *ler_linha(FILE *f) {
    size_t n=0, cap=256; int c; char *s=malloc(cap);
    if(!s) return NULL;
    while((c=fgetc(f))!=EOF) {
        if(n+2>cap) { cap*=2; char *p=realloc(s,cap); if(!p){free(s);return NULL;} s=p; }
        s[n++]=(char)c; if(c=='\n') break;
    }
    if(n==0 && c==EOF){free(s);return NULL;} s[n]='\0'; return s;
}

static int comparar_offsets(const void *a, const void *b) {
    long x = *(const long *)a, y = *(const long *)b;
    return (x > y) - (x < y);
}

static char *ler_registro(FILE *dados, long offset) {
    if(fseek(dados,offset,SEEK_SET)!=0) return NULL;
    return ler_linha(dados);
}

static int buscar(const Args *a) {
    if(!a->reader || !a->input || !a->query || !a->output || a->nindices==0) return 1;
    Indice *idx[MAX_INDICES]={0}; char err[256];
    double total_start=tempo_agora_ms(), load_start=tempo_agora_ms();
    for(size_t i=0;i<a->nindices;i++) {
        idx[i]=indice_carregar(a->indices[i],err,sizeof err);
        if(!idx[i]) { fprintf(stderr,"Erro ao carregar %s: %s\n",a->indices[i],err); goto falha; }
        if(strcmp(indice_leitor(idx[i]),a->reader)!=0 || indice_validar_dados(idx[i],a->input,err,sizeof err)!=0) {
            fprintf(stderr,"Indice %s incompatível com o leitor/arquivo de dados: %s\n",a->indices[i],err); goto falha;
        }
        for(size_t j=0;j<i;j++) if(strcmp(indice_coluna(idx[i]),indice_coluna(idx[j]))==0) { fprintf(stderr,"Forneça no máximo um índice por coluna.\n"); goto falha; }
    }
    double load_ms=tempo_agora_ms()-load_start;
    for(size_t i=0;i<a->nindices;i++) indice_zerar_contadores(idx[i]);
    FILE *q=fopen(a->query,"rb"), *dados=fopen(a->input,"rb"), *out=fopen(a->output,"wb");
    if(!q||!dados||!out) { fprintf(stderr,"Não foi possível abrir consulta, dados ou saída.\n"); if(q)fclose(q);if(dados)fclose(dados);if(out)fclose(out);goto falha; }
    char *cab=ler_linha(dados); if(!cab) { fclose(q);fclose(dados);fclose(out);goto falha; }
    long *vistos=NULL; size_t nv=0, cap=0, chaves=0, encontrados=0;
    double query_ms=0, parse_ms=0, search_ms=0, union_ms=0, sort_ms=0, fetch_ms=0, write_ms=0;
    char *linha;
    for(;;) {
        double query_start=tempo_agora_ms();
        linha=ler_linha(q);
        query_ms += tempo_agora_ms()-query_start;
        if(linha==NULL) break;
        size_t len=strlen(linha); while(len && (linha[len-1]=='\n'||linha[len-1]=='\r')) linha[--len]='\0';
        if(!len) {free(linha);continue;}
        double parse_start=tempo_agora_ms();
        char *p1=strchr(linha,'|'); if(!p1 || strncmp(linha,"KEY|",4)!=0) { fprintf(stderr,"Linha de consulta inválida: %s\n",linha); free(linha); free(vistos); fclose(q);fclose(dados);fclose(out);goto falha; }
        char *col=p1+1, *p2=strchr(col,'|'); if(!p2) {fprintf(stderr,"Consulta sem valor: %s\n",linha);free(linha);free(vistos);fclose(q);fclose(dados);fclose(out);goto falha;}
        *p2='\0'; const char *valor=p2+1; chaves++;
        size_t k; for(k=0;k<a->nindices;k++) if(strcmp(indice_coluna(idx[k]),col)==0) break;
        if(k==a->nindices) {fprintf(stderr,"Não foi fornecido índice para a coluna %s.\n",col);free(linha);free(vistos);fclose(q);fclose(dados);fclose(out);goto falha;}
        parse_ms += tempo_agora_ms()-parse_start;
        long *offs=NULL; size_t no=0;
        double search_start=tempo_agora_ms();
        int busca_erro=indice_buscar(idx[k],valor,&offs,&no);
        search_ms += tempo_agora_ms()-search_start;
        if(busca_erro!=0) {fprintf(stderr,"Valor de consulta inválido para %s: %s\n",col,valor);free(linha);free(vistos);fclose(q);fclose(dados);fclose(out);goto falha;}
        double union_start=tempo_agora_ms();
        for(size_t z=0;z<no;z++) {
            if(nv==cap){size_t nc=cap?cap*2:64;long *v=realloc(vistos,nc*sizeof *v);if(!v){free(offs);free(linha);free(vistos);fclose(q);fclose(dados);fclose(out);goto falha;}vistos=v;cap=nc;}
            vistos[nv++]=offs[z];
        }
        union_ms += tempo_agora_ms()-union_start;
        free(offs); free(linha);
    }
    double sort_start=tempo_agora_ms();
    size_t candidatos=nv;
    if(nv>1) qsort(vistos,nv,sizeof *vistos,comparar_offsets);
    for(size_t i=0;i<nv;i++) if(encontrados==0 || vistos[i]!=vistos[encontrados-1]) vistos[encontrados++]=vistos[i];
    sort_ms=tempo_agora_ms()-sort_start;
    double write_start=tempo_agora_ms(); int write_ok=fputs(cab,out)!=EOF; write_ms+=tempo_agora_ms()-write_start;
    if(!write_ok){free(cab);free(vistos);fclose(q);fclose(dados);fclose(out);goto falha;}
    for(size_t i=0;i<encontrados;i++) {
        double fetch_start=tempo_agora_ms(); char *registro=ler_registro(dados,vistos[i]); fetch_ms+=tempo_agora_ms()-fetch_start;
        if(!registro){fprintf(stderr,"Falha ao recuperar registro no offset %ld.\n",vistos[i]);free(cab);free(vistos);fclose(q);fclose(dados);fclose(out);goto falha;}
        write_start=tempo_agora_ms(); write_ok=fputs(registro,out)!=EOF; write_ms+=tempo_agora_ms()-write_start; free(registro);
        if(!write_ok){free(cab);free(vistos);fclose(q);fclose(dados);fclose(out);goto falha;}
    }
    write_start=tempo_agora_ms(); write_ok=fflush(out)==0; write_ms+=tempo_agora_ms()-write_start;
    if(!write_ok){free(cab);free(vistos);fclose(q);fclose(dados);fclose(out);goto falha;}
    free(cab);free(vistos); fclose(q);fclose(dados); if(fclose(out)!=0) goto falha;
    uint64_t comparacoes=0;
    for(size_t i=0;i<a->nindices;i++) comparacoes += indice_contadores(idx[i]).comparacoes;
    printf("STATUS=OK\nINDEX_COUNT=%zu\nQUERY_KEYS=%zu\nSEARCH_COMPARISONS=%" PRIu64 "\nMATCHED_OFFSETS=%zu\nOUTPUT_RECORDS=%zu\nLOAD_INDEX_MS=%.3f\nQUERY_READ_MS=%.3f\nQUERY_PARSE_MS=%.3f\nSEARCH_MS=%.3f\nUNION_MS=%.3f\nSORT_DEDUP_MS=%.3f\nFETCH_MS=%.3f\nWRITE_MS=%.3f\nTOTAL_MS=%.3f\n",a->nindices,chaves,comparacoes,candidatos,encontrados,load_ms,query_ms,parse_ms,search_ms,union_ms,sort_ms,fetch_ms,write_ms,tempo_agora_ms()-total_start);
    for(size_t i=0;i<a->nindices;i++) indice_destruir(&idx[i]);
    return 0;
falha:
    for(size_t i=0;i<a->nindices;i++) indice_destruir(&idx[i]);
    return 1;
}

int main(int argc,char **argv) {
    Args a; if(argumentos(argc,argv,&a)!=0){uso(argv[0]);return 2;}
    if(a.mode && strcmp(a.mode,"index")==0) return indexar(&a);
    if(a.mode && strcmp(a.mode,"search")==0) return buscar(&a);
    uso(argv[0]); return 2;
}
