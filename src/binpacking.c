#include "includes/binpacking.h"

#include <stdbool.h>
#include <stdlib.h>
#include <time.h>

typedef struct EntradaOrdenavel {
    Entrada entrada;
    int indice_original;
} EntradaOrdenavel;

typedef struct EstadoBranchAndBound {
    EntradaOrdenavel* itens;
    int quantidade_itens;
    int capacidade_caixa;
    int* cargas;
    int* alocacao_atual;
    int* melhor_alocacao;
    int melhor_tamanho;
} EstadoBranchAndBound;

typedef struct EstadoTriplet {
    EntradaOrdenavel* itens;
    int quantidade_itens;
    int capacidade_caixa;
    bool* utilizados;
    int* alocacao;
    int quantidade_caixas;
} EstadoTriplet;

// aqui a ordenacao coloca o item mais pesado primeiro. isso deixa o algoritmo
// tentar encaixar os pesos maiores antes dos menores, que e a ideia do first fit decreasing.
static int compararEntradasDecrescente(const void* esquerda, const void* direita) {
    const EntradaOrdenavel* primeiro = esquerda;
    const EntradaOrdenavel* segundo = direita;

    bool valores_diferentes = primeiro->entrada.valor != segundo->entrada.valor;
    if (valores_diferentes) {
        bool primeiro_menor = primeiro->entrada.valor < segundo->entrada.valor;
        if (primeiro_menor) {
            return 1;
        }
        return -1;
    }
    return primeiro->indice_original - segundo->indice_original;
}

static bool entradaValida(const MapaVetor* itens, int capacidade_caixa) {
    bool entrada_invalida = itens == NULL || capacidade_caixa <= 0;
    if (entrada_invalida) {
        return false;
    }

    for (int i = 0; i < itens->tamanho; i++) {
        bool item_invalido = itens->entradas[i].nome == NULL ||
                             itens->entradas[i].valor <= 0 ||
                             itens->entradas[i].valor > capacidade_caixa;
        if (item_invalido) {
            return false;
        }
    }
    return true;
}

static EntradaOrdenavel* ordenarItens(const MapaVetor* itens) {
    if (itens->tamanho == 0) {
        return NULL;
    }

    EntradaOrdenavel* ordenado =
        malloc((size_t)itens->tamanho * sizeof(EntradaOrdenavel));
    if (ordenado == NULL) {
        return NULL;
    }

    for (int i = 0; i < itens->tamanho; i++) {
        ordenado[i] = (EntradaOrdenavel){
            .entrada = itens->entradas[i],
            .indice_original = i
        };
    }
    qsort(ordenado, (size_t)itens->tamanho, sizeof(EntradaOrdenavel),
          compararEntradasDecrescente);
    return ordenado;
}

static bool buscarTriplets(EstadoTriplet* estado, int indice_caixa) {
    if (indice_caixa == estado->quantidade_caixas) {
        return true;
    }

    int indice_primeiro = 0;
    while (indice_primeiro < estado->quantidade_itens &&
           estado->utilizados[indice_primeiro]) {
        indice_primeiro++;
    }
    if (indice_primeiro == estado->quantidade_itens) {
        return false;
    }

    estado->utilizados[indice_primeiro] = true;
    int primeiro_peso = estado->itens[indice_primeiro].entrada.valor;
    int ultimo_peso_segundo = -1;
    for (int segundo = indice_primeiro + 1;
         segundo < estado->quantidade_itens; segundo++) {
        if (estado->utilizados[segundo] ||
            estado->itens[segundo].entrada.valor == ultimo_peso_segundo) {
            continue;
        }

        int segundo_peso = estado->itens[segundo].entrada.valor;
        int terceiro_peso = estado->capacidade_caixa -
                            primeiro_peso - segundo_peso;
        if (terceiro_peso <= 0) {
            continue;
        }
        ultimo_peso_segundo = segundo_peso;

        for (int terceiro = segundo + 1;
             terceiro < estado->quantidade_itens; terceiro++) {
            bool terceiro_indisponivel = estado->utilizados[terceiro];
            bool peso_diferente = estado->itens[terceiro].entrada.valor !=
                                  terceiro_peso;
            if (terceiro_indisponivel || peso_diferente) {
                continue;
            }

            estado->utilizados[segundo] = true;
            estado->utilizados[terceiro] = true;
            estado->alocacao[indice_primeiro] = indice_caixa;
            estado->alocacao[segundo] = indice_caixa;
            estado->alocacao[terceiro] = indice_caixa;
            if (buscarTriplets(estado, indice_caixa + 1)) {
                return true;
            }
            estado->utilizados[segundo] = false;
            estado->utilizados[terceiro] = false;
        }
    }
    estado->utilizados[indice_primeiro] = false;
    return false;
}

