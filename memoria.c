/* memoria.c - alocacao dinamica e manipulacao dos dados */

#include <stdlib.h>
#include <string.h>
#include "estruturas.h"

/* ---------- funcoes de apoio ---------- */

/* aumenta o vetor (dobra a capacidade) se nao couber */
void *redimensionarVetor(void *vetor, int *capacidade, int necessario, size_t tamanhoItem)
{
    void *temporario;
    int novaCapacidade;

    if (capacidade == NULL || tamanhoItem == 0 || necessario < 0)
        return NULL;

    if (vetor != NULL && necessario <= *capacidade)
        return vetor;

    novaCapacidade = (*capacidade > 0) ? *capacidade : CAPACIDADE_INICIAL;
    while (novaCapacidade < necessario)
        novaCapacidade *= 2;

    /* usa temporario pra nao perder o vetor se o realloc falhar */
    temporario = realloc(vetor, (size_t)novaCapacidade * tamanhoItem);
    if (temporario == NULL)
        return NULL;

    *capacidade = novaCapacidade;
    return temporario;
}

/* diminui o vetor pela metade se estiver muito vazio */
void *encolherVetor(void *vetor, int *capacidade, int quantidade, size_t tamanhoItem)
{
    void *temporario;
    int novaCapacidade;

    if (vetor == NULL || capacidade == NULL || tamanhoItem == 0)
        return vetor;

    if (*capacidade <= CAPACIDADE_INICIAL || quantidade >= *capacidade / 4)
        return vetor;

    novaCapacidade = *capacidade / 2;
    if (novaCapacidade < CAPACIDADE_INICIAL)
        novaCapacidade = CAPACIDADE_INICIAL;

    temporario = realloc(vetor, (size_t)novaCapacidade * tamanhoItem);
    if (temporario == NULL)
        return vetor;

    *capacidade = novaCapacidade;
    return temporario;
}

/* garante o '\0' no final da string */
static void finalizarString(char *texto, size_t tamanho)
{
    if (texto != NULL && tamanho > 0)
        texto[tamanho - 1] = '\0';
}

/* ---------- inicio e fim do sistema ---------- */

/* cria os vetores com calloc */
int inicializarSistema(SistemaAgua *sistema)
{
    if (sistema == NULL)
        return ERRO_PONTEIRO_NULO;

    memset(sistema, 0, sizeof(SistemaAgua));

    sistema->estacoes.itens  = calloc(CAPACIDADE_INICIAL, sizeof(EstacaoTratamento));
    sistema->registros.itens = calloc(CAPACIDADE_INICIAL, sizeof(RegistroQualidade));
    sistema->ordens.itens    = calloc(CAPACIDADE_INICIAL, sizeof(OrdemServico));

    /* se algum falhar, libera o que ja foi alocado */
    if (sistema->estacoes.itens == NULL ||
        sistema->registros.itens == NULL ||
        sistema->ordens.itens == NULL)
    {
        liberarSistema(sistema);
        return ERRO_MEMORIA;
    }

    sistema->estacoes.capacidade  = CAPACIDADE_INICIAL;
    sistema->registros.capacidade = CAPACIDADE_INICIAL;
    sistema->ordens.capacidade    = CAPACIDADE_INICIAL;

    sistema->estacoes.proximoId  = 1;
    sistema->registros.proximoId = 1;
    sistema->ordens.proximoId    = 1;

    return OK;
}

/* libera tudo no final do programa */
void liberarSistema(SistemaAgua *sistema)
{
    if (sistema == NULL)
        return;

    free(sistema->estacoes.itens);
    free(sistema->registros.itens);
    free(sistema->ordens.itens);

    sistema->estacoes.itens  = NULL;
    sistema->registros.itens = NULL;
    sistema->ordens.itens    = NULL;

    sistema->estacoes.quantidade  = sistema->estacoes.capacidade  = 0;
    sistema->registros.quantidade = sistema->registros.capacidade = 0;
    sistema->ordens.quantidade    = sistema->ordens.capacidade    = 0;
}

/* ---------- usadas no carregamento do arquivo ---------- */
/* ordem: reservar -> fread -> ajustar quantidade -> atualizarProximosIds */

