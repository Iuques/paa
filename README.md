# Bin Packing Problem

This project implements the First-Fit Decreasing (FFD) constructive heuristic
for the one-dimensional Bin Packing Problem, using the project's `Entry` and
`VectorMap` structures.

## Build and run

```sh
make
./bin/paa caminho/para/instancia.txt
```

Também é possível executar com `make run INPUT=caminho/para/instancia.txt`.

The input follows the Falkenauer format: the first integer is the number of
items, the second integer is the common bin capacity, and the remaining
integers are the item weights. `//` starts an optional comment through the
end of its line:

```text
4 // quantidade de itens
10 // capacidade dos bins
6 // pesos dos itens
5
5
4
```

FFD sorts items by non-increasing weight, then assigns each item to the first
bin with enough remaining capacity, opening a new bin when necessary. The
number of bins is determined dynamically by the algorithm. The program prints
the number of bins used on the console and writes the detailed assignment to
`output.txt` in the current working directory. The input file must contain
exactly the declared number of positive weights, and no weight may exceed the
bin capacity.

The algorithm uses `O(n log n)` time to sort `n` items, followed by a linear
scan over the bins for each item (`O(nB)` for `B` bins; `O(n^2)` in the worst
case), and `O(n)` auxiliary space. FFD has the approximation guarantee
`FFD(I) <= (11/9) OPT(I) + 1`.

Run the tests with `make test`.