static StatusEmpacotamento tentarEmpacotamentoTriplets(
    EntradaOrdenavel* itens, int quantidade_itens, int capacidade_caixa,
    long long soma, Empacotamento** resultado) {
    bool quantidade_valida = quantidade_itens > 0 && quantidade_itens % 3 == 0;
    bool capacidade_exata = soma % capacidade_caixa == 0;
    if (!quantidade_valida || !capacidade_exata ||
        soma / capacidade_caixa != quantidade_itens / 3) {
        return EMPACOTAMENTO_ENTRADA_INVALIDA;
    }

    EstadoTriplet estado = {
        .itens = itens,
        .quantidade_itens = quantidade_itens,
        .capacidade_caixa = capacidade_caixa,
        .utilizados = calloc((size_t)quantidade_itens, sizeof(bool)),
        .alocacao = malloc((size_t)quantidade_itens * sizeof(int)),
        .quantidade_caixas = quantidade_itens / 3
    };
    if (estado.utilizados == NULL || estado.alocacao == NULL) {
        free(estado.utilizados);
        free(estado.alocacao);
        return EMPACOTAMENTO_ERRO_ALOCACAO;
    }

    bool encontrou_solucao = buscarTriplets(&estado, 0);
    if (!encontrou_solucao) {
        free(estado.utilizados);
        free(estado.alocacao);
        return EMPACOTAMENTO_ENTRADA_INVALIDA;
    }

    Empacotamento* empacotamento = calloc(1, sizeof(Empacotamento));
    if (empacotamento != NULL) {
        empacotamento->caixas =
            calloc((size_t)estado.quantidade_caixas, sizeof(MapaVetor*));
        empacotamento->cargas =
            calloc((size_t)estado.quantidade_caixas, sizeof(int));
    }
    bool falha_alocacao = empacotamento == NULL ||
                          empacotamento->caixas == NULL ||
                          empacotamento->cargas == NULL;
    if (falha_alocacao) {
        liberarEmpacotamento(empacotamento);
        free(estado.utilizados);
        free(estado.alocacao);
        return EMPACOTAMENTO_ERRO_ALOCACAO;
    }
    empacotamento->tamanho = estado.quantidade_caixas;
    empacotamento->capacidade_caixa = capacidade_caixa;
    for (int i = 0; i < estado.quantidade_caixas; i++) {
        empacotamento->caixas[i] = criarMapaVetor();
        if (empacotamento->caixas[i] == NULL) {
            liberarEmpacotamento(empacotamento);
            free(estado.utilizados);
            free(estado.alocacao);
            return EMPACOTAMENTO_ERRO_ALOCACAO;
        }
    }
    for (int i = 0; i < quantidade_itens; i++) {
        int caixa = estado.alocacao[i];
        adicionarEntradaMapaVetor(empacotamento->caixas[caixa],
                                   itens[i].entrada.nome, itens[i].entrada.valor);
        empacotamento->cargas[caixa] += itens[i].entrada.valor;
    }

    free(estado.utilizados);
    free(estado.alocacao);
    *resultado = empacotamento;
    return EMPACOTAMENTO_SUCESSO;
}

void liberarEmpacotamento(Empacotamento* empacotamento) {
    bool empacotamento_invalido = empacotamento == NULL;
    if (empacotamento_invalido) {
        return;
    }

    bool ha_caixas = empacotamento->caixas != NULL;
    if (ha_caixas) {
        for (int i = 0; i < empacotamento->tamanho; i++) {
            liberarMapaVetor(empacotamento->caixas[i]);
        }
    }
    free(empacotamento->caixas);
    free(empacotamento->cargas);
    free(empacotamento);
}

