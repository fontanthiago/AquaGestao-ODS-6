/* persistencia.c - gravacao e leitura dos dados em arquivo binario
 *
 * Formato de cada arquivo:
 *   [CabecalhoArquivo][item 0][item 1][item 2]...
 * O cabecalho guarda uma assinatura, a versao, o tamanho de cada item e a
 * quantidade, para detectar arquivo corrompido ou de outra versao do programa.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stddef.h>
#include <errno.h>
#include "persistencia.h"

#define VERSAO_ARQUIVO      1
#define LIMITE_ITENS        1000000
#define ARQUIVO_INEXISTENTE 1      /* uso interno: arquivo ainda nao existe (1a execucao) */

typedef struct {
    char magia[4];       /* "AGUA" */
    int  versao;
    int  tamanhoItem;    /* sizeof da struct gravada */
    int  quantidade;
} CabecalhoArquivo;

/* ---------- funcoes de apoio ---------- */

/* escreve o cabecalho no inicio do arquivo (rewind + fwrite) */
static int escreverCabecalho(FILE *f, size_t tamanhoItem, int quantidade)
{
    CabecalhoArquivo cab;

    memset(&cab, 0, sizeof(cab));
    memcpy(cab.magia, "AGUA", 4);
    cab.versao      = VERSAO_ARQUIVO;
    cab.tamanhoItem = (int)tamanhoItem;
    cab.quantidade  = quantidade;

    rewind(f);
    if (fwrite(&cab, sizeof(cab), 1, f) != 1)
        return ERRO_ARQUIVO_ESCRITA;
    return OK;
}

/* abre o arquivo, confere o cabecalho e o tamanho total (fseek + ftell)
   e deixa o ponteiro logo depois do cabecalho, pronto para ler os itens.
   Retorna OK, ARQUIVO_INEXISTENTE ou um erro (e nesse caso ja fechou o arquivo) */
static int abrirValidando(const char *arquivo, size_t tamanhoItem, const char *modo,
                          FILE **saida, CabecalhoArquivo *cab)
{
    FILE *f;
    long tamanhoArquivo, esperado;

    *saida = NULL;

    f = fopen(arquivo, modo);
    if (f == NULL)
        return (errno == ENOENT) ? ARQUIVO_INEXISTENTE : ERRO_ARQUIVO_ABRIR;

    rewind(f);
    if (fread(cab, sizeof(*cab), 1, f) != 1 ||
        memcmp(cab->magia, "AGUA", 4) != 0 ||
        cab->versao != VERSAO_ARQUIVO ||
        cab->tamanhoItem != (int)tamanhoItem ||
        cab->quantidade < 0 || cab->quantidade > LIMITE_ITENS)
    {
        fclose(f);
        return ERRO_ARQUIVO_CORROMPIDO;
    }

    /* o tamanho do arquivo tem que bater com a quantidade do cabecalho */
    if (fseek(f, 0, SEEK_END) != 0 || (tamanhoArquivo = ftell(f)) < 0) {
        fclose(f);
        return ERRO_ARQUIVO_LEITURA;
    }
    esperado = (long)sizeof(*cab) + (long)cab->quantidade * (long)tamanhoItem;
    if (tamanhoArquivo != esperado) {
        fclose(f);
        return ERRO_ARQUIVO_CORROMPIDO;
    }

    if (fseek(f, (long)sizeof(*cab), SEEK_SET) != 0) {
        fclose(f);
        return ERRO_ARQUIVO_LEITURA;
    }

    *saida = f;
    return OK;
}

/* grava um vetor inteiro. Escreve em "arquivo.tmp" e so troca pelo original
   no final, entao uma falha no meio nao estraga o arquivo antigo */
