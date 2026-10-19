#include "includes/file.h"

#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TAMANHO_LINHA_ENTRADA 4096

static void liberarItens(MapaVetor* itens) {
    if (itens == NULL) {
        return;
    }

    for (int i = 0; i < itens->tamanho; i++) {
        free(itens->entradas[i].nome);
    }
    liberarMapaVetor(itens);
}

static int parsearInteiro(char** cursor, int* valor) {
    // essa rotina tenta ler um numero inteiro do texto. se o texto estiver baguncado,
    // ela retorna falso e o parser cai na validacao de erro.
    errno = 0;
    char* fim;
    long inteiro = strtol(*cursor, &fim, 10);
    if (*cursor == fim || errno == ERANGE || inteiro < INT_MIN || inteiro > INT_MAX) {
        return 0;
    }

    *cursor = fim;
    *valor = (int)inteiro;
    return 1;
}

static int adicionarItem(MapaVetor* itens, int indice, int peso) {
    char nome[32];
    int comprimento = snprintf(nome, sizeof(nome), "item-%d", indice + 1);
    if (comprimento < 0 || (size_t)comprimento >= sizeof(nome)) {
        return 0;
    }

    char* nome_item = malloc((size_t)comprimento + 1);
    if (nome_item == NULL) {
        return 0;
    }
    memcpy(nome_item, nome, (size_t)comprimento + 1);

    int tamanho_anterior = itens->tamanho;
    adicionarEntradaMapaVetor(itens, nome_item, peso);
    if (itens->tamanho != tamanho_anterior + 1) {
        free(nome_item);
        return 0;
    }
    return 1;
}

StatusArquivo lerMelhorResultadoArquivo(const char* caminho, const char* nome_arquivo,
                                       int* melhores_caixas) {
    if (caminho == NULL || nome_arquivo == NULL || melhores_caixas == NULL) {
        return STATUS_ARQUIVO_FORMATO_INVALIDO;
    }

    FILE* arquivo_entrada = fopen(caminho, "r");
    if (arquivo_entrada == NULL) {
        return STATUS_ARQUIVO_ERRO_ABERTURA;
    }

    char linha[TAMANHO_LINHA_ENTRADA];
    int encontrado = 0;
    StatusArquivo status = STATUS_ARQUIVO_NAO_ENCONTRADO;

    while (fgets(linha, sizeof(linha), arquivo_entrada) != NULL) {
        char* cursor = linha;
        while (*cursor == ' ' || *cursor == '\t' || *cursor == '\r' ||
               *cursor == '\n' || *cursor == '\v' || *cursor == '\f') {
            cursor++;
        }
        if (*cursor == '\0' || *cursor == '#') {
            continue;
        }

        char* primeiro = cursor;
        while (*cursor != '\0' && *cursor != ' ' && *cursor != '\t' &&
               *cursor != '\r' && *cursor != '\n' && *cursor != '\v' &&
               *cursor != '\f') {
            cursor++;
        }
        if (*cursor != '\0') {
            *cursor = '\0';
            cursor++;
        }

        if (strcmp(primeiro, nome_arquivo) != 0) {
            continue;
        }

        while (*cursor == ' ' || *cursor == '\t' || *cursor == '\r' ||
               *cursor == '\n' || *cursor == '\v' || *cursor == '\f') {
            cursor++;
        }
        if (*cursor == '\0') {
            status = STATUS_ARQUIVO_FORMATO_INVALIDO;
            break;
        }

        errno = 0;
        char* fim = NULL;
        long inteiro = strtol(cursor, &fim, 10);
        if (cursor == fim || errno == ERANGE || inteiro < 0 || inteiro > INT_MAX) {
            status = STATUS_ARQUIVO_FORMATO_INVALIDO;
            break;
        }

        *melhores_caixas = (int)inteiro;
        encontrado = 1;
        status = STATUS_ARQUIVO_SUCESSO;
        break;
    }

    if (ferror(arquivo_entrada)) {
        status = STATUS_ARQUIVO_ERRO_ABERTURA;
    }

    if (fclose(arquivo_entrada) != 0 && status == STATUS_ARQUIVO_SUCESSO) {
        status = STATUS_ARQUIVO_ERRO_ABERTURA;
    }

    if (!encontrado && status == STATUS_ARQUIVO_NAO_ENCONTRADO) {
        return STATUS_ARQUIVO_NAO_ENCONTRADO;
    }

    return status;
}

