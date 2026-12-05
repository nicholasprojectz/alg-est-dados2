# Trabalho II - Índices em memória e compressão

**Algoritmos e Estruturas de Dados II - Nicholas e William**

Evolução do projeto do Trabalho I, com árvore B para `id_produto`, tabela hash para `id_usuario` dos acessos e compressão RLE do arquivo de produtos.

## Compilar e executar

É necessário ter GCC com suporte a C11.

No Linux/macOS:

```sh
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic Trabalho_Algoritmos_II.c -o trabalho
./trabalho
```

No Windows, execute `compilar.bat` (o GCC precisa estar no PATH), ou no terminal:

```sh
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic Trabalho_Algoritmos_II.c -o trabalho.exe
.\trabalho.exe
```

Ao abrir, o programa cria a árvore B e o hash e mostra os tempos de criação. As buscas (opções 5 a 8, 14 e 15) mostram o tempo médio de 1.000 repetições.

## Medições

A opção 16 do menu, ou `./trabalho --experimentos`, mede a criação dos índices, as consultas, a inclusão e remoção em cópias dos dados e a compressão, e grava os resultados em `tempos_criacao.csv`, `tempos_consultas.csv`, `tempos_alteracoes.csv` e `tempos_compressao.csv`. Os tempos variam conforme a máquina; os resultados entregues estão no PDF.

## Arquivos

| Arquivo | Conteúdo |
|---|---|
| Trabalho_Algoritmos_II.c | Operações em arquivos, menu e programa principal |
| indices_memoria.h | Árvore B, hash e consultas |
| compressao_rle.h | Compactação e descompactação RLE |
| experimentos.h | Medições e geração dos CSVs |
| produtos.dat / acessos.dat | Arquivos de dados, com registros de 113 e 84 bytes |
| produtos.rle | produtos.dat compactado |
| Entrega_Trabalho_II_Resumida.pdf | Relatório com descrição dos índices, tempos medidos e declaração de IA |

Os `.h` são incluídos pelo arquivo principal: basta compilar `Trabalho_Algoritmos_II.c`. Os índices parciais (`.idx`) são recriados e gravados sempre que o programa abre.

## Armazenamento e recuperação

Árvore e hash são reconstruídos ao iniciar e depois de cada inclusão ou remoção, porque essas operações deslocam os registros no arquivo. Se `produtos.dat` não existir ao iniciar, o programa o recupera de `produtos.rle`. As buscas usam o arquivo descompactado, que mantém o tamanho fixo dos registros.
