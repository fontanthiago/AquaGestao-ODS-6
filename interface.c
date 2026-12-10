/* interface.c - menus, telas e fluxo de cada operacao */

#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "interface.h"
#include "validacao.h"
#include "persistencia.h"

#define TAM_ARRAY(a) ((int)(sizeof(a) / sizeof((a)[0])))

/* pede um campo: se cancelou (/c) avisa e sai da funcao; se acabou a entrada, sai quieto */
#define PEDIR(chamada)                                              \
    do {                                                            \
        int _r = (chamada);                                         \
        if (_r != ENTRADA_OK) {                                     \
            if (_r == ENTRADA_CANCELADA)                            \
                puts("  Operacao cancelada.");                      \
            return;                                                 \
        }                                                           \
    } while (0)

/* ---------- textos dos enums ---------- */

static const char *textoStatusEstacao(int s)
{
    switch (s) {
        case ESTACAO_INATIVA:    return "Inativa";
        case ESTACAO_ATIVA:      return "Ativa";
        case ESTACAO_MANUTENCAO: return "Manutencao";
        default:                 return "?";
    }
}

static const char *textoPrioridade(int p)
{
    switch (p) {
        case PRIORIDADE_BAIXA:   return "Baixa";
        case PRIORIDADE_MEDIA:   return "Media";
        case PRIORIDADE_ALTA:    return "Alta";
        case PRIORIDADE_URGENTE: return "Urgente";
        default:                 return "?";
    }
}

static const char *textoStatusOrdem(int s)
{
    switch (s) {
        case OS_ABERTA:       return "Aberta";
        case OS_EM_ANDAMENTO: return "Em andamento";
        case OS_CONCLUIDA:    return "Concluida";
        case OS_CANCELADA:    return "Cancelada";
        default:              return "?";
    }
}

/* diz quais parametros reprovaram a amostra */
static void motivosForaDoPadrao(const RegistroQualidade *r, char *saida, size_t tam)
{
    const char *motivos[4];
    int i, n = 0;
    size_t usado = 0;

    if (r->ph < PH_MIN || r->ph > PH_MAX)                          motivos[n++] = "pH";
    if (r->turbidez < 0.0f || r->turbidez > TURBIDEZ_MAX)          motivos[n++] = "turbidez";
    if (r->cloroResidual < CLORO_MIN || r->cloroResidual > CLORO_MAX) motivos[n++] = "cloro";
    if (r->coliformesPresentes)                                    motivos[n++] = "coliformes";

    saida[0] = '\0';
    for (i = 0; i < n; i++) {
        int escrito = snprintf(saida + usado, tam - usado, "%s%s", i ? ", " : "", motivos[i]);
        if (escrito < 0 || (size_t)escrito >= tam - usado) break;
        usado += (size_t)escrito;
    }
}

/* ---------- impressao ---------- */

static void imprimirDetalheEstacao(const EstacaoTratamento *e)
{
    printf("\n  ID:                 %d\n", e->id);
    printf("  Nome:               %s\n", e->nome);
    printf("  Cidade:             %s\n", e->cidade);
    printf("  Capacidade:         %.0f litros/dia\n", (double)e->capacidadeLitrosDia);
    printf("  Populacao atendida: %d\n", e->populacaoAtendida);
    printf("  Status:             %s\n", textoStatusEstacao(e->status));
}

static void imprimirDetalheRegistro(const RegistroQualidade *r)
{
    char motivos[64];

    printf("\n  ID:            %d\n", r->id);
    printf("  Estacao:       %d\n", r->idEstacao);
    printf("  Data:          %s\n", r->data);
    printf("  pH:            %.2f\n", (double)r->ph);
    printf("  Turbidez:      %.2f uT\n", (double)r->turbidez);
    printf("  Cloro residual:%.2f mg/L\n", (double)r->cloroResidual);
    printf("  Coliformes:    %s\n", r->coliformesPresentes ? "presentes" : "ausentes");
    if (r->dentroDoPadrao) {
        printf("  Resultado:     DENTRO do padrao\n");
    } else {
        motivosForaDoPadrao(r, motivos, sizeof(motivos));
        printf("  Resultado:     FORA do padrao (%s)\n", motivos);
    }
}

static void imprimirDetalheOrdem(const OrdemServico *o)
{
    printf("\n  ID:           %d\n", o->id);
    printf("  Estacao:      %d\n", o->idEstacao);
    printf("  Abertura:     %s\n", o->dataAbertura);
    printf("  Descricao:    %s\n", o->descricao);
    printf("  Responsavel:  %s\n", o->responsavel);
    printf("  Prioridade:   %s\n", textoPrioridade(o->prioridade));
    printf("  Status:       %s\n", textoStatusOrdem(o->status));
}

static void imprimirTabelaEstacoes(const SistemaAgua *s)
{
    const EstacaoTratamento *p, *fim;

    if (s->estacoes.itens == NULL || s->estacoes.quantidade == 0) {
        puts("\n  (nenhuma estacao cadastrada)");
        return;
    }
    printf("\n%-4s %-28s %-18s %17s %11s  %s\n",
           "ID", "Nome", "Cidade", "Capacidade L/dia", "Populacao", "Status");
    fim = s->estacoes.itens + s->estacoes.quantidade;
    for (p = s->estacoes.itens; p < fim; p++)
        printf("%-4d %-28.28s %-18.18s %17.0f %11d  %s\n", p->id, p->nome, p->cidade,
               (double)p->capacidadeLitrosDia, p->populacaoAtendida,
               textoStatusEstacao(p->status));
}

static void imprimirCabecalhoRegistros(void)
{
    printf("\n%-4s %-4s %-10s %6s %9s %7s  %-10s %s\n",
           "ID", "Est.", "Data", "pH", "Turbidez", "Cloro", "Coliformes", "Resultado");
}

