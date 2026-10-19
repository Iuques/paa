#ifndef FILE_H
#define FILE_H

#include "binpacking.h"

#define NOME_ARQUIVO_SAIDA "output.txt"

typedef enum StatusArquivo {
    STATUS_ARQUIVO_SUCESSO,
    STATUS_ARQUIVO_ERRO_ABERTURA,
    STATUS_ARQUIVO_FORMATO_INVALIDO,
    STATUS_ARQUIVO_ERRO_ALOCACAO,
    STATUS_ARQUIVO_ERRO_ESCRITA,
    STATUS_ARQUIVO_NAO_ENCONTRADO
} StatusArquivo;

StatusArquivo lerArquivoFalkenauer(const char* caminho, int* capacidade_caixa,
                                   MapaVetor** itens);

StatusArquivo lerMelhorResultadoArquivo(const char* caminho,
                                       const char* nome_arquivo,
                                       int* melhores_caixas);

StatusArquivo escreverArquivoEmpacotamento(const char* caminho,
                                          const Empacotamento* empacotamento);

#endif
