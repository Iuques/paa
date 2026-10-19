#include "includes/entry.h"

// essa funcao cria a entrada basica do item. nome e valor ficam juntos
// para facilitar a busca e a ordenacao depois.
Entrada criarEntrada(char* nome, int valor) {
    return (Entrada){.nome = nome, .valor = valor};
}