static void imprimirLinhaRegistro(const RegistroQualidade *p)
{
    printf("%-4d %-4d %-10s %6.2f %9.2f %7.2f  %-10s %s\n", p->id, p->idEstacao, p->data,
           (double)p->ph, (double)p->turbidez, (double)p->cloroResidual,
           p->coliformesPresentes ? "presentes" : "ausentes",
           p->dentroDoPadrao ? "OK" : "FORA DO PADRAO");
}

static void imprimirTabelaRegistros(const SistemaAgua *s)
{
    const RegistroQualidade *p, *fim;

    if (s->registros.itens == NULL || s->registros.quantidade == 0) {
        puts("\n  (nenhuma amostra registrada)");
        return;
    }
    imprimirCabecalhoRegistros();
    fim = s->registros.itens + s->registros.quantidade;
    for (p = s->registros.itens; p < fim; p++)
        imprimirLinhaRegistro(p);
}

static void imprimirCabecalhoOrdens(void)
{
    printf("\n%-4s %-4s %-10s %-8s %-13s %-16s %s\n",
           "ID", "Est.", "Abertura", "Prior.", "Status", "Responsavel", "Descricao");
}

static void imprimirLinhaOrdem(const OrdemServico *p)
{
    printf("%-4d %-4d %-10s %-8s %-13s %-16.16s %.40s\n", p->id, p->idEstacao, p->dataAbertura,
           textoPrioridade(p->prioridade), textoStatusOrdem(p->status),
           p->responsavel, p->descricao);
}

static void imprimirTabelaOrdens(const SistemaAgua *s)
{
    const OrdemServico *p, *fim;

    if (s->ordens.itens == NULL || s->ordens.quantidade == 0) {
        puts("\n  (nenhuma ordem de servico)");
        return;
    }
    imprimirCabecalhoOrdens();
    fim = s->ordens.itens + s->ordens.quantidade;
    for (p = s->ordens.itens; p < fim; p++)
        imprimirLinhaOrdem(p);
}

/* ---------- apoio das telas ---------- */

/* quantos registros e ordens pertencem a uma estacao */
static void contarDependentes(const SistemaAgua *s, int idEstacao, int *registros, int *ordens)
{
    const RegistroQualidade *r, *fimR;
    const OrdemServico *o, *fimO;

    *registros = 0;
    *ordens = 0;

    if (s->registros.itens != NULL) {
        fimR = s->registros.itens + s->registros.quantidade;
        for (r = s->registros.itens; r < fimR; r++)
            if (r->idEstacao == idEstacao) (*registros)++;
    }
    if (s->ordens.itens != NULL) {
        fimO = s->ordens.itens + s->ordens.quantidade;
        for (o = s->ordens.itens; o < fimO; o++)
            if (o->idEstacao == idEstacao) (*ordens)++;
    }
}

/* pede o id de uma estacao e so aceita um que exista */
static int lerIdEstacao(SistemaAgua *s, int *id, ModoEntrada modo)
{
    int tmp = *id, r;

    for (;;) {
        r = lerInteiro("ID da estacao", 1, INT_MAX, &tmp, modo);
        if (r != ENTRADA_OK)
            return r;
        if (buscarEstacao(s, tmp) != NULL) {
            *id = tmp;
            return ENTRADA_OK;
        }
        printf("  Nao existe estacao com ID %d. Confira a lista acima ou digite /c.\n", tmp);
        if (modo == ENTRADA_MANTER)
            modo = ENTRADA_OBRIGATORIA;   /* o valor antigo nao serve mais */
    }
}

/* ======================================================================
 *  ESTACOES
 * ====================================================================== */

static void acaoCadastrarEstacao(SistemaAgua *s)
{
    EstacaoTratamento e;
    int status = ESTACAO_ATIVA, id;

    memset(&e, 0, sizeof(e));
    puts("\n-- Cadastrar estacao (digite /c em qualquer campo para cancelar) --");
    PEDIR(lerTexto("Nome", e.nome, TAM_NOME, ENTRADA_OBRIGATORIA));
    PEDIR(lerTexto("Cidade", e.cidade, TAM_CIDADE, ENTRADA_OBRIGATORIA));
    PEDIR(lerDecimal("Capacidade em litros/dia", 1.0f, 1.0e10f, &e.capacidadeLitrosDia, ENTRADA_OBRIGATORIA));
    PEDIR(lerInteiro("Populacao atendida", 0, 100000000, &e.populacaoAtendida, ENTRADA_OBRIGATORIA));
    puts("  Status: 0 = Inativa, 1 = Ativa, 2 = Em manutencao");
    PEDIR(lerInteiro("Status", 0, 2, &status, ENTRADA_MANTER));
    e.status = (StatusEstacao)status;

    id = inserirEstacao(s, &e);
    if (id > 0) printf("  Estacao cadastrada com ID %d.\n", id);
    else        printf("  %s\n", mensagemErro(id));
}

static void acaoConsultarEstacao(SistemaAgua *s)
{
    int id = 0, regs, ords;
    EstacaoTratamento *e;

    puts("\n-- Consultar estacao --");
    PEDIR(lerInteiro("ID da estacao", 1, INT_MAX, &id, ENTRADA_OBRIGATORIA));

    e = buscarEstacao(s, id);
    if (e == NULL) {
        printf("  %s\n", mensagemErro(ERRO_NAO_ENCONTRADO));
        return;
    }
    imprimirDetalheEstacao(e);
    contarDependentes(s, id, &regs, &ords);
    printf("  Amostras registradas: %d | Ordens de servico: %d\n", regs, ords);
}

