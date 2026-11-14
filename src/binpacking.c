#include "includes/binpacking.h"

#include <stdbool.h>
#include <stdlib.h>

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
