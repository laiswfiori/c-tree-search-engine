# Protocolo experimental

Na raiz do repositório, compile o programa e passe os caminhos dos dois CSVs oficiais do Projeto 1:

```powershell
gcc -std=c99 -Wall -Wextra -pedantic -O2 -Iheaders src\*.c -lm -o trabalho.exe
python experimentos\rodar_experimentos.py `
  --nasa .\dados\asteroids.csv `
  --ancine .\dados\salas-de-exibicao-e-complexos.csv `
  --exe .\trabalho.exe
```

O script seleciona amostras uniformes sem reposição de 1.000 e 5.000 registros, preservando a ordem original das linhas. A semente é fixa (20261207, acrescida do tamanho; ANCINE recebe mais 100000). Se uma base tiver menos registros, usa o tamanho disponível. NASA indexa `year` e `on_sentry_list`; ANCINE indexa `UF_COMPLEXO` e `SITUACAO_SALA`.

São executadas dez repetições por base, tamanho, árvore e configuração de busca. A ordem das árvores é alternada por repetição. O índice primário é reconstruído em todas as repetições; o índice secundário para consultas complexas é construído uma vez e registrado como `preparacao_busca`. Consultas simples contêm 1, 10, 100 ou 1.000 chaves. Consultas complexas contêm 10, 100 ou 1.000 chaves, alternando entre duas colunas. Chaves ausentes são inseridas a cada 17 posições, e a cada 50 posições uma chave existente é repetida. As demais são escolhidas entre as três chaves existentes menos frequentes na amostra. O CSV `consultas_experimentais.csv` registra cada chave, coluna, posição e semente.

As mesmas amostras e consultas são executadas nas três árvores. Para cada busca o programa compara tamanho e SHA-256 dos resultados; qualquer diferença interrompe o protocolo. As estatísticas usam dez observações, média e desvio padrão amostral. Os testes t são bilaterais e pareados por repetição, com alpha 0,05; diferenças percentuais usam a média do segundo método como referência.

## Artefatos produzidos

- `dados_brutos.csv`: métricas emitidas em cada repetição de indexação, preparação e busca.
- `resumo.csv`: média, desvio padrão amostral e `n` por fase, árvore, tamanho e métrica.
- `testes_t_pareados.csv`: comparações ABB × AVL e AVL × rubro-negra em buscas de 1.000 chaves no maior tamanho, para tempos de árvore e tempo total.
- `consultas_experimentais.csv`: manifesto completo das consultas.
- `nasa_tempos.png` e `ancine_tempos.png`: tempo médio de construção por tamanho e tempo médio de busca por número de chaves.

`SEARCH_MS` soma o tempo gasto procurando as chaves nas árvores. `MATCHED_OFFSETS` conta todos os offsets acumulados antes da ordenação e deduplicação, inclusive ocorrências repetidas de consultas; `OUTPUT_RECORDS` conta os offsets únicos recuperados e gravados. `TOTAL_MS` inclui carregamento/validação dos índices, consulta, união, ordenação e deduplicação, leitura dos registros e escrita. Veja `../RELATORIO.md` para complexidade e interpretação detalhada.
