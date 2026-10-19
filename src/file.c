#include "includes/file.h"

#include <errno.h>
#include <limits.h>
#include <stdbool.h>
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
    bool valor_invalido = *cursor == fim || errno == ERANGE ||
                          inteiro < INT_MIN || inteiro > INT_MAX;
    if (valor_invalido) {
        return 0;
    }

    *cursor = fim;
    *valor = (int)inteiro;
    return 1;
}

static int adicionarItem(MapaVetor* itens, int indice, int peso) {
    char nome[32];
    int comprimento = snprintf(nome, sizeof(nome), "item-%d", indice + 1);
    bool nome_invalido = comprimento < 0 || (size_t)comprimento >= sizeof(nome);
    if (nome_invalido) {
        return 0;
    }

    char* nome_item = malloc((size_t)comprimento + 1);
    if (nome_item == NULL) {
        return 0;
    }
    memcpy(nome_item, nome, (size_t)comprimento + 1);

    int tamanho_anterior = itens->tamanho;
    adicionarEntradaMapaVetor(itens, nome_item, peso);
    bool insercao_falhou = itens->tamanho != tamanho_anterior + 1;
    if (insercao_falhou) {
        free(nome_item);
        return 0;
    }
    return 1;
}

StatusArquivo lerMelhorResultadoArquivo(const char* caminho, const char* nome_arquivo,
                                       int* melhores_caixas) {
    bool parametros_invalidos = caminho == NULL || nome_arquivo == NULL || melhores_caixas == NULL;
    if (parametros_invalidos) {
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
        bool linha_vazia_ou_comentario = *cursor == '\0' || *cursor == '#';
        if (linha_vazia_ou_comentario) {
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

        bool nome_nao_igual = strcmp(primeiro, nome_arquivo) != 0;
        if (nome_nao_igual) {
            continue;
        }

        while (*cursor == ' ' || *cursor == '\t' || *cursor == '\r' ||
               *cursor == '\n' || *cursor == '\v' || *cursor == '\f') {
            cursor++;
        }
        bool valor_faltando = *cursor == '\0';
        if (valor_faltando) {
            status = STATUS_ARQUIVO_FORMATO_INVALIDO;
            break;
        }

        errno = 0;
        char* fim = NULL;
        long inteiro = strtol(cursor, &fim, 10);
        bool inteiro_invalido = cursor == fim || errno == ERANGE ||
                                inteiro < 0 || inteiro > INT_MAX;
        if (inteiro_invalido) {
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

    bool fechou_invalido = fclose(arquivo_entrada) != 0 && status == STATUS_ARQUIVO_SUCESSO;
    if (fechou_invalido) {
        status = STATUS_ARQUIVO_ERRO_ABERTURA;
    }

    bool nao_encontrado = !encontrado && status == STATUS_ARQUIVO_NAO_ENCONTRADO;
    if (nao_encontrado) {
        return STATUS_ARQUIVO_NAO_ENCONTRADO;
    }

    return status;
}

StatusArquivo lerArquivoFalkenauer(const char* caminho, int* capacidade_caixa,
                                   MapaVetor** itens) {
    bool parametros_invalidos = caminho == NULL || capacidade_caixa == NULL || itens == NULL;
    if (parametros_invalidos) {
        return STATUS_ARQUIVO_FORMATO_INVALIDO;
    }
    *itens = NULL;

    FILE* arquivo_entrada = fopen(caminho, "r");
    if (arquivo_entrada == NULL) {
        return STATUS_ARQUIVO_ERRO_ABERTURA;
    }

    MapaVetor* itens_lidos = criarMapaVetor();
    bool falha_alocacao = itens_lidos == NULL;
    if (falha_alocacao) {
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
        bool linha_longa = comprimento_linha > 0 && linha[comprimento_linha - 1] != '\n' &&
                           !feof(arquivo_entrada);
        if (linha_longa) {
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
            bool inteiro_invalido = !parsearInteiro(&cursor, &valor);
            if (inteiro_invalido) {
                status = STATUS_ARQUIVO_FORMATO_INVALIDO;
                break;
            }
            bool separador_invalido = *cursor != '\0' && *cursor != ' ' && *cursor != '\t' &&
                                      *cursor != '\r' && *cursor != '\n' && *cursor != '\v' &&
                                      *cursor != '\f';
            if (separador_invalido) {
                status = STATUS_ARQUIVO_FORMATO_INVALIDO;
                break;
            }

            if (quantidade_itens < 0) {
                // primeiro numero e a quantidade total de itens. se vier zero ou menor,
                // e entrada invalidada sem chance.
                bool quantidade_invalida = valor <= 0;
                if (quantidade_invalida) {
                    status = STATUS_ARQUIVO_FORMATO_INVALIDO;
                    break;
                }
                quantidade_itens = valor;
            } else if (capacidade == 0) {
                bool capacidade_invalida = valor <= 0;
                if (capacidade_invalida) {
                    status = STATUS_ARQUIVO_FORMATO_INVALIDO;
                    break;
                }
                capacidade = valor;
            } else {
                bool valor_invalido = valores_lidos >= quantidade_itens || valor <= 0 ||
                                      valor > capacidade;
                if (valor_invalido) {
                    status = STATUS_ARQUIVO_FORMATO_INVALIDO;
                    break;
                }
                bool falha_item = !adicionarItem(itens_lidos, valores_lidos, valor);
                if (falha_item) {
                    status = STATUS_ARQUIVO_ERRO_ALOCACAO;
                    break;
                }
                valores_lidos++;
            }
        }
        bool leitura_invalida = status != STATUS_ARQUIVO_SUCESSO;
        if (leitura_invalida) {
            break;
        }
    }

    if (ferror(arquivo_entrada)) {
        status = STATUS_ARQUIVO_ERRO_ABERTURA;
    }
    bool fechamento_invalido = fclose(arquivo_entrada) != 0 && status == STATUS_ARQUIVO_SUCESSO;
    if (fechamento_invalido) {
        status = STATUS_ARQUIVO_ERRO_ABERTURA;
    }
    bool formato_invalido_final = status == STATUS_ARQUIVO_SUCESSO &&
                                  (quantidade_itens < 0 || capacidade <= 0 || valores_lidos != quantidade_itens);
    if (formato_invalido_final) {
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
    bool parametros_invalidos = caminho == NULL || empacotamento == NULL;
    if (parametros_invalidos) {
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