static void acaoAlterarEstacao(SistemaAgua *s)
{
    int id = 0, status, r;
    EstacaoTratamento *atual, novo;

    puts("\n-- Alterar estacao --");
    PEDIR(lerInteiro("ID da estacao", 1, INT_MAX, &id, ENTRADA_OBRIGATORIA));

    atual = buscarEstacao(s, id);
    if (atual == NULL) {
        printf("  %s\n", mensagemErro(ERRO_NAO_ENCONTRADO));
        return;
    }
    novo = *atual;                      /* edita uma copia; so grava no final */

    puts("  (Enter mantem o valor entre [ ]; /c cancela)");
    PEDIR(lerTexto("Nome", novo.nome, TAM_NOME, ENTRADA_MANTER));
    PEDIR(lerTexto("Cidade", novo.cidade, TAM_CIDADE, ENTRADA_MANTER));
    PEDIR(lerDecimal("Capacidade em litros/dia", 1.0f, 1.0e10f, &novo.capacidadeLitrosDia, ENTRADA_MANTER));
    PEDIR(lerInteiro("Populacao atendida", 0, 100000000, &novo.populacaoAtendida, ENTRADA_MANTER));
    puts("  Status: 0 = Inativa, 1 = Ativa, 2 = Em manutencao");
    status = novo.status;
    PEDIR(lerInteiro("Status", 0, 2, &status, ENTRADA_MANTER));
    novo.status = (StatusEstacao)status;

    r = alterarEstacao(s, id, &novo);
    printf("  %s\n", r == OK ? "Estacao alterada." : mensagemErro(r));
}

static void acaoExcluirEstacao(SistemaAgua *s)
{
    int id = 0, regs, ords, r;
    EstacaoTratamento *e;

    puts("\n-- Excluir estacao --");
    PEDIR(lerInteiro("ID da estacao", 1, INT_MAX, &id, ENTRADA_OBRIGATORIA));

    e = buscarEstacao(s, id);
    if (e == NULL) {
        printf("  %s\n", mensagemErro(ERRO_NAO_ENCONTRADO));
        return;
    }
    imprimirDetalheEstacao(e);
    contarDependentes(s, id, &regs, &ords);
    if (regs > 0 || ords > 0)
        printf("\n  ATENCAO: tambem serao excluidas %d amostra(s) e %d ordem(ns) de servico dela.\n", regs, ords);

    if (!confirmar("Confirma a exclusao?")) {
        puts("  Exclusao cancelada.");
        return;
    }
    r = removerEstacao(s, id);
    printf("  %s\n", r == OK ? "Estacao excluida." : mensagemErro(r));
}

static void acaoListarEstacoes(SistemaAgua *s)
{
    puts("\n-- Estacoes cadastradas --");
    imprimirTabelaEstacoes(s);
}

/* ======================================================================
 *  REGISTROS DE QUALIDADE
 * ====================================================================== */

/* depois de uma amostra reprovada: oferece abrir a ordem de servico na hora */
static void abrirOrdemCorretiva(SistemaAgua *s, const RegistroQualidade *reg)
{
    OrdemServico o;
    int prioridade = PRIORIDADE_ALTA, id;

    memset(&o, 0, sizeof(o));
    o.idEstacao = reg->idEstacao;
    snprintf(o.dataAbertura, sizeof(o.dataAbertura), "%s", reg->data);
    snprintf(o.descricao, sizeof(o.descricao), "Corrigir qualidade da agua (amostra #%d)", reg->id);
    o.status = OS_ABERTA;

    PEDIR(lerTexto("Responsavel pela ordem", o.responsavel, TAM_RESPONSAVEL, ENTRADA_OBRIGATORIA));
    puts("  Prioridade: 1 = Baixa, 2 = Media, 3 = Alta, 4 = Urgente");
    PEDIR(lerInteiro("Prioridade", 1, 4, &prioridade, ENTRADA_MANTER));
    o.prioridade = (Prioridade)prioridade;

    id = inserirOrdem(s, &o);
    if (id > 0) printf("  Ordem de servico #%d aberta.\n", id);
    else        printf("  %s\n", mensagemErro(id));
}

static void acaoCadastrarRegistro(SistemaAgua *s)
{
    RegistroQualidade r, copia;
    RegistroQualidade *novo;
    char motivos[64];
    int coliformes = 0, id;

    if (s->estacoes.quantidade == 0) {
        puts("\n  Cadastre uma estacao antes de registrar amostras.");
        return;
    }

    memset(&r, 0, sizeof(r));
    puts("\n-- Registrar amostra de qualidade (digite /c em qualquer campo para cancelar) --");
    imprimirTabelaEstacoes(s);
    puts("");
    PEDIR(lerIdEstacao(s, &r.idEstacao, ENTRADA_OBRIGATORIA));
    PEDIR(lerData("Data da coleta", r.data, sizeof(r.data), ENTRADA_OBRIGATORIA));
    PEDIR(lerDecimal("pH", 0.0f, 14.0f, &r.ph, ENTRADA_OBRIGATORIA));
    PEDIR(lerDecimal("Turbidez em uT", 0.0f, 1000.0f, &r.turbidez, ENTRADA_OBRIGATORIA));
    PEDIR(lerDecimal("Cloro residual em mg/L", 0.0f, 100.0f, &r.cloroResidual, ENTRADA_OBRIGATORIA));
    PEDIR(lerSimNao("Coliformes presentes?", &coliformes, ENTRADA_OBRIGATORIA));
    r.coliformesPresentes = coliformes;

    id = inserirRegistro(s, &r);
    if (id <= 0) {
        printf("  %s\n", mensagemErro(id));
        return;
    }
    printf("  Amostra registrada com ID %d.\n", id);

    novo = buscarRegistro(s, id);
    if (novo == NULL)
        return;
    if (novo->dentroDoPadrao) {
        puts("  Resultado: DENTRO do padrao de potabilidade.");
        return;
    }

    copia = *novo;
    motivosForaDoPadrao(&copia, motivos, sizeof(motivos));
    printf("  Resultado: FORA do padrao (%s).\n", motivos);
    if (confirmar("Abrir uma ordem de servico corretiva agora?"))
        abrirOrdemCorretiva(s, &copia);
}