int reservarEstacoes(SistemaAgua *sistema, int n)
{
    EstacaoTratamento *novo;
    if (sistema == NULL) return ERRO_PONTEIRO_NULO;

    novo = redimensionarVetor(sistema->estacoes.itens, &sistema->estacoes.capacidade,
                              n, sizeof(EstacaoTratamento));
    if (novo == NULL) return ERRO_MEMORIA;
    sistema->estacoes.itens = novo;
    return OK;
}

int reservarRegistros(SistemaAgua *sistema, int n)
{
    RegistroQualidade *novo;
    if (sistema == NULL) return ERRO_PONTEIRO_NULO;

    novo = redimensionarVetor(sistema->registros.itens, &sistema->registros.capacidade,
                              n, sizeof(RegistroQualidade));
    if (novo == NULL) return ERRO_MEMORIA;
    sistema->registros.itens = novo;
    return OK;
}

int reservarOrdens(SistemaAgua *sistema, int n)
{
    OrdemServico *novo;
    if (sistema == NULL) return ERRO_PONTEIRO_NULO;

    novo = redimensionarVetor(sistema->ordens.itens, &sistema->ordens.capacidade,
                              n, sizeof(OrdemServico));
    if (novo == NULL) return ERRO_MEMORIA;
    sistema->ordens.itens = novo;
    return OK;
}

/* acha o maior id de cada lista pra continuar a contagem */
void atualizarProximosIds(SistemaAgua *sistema)
{
    int maior;

    if (sistema == NULL)
        return;

    {
        EstacaoTratamento *p   = sistema->estacoes.itens;
        EstacaoTratamento *fim = p + sistema->estacoes.quantidade;
        for (maior = 0; p != NULL && p < fim; p++)
            if (p->id > maior) maior = p->id;
        sistema->estacoes.proximoId = maior + 1;
    }

    {
        RegistroQualidade *p   = sistema->registros.itens;
        RegistroQualidade *fim = p + sistema->registros.quantidade;
        for (maior = 0; p != NULL && p < fim; p++)
            if (p->id > maior) maior = p->id;
        sistema->registros.proximoId = maior + 1;
    }

    {
        OrdemServico *p   = sistema->ordens.itens;
        OrdemServico *fim = p + sistema->ordens.quantidade;
        for (maior = 0; p != NULL && p < fim; p++)
            if (p->id > maior) maior = p->id;
        sistema->ordens.proximoId = maior + 1;
    }
}

/* ---------- estacoes ---------- */

/* cadastra estacao, retorna o id */
int inserirEstacao(SistemaAgua *sistema, const EstacaoTratamento *nova)
{
    ListaEstacoes *lista;
    EstacaoTratamento *destino;

    if (sistema == NULL || nova == NULL)
        return ERRO_PONTEIRO_NULO;

    lista = &sistema->estacoes;

    if (reservarEstacoes(sistema, lista->quantidade + 1) != OK)
        return ERRO_MEMORIA;

    destino = lista->itens + lista->quantidade;   /* primeira posicao livre */

    *destino = *nova;
    destino->id = lista->proximoId++;
    finalizarString(destino->nome, TAM_NOME);
    finalizarString(destino->cidade, TAM_CIDADE);

    lista->quantidade++;
    return destino->id;
}

/* busca pelo id, retorna NULL se nao achar */
EstacaoTratamento *buscarEstacao(SistemaAgua *sistema, int id)
{
    EstacaoTratamento *p, *fim;

    if (sistema == NULL || sistema->estacoes.itens == NULL)
        return NULL;

    p   = sistema->estacoes.itens;
    fim = p + sistema->estacoes.quantidade;

    for (; p < fim; p++)
        if (p->id == id)
            return p;

    return NULL;
}

/* altera os dados mantendo o id */
int alterarEstacao(SistemaAgua *sistema, int id, const EstacaoTratamento *novosDados)
{
    EstacaoTratamento *alvo;

    if (sistema == NULL || novosDados == NULL)
        return ERRO_PONTEIRO_NULO;

    alvo = buscarEstacao(sistema, id);
    if (alvo == NULL)
        return ERRO_NAO_ENCONTRADO;

    *alvo = *novosDados;
    alvo->id = id;
    finalizarString(alvo->nome, TAM_NOME);
    finalizarString(alvo->cidade, TAM_CIDADE);
    return OK;
}

