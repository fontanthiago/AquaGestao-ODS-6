/* estruturas.h - structs e funcoes do sistema de agua (ODS 6) */

#ifndef ESTRUTURAS_H
#define ESTRUTURAS_H

#include <stddef.h>

#define TAM_NOME         60
#define TAM_CIDADE       40
#define TAM_DATA         11   /* dd/mm/aaaa */
#define TAM_DESCRICAO   150
#define TAM_RESPONSAVEL  60

#define CAPACIDADE_INICIAL 4

/* limites de potabilidade (Portaria GM/MS 888/2021) */
#define PH_MIN        6.0f
#define PH_MAX        9.0f
#define TURBIDEZ_MAX  5.0f
#define CLORO_MIN     0.2f
#define CLORO_MAX     5.0f

/* retornos das funcoes (insercao retorna o id quando da certo) */
typedef enum {
    OK                       =  0,
    ERRO_PONTEIRO_NULO       = -1,
    ERRO_MEMORIA             = -2,
    ERRO_NAO_ENCONTRADO      = -3,
    ERRO_ESTACAO_INEXISTENTE = -4
} CodigoRetorno;

typedef enum {
    ESTACAO_INATIVA    = 0,
    ESTACAO_ATIVA      = 1,
    ESTACAO_MANUTENCAO = 2
} StatusEstacao;

typedef enum {
    PRIORIDADE_BAIXA   = 1,
    PRIORIDADE_MEDIA   = 2,
    PRIORIDADE_ALTA    = 3,
    PRIORIDADE_URGENTE = 4
} Prioridade;

typedef enum {
    OS_ABERTA       = 0,
    OS_EM_ANDAMENTO = 1,
    OS_CONCLUIDA    = 2,
    OS_CANCELADA    = 3
} StatusOrdem;

/* obs: as structs nao tem ponteiro dentro, da pra salvar direto com fwrite */

/* estacao de tratamento */
typedef struct {
    int           id;
    char          nome[TAM_NOME];
    char          cidade[TAM_CIDADE];
    float         capacidadeLitrosDia;
    int           populacaoAtendida;
    StatusEstacao status;
} EstacaoTratamento;

/* amostra de qualidade da agua */
typedef struct {
    int   id;
    int   idEstacao;
    char  data[TAM_DATA];
    float ph;
    float turbidez;             /* uT */
    float cloroResidual;        /* mg/L */
    int   coliformesPresentes;  /* 0 = nao, 1 = sim */
    int   dentroDoPadrao;       /* o sistema calcula */
} RegistroQualidade;

/* ordem de servico */
typedef struct {
    int         id;
    int         idEstacao;
    char        dataAbertura[TAM_DATA];
    char        descricao[TAM_DESCRICAO];
    char        responsavel[TAM_RESPONSAVEL];
    Prioridade  prioridade;
    StatusOrdem status;
} OrdemServico;

/* listas dinamicas */
typedef struct {
    EstacaoTratamento *itens;
    int quantidade;
    int capacidade;
    int proximoId;
} ListaEstacoes;

typedef struct {
    RegistroQualidade *itens;
    int quantidade;
    int capacidade;
    int proximoId;
} ListaRegistros;

typedef struct {
    OrdemServico *itens;
    int quantidade;
    int capacidade;
    int proximoId;
} ListaOrdens;

/* junta tudo, o main passa &sistema pras funcoes */
typedef struct {
    ListaEstacoes  estacoes;
    ListaRegistros registros;
    ListaOrdens    ordens;
} SistemaAgua;

/* colunas da matriz de relatorio */
typedef enum {
    COL_MEDIA_PH = 0,
    COL_MEDIA_TURBIDEZ,
    COL_MEDIA_CLORO,
    COL_TOTAL_AMOSTRAS,
    COL_PERCENTUAL_CONFORMIDADE,
    NUM_INDICADORES
} ColunaIndicador;

/* inicio e fim */
int  inicializarSistema(SistemaAgua *sistema);
void liberarSistema(SistemaAgua *sistema);

/* aumentar / diminuir vetor */
void *redimensionarVetor(void *vetor, int *capacidade, int necessario, size_t tamanhoItem);
void *encolherVetor(void *vetor, int *capacidade, int quantidade, size_t tamanhoItem);

/* usadas no carregamento do arquivo */
int  reservarEstacoes(SistemaAgua *sistema, int n);
int  reservarRegistros(SistemaAgua *sistema, int n);
int  reservarOrdens(SistemaAgua *sistema, int n);
void atualizarProximosIds(SistemaAgua *sistema);

/* estacoes */
int                inserirEstacao(SistemaAgua *sistema, const EstacaoTratamento *nova);
EstacaoTratamento *buscarEstacao(SistemaAgua *sistema, int id);
int                alterarEstacao(SistemaAgua *sistema, int id, const EstacaoTratamento *novosDados);
int                removerEstacao(SistemaAgua *sistema, int id);

/* registros */
int                inserirRegistro(SistemaAgua *sistema, const RegistroQualidade *novo);
RegistroQualidade *buscarRegistro(SistemaAgua *sistema, int id);
int                alterarRegistro(SistemaAgua *sistema, int id, const RegistroQualidade *novosDados);
int                removerRegistro(SistemaAgua *sistema, int id);
int                verificarPotabilidade(const RegistroQualidade *registro);

/* ordens */
int           inserirOrdem(SistemaAgua *sistema, const OrdemServico *nova);
OrdemServico *buscarOrdem(SistemaAgua *sistema, int id);
int           alterarOrdem(SistemaAgua *sistema, int id, const OrdemServico *novosDados);
int           removerOrdem(SistemaAgua *sistema, int id);

/* relatorio */
float **gerarMatrizIndicadores(const SistemaAgua *sistema, int *linhas);
void    liberarMatriz(float **matriz, int linhas);

const char *mensagemErro(int codigo);

#endif