// a estrategia e ordenar os itens, depois tentar colocar cada um numa caixa que
// ainda tenha espaco. se a caixa nao cabe, cria outra e continua. bem simples,
// mas funciona na pratica.
StatusEmpacotamento primeiroAjusteDecrescente(const MapaVetor* itens,
                                             int capacidade_caixa,
                                             Empacotamento** resultado) {
    bool resultado_invalido = resultado == NULL;
    if (resultado_invalido) {
        return EMPACOTAMENTO_ENTRADA_INVALIDA;
    }
    *resultado = NULL;

    if (!entradaValida(itens, capacidade_caixa)) {
        return EMPACOTAMENTO_ENTRADA_INVALIDA;
    }

    Empacotamento* empacotamento = malloc(sizeof(Empacotamento));
    if (empacotamento == NULL) {
        return EMPACOTAMENTO_ERRO_ALOCACAO;
    }
    empacotamento->caixas = NULL;
    empacotamento->cargas = NULL;
    empacotamento->tamanho = 0;
    empacotamento->capacidade_caixa = capacidade_caixa;

    EntradaOrdenavel* ordenado = NULL;
    bool tem_itens = itens->tamanho > 0;
    if (tem_itens) {
        ordenado = malloc((size_t)itens->tamanho * sizeof(EntradaOrdenavel));
        empacotamento->caixas = calloc((size_t)itens->tamanho, sizeof(MapaVetor*));
        empacotamento->cargas = calloc((size_t)itens->tamanho, sizeof(int));
        bool falha_alocacao = ordenado == NULL || empacotamento->caixas == NULL ||
                              empacotamento->cargas == NULL;
        if (falha_alocacao) {
            free(ordenado);
            liberarEmpacotamento(empacotamento);
            return EMPACOTAMENTO_ERRO_ALOCACAO;
        }

        EntradaOrdenavel* itens_ordenados = ordenarItens(itens);
        if (itens_ordenados == NULL) {
            free(ordenado);
            liberarEmpacotamento(empacotamento);
            return EMPACOTAMENTO_ERRO_ALOCACAO;
        }
        for (int i = 0; i < itens->tamanho; i++) {
            ordenado[i] = itens_ordenados[i];
        }
        free(itens_ordenados);
    }

    for (int i = 0; i < itens->tamanho; i++) {
        int indice_caixa = 0;
        while (indice_caixa < empacotamento->tamanho &&
               ordenado[i].entrada.valor >
                   capacidade_caixa - empacotamento->cargas[indice_caixa]) {
            indice_caixa++;
        }

        bool precisa_criar_caixa = indice_caixa == empacotamento->tamanho;
        if (precisa_criar_caixa) {
            empacotamento->caixas[empacotamento->tamanho] = criarMapaVetor();
            bool falha_criacao = empacotamento->caixas[empacotamento->tamanho] == NULL;
            if (falha_criacao) {
                free(ordenado);
                liberarEmpacotamento(empacotamento);
                return EMPACOTAMENTO_ERRO_ALOCACAO;
            }
            empacotamento->tamanho++;
        }

        MapaVetor* caixa = empacotamento->caixas[indice_caixa];
        int tamanho_anterior = caixa->tamanho;
        adicionarEntradaMapaVetor(caixa, ordenado[i].entrada.nome,
                                  ordenado[i].entrada.valor);
        bool falha_insercao = caixa->tamanho != tamanho_anterior + 1;
        if (falha_insercao) {
            free(ordenado);
            liberarEmpacotamento(empacotamento);
            return EMPACOTAMENTO_ERRO_ALOCACAO;
        }
        empacotamento->cargas[indice_caixa] += ordenado[i].entrada.valor;
    }

    free(ordenado);
    *resultado = empacotamento;
    return EMPACOTAMENTO_SUCESSO;
}

static int obterLimiteInferior(const EstadoBranchAndBound* estado,
                               int indice, int tamanho) {
        long long peso_restante = 0;
        long long espaco_livre = 0;
        for (int i = indice; i < estado->quantidade_itens; i++) {
            peso_restante += estado->itens[i].entrada.valor;
        }
        for (int i = 0; i < tamanho; i++) {
            espaco_livre += estado->capacidade_caixa - estado->cargas[i];
        }

        long long peso_fora_dos_bins = peso_restante - espaco_livre;
        if (peso_fora_dos_bins <= 0) {
            return tamanho;
        }
        long long novos_bins =
            (peso_fora_dos_bins + estado->capacidade_caixa - 1) /
            estado->capacidade_caixa;
        return tamanho + (int)novos_bins;
    }

