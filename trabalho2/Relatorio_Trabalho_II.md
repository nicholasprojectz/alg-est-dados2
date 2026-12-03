# Trabalho II
Índices em memória e compressão

Algoritmos e Estruturas de Dados II | Nicholas e William | 29/11/2026

## 1. Objetivo e base utilizada

O projeto amplia o sistema do Trabalho I com dois índices em memória e compressão sem perdas. Foram mantidos os arquivos fornecidos, o formato dos registros e as operações de consulta, inclusão e remoção. O arquivo de produtos recebe uma árvore B; o arquivo de acessos recebe um índice hash por usuário.

| Arquivo | Registros | Bytes por registro | Tamanho total |
| --- | --- | --- | --- |
| produtos.dat | 66.001 | 113 | 7.458.113 bytes |
| acessos.dat | 1.000.000 | 84 | 84.000.000 bytes |

Produtos estão ordenados por id_produto e acessos por id_acesso. O campo id_usuario pode aparecer em vários acessos e não é a chave de ordenação, atendendo ao requisito do índice hash.

## 2. Árvore B para produtos

Foi implementada uma árvore B em memória. Cada chave é armazenada com o endereço em bytes do produto em produtos.dat. Os pares aparecem tanto nos nós internos quanto nas folhas. A consulta percorre a árvore e lê diretamente o registro encontrado no arquivo.

O limite de cada nó foi definido por uma página de 4.096 bytes. No ambiente de 64 bits, o cabeçalho ocupa 8 bytes, cada par ocupa 16 bytes (incluindo alinhamento) e cada ponteiro ocupa 8 bytes. Para grau mínimo t, o nó comporta 2t - 1 pares e 2t filhos:

8 + (2t - 1) × 16 + 2t × 8 ≤ 4.096. Portanto, t = 85.

| Característica | Valor utilizado |
| --- | --- |
| Grau mínimo / ordem máxima | 85 / 170 filhos |
| Capacidade máxima por nó | 169 chaves e 170 filhos |
| Mínimo por nó não raiz | 84 chaves |
| Tamanho efetivo do nó | 4.072 bytes |
| Árvore construída | 786 nós e 3 níveis |

A macro GRAU_B calcula a capacidade usando sizeof, e uma verificação de compilação impede que o nó ultrapasse a página. Durante a inserção, nós cheios são divididos e o par central sobe para o pai. A raiz pode ter menos chaves que o mínimo dos demais nós.


# 3. Hash para os acessos

A tabela hash indexa id_usuario em acessos.dat. São usados 131.071 baldes e a função h(usuario) = usuario mod 131071, considerando o valor inteiro sem sinal. Cada entrada guarda o usuário, a posição do acesso e o índice da próxima entrada da cadeia.

As colisões são resolvidas por encadeamento separado: usuários que caem no mesmo balde compartilham uma lista. As listas usam posições em um vetor de entradas, evitando uma alocação individual para cada acesso. A busca percorre a cadeia e compara o usuário completo, descartando entradas de outros usuários.

Usuários repetidos mantêm uma entrada para cada acesso. Assim, a consulta devolve todos os registros daquele usuário. O endereço no arquivo é calculado por número do registro × 84. O custo depende do tamanho da cadeia e da leitura dos resultados; não é constante no pior caso.

| Característica | Resultado na base |
| --- | --- |
| Entradas / usuários distintos | 1.000.000 / 170.337 |
| Baldes totais / ocupados | 131.071 / 95.718 |
| Maior cadeia | 529 entradas |
| Memória das entradas e baldes | 12.524.284 bytes |

## 4. Compressão dos produtos

Foi escolhida compressão RLE, aproveitando os espaços de preenchimento nos campos de categoria e marca. Uma sequência de quatro ou mais bytes iguais é representada por três bytes: marcador 0xFF, quantidade e valor. Quantidades acima de 255 são divididas em blocos. O próprio byte 0xFF sempre usa essa representação para não ser confundido com o marcador.

Exemplo: dez espaços consecutivos, que ocupam dez bytes, passam a ocupar FF 0A 20, em hexadecimal: marcador, dez repetições e código do espaço. Os demais bytes são gravados literalmente.

O arquivo produtos.rle contém um cabeçalho de 20 bytes: identificação RLP1, tamanho original de 64 bits e checksum FNV-1a de 64 bits. A descompactação confere o tamanho e o checksum antes de instalar o arquivo recuperado. Esse checksum serve para integridade acidental; não fornece criptografia.

A aplicação opera sobre produtos.dat com registros fixos. A versão compactada é utilizada para armazenamento e recuperação: quando produtos.dat está ausente, o programa o recupera automaticamente de produtos.rle. O arquivo compactado é atualizado pela opção 17 ou pelos experimentos. As consultas não acessam diretamente o conteúdo compactado.


# 5. Método de medição