static int gravarArquivo(const char *arquivo, const void *itens, int quantidade, size_t tamanhoItem)
{
    char temporario[256];
    FILE *f;
    int r;

    if (arquivo == NULL || quantidade < 0 || (quantidade > 0 && itens == NULL))
        return ERRO_PONTEIRO_NULO;

    snprintf(temporario, sizeof(temporario), "%s.tmp", arquivo);

    f = fopen(temporario, "wb");
    if (f == NULL)
        return ERRO_ARQUIVO_ABRIR;

    r = escreverCabecalho(f, tamanhoItem, quantidade);
    if (r == OK && quantidade > 0 &&
        fwrite(itens, tamanhoItem, (size_t)quantidade, f) != (size_t)quantidade)
        r = ERRO_ARQUIVO_ESCRITA;

    if (fclose(f) != 0 && r == OK)
        r = ERRO_ARQUIVO_ESCRITA;

    if (r != OK) {
        remove(temporario);
        return r;
    }

    remove(arquivo);   /* no Windows o rename nao sobrescreve */
    if (rename(temporario, arquivo) != 0)
        return ERRO_ARQUIVO_ESCRITA;
    return OK;
}

/* percorre os itens a partir da posicao atual procurando o id.
   Devolve em "posicao" o byte (ftell) onde o registro comeca */
static int procurarPosicao(FILE *f, const CabecalhoArquivo *cab, size_t tamanhoItem,
                           int id, void *buffer, long *posicao)
{
    int i, idLido;
    long pos;

    for (i = 0; i < cab->quantidade; i++) {
        pos = ftell(f);
        if (pos < 0 || fread(buffer, tamanhoItem, 1, f) != 1)
            return ERRO_ARQUIVO_LEITURA;

        memcpy(&idLido, buffer, sizeof(int));   /* id e sempre o primeiro campo */
        if (idLido == id) {
            *posicao = pos;
            return OK;
        }
    }
    return ERRO_NAO_ENCONTRADO;
}

/* ---------- carregar (na inicializacao) ---------- */
/* ordem: abrir -> reservar -> fread -> ajustar quantidade (atualizarProximosIds fica no final) */

static int carregarEstacoes(SistemaAgua *sistema)
{
    FILE *f;
    CabecalhoArquivo cab;
    int r;

    r = abrirValidando(ARQ_ESTACOES, sizeof(EstacaoTratamento), "rb", &f, &cab);
    if (r == ARQUIVO_INEXISTENTE) { sistema->estacoes.quantidade = 0; return OK; }
    if (r != OK) return r;

    r = reservarEstacoes(sistema, cab.quantidade);
    if (r == OK && cab.quantidade > 0 &&
        fread(sistema->estacoes.itens, sizeof(EstacaoTratamento),
              (size_t)cab.quantidade, f) != (size_t)cab.quantidade)
        r = ERRO_ARQUIVO_LEITURA;

    fclose(f);
    if (r == OK) sistema->estacoes.quantidade = cab.quantidade;
    return r;
}

static int carregarRegistros(SistemaAgua *sistema)
{
    FILE *f;
    CabecalhoArquivo cab;
    int r;

    r = abrirValidando(ARQ_REGISTROS, sizeof(RegistroQualidade), "rb", &f, &cab);
    if (r == ARQUIVO_INEXISTENTE) { sistema->registros.quantidade = 0; return OK; }
    if (r != OK) return r;

    r = reservarRegistros(sistema, cab.quantidade);
    if (r == OK && cab.quantidade > 0 &&
        fread(sistema->registros.itens, sizeof(RegistroQualidade),
              (size_t)cab.quantidade, f) != (size_t)cab.quantidade)
        r = ERRO_ARQUIVO_LEITURA;

    fclose(f);
    if (r == OK) sistema->registros.quantidade = cab.quantidade;
    return r;
}

static int carregarOrdens(SistemaAgua *sistema)
{
    FILE *f;
    CabecalhoArquivo cab;
    int r;

    r = abrirValidando(ARQ_ORDENS, sizeof(OrdemServico), "rb", &f, &cab);
    if (r == ARQUIVO_INEXISTENTE) { sistema->ordens.quantidade = 0; return OK; }
    if (r != OK) return r;

    r = reservarOrdens(sistema, cab.quantidade);
    if (r == OK && cab.quantidade > 0 &&
        fread(sistema->ordens.itens, sizeof(OrdemServico),
              (size_t)cab.quantidade, f) != (size_t)cab.quantidade)
        r = ERRO_ARQUIVO_LEITURA;

    fclose(f);
    if (r == OK) sistema->ordens.quantidade = cab.quantidade;
    return r;
}

/* arquivo com problema: guarda os tres como .corrompido para o salvamento
   do final do programa nao apagar nada que ainda de pra aproveitar */
