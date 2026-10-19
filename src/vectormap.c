#include "includes/vectormap.h"
#include <stdbool.h>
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
    bool mapa_invalido = mapa == NULL || nome == NULL;
    if (mapa_invalido) {
        return;
    }

    // quando o vetor chega no limite, a gente dobra a capacidade e segue em frente.
    // sem esse passo, a proxima insercao ia estourar o array.
    bool vetor_cheio = mapa->tamanho == mapa->capacidade;
    if (vetor_cheio) {
        duplicarCapacidadeMapaVetor(mapa);
        bool ainda_cheio = mapa->tamanho == mapa->capacidade;
        if (ainda_cheio) {
            return;
        }
    }

    mapa->entradas[mapa->tamanho] = criarEntrada(nome, valor);
    mapa->tamanho++;
}

void duplicarCapacidadeMapaVetor(MapaVetor* mapa) {
    bool mapa_invalido = mapa == NULL;
    if (mapa_invalido) {
        return;
    }

    int nova_capacidade;
    if (mapa->capacidade > 0) {
        nova_capacidade = mapa->capacidade * 2;
    } else {
        nova_capacidade = 10;
    }
    Entrada* novas_entradas = realloc(mapa->entradas,
                                     (size_t)nova_capacidade * sizeof(Entrada));

    bool realloc_falhou = novas_entradas == NULL;
    if (realloc_falhou) {
        return;
    }

    mapa->entradas = novas_entradas;
    mapa->capacidade = nova_capacidade;
}

Entrada* buscarEntradaMapaVetor(MapaVetor* mapa, char* nome) {
    bool mapa_invalido = mapa == NULL || nome == NULL;
    if (mapa_invalido) {
        return NULL;
    }

    for (int i = 0; i < mapa->tamanho; i++) {
        bool nome_igual = strcmp(mapa->entradas[i].nome, nome) == 0;
        if (nome_igual) {
            return &mapa->entradas[i];
        }
    }

    return NULL;
}

void removerEntradaMapaVetor(MapaVetor* mapa, char* nome) {
    bool mapa_invalido = mapa == NULL || nome == NULL;
    if (mapa_invalido) {
        return;
    }

    for (int i = 0; i < mapa->tamanho; i++) {
        bool nome_igual = strcmp(mapa->entradas[i].nome, nome) == 0;
        if (nome_igual) {
            for (int j = i; j < mapa->tamanho - 1; j++) {
                mapa->entradas[j] = mapa->entradas[j + 1];
            }
            mapa->tamanho--;
            return;
        }
    }
}