Os resultados seguintes foram obtidos executando o programa em 29/11/2026, em Linux x86-64, GCC 14.2.0, otimização -O2, ambiente virtualizado com processador identificado como AMD EPYC 9V74. O relógio utilizado foi CLOCK_MONOTONIC. Os dados são medições reais desta execução, preservadas nos CSVs incluídos.

A criação inclui leitura dos arquivos, alocação e preenchimento dos índices. A recriação inclui a liberação do índice anterior. Nas consultas, os arquivos ficam abertos e cada método tem uma execução prévia de conferência. O cache do sistema não foi esvaziado. Portanto, os tempos representam esse ambiente com cache aquecido, não latência física de disco.

Produtos: cinco chaves, com 1.000 repetições por método. A comparação usa o índice parcial do Trabalho I, com uma entrada a cada 100 registros, e a árvore B. O índice parcial fica em memória durante a consulta, como no projeto original. Ambos os métodos incluem a leitura do produto encontrado.

Acessos: cinco usuários, com cinco repetições por método. A comparação é entre varredura completa do arquivo e hash. Ambos leem todos os registros encontrados. A quantidade e uma soma de verificação dos registros são comparadas em cada repetição. A chave -1 representa uma consulta sem resultado.

## 5.1. Criação dos índices em memória

| Índice | Registros | Criação (ms) | Memória (bytes) |
| --- | --- | --- | --- |
| Árvore B | 66.001 | 4,250175 | 3.200.592 |
| Hash | 1.000.000 | 51,909571 | 12.524.284 |

Memória corresponde aos nós ou vetores alocados do índice final, sem metadados do alocador, buffers de arquivo e índices parciais. Durante a recriação, o índice novo é montado antes da liberação do anterior, elevando temporariamente o consumo.

## 5.2. Consultas aos produtos

| id_produto | Resultados | Parcial (ms) | Árvore B (ms) |
| --- | --- | --- | --- |
| 1000978 | 1 | 0,001009 | 0,000211 |
| 12100870 | 1 | 0,001808 | 0,000216 |
| 23300216 | 1 | 0,001146 | 0,000252 |
| 61700012 | 1 | 0,000205 | 0,000224 |
| -1 | 0 | 0,000008 | 0,000018 |

A árvore B reduziu o tempo nas três primeiras consultas. O último produto pertence a um bloco parcial com apenas um registro, aproximando os custos. Para a chave ausente abaixo do primeiro produto, o índice parcial consegue encerrar a busca rapidamente. Ganho de desempenho não é garantido para toda chave.


# 5.3. Consultas aos acessos

| id_usuario | Acessos | Exaustiva (ms) | Hash (ms) |
| --- | --- | --- | --- |
| 520088904 | 18 | 13,204342 | 0,007857 |
| 525086979 | 40 | 13,086017 | 0,020687 |
| 512515752 | 41 | 15,562469 | 0,402878 |
| 536873532 | 11 | 13,592770 | 0,005161 |
| -1 | 0 | 19,845159 | 0,000144 |

O hash evita a leitura do milhão de registros a cada consulta. Depois de encontrar o balde, percorre a cadeia correspondente e lê somente os acessos do usuário. Todas as comparações retornaram a mesma quantidade e soma de verificação dos registros. A variação entre linhas também reflete o número de resultados, as posições dos registros e a oscilação do ambiente compartilhado.

## 5.4. Inclusão, remoção e recriação

As alterações físicas mudam a posição dos registros no arquivo. Para manter os endereços corretos, a implementação reconstrói o índice em memória do arquivo alterado e seu índice parcial. Essa opção de recriação é prevista no enunciado; não foi implementada remoção individual com reequilíbrio da árvore.

Nos experimentos, foram usadas cópias dos dados. Em produtos, foi inserido o ID 0 no início, deslocando os demais registros, e depois removido. Em acessos, foi acrescentado o ID 1000001 ao final, com os demais campos copiados do último acesso, e depois removido fisicamente.

| Índice | Operação | Dados (ms) | Índice em memória (ms) | Parcial (ms) |
| --- | --- | --- | --- | --- |
| B | Inclusão | 12,360018 | 4,584928 | 0,441205 |
| B | Remoção | 16,610660 | 3,984768 | 0,450468 |
| Hash | Inclusão | 0,022793 | 69,068817 | 8,456285 |
| Hash | Remoção | 141,066829 | 54,649426 | 6,558966 |

“Dados” mede somente a inclusão ou remoção no arquivo; as demais colunas medem as reconstruções separadamente. A coluna do índice parcial não inclui gravação do .idx. A aplicação normal também salva esse índice, mas esse custo de persistência não está incluído na tabela. Cada alteração foi medida uma vez.

A inclusão no final de acessos é barata, pois acrescenta um registro. A remoção reescreve o arquivo sem o registro excluído e, por isso, é mais cara. Após remover os registros de teste, as cópias foram comparadas byte a byte com os arquivos originais e ficaram idênticas.