/* apaga os registros de uma estacao (usado ao excluir a estacao) */
static int removerRegistrosDaEstacao(SistemaAgua *sistema, int idEstacao)
{
    RegistroQualidade *leitura, *escrita, *fim;
    int removidos;

    leitura = escrita = sistema->registros.itens;
    if (leitura == NULL) return 0;
    fim = leitura + sistema->registros.quantidade;

    /* copia so os que ficam */
    for (; leitura < fim; leitura++) {
        if (leitura->idEstacao != idEstacao) {
            if (escrita != leitura)
                *escrita = *leitura;
            escrita++;
        }
    }

    removidos = (int)(fim - escrita);
    sistema->registros.quantidade = (int)(escrita - sistema->registros.itens);

    sistema->registros.itens = encolherVetor(sistema->registros.itens,
                                             &sistema->registros.capacidade,
                                             sistema->registros.quantidade,
                                             sizeof(RegistroQualidade));
    return removidos;
}

/* mesma coisa pras ordens de servico */
static int removerOrdensDaEstacao(SistemaAgua *sistema, int idEstacao)
{
    OrdemServico *leitura, *escrita, *fim;
    int removidos;

    leitura = escrita = sistema->ordens.itens;
    if (leitura == NULL) return 0;
    fim = leitura + sistema->ordens.quantidade;

    for (; leitura < fim; leitura++) {
        if (leitura->idEstacao != idEstacao) {
            if (escrita != leitura)
                *escrita = *leitura;
            escrita++;
        }
    }

    removidos = (int)(fim - escrita);
    sistema->ordens.quantidade = (int)(escrita - sistema->ordens.itens);

    sistema->ordens.itens = encolherVetor(sistema->ordens.itens, &sistema->ordens.capacidade,
                                          sistema->ordens.quantidade, sizeof(OrdemServico));
    return removidos;
}

/* exclui a estacao junto com os registros e ordens dela */
int removerEstacao(SistemaAgua *sistema, int id)
{
    EstacaoTratamento *alvo, *fim;

    if (sistema == NULL)
        return ERRO_PONTEIRO_NULO;

    alvo = buscarEstacao(sistema, id);
    if (alvo == NULL)
        return ERRO_NAO_ENCONTRADO;

    removerRegistrosDaEstacao(sistema, id);
    removerOrdensDaEstacao(sistema, id);

    /* puxa os itens seguintes uma posicao pra tras */
    fim = sistema->estacoes.itens + sistema->estacoes.quantidade;
    memmove(alvo, alvo + 1, (size_t)(fim - (alvo + 1)) * sizeof(EstacaoTratamento));

    sistema->estacoes.quantidade--;
    sistema->estacoes.itens = encolherVetor(sistema->estacoes.itens,
                                            &sistema->estacoes.capacidade,
                                            sistema->estacoes.quantidade,
                                            sizeof(EstacaoTratamento));
    return OK;
}

/* ---------- registros de qualidade ---------- */

/* 1 = agua potavel, 0 = fora do padrao */
int verificarPotabilidade(const RegistroQualidade *registro)
{
    if (registro == NULL)
        return 0;

    return registro->ph            >= PH_MIN    && registro->ph            <= PH_MAX
        && registro->turbidez      >= 0.0f      && registro->turbidez      <= TURBIDEZ_MAX
        && registro->cloroResidual >= CLORO_MIN && registro->cloroResidual <= CLORO_MAX
        && registro->coliformesPresentes == 0;
}

/* cadastra registro (a estacao tem que existir) */
int inserirRegistro(SistemaAgua *sistema, const RegistroQualidade *novo)
{
    ListaRegistros *lista;
    RegistroQualidade *destino;

    if (sistema == NULL || novo == NULL)
        return ERRO_PONTEIRO_NULO;

    if (buscarEstacao(sistema, novo->idEstacao) == NULL)
        return ERRO_ESTACAO_INEXISTENTE;

    lista = &sistema->registros;

    if (reservarRegistros(sistema, lista->quantidade + 1) != OK)
        return ERRO_MEMORIA;

    destino = lista->itens + lista->quantidade;
    *destino = *novo;
    destino->id = lista->proximoId++;
    destino->coliformesPresentes = destino->coliformesPresentes ? 1 : 0;
    destino->dentroDoPadrao = verificarPotabilidade(destino);
    finalizarString(destino->data, TAM_DATA);

    lista->quantidade++;
    return destino->id;
}