static void acaoConsultarRegistro(SistemaAgua *s)
{
    int id = 0;
    RegistroQualidade *r;

    puts("\n-- Consultar amostra --");
    PEDIR(lerInteiro("ID da amostra", 1, INT_MAX, &id, ENTRADA_OBRIGATORIA));

    r = buscarRegistro(s, id);
    if (r == NULL) {
        printf("  %s\n", mensagemErro(ERRO_NAO_ENCONTRADO));
        return;
    }
    imprimirDetalheRegistro(r);
}

static void acaoAlterarRegistro(SistemaAgua *s)
{
    int id = 0, coliformes, r;
    RegistroQualidade *atual, novo;

    puts("\n-- Alterar amostra --");
    PEDIR(lerInteiro("ID da amostra", 1, INT_MAX, &id, ENTRADA_OBRIGATORIA));

    atual = buscarRegistro(s, id);
    if (atual == NULL) {
        printf("  %s\n", mensagemErro(ERRO_NAO_ENCONTRADO));
        return;
    }
    novo = *atual;

    puts("  (Enter mantem o valor entre [ ]; /c cancela)");
    PEDIR(lerIdEstacao(s, &novo.idEstacao, ENTRADA_MANTER));
    PEDIR(lerData("Data da coleta", novo.data, sizeof(novo.data), ENTRADA_MANTER));
    PEDIR(lerDecimal("pH", 0.0f, 14.0f, &novo.ph, ENTRADA_MANTER));
    PEDIR(lerDecimal("Turbidez em uT", 0.0f, 1000.0f, &novo.turbidez, ENTRADA_MANTER));
    PEDIR(lerDecimal("Cloro residual em mg/L", 0.0f, 100.0f, &novo.cloroResidual, ENTRADA_MANTER));
    coliformes = novo.coliformesPresentes;
    PEDIR(lerSimNao("Coliformes presentes?", &coliformes, ENTRADA_MANTER));
    novo.coliformesPresentes = coliformes;

    r = alterarRegistro(s, id, &novo);
    if (r != OK) {
        printf("  %s\n", mensagemErro(r));
        return;
    }
    puts("  Amostra alterada (resultado recalculado).");
    atual = buscarRegistro(s, id);
    if (atual != NULL)
        printf("  Resultado agora: %s\n", atual->dentroDoPadrao ? "DENTRO do padrao" : "FORA do padrao");
}

static void acaoExcluirRegistro(SistemaAgua *s)
{
    int id = 0, r;
    RegistroQualidade *reg;

    puts("\n-- Excluir amostra --");
    PEDIR(lerInteiro("ID da amostra", 1, INT_MAX, &id, ENTRADA_OBRIGATORIA));

    reg = buscarRegistro(s, id);
    if (reg == NULL) {
        printf("  %s\n", mensagemErro(ERRO_NAO_ENCONTRADO));
        return;
    }
    imprimirDetalheRegistro(reg);
    if (!confirmar("Confirma a exclusao?")) {
        puts("  Exclusao cancelada.");
        return;
    }
    r = removerRegistro(s, id);
    printf("  %s\n", r == OK ? "Amostra excluida." : mensagemErro(r));
}

static void acaoListarRegistros(SistemaAgua *s)
{
    puts("\n-- Amostras registradas --");
    imprimirTabelaRegistros(s);
}

/* ======================================================================
 *  ORDENS DE SERVICO
 * ====================================================================== */

static void acaoCadastrarOrdem(SistemaAgua *s)
{
    OrdemServico o;
    int prioridade = PRIORIDADE_MEDIA, id;

    if (s->estacoes.quantidade == 0) {
        puts("\n  Cadastre uma estacao antes de abrir ordens de servico.");
        return;
    }

    memset(&o, 0, sizeof(o));
    puts("\n-- Abrir ordem de servico (digite /c em qualquer campo para cancelar) --");
    imprimirTabelaEstacoes(s);
    puts("");
    PEDIR(lerIdEstacao(s, &o.idEstacao, ENTRADA_OBRIGATORIA));
    PEDIR(lerData("Data de abertura", o.dataAbertura, sizeof(o.dataAbertura), ENTRADA_OBRIGATORIA));
    PEDIR(lerTexto("Descricao do servico", o.descricao, TAM_DESCRICAO, ENTRADA_OBRIGATORIA));
    PEDIR(lerTexto("Responsavel", o.responsavel, TAM_RESPONSAVEL, ENTRADA_OBRIGATORIA));
    puts("  Prioridade: 1 = Baixa, 2 = Media, 3 = Alta, 4 = Urgente");
    PEDIR(lerInteiro("Prioridade", 1, 4, &prioridade, ENTRADA_MANTER));
    o.prioridade = (Prioridade)prioridade;
    o.status = OS_ABERTA;

    id = inserirOrdem(s, &o);
    if (id > 0) printf("  Ordem de servico cadastrada com ID %d.\n", id);
    else        printf("  %s\n", mensagemErro(id));
}

static void acaoConsultarOrdem(SistemaAgua *s)
{
    int id = 0;
    OrdemServico *o;

    puts("\n-- Consultar ordem de servico --");
    PEDIR(lerInteiro("ID da ordem", 1, INT_MAX, &id, ENTRADA_OBRIGATORIA));

    o = buscarOrdem(s, id);
    if (o == NULL) {
        printf("  %s\n", mensagemErro(ERRO_NAO_ENCONTRADO));
        return;
    }
    imprimirDetalheOrdem(o);
}