static void guardarArquivosCorrompidos(void)
{
    const char *nomes[3] = { ARQ_ESTACOES, ARQ_REGISTROS, ARQ_ORDENS };
    char destino[256];
    FILE *f;
    int i;

    for (i = 0; i < 3; i++) {
        f = fopen(nomes[i], "rb");
        if (f == NULL)
            continue;
        fclose(f);

        snprintf(destino, sizeof(destino), "%s.corrompido", nomes[i]);
        remove(destino);
        rename(nomes[i], destino);
    }
}

int carregarSistema(SistemaAgua *sistema)
{
    int r;

    if (sistema == NULL)
        return ERRO_PONTEIRO_NULO;

    r = carregarEstacoes(sistema);
    if (r == OK) r = carregarRegistros(sistema);
    if (r == OK) r = carregarOrdens(sistema);

    if (r != OK) {
        /* comeca vazio; so mexe nos arquivos se o problema foi o conteudo deles */
        sistema->estacoes.quantidade  = 0;
        sistema->registros.quantidade = 0;
        sistema->ordens.quantidade    = 0;
        if (r == ERRO_ARQUIVO_CORROMPIDO || r == ERRO_ARQUIVO_LEITURA)
            guardarArquivosCorrompidos();
    }

    atualizarProximosIds(sistema);
    return r;
}

/* ---------- salvar (ao encerrar) ---------- */

int salvarSistema(const SistemaAgua *sistema)
{
    int r;

    if (sistema == NULL)
        return ERRO_PONTEIRO_NULO;

    r = gravarArquivo(ARQ_ESTACOES, sistema->estacoes.itens,
                      sistema->estacoes.quantidade, sizeof(EstacaoTratamento));
    if (r != OK) return r;

    r = gravarArquivo(ARQ_REGISTROS, sistema->registros.itens,
                      sistema->registros.quantidade, sizeof(RegistroQualidade));
    if (r != OK) return r;

    return gravarArquivo(ARQ_ORDENS, sistema->ordens.itens,
                         sistema->ordens.quantidade, sizeof(OrdemServico));
}

/* ---------- acesso direto ao disco ---------- */

/* acha o registro pelo id e copia para "saida" (pode ser NULL).
   "posicao" (pode ser NULL) recebe o byte onde ele comeca no arquivo */
int buscarNoDisco(const char *arquivo, size_t tamanhoItem, int id, void *saida, long *posicao)
{
    FILE *f;
    CabecalhoArquivo cab;
    void *buffer;
    long pos = 0;
    int r;

    if (arquivo == NULL || tamanhoItem == 0)
        return ERRO_ARGUMENTO_INVALIDO;

    r = abrirValidando(arquivo, tamanhoItem, "rb", &f, &cab);
    if (r == ARQUIVO_INEXISTENTE) return ERRO_NAO_ENCONTRADO;
    if (r != OK) return r;

    buffer = malloc(tamanhoItem);
    if (buffer == NULL) {
        fclose(f);
        return ERRO_MEMORIA;
    }

    r = procurarPosicao(f, &cab, tamanhoItem, id, buffer, &pos);
    if (r == OK) {
        if (saida != NULL)   memcpy(saida, buffer, tamanhoItem);
        if (posicao != NULL) *posicao = pos;
    }

    free(buffer);
    fclose(f);
    return r;
}

/* sobrescreve o registro no proprio arquivo (fseek ate a posicao + fwrite).
   O id do registro novo tem que ser igual ao id procurado */
int editarNoDisco(const char *arquivo, size_t tamanhoItem, int id, const void *novo)
{
    FILE *f;
    CabecalhoArquivo cab;
    void *buffer;
    long pos = 0;
    int r, idNovo;

    if (arquivo == NULL || novo == NULL || tamanhoItem == 0)
        return ERRO_ARGUMENTO_INVALIDO;

    memcpy(&idNovo, novo, sizeof(int));
    if (idNovo != id)
        return ERRO_ARGUMENTO_INVALIDO;

    r = abrirValidando(arquivo, tamanhoItem, "rb+", &f, &cab);
    if (r == ARQUIVO_INEXISTENTE) return ERRO_NAO_ENCONTRADO;
    if (r != OK) return r;

    buffer = malloc(tamanhoItem);
    if (buffer == NULL) {
        fclose(f);
        return ERRO_MEMORIA;
    }

    r = procurarPosicao(f, &cab, tamanhoItem, id, buffer, &pos);
    if (r == OK) {
        if (fseek(f, pos, SEEK_SET) != 0 ||
            fwrite(novo, tamanhoItem, 1, f) != 1 ||
            fflush(f) != 0)
            r = ERRO_ARQUIVO_ESCRITA;
    }

    free(buffer);
    if (fclose(f) != 0 && r == OK)
        r = ERRO_ARQUIVO_ESCRITA;
    return r;
}

