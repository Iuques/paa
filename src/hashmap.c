#include "includes/hashmap.h"
#include <stdlib.h>
#include <string.h>

// mapa hash e um conjunto de baldes. cada balde guarda itens com valor
// parecido no hash, isso ajuda a achar rapido sem varrer tudo.
MapaHash* criarMapaHash(void) {
    MapaHash* mapa = malloc(sizeof(MapaHash));
    if (mapa == NULL) {
        return NULL;
    }

    mapa->capacidade = 10;
    mapa->tamanho = 0;
    mapa->baldes = calloc((size_t)mapa->capacidade, sizeof(MapaVetor*));

    if (mapa->baldes == NULL) {
        free(mapa);
        return NULL;
    }

    for (int i = 0; i < mapa->capacidade; i++) {
        mapa->baldes[i] = criarMapaVetor();
    }

    return mapa;
}

int calcularHash(char* chave) {
    if (chave == NULL || chave[0] == '\0') {
        return -1;
    }

    unsigned long valor_hash = 5381;
    for (const unsigned char* ponteiro = (const unsigned char*)chave;
         *ponteiro != '\0'; ponteiro++) {
        valor_hash = ((valor_hash << 5) + valor_hash) + *ponteiro;
    }

    return (int)(valor_hash & 0x7fffffffUL);
}

void adicionarEntradaMapaHash(MapaHash* mapa, char* nome, int valor) {
    if (mapa == NULL || nome == NULL) {
        return;
    }

    // quando o mapa ja ta quase cheio, ele expande pra nao perder perfomance
    // e para evitar que a busca comece a andar igual tartaruga.
    if ((double)mapa->tamanho >= mapa->capacidade * 0.7) {
        duplicarCapacidadeMapaHash(mapa);
    }

    MapaVetor* vetor = mapa->baldes[calcularHash(nome) % mapa->capacidade];
    if (vetor == NULL) {
        return;
    }

    Entrada* existente = buscarEntradaMapaVetor(vetor, nome);
    if (existente != NULL) {
        existente->valor = valor;
        return;
    }

    adicionarEntradaMapaVetor(vetor, nome, valor);
    mapa->tamanho++;
}

void duplicarCapacidadeMapaHash(MapaHash* mapa) {
    if (mapa == NULL) {
        return;
    }

    // a ideia aqui e mover tudo para nova lista de baldes. e um passo chato,
    // mas sem isso o mapa vira um caos quando cresce bastante.

    int capacidade_antiga = mapa->capacidade;
    int nova_capacidade = mapa->capacidade > 0 ? mapa->capacidade * 2 : 10;
    MapaVetor** novos_baldes = calloc((size_t)nova_capacidade, sizeof(MapaVetor*));

    if (novos_baldes == NULL) {
        return;
    }

    for (int i = 0; i < nova_capacidade; i++) {
        novos_baldes[i] = criarMapaVetor();
    }

    for (int i = 0; i < capacidade_antiga; i++) {
        MapaVetor* vetor_antigo = mapa->baldes[i];
        if (vetor_antigo == NULL) {
            continue;
        }

        for (int j = 0; j < vetor_antigo->tamanho; j++) {
            Entrada entrada = vetor_antigo->entradas[j];
            MapaVetor* novo_vetor = novos_baldes[calcularHash(entrada.nome) % nova_capacidade];
            adicionarEntradaMapaVetor(novo_vetor, entrada.nome, entrada.valor);
        }

        free(vetor_antigo->entradas);
        free(vetor_antigo);
    }

    free(mapa->baldes);
    mapa->baldes = novos_baldes;
    mapa->capacidade = nova_capacidade;
}

Entrada* buscarEntradaMapaHash(MapaHash* mapa, char* nome) {
    if (mapa == NULL || nome == NULL || mapa->capacidade <= 0) {
        return NULL;
    }

    MapaVetor* balde = mapa->baldes[calcularHash(nome) % mapa->capacidade];
    if (balde == NULL) {
        return NULL;
    }

    return buscarEntradaMapaVetor(balde, nome);
}

void removerEntradaMapaHash(MapaHash* mapa, char* nome) {
    if (mapa == NULL || nome == NULL || mapa->capacidade <= 0) {
        return;
    }

    MapaVetor* balde = mapa->baldes[calcularHash(nome) % mapa->capacidade];
    if (balde == NULL) {
        return;
    }

    Entrada* encontrado = buscarEntradaMapaVetor(balde, nome);
    if (encontrado == NULL) {
        return;
    }

    removerEntradaMapaVetor(balde, nome);
    if (mapa->tamanho > 0) {
        mapa->tamanho--;
    }
}