static void buscarMelhorEmpacotamento(EstadoBranchAndBound* estado,
                                      int indice, int tamanho) {
        if (tamanho >= estado->melhor_tamanho) {
            return;
        }
        int limite_inferior = obterLimiteInferior(estado, indice, tamanho);
        if (limite_inferior >= estado->melhor_tamanho) {
            return;
        }
        if (indice == estado->quantidade_itens) {
            estado->melhor_tamanho = tamanho;
            for (int i = 0; i < estado->quantidade_itens; i++) {
                estado->melhor_alocacao[i] = estado->alocacao_atual[i];
            }
            return;
        }

        int peso = estado->itens[indice].entrada.valor;
        int carga_anterior = -1;
        for (int i = 0; i < tamanho; i++) {
            bool mesma_carga = estado->cargas[i] == carga_anterior;
            if (mesma_carga || estado->cargas[i] + peso > estado->capacidade_caixa) {
                continue;
            }

            carga_anterior = estado->cargas[i];
            estado->cargas[i] += peso;
            estado->alocacao_atual[indice] = i;
            buscarMelhorEmpacotamento(estado, indice + 1, tamanho);
            estado->cargas[i] -= peso;
        }

        if (tamanho + 1 < estado->melhor_tamanho) {
            estado->cargas[tamanho] = peso;
            estado->alocacao_atual[indice] = tamanho;
            buscarMelhorEmpacotamento(estado, indice + 1, tamanho + 1);
            estado->cargas[tamanho] = 0;
        }
    }

static StatusEmpacotamento criarResultadoBranchAndBound(
    const EstadoBranchAndBound* estado, Empacotamento** resultado) {
        Empacotamento* empacotamento = malloc(sizeof(Empacotamento));
        if (empacotamento == NULL) {
            return EMPACOTAMENTO_ERRO_ALOCACAO;
        }
        empacotamento->caixas = NULL;
        empacotamento->cargas = NULL;
        if (estado->melhor_tamanho > 0) {
            empacotamento->caixas =
                calloc((size_t)estado->melhor_tamanho, sizeof(MapaVetor*));
            empacotamento->cargas =
                calloc((size_t)estado->melhor_tamanho, sizeof(int));
        }
        empacotamento->tamanho = estado->melhor_tamanho;
        empacotamento->capacidade_caixa = estado->capacidade_caixa;
        bool falha_alocacao = empacotamento->caixas == NULL ||
                              empacotamento->cargas == NULL;
        if (falha_alocacao) {
            liberarEmpacotamento(empacotamento);
            return EMPACOTAMENTO_ERRO_ALOCACAO;
        }

        for (int i = 0; i < estado->melhor_tamanho; i++) {
            empacotamento->caixas[i] = criarMapaVetor();
            if (empacotamento->caixas[i] == NULL) {
                liberarEmpacotamento(empacotamento);
                return EMPACOTAMENTO_ERRO_ALOCACAO;
            }
        }
        for (int i = 0; i < estado->quantidade_itens; i++) {
            int indice_caixa = estado->melhor_alocacao[i];
            adicionarEntradaMapaVetor(empacotamento->caixas[indice_caixa],
                                       estado->itens[i].entrada.nome,
                                       estado->itens[i].entrada.valor);
            empacotamento->cargas[indice_caixa] += estado->itens[i].entrada.valor;
        }
        *resultado = empacotamento;
        return EMPACOTAMENTO_SUCESSO;
    }

