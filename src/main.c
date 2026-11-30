#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "includes/binpacking.h"
#include "includes/file.h"

static void liberarItens(MapaVetor* itens) {
    if (itens == NULL) {
        return;
    }

    for (int i = 0; i < itens->tamanho; i++) {
        free(itens->entradas[i].nome);
    }
    liberarMapaVetor(itens);
}

static const char* obterNomeArquivoBase(const char* caminho) {
    if (caminho == NULL) {
        return NULL;
    }

    const char* separador = strrchr(caminho, '/');
    if (separador == NULL) {
        return caminho;
    }
    return separador + 1;
}

int main(int argc, char** argv) {
    if (argc < 2 || argc > 4) {
        fprintf(stderr,
                "Uso: %s <arquivo-de-entrada> [arquivo-de-melhores-resultados] [solucao]\n",
                argv[0]);
        return EXIT_FAILURE;
    }

    int solucao = 0;
    if (argc == 4 && argv[3][0] != '\0') {
        if (strcmp(argv[3], "0") == 0) {
            solucao = 0;
        } else if (strcmp(argv[3], "1") == 0) {
            solucao = 1;
        } else if (strcmp(argv[3], "2") == 0) {
            solucao = 2;
        } else {
            fprintf(stderr, "Erro: solucao deve ser 0 (FFD), 1 (Branch-and-Bound) ou 2 (Algoritmo Genetico).\n");
            return EXIT_FAILURE;
        }
    }

    int capacidade_caixa;
    MapaVetor* itens = NULL;
    StatusArquivo status_arquivo = lerArquivoFalkenauer(argv[1], &capacidade_caixa, &itens);
    if (status_arquivo != STATUS_ARQUIVO_SUCESSO) {
        if (status_arquivo == STATUS_ARQUIVO_ERRO_ABERTURA) {
            fprintf(stderr, "Erro: nao foi possivel abrir ou ler '%s'.\n",
                    argv[1]);
        } else if (status_arquivo == STATUS_ARQUIVO_FORMATO_INVALIDO) {
            fprintf(stderr,
                    "Erro: arquivo deve conter quantidade, capacidade e exatamente essa quantidade de pesos positivos (com comentarios // opcionais).\n");
        } else {
            fprintf(stderr, "Erro: nao foi possivel alocar os dados do arquivo.\n");
        }
        return EXIT_FAILURE;
    }

    struct timespec tempo_inicial;
    timespec_get(&tempo_inicial, TIME_UTC);

    Empacotamento* empacotamento = NULL;
    StatusEmpacotamento status_empacotamento;
    if (solucao == 0) {
        status_empacotamento =
            primeiroAjusteDecrescente(itens, capacidade_caixa, &empacotamento);
    } else if (solucao == 1) {
        status_empacotamento =
            branchAndBound(itens, capacidade_caixa, &empacotamento);
    } else {
        status_empacotamento =
            algoritmoGenetico(itens, capacidade_caixa, &empacotamento);
    }
    if (status_empacotamento != EMPACOTAMENTO_SUCESSO) {
        if (status_empacotamento == EMPACOTAMENTO_ENTRADA_INVALIDA) {
            fprintf(stderr,
                    "Erro: arquivo contem capacidade ou pesos invalidos.\n");
        } else {
            fprintf(stderr,
                    "Erro: nao foi possivel alocar memoria para o empacotamento.\n");
        }
        liberarItens(itens);
        return EXIT_FAILURE;
    }

    status_arquivo = escreverArquivoEmpacotamento(NOME_ARQUIVO_SAIDA, empacotamento);
    if (status_arquivo != STATUS_ARQUIVO_SUCESSO) {
        fprintf(stderr, "Erro: nao foi possivel escrever '%s'.\n", NOME_ARQUIVO_SAIDA);
        liberarEmpacotamento(empacotamento);
        liberarItens(itens);
        return EXIT_FAILURE;
    }

    struct timespec tempo_final;
    timespec_get(&tempo_final, TIME_UTC);
    long long tempo_decorrido_ns =
        ((long long)tempo_final.tv_sec - (long long)tempo_inicial.tv_sec) *
            1000000000LL +
        ((long long)tempo_final.tv_nsec - (long long)tempo_inicial.tv_nsec);

    printf("Algoritmo utilizado: %s\n",
           solucao == 0 ? "First Fit Decreasing" :
           solucao == 1 ? "Branch-and-Bound" : "Algoritmo Genetico");
    printf("Empacotamento concluido: %d bins. Resultado salvo em %s\n",
           empacotamento->tamanho, NOME_ARQUIVO_SAIDA);
    printf("Tempo de execucao: %lld ns\n", tempo_decorrido_ns);

    if (argc >= 3) {
        const char* nome_arquivo_entrada = obterNomeArquivoBase(argv[1]);
        int melhores_caixas = -1;
        status_arquivo = lerMelhorResultadoArquivo(argv[2], nome_arquivo_entrada, &melhores_caixas);
        if (status_arquivo == STATUS_ARQUIVO_SUCESSO) {
            printf("Melhor resultado registrado para %s: %d bins\n",
                   nome_arquivo_entrada, melhores_caixas);
            printf("Diferenca em relacao ao melhor resultado: %d bins (%d - %d)\n",
                   empacotamento->tamanho - melhores_caixas, empacotamento->tamanho,
                   melhores_caixas);
        } else if (status_arquivo == STATUS_ARQUIVO_NAO_ENCONTRADO) {
            printf("Nenhum melhor resultado encontrado para %s no arquivo %s.\n",
                   nome_arquivo_entrada, argv[2]);
        } else if (status_arquivo == STATUS_ARQUIVO_ERRO_ABERTURA) {
            fprintf(stderr, "Erro: nao foi possivel abrir ou ler '%s'.\n",
                    argv[2]);
            liberarEmpacotamento(empacotamento);
            liberarItens(itens);
            return EXIT_FAILURE;
        } else {
            fprintf(stderr,
                    "Erro: arquivo de melhores resultados '%s' esta em formato invalido.\n",
                    argv[2]);
            liberarEmpacotamento(empacotamento);
            liberarItens(itens);
            return EXIT_FAILURE;
        }
    }

    liberarEmpacotamento(empacotamento);
    liberarItens(itens);
    return EXIT_SUCCESS;
}
