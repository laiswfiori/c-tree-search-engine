# Projeto 2 — Árvores de Busca

Programa em C para construir índices persistentes sobre arquivos CSV e realizar consultas usando três estruturas de busca: **ABB**, **AVL** e **árvore rubro-negra**.

## Requisitos

- GCC
- Python 3 (para executar os testes e experimentos)

## Compilação

Na raiz do projeto:

```bash
make
```

O executável gerado será `trabalho`. Para remover os arquivos de compilação:

```bash
make clean
```

## Uso

O programa possui dois modos: `index` (construção do índice) e `search` (consulta).

### 1. Construir um índice

```bash
./trabalho --mode index \
  --reader nasa \
  --input dados/asteroids.csv \
  --tree avl \
  --key year \
  --index indices/nasa_year_avl.idx
```

Parâmetros principais:

- `--reader`: leitor do conjunto de dados (`nasa` ou `ancine`).
- `--input`: arquivo CSV de entrada.
- `--tree`: estrutura (`abb`, `avl` ou `rubro_negra`).
- `--key`: coluna que será indexada.
- `--index`: caminho do arquivo de índice a ser criado.

O programa também aceita `--type int|double|string`, `--delimiter C` e `--limit N` quando necessário.

### 2. Executar uma busca

Crie um arquivo de consultas. Cada linha deve seguir o formato:

```text
KEY|coluna|valor
```

Exemplo de `consultas.txt`:

```text
KEY|year|2020
KEY|year|2021
```

Execute a busca usando o índice criado:

```bash
./trabalho --mode search \
  --reader nasa \
  --input dados/asteroids.csv \
  --index indices/nasa_year_avl.idx \
  --query consultas.txt \
  --output resultados.csv
```

É possível informar mais de um `--index`, desde que cada índice corresponda a uma coluna diferente. As consultas podem combinar essas colunas.

O resultado é gravado em um CSV, preservando o cabeçalho e recuperando os registros correspondentes no arquivo original.

## Testes

Para executar o teste integrado:

```bash
python3 experimentos/testar_funcionalidade.py ./trabalho
```

O teste verifica a construção e persistência dos índices, buscas simples e combinadas, consistência dos resultados entre as três árvores e validação do arquivo de dados.

## Experimentos

Os scripts, dados e resultados usados na avaliação experimental estão na pasta `experimentos/`. As instruções para reproduzir os experimentos estão em [`experimentos/README.md`](experimentos/README.md).

## Organização

- `src/`: implementação do programa, incluindo as três árvores e os módulos de indexação, busca e persistência.
- `headers/`: arquivos de cabeçalho e definições das estruturas e interfaces dos módulos.
- `dados/`: conjuntos de dados utilizados nos experimentos.
- `indices/`: diretório destinado aos arquivos de índices gerados pelo programa.
- `consultas/`: arquivos com consultas de exemplo para buscas simples e complexas.
- `resultados/`: arquivos gerados como saída das operações de busca.
- `experimentos/`: scripts de execução e análise, CSVs brutos, gráficos e documentação do protocolo experimental.
- `Makefile`: compilação do projeto e limpeza dos arquivos gerados.

![floppa](/assets/floppa.jpg)