RegistroQualidade *buscarRegistro(SistemaAgua *sistema, int id)
{
    RegistroQualidade *p, *fim;

    if (sistema == NULL || sistema->registros.itens == NULL)
        return NULL;

    p   = sistema->registros.itens;
    fim = p + sistema->registros.quantidade;

    for (; p < fim; p++)
        if (p->id == id)
            return p;

    return NULL;
}

int alterarRegistro(SistemaAgua *sistema, int id, const RegistroQualidade *novosDados)
{
    RegistroQualidade *alvo;

    if (sistema == NULL || novosDados == NULL)
        return ERRO_PONTEIRO_NULO;

    alvo = buscarRegistro(sistema, id);
    if (alvo == NULL)
        return ERRO_NAO_ENCONTRADO;

    if (buscarEstacao(sistema, novosDados->idEstacao) == NULL)
        return ERRO_ESTACAO_INEXISTENTE;

    *alvo = *novosDados;
    alvo->id = id;
    alvo->coliformesPresentes = alvo->coliformesPresentes ? 1 : 0;
    alvo->dentroDoPadrao = verificarPotabilidade(alvo);
    finalizarString(alvo->data, TAM_DATA);
    return OK;
}

int removerRegistro(SistemaAgua *sistema, int id)
{
    RegistroQualidade *alvo, *fim;

    if (sistema == NULL)
        return ERRO_PONTEIRO_NULO;

    alvo = buscarRegistro(sistema, id);
    if (alvo == NULL)
        return ERRO_NAO_ENCONTRADO;

    fim = sistema->registros.itens + sistema->registros.quantidade;
    memmove(alvo, alvo + 1, (size_t)(fim - (alvo + 1)) * sizeof(RegistroQualidade));

    sistema->registros.quantidade--;
    sistema->registros.itens = encolherVetor(sistema->registros.itens,
                                             &sistema->registros.capacidade,
                                             sistema->registros.quantidade,
                                             sizeof(RegistroQualidade));
    return OK;
}

/* ---------- ordens de servico ---------- */

int inserirOrdem(SistemaAgua *sistema, const OrdemServico *nova)
{
    ListaOrdens *lista;
    OrdemServico *destino;

    if (sistema == NULL || nova == NULL)
        return ERRO_PONTEIRO_NULO;

    if (buscarEstacao(sistema, nova->idEstacao) == NULL)
        return ERRO_ESTACAO_INEXISTENTE;

    lista = &sistema->ordens;

    if (reservarOrdens(sistema, lista->quantidade + 1) != OK)
        return ERRO_MEMORIA;

    destino = lista->itens + lista->quantidade;
    *destino = *nova;
    destino->id = lista->proximoId++;
    finalizarString(destino->dataAbertura, TAM_DATA);
    finalizarString(destino->descricao, TAM_DESCRICAO);
    finalizarString(destino->responsavel, TAM_RESPONSAVEL);

    lista->quantidade++;
    return destino->id;
}

OrdemServico *buscarOrdem(SistemaAgua *sistema, int id)
{
    OrdemServico *p, *fim;

    if (sistema == NULL || sistema->ordens.itens == NULL)
        return NULL;

    p   = sistema->ordens.itens;
    fim = p + sistema->ordens.quantidade;

    for (; p < fim; p++)
        if (p->id == id)
            return p;

    return NULL;
}

int alterarOrdem(SistemaAgua *sistema, int id, const OrdemServico *novosDados)
{
    OrdemServico *alvo;

    if (sistema == NULL || novosDados == NULL)
        return ERRO_PONTEIRO_NULO;

    alvo = buscarOrdem(sistema, id);
    if (alvo == NULL)
        return ERRO_NAO_ENCONTRADO;

    if (buscarEstacao(sistema, novosDados->idEstacao) == NULL)
        return ERRO_ESTACAO_INEXISTENTE;

    *alvo = *novosDados;
    alvo->id = id;
    finalizarString(alvo->dataAbertura, TAM_DATA);
    finalizarString(alvo->descricao, TAM_DESCRICAO);
    finalizarString(alvo->responsavel, TAM_RESPONSAVEL);
    return OK;
}