static void acaoAlterarOrdem(SistemaAgua *s)
{
    int id = 0, prioridade, status, r;
    OrdemServico *atual, novo;

    puts("\n-- Alterar ordem de servico --");
    PEDIR(lerInteiro("ID da ordem", 1, INT_MAX, &id, ENTRADA_OBRIGATORIA));

    atual = buscarOrdem(s, id);
    if (atual == NULL) {
        printf("  %s\n", mensagemErro(ERRO_NAO_ENCONTRADO));
        return;
    }
    novo = *atual;

    puts("  (Enter mantem o valor entre [ ]; /c cancela)");
    PEDIR(lerIdEstacao(s, &novo.idEstacao, ENTRADA_MANTER));
    PEDIR(lerData("Data de abertura", novo.dataAbertura, sizeof(novo.dataAbertura), ENTRADA_MANTER));
    PEDIR(lerTexto("Descricao do servico", novo.descricao, TAM_DESCRICAO, ENTRADA_MANTER));
    PEDIR(lerTexto("Responsavel", novo.responsavel, TAM_RESPONSAVEL, ENTRADA_MANTER));
    puts("  Prioridade: 1 = Baixa, 2 = Media, 3 = Alta, 4 = Urgente");
    prioridade = novo.prioridade;
    PEDIR(lerInteiro("Prioridade", 1, 4, &prioridade, ENTRADA_MANTER));
    novo.prioridade = (Prioridade)prioridade;
    puts("  Status: 0 = Aberta, 1 = Em andamento, 2 = Concluida, 3 = Cancelada");
    status = novo.status;
    PEDIR(lerInteiro("Status", 0, 3, &status, ENTRADA_MANTER));
    novo.status = (StatusOrdem)status;

    r = alterarOrdem(s, id, &novo);
    printf("  %s\n", r == OK ? "Ordem alterada." : mensagemErro(r));
}

static void acaoExcluirOrdem(SistemaAgua *s)
{
    int id = 0, r;
    OrdemServico *o;

    puts("\n-- Excluir ordem de servico --");
    PEDIR(lerInteiro("ID da ordem", 1, INT_MAX, &id, ENTRADA_OBRIGATORIA));

    o = buscarOrdem(s, id);
    if (o == NULL) {
        printf("  %s\n", mensagemErro(ERRO_NAO_ENCONTRADO));
        return;
    }
    imprimirDetalheOrdem(o);
    if (!confirmar("Confirma a exclusao?")) {
        puts("  Exclusao cancelada.");
        return;
    }
    r = removerOrdem(s, id);
    printf("  %s\n", r == OK ? "Ordem excluida." : mensagemErro(r));
}

static void acaoListarOrdens(SistemaAgua *s)
{
    puts("\n-- Ordens de servico --");
    imprimirTabelaOrdens(s);
}

/* ======================================================================
 *  RELATORIOS
 * ====================================================================== */

/* usa a matriz (float **) gerada pela Parte 1: uma linha por estacao */
static void acaoRelatorioMatriz(SistemaAgua *s)
{
    int linhas = 0, i;
    float **m = gerarMatrizIndicadores(s, &linhas);

    puts("\n-- Indicadores de qualidade por estacao --");
    if (m == NULL) {
        puts("  Nenhuma estacao cadastrada (ou memoria insuficiente).");
        return;
    }

    printf("\n%-4s %-24s %9s %10s %9s %9s %11s\n",
           "ID", "Estacao", "pH medio", "Turb.media", "Cloro med", "Amostras", "Conforme");
    for (i = 0; i < linhas; i++) {
        const EstacaoTratamento *e = s->estacoes.itens + i;     /* linha i = estacao i */
        const float *linha = m[i];
        int total = (int)linha[COL_TOTAL_AMOSTRAS];

        if (total == 0)
            printf("%-4d %-24.24s %s\n", e->id, e->nome, "sem amostras");
        else
            printf("%-4d %-24.24s %9.2f %10.2f %9.2f %9d %10.1f%%\n", e->id, e->nome,
                   (double)linha[COL_MEDIA_PH], (double)linha[COL_MEDIA_TURBIDEZ],
                   (double)linha[COL_MEDIA_CLORO], total,
                   (double)linha[COL_PERCENTUAL_CONFORMIDADE]);
    }
    liberarMatriz(m, linhas);
}

static void acaoRelatorioForaDoPadrao(SistemaAgua *s)
{
    const RegistroQualidade *p, *fim;
    char motivos[64];
    int achou = 0;

    puts("\n-- Amostras fora do padrao de potabilidade --");
    if (s->registros.itens == NULL || s->registros.quantidade == 0) {
        puts("\n  (nenhuma amostra registrada)");
        return;
    }

    fim = s->registros.itens + s->registros.quantidade;
    for (p = s->registros.itens; p < fim; p++) {
        if (p->dentroDoPadrao)
            continue;
        if (!achou) {
            printf("\n%-4s %-4s %-10s %6s %9s %7s  %s\n",
                   "ID", "Est.", "Data", "pH", "Turbidez", "Cloro", "Reprovou em");
            achou = 1;
        }
        motivosForaDoPadrao(p, motivos, sizeof(motivos));
        printf("%-4d %-4d %-10s %6.2f %9.2f %7.2f  %s\n", p->id, p->idEstacao, p->data,
               (double)p->ph, (double)p->turbidez, (double)p->cloroResidual, motivos);
    }
    if (!achou)
        puts("\n  Todas as amostras estao dentro do padrao.");
}

/* comparador do qsort: recebe ponteiros para elementos do vetor de ponteiros
   maior prioridade primeiro; empate: ordem mais antiga (menor id) primeiro */