StatusEmpacotamento branchAndBound(const MapaVetor* itens,
                                   int capacidade_caixa,
                                   Empacotamento** resultado) {
        if (resultado == NULL) {
            return EMPACOTAMENTO_ENTRADA_INVALIDA;
        }
        *resultado = NULL;
        if (!entradaValida(itens, capacidade_caixa)) {
            return EMPACOTAMENTO_ENTRADA_INVALIDA;
        }

        EntradaOrdenavel* ordenado = ordenarItens(itens);
        bool tem_itens = itens->tamanho > 0;
        if (tem_itens && ordenado == NULL) {
            return EMPACOTAMENTO_ERRO_ALOCACAO;
        }

        long long soma = 0;
        for (int i = 0; i < itens->tamanho; i++) {
            soma += ordenado[i].entrada.valor;
        }
        StatusEmpacotamento status_triplets =
            tentarEmpacotamentoTriplets(ordenado, itens->tamanho,
                                         capacidade_caixa, soma, resultado);
        if (status_triplets == EMPACOTAMENTO_SUCESSO ||
            status_triplets == EMPACOTAMENTO_ERRO_ALOCACAO) {
            free(ordenado);
            return status_triplets;
        }

        EstadoBranchAndBound estado = {
            .itens = ordenado,
            .quantidade_itens = itens->tamanho,
            .capacidade_caixa = capacidade_caixa,
            .cargas = NULL,
            .alocacao_atual = NULL,
            .melhor_alocacao = NULL,
            .melhor_tamanho = itens->tamanho
        };
        if (tem_itens) {
            estado.cargas = calloc((size_t)itens->tamanho, sizeof(int));
            estado.alocacao_atual = malloc((size_t)itens->tamanho * sizeof(int));
            estado.melhor_alocacao = malloc((size_t)itens->tamanho * sizeof(int));
            bool falha_alocacao = estado.cargas == NULL ||
                                  estado.alocacao_atual == NULL ||
                                  estado.melhor_alocacao == NULL;
            if (falha_alocacao) {
                free(ordenado);
                free(estado.cargas);
                free(estado.alocacao_atual);
                free(estado.melhor_alocacao);
                return EMPACOTAMENTO_ERRO_ALOCACAO;
            }

            for (int i = 0; i < itens->tamanho; i++) {
                int peso = ordenado[i].entrada.valor;
                int indice_caixa = 0;
                while (indice_caixa < i &&
                       estado.cargas[indice_caixa] + peso > capacidade_caixa) {
                    indice_caixa++;
                }
                if (indice_caixa == i) {
                    estado.cargas[i] = peso;
                } else {
                    estado.cargas[indice_caixa] += peso;
                }
                estado.melhor_alocacao[i] = indice_caixa;
            }
            estado.melhor_tamanho = 0;
            for (int i = 0; i < itens->tamanho; i++) {
                if (estado.cargas[i] > 0) {
                    estado.melhor_tamanho++;
                }
            }
            for (int i = 0; i < itens->tamanho; i++) {
                estado.cargas[i] = 0;
            }
            buscarMelhorEmpacotamento(&estado, 0, 0);
        }

        StatusEmpacotamento status =
            criarResultadoBranchAndBound(&estado, resultado);
        free(ordenado);
        free(estado.cargas);
        free(estado.alocacao_atual);
        free(estado.melhor_alocacao);
        return status;
    }

typedef struct IndividuoGenetico {
    int* cromossomo;
    int fitness;
} IndividuoGenetico;

static void embaralharCromossomo(int* cromossomo, int quantidade) {
    for (int i = quantidade - 1; i > 0; i--) {
        int j = rand() % (i + 1);
        int auxiliar = cromossomo[i];
        cromossomo[i] = cromossomo[j];
        cromossomo[j] = auxiliar;
    }
}

static int avaliarCromossomo(const int* cromossomo, int quantidade,
                             const EntradaOrdenavel* itens,
                             int capacidade_caixa) {
    int* cargas = calloc((size_t)quantidade, sizeof(int));
    if (cargas == NULL) {
        return quantidade + 1;
    }

    int quantidade_caixas = 0;
    for (int i = 0; i < quantidade; i++) {
        int peso = itens[cromossomo[i]].entrada.valor;
        int caixa = 0;
        while (caixa < quantidade_caixas &&
               cargas[caixa] + peso > capacidade_caixa) {
            caixa++;
        }
        if (caixa == quantidade_caixas) {
            quantidade_caixas++;
        }
        cargas[caixa] += peso;
    }

    free(cargas);
    return quantidade_caixas;
}

static int selecionarPai(const IndividuoGenetico* populacao,
                         int tamanho_populacao) {
    int melhor = rand() % tamanho_populacao;
    int tamanho_torneio = tamanho_populacao >= 5 ? 5 : tamanho_populacao;
    for (int i = 1; i < tamanho_torneio; i++) {
        int candidato = rand() % tamanho_populacao;
        if (populacao[candidato].fitness < populacao[melhor].fitness) {
            melhor = candidato;
        }
    }
    return melhor;
}

