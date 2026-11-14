#include <assert.h>
#include <stdio.h>

#include "binpacking.h"

int main(void) {
    MapaVetor* itens = criarMapaVetor();
    assert(itens != NULL);
    adicionarEntradaMapaVetor(itens, "a", 6);
    adicionarEntradaMapaVetor(itens, "b", 5);
    adicionarEntradaMapaVetor(itens, "c", 5);
    adicionarEntradaMapaVetor(itens, "d", 4);
    adicionarEntradaMapaVetor(itens, "e", 4);
    adicionarEntradaMapaVetor(itens, "f", 3);
    adicionarEntradaMapaVetor(itens, "g", 3);

    Empacotamento* empacotamento = NULL;
    StatusEmpacotamento status = primeiroAjusteDecrescente(itens, 10, &empacotamento);
    assert(status == EMPACOTAMENTO_SUCESSO);
    assert(empacotamento != NULL);
    assert(empacotamento->tamanho == 3);
    assert(empacotamento->capacidade_caixa == 10);

    int itens_empacotados = 0;
    for (int i = 0; i < empacotamento->tamanho; i++) {
        int carga_calculada = 0;
        for (int j = 0; j < empacotamento->caixas[i]->tamanho; j++) {
            carga_calculada += empacotamento->caixas[i]->entradas[j].valor;
            itens_empacotados++;
        }
        assert(carga_calculada == empacotamento->cargas[i]);
        assert(carga_calculada <= empacotamento->capacidade_caixa);
    }
    assert(itens_empacotados == itens->tamanho);
    liberarEmpacotamento(empacotamento);

    MapaVetor* itens_branch_and_bound = criarMapaVetor();
    assert(itens_branch_and_bound != NULL);
    adicionarEntradaMapaVetor(itens_branch_and_bound, "a", 2);
    adicionarEntradaMapaVetor(itens_branch_and_bound, "b", 2);
    adicionarEntradaMapaVetor(itens_branch_and_bound, "c", 2);
    adicionarEntradaMapaVetor(itens_branch_and_bound, "d", 3);
    adicionarEntradaMapaVetor(itens_branch_and_bound, "e", 5);
    adicionarEntradaMapaVetor(itens_branch_and_bound, "f", 6);
    status = branchAndBound(itens_branch_and_bound, 10, &empacotamento);
    assert(status == EMPACOTAMENTO_SUCESSO);
    assert(empacotamento != NULL);
    assert(empacotamento->tamanho == 2);
    liberarEmpacotamento(empacotamento);
    liberarMapaVetor(itens_branch_and_bound);

    status = primeiroAjusteDecrescente(itens, 0, &empacotamento);
    assert(status == EMPACOTAMENTO_ENTRADA_INVALIDA);
    assert(empacotamento == NULL);

    MapaVetor* itens_invalidos = criarMapaVetor();
    assert(itens_invalidos != NULL);
    adicionarEntradaMapaVetor(itens_invalidos, "too-heavy", 11);
    status = primeiroAjusteDecrescente(itens_invalidos, 10, &empacotamento);
    assert(status == EMPACOTAMENTO_ENTRADA_INVALIDA);
    assert(empacotamento == NULL);
    status = branchAndBound(itens_invalidos, 10, &empacotamento);
    assert(status == EMPACOTAMENTO_ENTRADA_INVALIDA);
    assert(empacotamento == NULL);

    liberarMapaVetor(itens_invalidos);
    liberarMapaVetor(itens);
    printf("binpacking tests: ok\n");
    return 0;
}