static int compararOrdensPorPrioridade(const void *a, const void *b)
{
    const OrdemServico *x = *(const OrdemServico * const *)a;
    const OrdemServico *y = *(const OrdemServico * const *)b;

    if (x->prioridade != y->prioridade)
        return (int)y->prioridade - (int)x->prioridade;
    return x->id - y->id;
}

static void acaoRelatorioOrdensPendentes(SistemaAgua *s)
{
    const OrdemServico **pendentes;
    const OrdemServico *p, *fim;
    int n = 0, i;

    puts("\n-- Ordens pendentes (abertas ou em andamento), da mais urgente para a menos --");
    if (s->ordens.itens == NULL || s->ordens.quantidade == 0) {
        puts("\n  (nenhuma ordem de servico)");
        return;
    }

    /* vetor de ponteiros: ordena os ponteiros, sem copiar nem mexer nas structs */
    pendentes = malloc((size_t)s->ordens.quantidade * sizeof(*pendentes));
    if (pendentes == NULL) {
        puts("  Erro: memoria insuficiente.");
        return;
    }

    fim = s->ordens.itens + s->ordens.quantidade;
    for (p = s->ordens.itens; p < fim; p++)
        if (p->status == OS_ABERTA || p->status == OS_EM_ANDAMENTO)
            pendentes[n++] = p;

    if (n == 0) {
        puts("\n  Nao ha ordens pendentes.");
    } else {
        qsort(pendentes, (size_t)n, sizeof(*pendentes), compararOrdensPorPrioridade);
        imprimirCabecalhoOrdens();
        for (i = 0; i < n; i++)
            imprimirLinhaOrdem(pendentes[i]);
    }
    free(pendentes);
}

static void acaoRelatorioResumo(SistemaAgua *s)
{
    const EstacaoTratamento *e, *fimE;
    const RegistroQualidade *r, *fimR;
    const OrdemServico *o, *fimO;
    int ativas = 0, manutencao = 0, inativas = 0, conformes = 0, porStatus[4] = { 0, 0, 0, 0 };
    long populacao = 0;
    double capacidade = 0.0;

    if (s->estacoes.itens != NULL) {
        fimE = s->estacoes.itens + s->estacoes.quantidade;
        for (e = s->estacoes.itens; e < fimE; e++) {
            if (e->status == ESTACAO_ATIVA)           ativas++;
            else if (e->status == ESTACAO_MANUTENCAO) manutencao++;
            else                                      inativas++;
            populacao  += e->populacaoAtendida;
            capacidade += e->capacidadeLitrosDia;
        }
    }
    if (s->registros.itens != NULL) {
        fimR = s->registros.itens + s->registros.quantidade;
        for (r = s->registros.itens; r < fimR; r++)
            conformes += r->dentroDoPadrao ? 1 : 0;
    }
    if (s->ordens.itens != NULL) {
        fimO = s->ordens.itens + s->ordens.quantidade;
        for (o = s->ordens.itens; o < fimO; o++)
            if (o->status >= 0 && o->status < 4) porStatus[o->status]++;
    }

    puts("\n-- Resumo geral --");
    printf("  Estacoes: %d (ativas: %d, em manutencao: %d, inativas: %d)\n",
           s->estacoes.quantidade, ativas, manutencao, inativas);
    printf("  Populacao atendida (soma): %ld pessoas\n", populacao);
    printf("  Capacidade total: %.0f litros/dia\n", capacidade);
    if (s->registros.quantidade > 0)
        printf("  Amostras: %d (dentro do padrao: %d = %.1f%%)\n", s->registros.quantidade,
               conformes, 100.0 * conformes / s->registros.quantidade);
    else
        printf("  Amostras: 0\n");
    printf("  Ordens de servico: %d (abertas: %d, em andamento: %d, concluidas: %d, canceladas: %d)\n",
           s->ordens.quantidade, porStatus[OS_ABERTA], porStatus[OS_EM_ANDAMENTO],
           porStatus[OS_CONCLUIDA], porStatus[OS_CANCELADA]);
}

/* ======================================================================
 *  ARQUIVOS (usa a Parte 2: fseek / ftell / rewind direto no disco)
 * ====================================================================== */

/* grava a memoria no disco para o arquivo refletir o que esta na tela */
static int salvarAntes(SistemaAgua *s)
{
    int r = salvarSistema(s);

    if (r != OK) {
        printf("  Nao foi possivel gravar antes de continuar: %s\n", mensagemErroArquivo(r));
        return 0;
    }
    return 1;
}

/* depois de mexer direto no arquivo, a memoria precisa acompanhar */
static void recarregarDoDisco(SistemaAgua *s)
{
    int r = carregarSistema(s);

    if (r != OK)
        printf("  Aviso ao recarregar: %s\n", mensagemErroArquivo(r));
}

static void acaoSalvarAgora(SistemaAgua *s)
{
    int r = salvarSistema(s);

    puts(r == OK ? "\n  Dados gravados em disco." : mensagemErroArquivo(r));
}

static void acaoRecarregar(SistemaAgua *s)
{
    puts("\n-- Recarregar dados do disco --");
    if (!confirmar("Isso descarta o que nao foi salvo. Continuar?")) {
        puts("  Cancelado.");
        return;
    }
    recarregarDoDisco(s);
    puts("  Dados recarregados.");
}