int removerOrdem(SistemaAgua *sistema, int id)
{
    OrdemServico *alvo, *fim;

    if (sistema == NULL)
        return ERRO_PONTEIRO_NULO;

    alvo = buscarOrdem(sistema, id);
    if (alvo == NULL)
        return ERRO_NAO_ENCONTRADO;

    fim = sistema->ordens.itens + sistema->ordens.quantidade;
    memmove(alvo, alvo + 1, (size_t)(fim - (alvo + 1)) * sizeof(OrdemServico));

    sistema->ordens.quantidade--;
    sistema->ordens.itens = encolherVetor(sistema->ordens.itens,
                                          &sistema->ordens.capacidade,
                                          sistema->ordens.quantidade,
                                          sizeof(OrdemServico));
    return OK;
}

/* ---------- matriz do relatorio ---------- */

/* uma linha por estacao, uma coluna por indicador
   tem que liberar depois com liberarMatriz */
float **gerarMatrizIndicadores(const SistemaAgua *sistema, int *linhas)
{
    float **matriz;
    int i, j;
    const RegistroQualidade *r, *fimR;
    int qtdEstacoes;

    if (linhas != NULL)
        *linhas = 0;

    if (sistema == NULL || linhas == NULL || sistema->estacoes.itens == NULL)
        return NULL;

    qtdEstacoes = sistema->estacoes.quantidade;
    if (qtdEstacoes == 0)
        return NULL;

    /* aloca as linhas */
    matriz = malloc((size_t)qtdEstacoes * sizeof(float *));
    if (matriz == NULL)
        return NULL;

    /* aloca as colunas de cada linha */
    for (i = 0; i < qtdEstacoes; i++) {
        matriz[i] = calloc(NUM_INDICADORES, sizeof(float));
        if (matriz[i] == NULL) {
            liberarMatriz(matriz, i);
            return NULL;
        }
    }

    /* soma os valores de cada amostra na linha da estacao */
    r    = sistema->registros.itens;
    fimR = (r != NULL) ? r + sistema->registros.quantidade : r;

    for (; r != NULL && r < fimR; r++) {
        for (i = 0; i < qtdEstacoes; i++) {
            if ((sistema->estacoes.itens + i)->id == r->idEstacao) {
                matriz[i][COL_MEDIA_PH]                += r->ph;
                matriz[i][COL_MEDIA_TURBIDEZ]          += r->turbidez;
                matriz[i][COL_MEDIA_CLORO]             += r->cloroResidual;
                matriz[i][COL_TOTAL_AMOSTRAS]          += 1.0f;
                matriz[i][COL_PERCENTUAL_CONFORMIDADE] += (float)r->dentroDoPadrao;
                break;
            }
        }
    }

    /* calcula medias e porcentagem */
    for (i = 0; i < qtdEstacoes; i++) {
        float total = matriz[i][COL_TOTAL_AMOSTRAS];
        if (total > 0.0f) {
            for (j = COL_MEDIA_PH; j <= COL_MEDIA_CLORO; j++)
                matriz[i][j] /= total;
            matriz[i][COL_PERCENTUAL_CONFORMIDADE] =
                matriz[i][COL_PERCENTUAL_CONFORMIDADE] * 100.0f / total;
        }
    }

    *linhas = qtdEstacoes;
    return matriz;
}

/* libera as linhas e depois o vetor de ponteiros */
void liberarMatriz(float **matriz, int linhas)
{
    int i;

    if (matriz == NULL)
        return;

    for (i = 0; i < linhas; i++)
        free(matriz[i]);

    free(matriz);
}

/* ---------- mensagens ---------- */

/* transforma o codigo de retorno em texto pro menu */
const char *mensagemErro(int codigo)
{
    if (codigo > 0)
        return "Operacao realizada com sucesso.";

    switch (codigo) {
        case OK:                       return "Operacao realizada com sucesso.";
        case ERRO_PONTEIRO_NULO:       return "Erro interno: ponteiro nulo.";
        case ERRO_MEMORIA:             return "Erro: memoria insuficiente.";
        case ERRO_NAO_ENCONTRADO:      return "Erro: registro nao encontrado.";
        case ERRO_ESTACAO_INEXISTENTE: return "Erro: estacao de tratamento inexistente.";
        default:                       return "Erro desconhecido.";
    }
}
