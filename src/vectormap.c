#include "includes/vectormap.h"
#include <stdlib.h>
#include <string.h>

// esse mapa e simples: guarda entradas em vetor e cresce quando necessario.
// nao e o mais elegante, mas funciona bem para experimentos e testes.
MapaVetor* criarMapaVetor(void) {
    MapaVetor* mapa = malloc(sizeof(MapaVetor));
    if (mapa == NULL) {
        return NULL;
    }

    mapa->capacidade = 10;
    mapa->tamanho = 0;
    mapa->entradas = malloc((size_t)mapa->capacidade * sizeof(Entrada));

    if (mapa->entradas == NULL) {
        free(mapa);
        return NULL;
    }

    return mapa;
}

void liberarMapaVetor(MapaVetor* mapa) {
    if (mapa == NULL) {
        return;
    }

    free(mapa->entradas);
    free(mapa);
}

void adicionarEntradaMapaVetor(MapaVetor* mapa, char* nome, int valor) {
    if (mapa == NULL || nome == NULL) {
        return;
    }

    // quando o vetor chega no limite, a gente dobra a capacidade e segue em frente.
    // sem esse passo, a proxima insercao ia estourar o array.
    if (mapa->tamanho == mapa->capacidade) {
        duplicarCapacidadeMapaVetor(mapa);
        if (mapa->tamanho == mapa->capacidade) {
            return;
        }
    }

    mapa->entradas[mapa->tamanho] = criarEntrada(nome, valor);
    mapa->tamanho++;
}

void duplicarCapacidadeMapaVetor(MapaVetor* mapa) {
    if (mapa == NULL) {
        return;
    }

    int nova_capacidade = mapa->capacidade > 0 ? mapa->capacidade * 2 : 10;
    Entrada* novas_entradas = realloc(mapa->entradas,
                                     (size_t)nova_capacidade * sizeof(Entrada));

    if (novas_entradas == NULL) {
        return;
    }

    mapa->entradas = novas_entradas;
    mapa->capacidade = nova_capacidade;
}

Entrada* buscarEntradaMapaVetor(MapaVetor* mapa, char* nome) {
    if (mapa == NULL || nome == NULL) {
        return NULL;
    }

    for (int i = 0; i < mapa->tamanho; i++) {
        if (strcmp(mapa->entradas[i].nome, nome) == 0) {
            return &mapa->entradas[i];
        }
    }

    return NULL;
}

void removerEntradaMapaVetor(MapaVetor* mapa, char* nome) {
    if (mapa == NULL || nome == NULL) {
        return;
    }

    for (int i = 0; i < mapa->tamanho; i++) {
        if (strcmp(mapa->entradas[i].nome, nome) == 0) {
            for (int j = i; j < mapa->tamanho - 1; j++) {
                mapa->entradas[j] = mapa->entradas[j + 1];
            }
            mapa->tamanho--;
            return;
        }
    }
}