static void acaoBuscarNoArquivo(SistemaAgua *s)
{
    int tipo = 1, id = 0, r = ERRO_NAO_ENCONTRADO;
    long pos = 0;
    EstacaoTratamento e;
    RegistroQualidade reg;
    OrdemServico o;

    puts("\n-- Buscar registro direto no arquivo --");
    puts("  Tipo: 1 = Estacao, 2 = Amostra de qualidade, 3 = Ordem de servico");
    PEDIR(lerInteiro("Tipo", 1, 3, &tipo, ENTRADA_OBRIGATORIA));
    PEDIR(lerInteiro("ID", 1, INT_MAX, &id, ENTRADA_OBRIGATORIA));
    if (!salvarAntes(s))
        return;

    if (tipo == 1) {
        r = buscarEstacaoNoDisco(id, &e, &pos);
        if (r == OK) { printf("  Encontrada no byte %ld de %s.\n", pos, ARQ_ESTACOES); imprimirDetalheEstacao(&e); }
    } else if (tipo == 2) {
        r = buscarRegistroNoDisco(id, &reg, &pos);
        if (r == OK) { printf("  Encontrada no byte %ld de %s.\n", pos, ARQ_REGISTROS); imprimirDetalheRegistro(&reg); }
    } else {
        r = buscarOrdemNoDisco(id, &o, &pos);
        if (r == OK) { printf("  Encontrada no byte %ld de %s.\n", pos, ARQ_ORDENS); imprimirDetalheOrdem(&o); }
    }
    if (r != OK)
        printf("  %s\n", mensagemErroArquivo(r));
}

static void acaoAlterarStatusNoArquivo(SistemaAgua *s)
{
    int id = 0, status, r;
    long pos = 0;
    OrdemServico o;

    puts("\n-- Alterar status de uma ordem direto no arquivo --");
    PEDIR(lerInteiro("ID da ordem", 1, INT_MAX, &id, ENTRADA_OBRIGATORIA));
    if (!salvarAntes(s))
        return;

    r = buscarOrdemNoDisco(id, &o, &pos);
    if (r != OK) {
        printf("  %s\n", mensagemErroArquivo(r));
        return;
    }
    printf("  Ordem #%d esta no byte %ld de %s (status atual: %s).\n",
           o.id, pos, ARQ_ORDENS, textoStatusOrdem(o.status));
    puts("  Status: 0 = Aberta, 1 = Em andamento, 2 = Concluida, 3 = Cancelada");
    status = o.status;
    PEDIR(lerInteiro("Novo status", 0, 3, &status, ENTRADA_MANTER));
    o.status = (StatusOrdem)status;

    r = editarOrdemNoDisco(id, &o);
    if (r != OK) {
        printf("  %s\n", mensagemErroArquivo(r));
        return;
    }
    puts("  Registro atualizado direto no arquivo (fseek + fwrite).");
    recarregarDoDisco(s);
}

static void acaoExcluirNoArquivo(SistemaAgua *s)
{
    int tipo = 1, id = 0, r;

    puts("\n-- Excluir registro direto no arquivo --");
    puts("  Tipo: 1 = Estacao (apaga tambem amostras e ordens dela), 2 = Amostra, 3 = Ordem");
    PEDIR(lerInteiro("Tipo", 1, 3, &tipo, ENTRADA_OBRIGATORIA));
    PEDIR(lerInteiro("ID", 1, INT_MAX, &id, ENTRADA_OBRIGATORIA));
    if (!confirmar("Confirma a exclusao no arquivo?")) {
        puts("  Exclusao cancelada.");
        return;
    }
    if (!salvarAntes(s))
        return;

    if (tipo == 1)      r = excluirEstacaoDoDisco(id);
    else if (tipo == 2) r = excluirRegistroDoDisco(id);
    else                r = excluirOrdemDoDisco(id);

    if (r != OK) {
        printf("  %s\n", mensagemErroArquivo(r));
        return;
    }
    puts("  Registro excluido do arquivo.");
    recarregarDoDisco(s);
}

static void acaoContarArquivos(SistemaAgua *s)
{
    puts("\n-- Registros: memoria x arquivo --");
    printf("  %-16s %-10s %s\n", "Arquivo", "Memoria", "Disco");
    printf("  %-16s %-10d %d\n", ARQ_ESTACOES, s->estacoes.quantidade,
           contarNoDisco(ARQ_ESTACOES, sizeof(EstacaoTratamento)));
    printf("  %-16s %-10d %d\n", ARQ_REGISTROS, s->registros.quantidade,
           contarNoDisco(ARQ_REGISTROS, sizeof(RegistroQualidade)));
    printf("  %-16s %-10d %d\n", ARQ_ORDENS, s->ordens.quantidade,
           contarNoDisco(ARQ_ORDENS, sizeof(OrdemServico)));
    puts("  (diferenca = alteracoes ainda nao salvas)");
}

/* ======================================================================
 *  MENUS (vetores de ponteiros para funcoes)
 * ====================================================================== */

void executarMenu(const char *titulo, const ItemMenu *itens, int quantidade,
                  const char *rotuloSaida, SistemaAgua *sistema)
{
    int i, opcao, r;

    if (titulo == NULL || itens == NULL || quantidade <= 0 || sistema == NULL)
        return;

    for (;;) {
        printf("\n===== %s =====\n", titulo);
        for (i = 0; i < quantidade; i++)
            printf("  %d - %s\n", i + 1, itens[i].titulo);
        printf("  0 - %s\n", rotuloSaida != NULL ? rotuloSaida : "Voltar");

        opcao = 0;
        r = lerInteiro("Opcao", 0, quantidade, &opcao, ENTRADA_OBRIGATORIA);
        if (r == ENTRADA_EOF)
            return;
        if (r == ENTRADA_CANCELADA)
            continue;                   /* /c no menu nao faz nada */
        if (opcao == 0)
            return;

        if (itens[opcao - 1].acao != NULL)
            itens[opcao - 1].acao(sistema);      /* chamada pelo ponteiro de funcao */

        if (entradaFoiEncerrada())
            return;
    }
}

