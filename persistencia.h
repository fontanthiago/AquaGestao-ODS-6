/* persistencia.h - gravacao e leitura dos dados em disco (FILE*) */

#ifndef PERSISTENCIA_H
#define PERSISTENCIA_H

#include <stddef.h>
#include "estruturas.h"

/* um arquivo binario por tipo de dado */
#define ARQ_ESTACOES  "estacoes.dat"
#define ARQ_REGISTROS "registros.dat"
#define ARQ_ORDENS    "ordens.dat"

/* codigos de erro de arquivo (continuam depois do CodigoRetorno de estruturas.h) */
typedef enum {
    ERRO_ARQUIVO_ABRIR      = -10,
    ERRO_ARQUIVO_LEITURA    = -11,
    ERRO_ARQUIVO_ESCRITA    = -12,
    ERRO_ARQUIVO_CORROMPIDO = -13,
    ERRO_ARGUMENTO_INVALIDO = -14
} CodigoArquivo;

/* ---------- carregar e salvar tudo ---------- */

/* chamar logo depois de inicializarSistema().
   Primeira execucao (sem arquivos) nao e erro: o sistema fica vazio.
   Se algum arquivo estiver corrompido, os .dat sao renomeados para
   .corrompido (nada e sobrescrito), o sistema fica vazio e retorna
   ERRO_ARQUIVO_CORROMPIDO. */
int carregarSistema(SistemaAgua *sistema);

/* chamar antes de liberarSistema(), ao encerrar.
   Grava em arquivo .tmp e so troca pelo original se deu tudo certo. */
int salvarSistema(const SistemaAgua *sistema);

/* ---------- acesso direto ao disco (fseek / ftell / rewind) ----------
   Mexem em UM registro do arquivo, sem carregar tudo na memoria.
   Todo registro comeca com "int id", e e por ele que a busca e feita.
   Depois de editar ou excluir direto no disco, chame carregarSistema()
   para a memoria acompanhar, e salvarSistema() ANTES se houver mudancas
   ainda nao gravadas. */

int buscarNoDisco(const char *arquivo, size_t tamanhoItem, int id, void *saida, long *posicao);
int editarNoDisco(const char *arquivo, size_t tamanhoItem, int id, const void *novo);
int excluirNoDisco(const char *arquivo, size_t tamanhoItem, int id);
int contarNoDisco(const char *arquivo, size_t tamanhoItem);

/* apaga todos os registros cujo int no byte "deslocamento" vale "valor".
   Retorna quantos foram apagados (>= 0) ou um codigo de erro (< 0). */
int excluirNoDiscoPorCampo(const char *arquivo, size_t tamanhoItem, size_t deslocamento, int valor);

/* versoes prontas para cada tipo */
int buscarEstacaoNoDisco(int id, EstacaoTratamento *saida, long *posicao);
int editarEstacaoNoDisco(int id, const EstacaoTratamento *novosDados);
int excluirEstacaoDoDisco(int id);   /* apaga tambem os registros e ordens dela */

int buscarRegistroNoDisco(int id, RegistroQualidade *saida, long *posicao);
int editarRegistroNoDisco(int id, const RegistroQualidade *novosDados);
int excluirRegistroDoDisco(int id);

int buscarOrdemNoDisco(int id, OrdemServico *saida, long *posicao);
int editarOrdemNoDisco(int id, const OrdemServico *novosDados);
int excluirOrdemDoDisco(int id);

/* texto para o menu (cai na mensagemErro() para os codigos antigos) */
const char *mensagemErroArquivo(int codigo);

#endif