/* copia para um arquivo temporario todos os registros menos os que tem o
   campo int (em "deslocamento") igual a "valor"; no final corrige a
   quantidade no cabecalho (rewind) e troca os arquivos */
int excluirNoDiscoPorCampo(const char *arquivo, size_t tamanhoItem, size_t deslocamento, int valor)
{
    FILE *entrada = NULL, *saida;
    CabecalhoArquivo cab;
    char temporario[256];
    void *buffer;
    int r, i, campo, mantidos = 0, removidos = 0;

    if (arquivo == NULL || tamanhoItem == 0 || deslocamento + sizeof(int) > tamanhoItem)
        return ERRO_ARGUMENTO_INVALIDO;

    r = abrirValidando(arquivo, tamanhoItem, "rb", &entrada, &cab);
    if (r == ARQUIVO_INEXISTENTE) return 0;
    if (r != OK) return r;

    snprintf(temporario, sizeof(temporario), "%s.tmp", arquivo);
    buffer = malloc(tamanhoItem);
    saida  = fopen(temporario, "wb");

    if (buffer == NULL)      r = ERRO_MEMORIA;
    else if (saida == NULL)  r = ERRO_ARQUIVO_ABRIR;
    else                     r = escreverCabecalho(saida, tamanhoItem, cab.quantidade);

    for (i = 0; r == OK && i < cab.quantidade; i++) {
        if (fread(buffer, tamanhoItem, 1, entrada) != 1) {
            r = ERRO_ARQUIVO_LEITURA;
            break;
        }
        memcpy(&campo, (char *)buffer + deslocamento, sizeof(int));
        if (campo == valor) {
            removidos++;
            continue;
        }
        if (fwrite(buffer, tamanhoItem, 1, saida) != 1) {
            r = ERRO_ARQUIVO_ESCRITA;
            break;
        }
        mantidos++;
    }

    if (r == OK)
        r = escreverCabecalho(saida, tamanhoItem, mantidos);   /* rewind + quantidade final */

    free(buffer);
    fclose(entrada);
    if (saida != NULL && fclose(saida) != 0 && r == OK)
        r = ERRO_ARQUIVO_ESCRITA;

    if (r != OK || removidos == 0) {
        remove(temporario);
        return (r != OK) ? r : 0;
    }

    remove(arquivo);   /* no Windows o rename nao sobrescreve */
    if (rename(temporario, arquivo) != 0)
        return ERRO_ARQUIVO_ESCRITA;
    return removidos;
}

/* exclui um registro pelo id */
int excluirNoDisco(const char *arquivo, size_t tamanhoItem, int id)
{
    int r = excluirNoDiscoPorCampo(arquivo, tamanhoItem, 0, id);   /* id esta no byte 0 */

    if (r < 0)  return r;
    if (r == 0) return ERRO_NAO_ENCONTRADO;
    return OK;
}

/* quantos registros o arquivo tem (so le o cabecalho) */
int contarNoDisco(const char *arquivo, size_t tamanhoItem)
{
    FILE *f;
    CabecalhoArquivo cab;
    int r;

    if (arquivo == NULL || tamanhoItem == 0)
        return ERRO_ARGUMENTO_INVALIDO;

    r = abrirValidando(arquivo, tamanhoItem, "rb", &f, &cab);
    if (r == ARQUIVO_INEXISTENTE) return 0;
    if (r != OK) return r;

    fclose(f);
    return cab.quantidade;
}

/* ---------- versoes para cada tipo ---------- */

int buscarEstacaoNoDisco(int id, EstacaoTratamento *saida, long *posicao)
{
    return buscarNoDisco(ARQ_ESTACOES, sizeof(EstacaoTratamento), id, saida, posicao);
}