# 6. Compressão e validação

| Métrica | Resultado |
| --- | --- |
| Tamanho original | 7.458.113 bytes |
| Tamanho compactado, incluindo cabeçalho | 2.488.989 bytes |
| Redução | 66,6271% |
| Tempo de compactação | 41,041378 ms |
| Tempo de descompactação | 38,511987 ms |
| Comparação após recuperar | Idêntico, byte a byte |

A redução foi calculada por (1 - tamanho compactado / tamanho original) × 100. A compactação e a descompactação processam o arquivo sequencialmente, sem carregá-lo inteiro em memória. Os tempos acima não incluem a comparação byte a byte, que foi executada separadamente.

## 6.1. Testes executados

A árvore foi validada com 100.000 inserções em ordem aleatória, inserções em ordem inversa, divisão de nós internos e tentativa de chave duplicada. Foram conferidas ordenação, ocupação, profundidade uniforme das folhas e todas as posições dos 66.001 produtos da base.

No hash, todas as 1.000.000 de entradas foram comparadas com o arquivo. Também foram verificadas cadeias sem ciclos ou entradas repetidas, colisões intencionais entre usuários diferentes, múltiplos acessos de um mesmo usuário e remoção que desloca registros.

A compressão foi testada com todos os 256 valores de byte, sequências próximas ao limite de 255 repetições, arquivo vazio, cabeçalho truncado e checksum alterado. Arquivos inválidos foram rejeitados sem substituir a saída válida existente. O menu e a recuperação automática de produtos.dat também foram exercitados.

A compilação passou com -Wall -Wextra -Wpedantic -Werror. Os testes passaram com AddressSanitizer e UndefinedBehaviorSanitizer. A verificação específica de vazamentos ficou desativada por incompatibilidade do ambiente com LeakSanitizer; não se afirma que ela foi realizada.

## 6.2. Como executar

```sh
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic \
    Trabalho_Algoritmos_II.c -o trabalho
./trabalho
./trabalho --experimentos
```

No Windows, use compilar.bat com GCC disponível no PATH, ou compile para trabalho.exe e execute .\trabalho.exe. A execução foi validada em Linux; Windows não foi testado neste ambiente. Os dados estão incluídos no pacote. O README descreve o menu, os testes e o uso dos CSVs.


# 7. Declaração de uso de IA

Foi utilizado o ChatGPT, da OpenAI, no ambiente Codex, como auxílio técnico na evolução do projeto do Trabalho I. Esse auxílio incluiu análise do material fornecido, geração e adaptação de código, execução de testes e elaboração da documentação.

Versão/modelo: GPT-6, conforme a identificação do ambiente. O identificador específico de build não foi disponibilizado nesta sessão. A mesma ferramenta e versão foram utilizadas nas etapas abaixo.

| Etapa | Finalidade e descrição do pedido |
| --- | --- |
| Análise do projeto | Identificar requisitos, examinar o formato dos arquivos e as operações existentes. |
| Desenvolvimento dos índices | Gerar e integrar árvore B e hash, tratamento de colisões e recriação após alterações. |
| Compressão dos dados | Implementar RLE e a recuperação integral do arquivo de produtos. |
| Testes e medições | Preparar e executar testes, medir os tempos reais e gerar tabelas comparativas. |
| Documentação | Organizar este relatório, explicar os algoritmos e preparar as instruções de execução. |

A base utilizada foi o projeto do Trabalho I fornecido para esta atividade. Esta declaração descreve o uso de IA na evolução aqui apresentada, sem atribuir à IA a autoria da base anterior.

## 8. Referências e materiais

Enunciado do Trabalho II e projeto do Trabalho I fornecidos para esta atividade. O projeto original identifica a dupla Nicholas e William e a base eCommerce behavior data from multi category store. Os dados usados nos experimentos são os arquivos já existentes no ZIP recebido.

NIST. Dictionary of Algorithms and Data Structures. B-tree. Consultado em 29/11/2026. Base conceitual da árvore balanceada com várias chaves por nó.

https://xlinux.nist.gov/dads/HTML/btree.html

NIST. Dictionary of Algorithms and Data Structures. Separate chaining. Consultado em 29/11/2026. Referência para resolução de colisões por listas.

https://xlinux.nist.gov/dads/HTML/separateChaining.html

IME-USP. Estruturas de Dados: Compressão de dados. Consultado em 29/11/2026. Referência conceitual para compressão sem perdas e RLE. A codificação por bytes e escapes deste projeto é uma implementação própria para os arquivos fornecidos.

https://www.ime.usp.br/~pf/estruturas-de-dados/aulas/compress.html

Evidências: tempos_criacao.csv, tempos_consultas.csv, tempos_alteracoes.csv, tempos_compressao.csv, execucao_experimentos.txt e os registros da pasta testes.
