#ifndef ENTRY_H
#define ENTRY_H

typedef struct Entrada {
    char* nome;
    int valor;
} Entrada;

Entrada criarEntrada(char* nome, int valor);

#endif