StatusArquivo lerArquivoFalkenauer(const char* caminho, int* capacidade_caixa,
                                   MapaVetor** itens) {
    if (caminho == NULL || capacidade_caixa == NULL || itens == NULL) {
        return STATUS_ARQUIVO_FORMATO_INVALIDO;
    }
    *itens = NULL;

    FILE* arquivo_entrada = fopen(caminho, "r");
    if (arquivo_entrada == NULL) {
        return STATUS_ARQUIVO_ERRO_ABERTURA;
    }

    MapaVetor* itens_lidos = criarMapaVetor();
    if (itens_lidos == NULL) {
        fclose(arquivo_entrada);
        return STATUS_ARQUIVO_ERRO_ALOCACAO;
    }

    char linha[TAMANHO_LINHA_ENTRADA];
    int quantidade_itens = -1;
    int capacidade = 0;
    int valores_lidos = 0;
    int numero_linha = 0;
    StatusArquivo status = STATUS_ARQUIVO_SUCESSO;

    while (fgets(linha, sizeof(linha), arquivo_entrada) != NULL) {
        // cada linha do arquivo e tratada como uma parte do dataset. se a linha
        // for maior que o limite, e sinal de entrada estranha e a leitura cai fora.
        numero_linha++;
        size_t comprimento_linha = strlen(linha);
        if (comprimento_linha > 0 && linha[comprimento_linha - 1] != '\n' &&
            !feof(arquivo_entrada)) {
            int caractere;
            while ((caractere = fgetc(arquivo_entrada)) != '\n' && caractere != EOF) {
            }
            status = STATUS_ARQUIVO_FORMATO_INVALIDO;
            break;
        }

        char* comentario = strstr(linha, "//");
        if (comentario != NULL) {
            *comentario = '\0';
        }

        char* cursor = linha;
        while (*cursor != '\0') {
            while (*cursor == ' ' || *cursor == '\t' || *cursor == '\r' ||
                   *cursor == '\n' || *cursor == '\v' || *cursor == '\f') {
                cursor++;
            }
            if (*cursor == '\0') {
                break;
            }

            int valor;
            if (!parsearInteiro(&cursor, &valor)) {
                status = STATUS_ARQUIVO_FORMATO_INVALIDO;
                break;
            }
            if (*cursor != '\0' && *cursor != ' ' && *cursor != '\t' &&
                *cursor != '\r' && *cursor != '\n' && *cursor != '\v' &&
                *cursor != '\f') {
                status = STATUS_ARQUIVO_FORMATO_INVALIDO;
                break;
            }

            if (quantidade_itens < 0) {
                // primeiro numero e a quantidade total de itens. se vier zero ou menor,
                // e entrada invalidada sem chance.
                if (valor <= 0) {
                    status = STATUS_ARQUIVO_FORMATO_INVALIDO;
                    break;
                }
                quantidade_itens = valor;
            } else if (capacidade == 0) {
                if (valor <= 0) {
                    status = STATUS_ARQUIVO_FORMATO_INVALIDO;
                    break;
                }
                capacidade = valor;
            } else {
                if (valores_lidos >= quantidade_itens || valor <= 0 ||
                    valor > capacidade) {
                    status = STATUS_ARQUIVO_FORMATO_INVALIDO;
                    break;
                }
                if (!adicionarItem(itens_lidos, valores_lidos, valor)) {
                    status = STATUS_ARQUIVO_ERRO_ALOCACAO;
                    break;
                }
                valores_lidos++;
            }
        }
        if (status != STATUS_ARQUIVO_SUCESSO) {
            break;
        }
    }

    if (ferror(arquivo_entrada)) {
        status = STATUS_ARQUIVO_ERRO_ABERTURA;
    }
    if (fclose(arquivo_entrada) != 0 && status == STATUS_ARQUIVO_SUCESSO) {
        status = STATUS_ARQUIVO_ERRO_ABERTURA;
    }
    if (status == STATUS_ARQUIVO_SUCESSO &&
        (quantidade_itens < 0 || capacidade <= 0 || valores_lidos != quantidade_itens)) {
        status = STATUS_ARQUIVO_FORMATO_INVALIDO;
    }

    if (status != STATUS_ARQUIVO_SUCESSO) {
        liberarItens(itens_lidos);
        return status;
    }

    *capacidade_caixa = capacidade;
    *itens = itens_lidos;
    return STATUS_ARQUIVO_SUCESSO;
}

StatusArquivo escreverArquivoEmpacotamento(const char* caminho,
                                          const Empacotamento* empacotamento) {
    if (caminho == NULL || empacotamento == NULL) {
        return STATUS_ARQUIVO_ERRO_ESCRITA;
    }

    FILE* arquivo_saida = fopen(caminho, "w");
    if (arquivo_saida == NULL) {
        return STATUS_ARQUIVO_ERRO_ABERTURA;
    }

    fprintf(arquivo_saida, "Bins utilizados: %d\n", empacotamento->tamanho);
    for (int i = 0; i < empacotamento->tamanho; i++) {
        fprintf(arquivo_saida, "Caixa %d:\n", i + 1);
        for (int j = 0; j < empacotamento->caixas[i]->tamanho; j++) {
            fprintf(arquivo_saida, "  %s (%d)\n",
                    empacotamento->caixas[i]->entradas[j].nome,
                    empacotamento->caixas[i]->entradas[j].valor);
        }
    }

    if (fclose(arquivo_saida) != 0) {
        return STATUS_ARQUIVO_ERRO_ESCRITA;
    }

    return STATUS_ARQUIVO_SUCESSO;
}
