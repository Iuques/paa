## Build and run

```sh
make
./bin/paa caminho/para/instancia.txt
./bin/paa caminho/para/instancia.txt solutions.txt
./bin/paa caminho/para/instancia.txt solutions.txt 1
./bin/paa caminho/para/instancia.txt solutions.txt 2
```

As instâncias estão disponíveis na pasta "Falkenauer", separadas entre uniformes e triplets.
O terceiro argumento seleciona o algoritmo: `0` (ou vazio) usa FFD, `1` usa
Branch-and-Bound e `2` usa Algoritmo Genético. Quando omitido, o padrão é FFD.
Também é possível executar com `make run INPUT=caminho/para/instancia.txt`.

Quando um arquivo de melhor resultado é informado no segundo argumento, o programa
compara a solução encontrada com o melhor valor registrado para a mesma instância
e imprime a diferença em bin packs.

```text
4 // quantidade de itens
10 // capacidade dos bins
6 // pesos dos itens
5
5
4
```