int editarEstacaoNoDisco(int id, const EstacaoTratamento *novosDados)
{
    EstacaoTratamento copia;

    if (novosDados == NULL)
        return ERRO_PONTEIRO_NULO;

    copia = *novosDados;
    copia.id = id;
    copia.nome[TAM_NOME - 1]     = '\0';
    copia.cidade[TAM_CIDADE - 1] = '\0';
    return editarNoDisco(ARQ_ESTACOES, sizeof(copia), id, &copia);
}

/* apaga a estacao e tudo que depende dela (igual a removerEstacao da memoria) */
int excluirEstacaoDoDisco(int id)
{
    int r;

    r = buscarEstacaoNoDisco(id, NULL, NULL);
    if (r != OK) return r;

    r = excluirNoDiscoPorCampo(ARQ_REGISTROS, sizeof(RegistroQualidade),
                               offsetof(RegistroQualidade, idEstacao), id);
    if (r < 0) return r;

    r = excluirNoDiscoPorCampo(ARQ_ORDENS, sizeof(OrdemServico),
                               offsetof(OrdemServico, idEstacao), id);
    if (r < 0) return r;

    return excluirNoDisco(ARQ_ESTACOES, sizeof(EstacaoTratamento), id);
}

int buscarRegistroNoDisco(int id, RegistroQualidade *saida, long *posicao)
{
    return buscarNoDisco(ARQ_REGISTROS, sizeof(RegistroQualidade), id, saida, posicao);
}

int editarRegistroNoDisco(int id, const RegistroQualidade *novosDados)
{
    RegistroQualidade copia;

    if (novosDados == NULL)
        return ERRO_PONTEIRO_NULO;

    if (buscarEstacaoNoDisco(novosDados->idEstacao, NULL, NULL) != OK)
        return ERRO_ESTACAO_INEXISTENTE;

    copia = *novosDados;
    copia.id = id;
    copia.coliformesPresentes = copia.coliformesPresentes ? 1 : 0;
    copia.dentroDoPadrao = verificarPotabilidade(&copia);   /* recalcula, igual alterarRegistro */
    copia.data[TAM_DATA - 1] = '\0';
    return editarNoDisco(ARQ_REGISTROS, sizeof(copia), id, &copia);
}

int excluirRegistroDoDisco(int id)
{
    return excluirNoDisco(ARQ_REGISTROS, sizeof(RegistroQualidade), id);
}

int buscarOrdemNoDisco(int id, OrdemServico *saida, long *posicao)
{
    return buscarNoDisco(ARQ_ORDENS, sizeof(OrdemServico), id, saida, posicao);
}

int editarOrdemNoDisco(int id, const OrdemServico *novosDados)
{
    OrdemServico copia;

    if (novosDados == NULL)
        return ERRO_PONTEIRO_NULO;

    if (buscarEstacaoNoDisco(novosDados->idEstacao, NULL, NULL) != OK)
        return ERRO_ESTACAO_INEXISTENTE;

    copia = *novosDados;
    copia.id = id;
    copia.dataAbertura[TAM_DATA - 1]         = '\0';
    copia.descricao[TAM_DESCRICAO - 1]       = '\0';
    copia.responsavel[TAM_RESPONSAVEL - 1]   = '\0';
    return editarNoDisco(ARQ_ORDENS, sizeof(copia), id, &copia);
}

int excluirOrdemDoDisco(int id)
{
    return excluirNoDisco(ARQ_ORDENS, sizeof(OrdemServico), id);
}

/* ---------- mensagens ---------- */

const char *mensagemErroArquivo(int codigo)
{
    switch (codigo) {
        case ERRO_ARQUIVO_ABRIR:      return "Erro: nao foi possivel abrir o arquivo.";
        case ERRO_ARQUIVO_LEITURA:    return "Erro: falha ao ler o arquivo.";
        case ERRO_ARQUIVO_ESCRITA:    return "Erro: falha ao gravar o arquivo.";
        case ERRO_ARQUIVO_CORROMPIDO: return "Erro: arquivo corrompido ou de outra versao (copia guardada como .corrompido).";
        case ERRO_ARGUMENTO_INVALIDO: return "Erro: argumento invalido.";
        default:                      return mensagemErro(codigo);
    }
}