static void acaoMenuEstacoes(SistemaAgua *s)
{
    static const ItemMenu itens[] = {
        { "Cadastrar estacao",   acaoCadastrarEstacao },
        { "Consultar por ID",    acaoConsultarEstacao },
        { "Alterar estacao",     acaoAlterarEstacao },
        { "Excluir estacao",     acaoExcluirEstacao },
        { "Listar estacoes",     acaoListarEstacoes }
    };
    executarMenu("ESTACOES DE TRATAMENTO", itens, TAM_ARRAY(itens), "Voltar", s);
}

static void acaoMenuRegistros(SistemaAgua *s)
{
    static const ItemMenu itens[] = {
        { "Registrar amostra",   acaoCadastrarRegistro },
        { "Consultar por ID",    acaoConsultarRegistro },
        { "Alterar amostra",     acaoAlterarRegistro },
        { "Excluir amostra",     acaoExcluirRegistro },
        { "Listar amostras",     acaoListarRegistros }
    };
    executarMenu("QUALIDADE DA AGUA", itens, TAM_ARRAY(itens), "Voltar", s);
}

static void acaoMenuOrdens(SistemaAgua *s)
{
    static const ItemMenu itens[] = {
        { "Abrir ordem de servico", acaoCadastrarOrdem },
        { "Consultar por ID",       acaoConsultarOrdem },
        { "Alterar ordem",          acaoAlterarOrdem },
        { "Excluir ordem",          acaoExcluirOrdem },
        { "Listar ordens",          acaoListarOrdens }
    };
    executarMenu("ORDENS DE SERVICO", itens, TAM_ARRAY(itens), "Voltar", s);
}

static void acaoMenuRelatorios(SistemaAgua *s)
{
    static const ItemMenu itens[] = {
        { "Indicadores por estacao (matriz)",   acaoRelatorioMatriz },
        { "Amostras fora do padrao",            acaoRelatorioForaDoPadrao },
        { "Ordens pendentes por prioridade",    acaoRelatorioOrdensPendentes },
        { "Resumo geral",                       acaoRelatorioResumo }
    };
    executarMenu("RELATORIOS", itens, TAM_ARRAY(itens), "Voltar", s);
}

static void acaoMenuArquivos(SistemaAgua *s)
{
    static const ItemMenu itens[] = {
        { "Salvar agora",                          acaoSalvarAgora },
        { "Recarregar do disco",                   acaoRecarregar },
        { "Buscar registro direto no arquivo",     acaoBuscarNoArquivo },
        { "Alterar status de ordem no arquivo",    acaoAlterarStatusNoArquivo },
        { "Excluir registro direto no arquivo",    acaoExcluirNoArquivo },
        { "Memoria x arquivo (contagem)",          acaoContarArquivos }
    };
    executarMenu("ARQUIVOS EM DISCO", itens, TAM_ARRAY(itens), "Voltar", s);
}

void menuPrincipal(SistemaAgua *sistema)
{
    static const ItemMenu itens[] = {
        { "Estacoes de tratamento",       acaoMenuEstacoes },
        { "Qualidade da agua (amostras)", acaoMenuRegistros },
        { "Ordens de servico",            acaoMenuOrdens },
        { "Relatorios",                   acaoMenuRelatorios },
        { "Arquivos em disco",            acaoMenuArquivos }
    };

    puts("\n  SISTEMA DE GESTAO DE AGUA E SANEAMENTO (ODS 6)");
    puts("  Dica: digite /c em qualquer campo para cancelar a operacao.");
    executarMenu("MENU PRINCIPAL", itens, TAM_ARRAY(itens), "Salvar e sair", sistema);
}

/* ======================================================================
 *  LINHA DE COMANDO (argc / argv) - mesma ideia: opcao -> ponteiro de funcao
 * ====================================================================== */

typedef struct {
    const char *opcao;
    const char *descricao;
    AcaoMenu    acao;
} ComandoLinha;

static const char *nomePrograma = "agua";

static void acaoAjuda(SistemaAgua *sistema);

static const ComandoLinha comandos[] = {
    { "--ajuda",        "mostra esta ajuda",                          acaoAjuda },
    { "--resumo",       "resumo geral e sai",                         acaoRelatorioResumo },
    { "--relatorio",    "indicadores por estacao e sai",              acaoRelatorioMatriz },
    { "--fora-padrao",  "amostras fora do padrao e sai",              acaoRelatorioForaDoPadrao },
    { "--pendentes",    "ordens pendentes por prioridade e sai",      acaoRelatorioOrdensPendentes }
};

static void acaoAjuda(SistemaAgua *sistema)
{
    int i;

    (void)sistema;
    printf("\nUso: %s [opcao ...]\n", nomePrograma);
    puts("Sem opcao, abre o menu interativo. Com opcao, mostra o relatorio e encerra.");
    puts("Opcoes:");
    for (i = 0; i < TAM_ARRAY(comandos); i++)
        printf("  %-14s %s\n", comandos[i].opcao, comandos[i].descricao);
}

int processarArgumentos(int argc, char *argv[], SistemaAgua *sistema)
{
    int i, j, achou;

    if (argc > 0 && argv != NULL && argv[0] != NULL)
        nomePrograma = argv[0];
    if (argc <= 1)
        return 0;

    /* primeiro confere se todas as opcoes existem */
    for (i = 1; i < argc; i++) {
        achou = 0;
        for (j = 0; j < TAM_ARRAY(comandos); j++)
            if (strcmp(argv[i], comandos[j].opcao) == 0)
                achou = 1;
        if (!achou) {
            printf("Opcao desconhecida: %s\n", argv[i]);
            acaoAjuda(sistema);
            return -1;
        }
    }

    /* depois executa na ordem em que vieram */
    for (i = 1; i < argc; i++)
        for (j = 0; j < TAM_ARRAY(comandos); j++)
            if (strcmp(argv[i], comandos[j].opcao) == 0)
                comandos[j].acao(sistema);

    return 1;
}
