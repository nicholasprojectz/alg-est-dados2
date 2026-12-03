# Trabalho II - Índices em memória e compressão

**Algoritmos e Estruturas de Dados II - Nicholas e William**

Evolução do projeto do Trabalho I, com árvore B para `id_produto`, tabela hash para `id_usuario` dos acessos e compressão RLE do arquivo de produtos. O pacote contém os dados, os fontes, os testes, os tempos medidos e o relatório.

## Compilar e executar

É necessário ter GCC com suporte a C11. Não há dependências externas de execução.

No Windows, abra a pasta extraída e execute `compilar.bat`. O script compila e abre o menu. O GCC precisa estar disponível no PATH.

Também é possível usar o terminal, dentro da pasta do projeto:

```sh
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic Trabalho_Algoritmos_II.c -o trabalho.exe
.\trabalho.exe
```

No Linux/macOS:

```sh
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic Trabalho_Algoritmos_II.c -o trabalho
./trabalho
```

A compilação e os testes foram executados em Linux x86-64 com GCC 14.2.0. O código contempla o relógio do Windows, mas a execução nesse sistema não foi validada neste ambiente. Os arquivos binários fornecidos usam little-endian e inteiros de 4 bytes; são compatíveis com PCs Windows/Linux e Macs atuais. Os IDs usados pelo programa estão entre 0 e INT_MAX. Os arquivos desta base têm menos de 2 GB; arquivos maiores não fazem parte do escopo validado.

## Demonstrar para a professora

Ao iniciar, o programa cria os índices em memória e mostra seus tamanhos e tempos. Use as opções:

| Opção | Operação | Exemplo |
|---|---|---|
| 8 | Busca pelo índice parcial de produtos | Produto 1000978 |
| 14 | Mesma busca pela árvore B | Produto 1000978 |
| 15 | Todos os acessos de um usuário pelo hash | Usuário 520088904: 18 acessos na base original |
| 9 / 10 | Incluir acesso / produto e recriar o índice correspondente | Produto 0 ainda não existe na base original |
| 11 / 12 | Remover acesso / produto e recriar o índice correspondente | Remover o registro incluído no teste |
| 16 | Executar comparações, alterações em cópias e compressão | Gera quatro arquivos CSV |
| 17 | Atualizar produtos.rle a partir de produtos.dat | Compactação sem perdas |
| 18 | Recuperar produtos_restaurados.dat e comparar com produtos.dat | Não substitui produtos.dat |
| 19 | Mostrar características dos índices | Grau, nós, memória e cadeias |

As opções de consulta por usuário leem todos os resultados, mas exibem no máximo 20 para não inundar a tela. Os acessos aparecem em ordem inversa de registro, conforme o encadeamento do hash.

As alterações pelo menu modificam os dados da pasta extraída. O modo de experimentos faz inclusão e remoção em cópias de teste e as elimina ao terminar. Depois de alterações manuais, a opção 17 atualiza a cópia compactada; ela não é atualizada automaticamente a cada inclusão ou remoção.

## Reproduzir os tempos

```sh
./trabalho --experimentos
```

No Windows: `.\trabalho.exe --experimentos`. Também pode usar a opção 16 do menu. Execute na pasta que contém os dados.

São produzidos `tempos_criacao.csv`, `tempos_consultas.csv`, `tempos_alteracoes.csv` e `tempos_compressao.csv`. Os CSVs usam vírgula como separador e ponto decimal. No Excel, use a importação de texto/CSV se necessário.

O relatório registra uma execução real de 29/11/2026. Novas execuções substituem os CSVs e podem apresentar tempos diferentes; o PDF entregue não é atualizado automaticamente. As consultas são feitas com os arquivos abertos e cache aquecido, incluindo a leitura dos registros encontrados. A criação dos índices é medida separadamente.

## Testes

```sh
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic testes/testes.c -o testes_exec
./testes_exec
```

No Windows, compile para `testes_exec.exe` e execute `.\testes_exec.exe`. Não use `-DNDEBUG`: os testes usam `assert`.

A suíte verifica estrutura e endereços da árvore, colisões e duplicidades do hash, alterações dos dados, arquivos vazios/inválidos e compressão/descompressão. O resultado registrado está em `testes/resultado_testes.txt`; a validação do menu está em `testes/resultado_menu.txt`.

Para verificar acessos inválidos à memória em ambiente compatível:

```sh
gcc -std=c11 -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer testes/testes.c -o testes_exec
ASAN_OPTIONS=detect_leaks=0 ./testes_exec
```

A execução registrada usou AddressSanitizer e UndefinedBehaviorSanitizer. A detecção de vazamentos foi desativada por limitação do ambiente de execução; não é um resultado de análise de vazamentos.

## Organização dos fontes

| Arquivo | Responsabilidade |
|---|---|
| Trabalho_Algoritmos_II.c | Operações em arquivos, menu, integração e programa principal |
| indices_memoria.h | Árvore B, hash, consultas e relógio |
| compressao_rle.h | Compactação, descompactação e comparação de arquivos |
| experimentos.h | Medições e geração dos CSVs |
| testes/testes.c | Testes automatizados |
| separa_dataset.c | Gerador original do Trabalho I, mantido sem alteração |
| Relatorio_Trabalho_II.pdf / .md | Relatório com resultados, método e declaração de IA |
| Declaracao_Uso_IA.md | Declaração de uso de IA separada |

Os módulos `.h` contêm funções estáticas e são incluídos pelo arquivo principal: basta compilar `Trabalho_Algoritmos_II.c`, sem juntar vários `.c` na mesma chamada. `separa_dataset.c` é um programa separado e não é necessário para usar os arquivos já incluídos.

## Armazenamento e recuperação

Os arquivos operacionais mantêm o formato fixo original: 113 bytes por produto e 84 por acesso. O formato RLE é uma representação compactada separada. Se `produtos.dat` não existir ao iniciar, o programa tenta recuperá-lo de `produtos.rle` antes de criar os índices. As buscas usam os offsets do arquivo descompactado.

Árvore e hash são reconstruídos quando o programa inicia e depois de cada alteração no respectivo arquivo. Isso corrige os endereços deslocados por inclusões e remoções físicas. Os índices parciais também são reconstruídos e salvos. O procedimento de substituição de arquivos usa uma cópia `.bak` durante a troca para preservar o original se a instalação do temporário falhar.

Não execute duas instâncias ao mesmo tempo na mesma pasta: arquivos de dados e temporários são compartilhados. Os experimentos usam os nomes reservados `teste_produtos.dat`, `teste_acessos.dat` e `teste_restaurado.dat`.