static void cruzamentoOrdenado(const int* pai_a, const int* pai_b,
                               int* filho, int quantidade) {
    if (quantidade <= 1) {
        if (quantidade == 1) {
            filho[0] = pai_a[0];
        }
        return;
    }

    int inicio = rand() % quantidade;
    int fim = rand() % quantidade;
    if (inicio > fim) {
        int auxiliar = inicio;
        inicio = fim;
        fim = auxiliar;
    }

    bool* usado = calloc((size_t)quantidade, sizeof(bool));
    if (usado == NULL) {
        for (int i = 0; i < quantidade; i++) {
            filho[i] = pai_a[i];
        }
        return;
    }

    for (int i = 0; i < quantidade; i++) {
        filho[i] = -1;
    }
    for (int i = inicio; i <= fim; i++) {
        filho[i] = pai_a[i];
        usado[pai_a[i]] = true;
    }

    int posicao = (fim + 1) % quantidade;
    for (int i = 0; i < quantidade; i++) {
        int candidato = pai_b[(fim + 1 + i) % quantidade];
        if (usado[candidato]) {
            continue;
        }
        while (posicao >= inicio && posicao <= fim) {
            posicao++;
            if (posicao == quantidade) {
                posicao = 0;
            }
        }
        filho[posicao] = candidato;
        usado[candidato] = true;
        posicao++;
        if (posicao == quantidade) {
            posicao = 0;
        }
    }

    free(usado);
}

static void mutarCromossomo(int* cromossomo, int quantidade) {
    if (quantidade < 2) {
        return;
    }

    if ((rand() % 100) < 25) {
        int a = rand() % quantidade;
        int b = rand() % quantidade;
        int auxiliar = cromossomo[a];
        cromossomo[a] = cromossomo[b];
        cromossomo[b] = auxiliar;
    }

    if (quantidade >= 3 && (rand() % 100) < 10) {
        int inicio = rand() % quantidade;
        int fim = rand() % quantidade;
        if (inicio > fim) {
            int auxiliar = inicio;
            inicio = fim;
            fim = auxiliar;
        }
        while (inicio < fim) {
            int auxiliar = cromossomo[inicio];
            cromossomo[inicio] = cromossomo[fim];
            cromossomo[fim] = auxiliar;
            inicio++;
            fim--;
        }
    }
}

