#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "file.h"

#define TEST_INPUT "tests/bin/falkenauer_input.txt"
#define TEST_OUTPUT "tests/bin/falkenauer_output.txt"

static void liberarItens(MapaVetor* itens) {
    if (itens == NULL) {
        return;
    }
    for (int i = 0; i < itens->tamanho; i++) {
        free(itens->entradas[i].nome);
    }
    liberarMapaVetor(itens);
}

int main(void) {
    FILE* entrada = fopen(TEST_INPUT, "w");
    assert(entrada != NULL);
    fputs("4 // item count\n"
          "10 // bin capacity\n"
          "6 // item weights\n"
          "5\n"
          "5\n"
          "4\n", entrada);
    assert(fclose(entrada) == 0);

    int capacidade_caixa = 0;
    MapaVetor* itens = NULL;
    assert(lerArquivoFalkenauer(TEST_INPUT, &capacidade_caixa, &itens) ==
           STATUS_ARQUIVO_SUCESSO);
    assert(capacidade_caixa == 10);
    assert(itens != NULL);
    assert(itens->tamanho == 4);
    assert(strcmp(itens->entradas[0].nome, "item-1") == 0);
    assert(itens->entradas[3].valor == 4);

    Empacotamento* empacotamento = NULL;
    assert(primeiroAjusteDecrescente(itens, capacidade_caixa, &empacotamento) ==
           EMPACOTAMENTO_SUCESSO);
    assert(empacotamento->tamanho == 2);
    assert(escreverArquivoEmpacotamento(TEST_OUTPUT, empacotamento) == STATUS_ARQUIVO_SUCESSO);

    FILE* saida = fopen(TEST_OUTPUT, "r");
    assert(saida != NULL);
    char resultado[256];
    size_t bytes_lidos = fread(resultado, 1, sizeof(resultado) - 1, saida);
    resultado[bytes_lidos] = '\0';
    assert(fclose(saida) == 0);
    assert(strstr(resultado, "Bins utilizados: 2") != NULL);
    assert(strstr(resultado, "item-1 (6)") != NULL);

    const char* melhores_resultados = "tests/bin/best_results.txt";
    FILE* melhores = fopen(melhores_resultados, "w");
    assert(melhores != NULL);
    fputs("example.txt\t2\n"
          "falkenauer_input.txt\t1\n",
          melhores);
    assert(fclose(melhores) == 0);
    int melhores_caixas = -1;
    assert(lerMelhorResultadoArquivo(melhores_resultados, "falkenauer_input.txt",
                                   &melhores_caixas) == STATUS_ARQUIVO_SUCESSO);
    assert(melhores_caixas == 1);
    assert(lerMelhorResultadoArquivo(melhores_resultados, "missing.txt",
                                   &melhores_caixas) == STATUS_ARQUIVO_NAO_ENCONTRADO);
    assert(remove(melhores_resultados) == 0);

    liberarEmpacotamento(empacotamento);
    liberarItens(itens);

    entrada = fopen(TEST_INPUT, "w");
    assert(entrada != NULL);
    fputs("2\n10\n6\n", entrada);
    assert(fclose(entrada) == 0);
    assert(lerArquivoFalkenauer(TEST_INPUT, &capacidade_caixa, &itens) ==
           STATUS_ARQUIVO_FORMATO_INVALIDO);
    assert(itens == NULL);

    assert(remove(TEST_INPUT) == 0);
    assert(remove(TEST_OUTPUT) == 0);
    printf("file tests: ok\n");
    return 0;
}
