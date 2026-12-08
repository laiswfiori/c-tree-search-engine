# Exemplos de execução

Os arquivos `.in` apresentam os comandos e as consultas usados; os arquivos `.out` registram as saídas reais do terminal. Nas buscas, os CSVs completos gerados pelo programa ficam em `resultados/`.

Execute os comandos a partir da raiz do repositório, depois de compilar com `make`. A etapa `indexacao` deve ser executada antes das buscas: ela reconstrói os arquivos `.idx` a partir dos datasets presentes em `dados/`.

Cada dataset possui:
- `indexacao.in` / `indexacao.out`: construção dos dois índices necessários aos exemplos;
- `busca_simples.in` / `busca_simples.out`: consulta em uma coluna;
- `busca_complexa.in` / `busca_complexa.out`: consulta em duas colunas, com união (OU) dos resultados.

Os tempos registrados nos `.out` correspondem à máquina e à execução em que os exemplos foram gerados; podem variar em novas execuções.