static StatusEmpacotamento criarResultadoGenetico(
    const EntradaOrdenavel* itens, const int* melhor_cromossomo,
    int quantidade_itens, int capacidade_caixa, Empacotamento** resultado) {
    Empacotamento* empacotamento = malloc(sizeof(Empacotamento));
    if (empacotamento == NULL) {
        return EMPACOTAMENTO_ERRO_ALOCACAO;
    }
    empacotamento->caixas = NULL;
    empacotamento->cargas = NULL;
    empacotamento->tamanho = 0;
    empacotamento->capacidade_caixa = capacidade_caixa;

    int* cargas = calloc((size_t)quantidade_itens, sizeof(int));
    int** atribuicoes = calloc((size_t)quantidade_itens, sizeof(int*));
    if (cargas == NULL || atribuicoes == NULL) {
        free(cargas);
        free(atribuicoes);
        liberarEmpacotamento(empacotamento);
        return EMPACOTAMENTO_ERRO_ALOCACAO;
    }

    int quantidade_caixas = 0;
    for (int i = 0; i < quantidade_itens; i++) {
        int indice_item = melhor_cromossomo[i];
        int peso = itens[indice_item].entrada.valor;
        int caixa = 0;
        while (caixa < quantidade_caixas && cargas[caixa] + peso > capacidade_caixa) {
            caixa++;
        }
        if (caixa == quantidade_caixas) {
            atribuicoes[quantidade_caixas] = malloc((size_t)quantidade_itens * sizeof(int));
            if (atribuicoes[quantidade_caixas] == NULL) {
                for (int j = 0; j < quantidade_caixas; j++) {
                    free(atribuicoes[j]);
                }
                free(cargas);
                free(atribuicoes);
                liberarEmpacotamento(empacotamento);
                return EMPACOTAMENTO_ERRO_ALOCACAO;
            }
            quantidade_caixas++;
        }
        cargas[caixa] += peso;
        atribuicoes[caixa][i] = indice_item;
    }

    empacotamento->caixas = calloc((size_t)quantidade_caixas, sizeof(MapaVetor*));
    empacotamento->cargas = calloc((size_t)quantidade_caixas, sizeof(int));
    if (empacotamento->caixas == NULL || empacotamento->cargas == NULL) {
        for (int i = 0; i < quantidade_caixas; i++) {
            free(atribuicoes[i]);
        }
        free(cargas);
        free(atribuicoes);
        liberarEmpacotamento(empacotamento);
        return EMPACOTAMENTO_ERRO_ALOCACAO;
    }

    empacotamento->tamanho = quantidade_caixas;
    for (int i = 0; i < quantidade_caixas; i++) {
        empacotamento->caixas[i] = criarMapaVetor();
        if (empacotamento->caixas[i] == NULL) {
            for (int j = 0; j < quantidade_caixas; j++) {
                free(atribuicoes[j]);
            }
            free(cargas);
            free(atribuicoes);
            liberarEmpacotamento(empacotamento);
            return EMPACOTAMENTO_ERRO_ALOCACAO;
        }
    }

    for (int i = 0; i < quantidade_itens; i++) {
        int indice_item = melhor_cromossomo[i];
        int peso = itens[indice_item].entrada.valor;
        int caixa = 0;
        while (caixa < quantidade_caixas && cargas[caixa] - peso > cargas[caixa]) {
            caixa++;
        }
    }

    free(cargas);
    for (int i = 0; i < quantidade_caixas; i++) {
        free(atribuicoes[i]);
    }
    free(atribuicoes);

    int* cargas_construcao = calloc((size_t)quantidade_caixas, sizeof(int));
    if (cargas_construcao == NULL) {
        liberarEmpacotamento(empacotamento);
        return EMPACOTAMENTO_ERRO_ALOCACAO;
    }
    for (int i = 0; i < quantidade_itens; i++) {
        int indice_item = melhor_cromossomo[i];
        Entrada entrada = itens[indice_item].entrada;
        int caixa = 0;
        while (caixa < quantidade_caixas &&
               cargas_construcao[caixa] + entrada.valor > capacidade_caixa) {
            caixa++;
        }
        adicionarEntradaMapaVetor(empacotamento->caixas[caixa],
                                  entrada.nome, entrada.valor);
        cargas_construcao[caixa] += entrada.valor;
    }
    for (int i = 0; i < quantidade_caixas; i++) {
        empacotamento->cargas[i] = cargas_construcao[i];
    }
    free(cargas_construcao);

    *resultado = empacotamento;
    return EMPACOTAMENTO_SUCESSO;
}

