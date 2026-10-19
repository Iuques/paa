#include "includes/hashmap.h"
#include <stdbool.h>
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
    bool mapa_invalido = mapa == NULL || nome == NULL;
    if (mapa_invalido) {
        return;
    }

    // quando o mapa ja ta quase cheio, ele expande pra nao perder perfomance
    // e para evitar que a busca comece a andar igual tartaruga.
    bool precisa_expandir = (double)mapa->tamanho >= mapa->capacidade * 0.7;
    if (precisa_expandir) {
        duplicarCapacidadeMapaHash(mapa);
    }

    MapaVetor* vetor = mapa->baldes[calcularHash(nome) % mapa->capacidade];
    bool vetor_invalido = vetor == NULL;
    if (vetor_invalido) {
        return;
    }

    Entrada* existente = buscarEntradaMapaVetor(vetor, nome);
    bool entrada_existente = existente != NULL;
    if (entrada_existente) {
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
    int nova_capacidade;
    if (mapa->capacidade > 0) {
        nova_capacidade = mapa->capacidade * 2;
    } else {
        nova_capacidade = 10;
    }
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
    bool mapa_invalido = mapa == NULL || nome == NULL || mapa->capacidade <= 0;
    if (mapa_invalido) {
        return NULL;
    }

    MapaVetor* balde = mapa->baldes[calcularHash(nome) % mapa->capacidade];
    bool balde_invalido = balde == NULL;
    if (balde_invalido) {
        return NULL;
    }

    return buscarEntradaMapaVetor(balde, nome);
}

void removerEntradaMapaHash(MapaHash* mapa, char* nome) {
    bool mapa_invalido = mapa == NULL || nome == NULL || mapa->capacidade <= 0;
    if (mapa_invalido) {
        return;
    }

    MapaVetor* balde = mapa->baldes[calcularHash(nome) % mapa->capacidade];
    bool balde_invalido = balde == NULL;
    if (balde_invalido) {
        return;
    }

    Entrada* encontrado = buscarEntradaMapaVetor(balde, nome);
    bool entrada_nao_encontrada = encontrado == NULL;
    if (entrada_nao_encontrada) {
        return;
    }

    removerEntradaMapaVetor(balde, nome);
    bool tem_itens = mapa->tamanho > 0;
    if (tem_itens) {
        mapa->tamanho--;
    }
}
