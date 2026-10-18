## Build and run

```sh
make
./bin/paa caminho/para/instancia.txt
./bin/paa caminho/para/instancia.txt caminho/para/melhores-resultados.txt
```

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

`make test` para testes unitários.