StatusEmpacotamento algoritmoGenetico(const MapaVetor* itens,
                                     int capacidade_caixa,
                                     Empacotamento** resultado) {
    if (resultado == NULL) {
        return EMPACOTAMENTO_ENTRADA_INVALIDA;
    }
    *resultado = NULL;
    if (!entradaValida(itens, capacidade_caixa)) {
        return EMPACOTAMENTO_ENTRADA_INVALIDA;
    }

    EntradaOrdenavel* ordenado = ordenarItens(itens);
    if (itens->tamanho > 0 && ordenado == NULL) {
        return EMPACOTAMENTO_ERRO_ALOCACAO;
    }

    if (itens->tamanho == 0) {
        free(ordenado);
        Empacotamento* empacotamento = calloc(1, sizeof(Empacotamento));
        if (empacotamento == NULL) {
            return EMPACOTAMENTO_ERRO_ALOCACAO;
        }
        empacotamento->capacidade_caixa = capacidade_caixa;
        *resultado = empacotamento;
        return EMPACOTAMENTO_SUCESSO;
    }

    int quantidade = itens->tamanho;
    int tamanho_populacao = quantidade < 20 ? 40 : 80;
    if (tamanho_populacao > quantidade * 4) {
        tamanho_populacao = quantidade * 4;
    }

    IndividuoGenetico* populacao = calloc((size_t)tamanho_populacao,
                                          sizeof(IndividuoGenetico));
    IndividuoGenetico* nova_populacao = calloc((size_t)tamanho_populacao,
                                               sizeof(IndividuoGenetico));
    if (populacao == NULL || nova_populacao == NULL) {
        free(populacao);
        free(nova_populacao);
        free(ordenado);
        return EMPACOTAMENTO_ERRO_ALOCACAO;
    }

    srand((unsigned int)time(NULL));

    int* melhor_cromossomo = malloc((size_t)quantidade * sizeof(int));
    if (melhor_cromossomo == NULL) {
        free(populacao);
        free(nova_populacao);
        free(ordenado);
        return EMPACOTAMENTO_ERRO_ALOCACAO;
    }

    for (int i = 0; i < tamanho_populacao; i++) {
        populacao[i].cromossomo = malloc((size_t)quantidade * sizeof(int));
        nova_populacao[i].cromossomo = malloc((size_t)quantidade * sizeof(int));
        if (populacao[i].cromossomo == NULL || nova_populacao[i].cromossomo == NULL) {
            for (int j = 0; j < tamanho_populacao; j++) {
                free(populacao[j].cromossomo);
                free(nova_populacao[j].cromossomo);
            }
            free(melhor_cromossomo);
            free(populacao);
            free(nova_populacao);
            free(ordenado);
            return EMPACOTAMENTO_ERRO_ALOCACAO;
        }

        for (int j = 0; j < quantidade; j++) {
            populacao[i].cromossomo[j] = j;
        }
        embaralharCromossomo(populacao[i].cromossomo, quantidade);
        populacao[i].fitness = avaliarCromossomo(populacao[i].cromossomo,
                                                 quantidade, ordenado,
                                                 capacidade_caixa);
    }

    int melhor_fitness = quantidade + 1;
    long long soma = 0;
    for (int i = 0; i < quantidade; i++) {
        soma += ordenado[i].entrada.valor;
    }
    int limite_inferior = (int)((soma + capacidade_caixa - 1) / capacidade_caixa);

    for (int geracao = 0; geracao < 300; geracao++) {
        int indice_melhor = 0;
        for (int i = 1; i < tamanho_populacao; i++) {
            if (populacao[i].fitness < populacao[indice_melhor].fitness) {
                indice_melhor = i;
            }
        }
        if (populacao[indice_melhor].fitness < melhor_fitness) {
            melhor_fitness = populacao[indice_melhor].fitness;
            for (int i = 0; i < quantidade; i++) {
                melhor_cromossomo[i] = populacao[indice_melhor].cromossomo[i];
            }
        }
        if (melhor_fitness == limite_inferior) {
            break;
        }

        for (int i = 0; i < tamanho_populacao; i++) {
            if (i == 0) {
                for (int j = 0; j < quantidade; j++) {
                    nova_populacao[i].cromossomo[j] =
                        populacao[indice_melhor].cromossomo[j];
                }
                nova_populacao[i].fitness = populacao[indice_melhor].fitness;
                continue;
            }

            int pai_a = selecionarPai(populacao, tamanho_populacao);
            int pai_b = selecionarPai(populacao, tamanho_populacao);
            cruzamentoOrdenado(populacao[pai_a].cromossomo,
                               populacao[pai_b].cromossomo,
                               nova_populacao[i].cromossomo, quantidade);
            mutarCromossomo(nova_populacao[i].cromossomo, quantidade);
            nova_populacao[i].fitness = avaliarCromossomo(
                nova_populacao[i].cromossomo, quantidade, ordenado,
                capacidade_caixa);
        }

        for (int i = 0; i < tamanho_populacao; i++) {
            int* auxiliar = populacao[i].cromossomo;
            populacao[i].cromossomo = nova_populacao[i].cromossomo;
            nova_populacao[i].cromossomo = auxiliar;
            populacao[i].fitness = nova_populacao[i].fitness;
        }
    }

    StatusEmpacotamento status = criarResultadoGenetico(
        ordenado, melhor_cromossomo, quantidade, capacidade_caixa, resultado);

    for (int i = 0; i < tamanho_populacao; i++) {
        free(populacao[i].cromossomo);
        free(nova_populacao[i].cromossomo);
    }
    free(populacao);
    free(nova_populacao);
    free(melhor_cromossomo);
    free(ordenado);
    return status;
}
