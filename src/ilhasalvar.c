// Salvar na ilha — ver ilhasalvar.h.
#include "ilhasalvar.h"
#include "sessao.h"
#include "ilha.h"
#include "ilhaacao.h"
#include "ajustes.h"
#include "atividade.h"
#include "dados.h"
#include "descoberta.h"
#include "idioma.h"
#include "salvos.h"
#ifdef NV_ANDROID
#include "salvosorg.h"
#include "ctxmenu.h"
#endif
#include "simkl.h"
#include "trakt.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ARQ_PERGUNTADO "salvar-perguntado.txt"
#define ARQ_ANTIGO     "salvos-intro.txt"   // o explicador de salvosintro.c
#define CHAVE_ONDE     "salvar:onde"

extern int trakt_watchlist_tipo(const char *imdb, const char *tipo, int adicionar);
#ifdef NV_ANDROID
extern int trakt_operacao_estado(int tipo);   // 1 = a lista (TK_OP_LISTA); devolve 1 = pendente (trakt.c)
#endif

static int perguntaAberta;
static Uint32 perguntaDesde;
static int opcao[3];            // AJ_SALVOS_* de cada botao, na ordem em que saem
static int nOpcao;
static CatItem pendente;
static int pendenteEntrar;

int ilhasalvar_pergunta_aberta(void) { return perguntaAberta; }

#ifdef NV_ANDROID
// T015 (desfazer a remocao feita pelo painel). `rem`: o que saiu, enquanto o aviso esta na tela.
// `ped`: o CH+ ja foi aceito e espera a remocao confirmar (ou falhar) no Nuvio, Trakt e Simkl.
// `salvo`: a copia do item da lista LOCAL antes de sair (indice >= 0); indice -1 = so a conta/o catalogo
// o tinha (a uniao o poe DEPOIS dos locais: nao pode virar local ao voltar).
static struct { int ativo; CatItem ci; int indice, cat; SalvoItem salvo; } rem;
static struct { int ativo, localFeito; CatItem ci; int indice, cat; SalvoItem salvo; Uint32 desde; } ped;
static char voltouImdb[24];
static char desfeitoImdb[24];   // o ultimo titulo cuja remocao foi desfeita (vale ate nova remocao pelo painel)
static unsigned remSerie;
#endif

void ilhasalvar_abrir_sessao(void) {
  perguntaAberta = pendenteEntrar = nOpcao = 0;
  perguntaDesde = 0;
#ifdef NV_ANDROID
  memset(&rem, 0, sizeof rem);   // outro perfil: nada do anterior volta
  memset(&ped, 0, sizeof ped);
  voltouImdb[0] = 0;
  desfeitoImdb[0] = 0;
#endif
  memset(opcao, 0, sizeof opcao); memset(&pendente, 0, sizeof pendente);
}

static int jaFoiPerguntado(void) {
  char *s = dados_ler(ARQ_PERGUNTADO);
  if (s) { free(s); return 1; }
  s = dados_ler(ARQ_ANTIGO);
  if (s) { free(s); return 1; }
  return salvos_n() > 0;   // quem ja tem lista usa o "+" faz tempo
}

const char *ilhasalvar_destino(void) {
  if (ajustes_fonte_biblioteca() == AJ_SALVOS_TRAKT) return i18n("Watchlist do Trakt");
  if (ajustes_fonte_biblioteca() == AJ_SALVOS_SIMKL) return i18n("Plan to Watch do Simkl");
  return i18n("Lista do Nuvio");
}

typedef struct { CatItem ci; int entrou; } SalvarCtx;

#ifdef NV_ANDROID
// Trakt/Simkl conforme Ajustes. 1 = o pedido saiu (ou nao ha servico); 0 = o servico recusou (escrita
// anterior ainda viva, sem sessao...). Quem desfaz a remocao do painel confere este retorno.
static int gravarRede(const CatItem *ci, int entrar) {
  if (ajustes_fonte_biblioteca() == AJ_SALVOS_TRAKT) return trakt_watchlist_tipo(ci->imdb, ci->tipo, entrar) != 0;
  if (ajustes_fonte_biblioteca() == AJ_SALVOS_SIMKL) return simkl_lista_tipo(ci->imdb, ci->tipo, entrar) != 0;
  return 1;
}
// T015, desfazer a remocao pelo painel. `indice` >= 0 (so ao entrar): o titulo volta a essa posicao da
// lista local, com os dados de `antes`. `semLocal` (so ao entrar): o titulo nao estava na lista local
// (so a conta/o catalogo o tinha): vai so o gesto para a conta, a lista local nao ganha o titulo.
// -1 / NULL / 0 = o gesto de sempre (no fim, agora). Devolve o retorno da rede (gravarRede).
static int gravarListaEm(const CatItem *ci, int entrar, int indice, const SalvoItem *antes, int semLocal) {
  int rede;
  if (entrar && semLocal) salvos_gesto_sem_local(ci, 1);
  else if (entrar && indice >= 0) salvos_definir_em(ci, indice, antes);
  else salvos_definir(ci, entrar);
  atividade_salvo(ci, entrar);
  rede = gravarRede(ci, entrar);
  cat_definir_na_lista_imdb(ci->imdb, entrar);
  desc_remontar_fileiras();
  return rede;
}
static void gravarLista(const CatItem *ci, int entrar) { (void)gravarListaEm(ci, entrar, -1, NULL, 0); }
#else
static void gravarLista(const CatItem *ci, int entrar) {
  salvos_definir(ci, entrar);
  atividade_salvo(ci, entrar);
  if (ajustes_fonte_biblioteca() == AJ_SALVOS_TRAKT) trakt_watchlist_tipo(ci->imdb, ci->tipo, entrar);
  else if (ajustes_fonte_biblioteca() == AJ_SALVOS_SIMKL) simkl_lista_tipo(ci->imdb, ci->tipo, entrar);
  cat_definir_na_lista_imdb(ci->imdb, entrar);
  desc_remontar_fileiras();
}
#endif

// DESFAZER do salvar/remover: o inverso exato, pelo mesmo caminho de gravacao.
static void desfazerSalvar(const void *p) {
  const SalvarCtx *c = p;
  gravarLista(&c->ci, !c->entrou);
}

void ilhasalvar_aviso(const CatItem *ci, int entrou) {
  char txt[200];
  static SalvarCtx c;
  IlhaAcao a;
  if (!ci) return;
  if (entrou) snprintf(txt, sizeof txt, i18n("Salvo em %s"), ilhasalvar_destino());
  else snprintf(txt, sizeof txt, "%s", i18n("Removido da lista"));
  c.ci = *ci; c.entrou = entrou;
  memset(&a, 0, sizeof a);
  a.icone = "aj_bookmark"; a.frase = txt; a.titulo = ci->titulo;
  a.onde = "";   // a frase ja diz onde
  a.thumb = ci->poster; a.arte = ci->backdrop; a.tipo = entrou ? ILHA_ACENTO : ILHA_INFO; a.voar = entrou;
  a.desfazer = desfazerSalvar; a.ctx = &c; a.ctxN = sizeof c;
  ilhaacao_feita(&a);
}

void ilhasalvar_executar(const CatItem *ci, int entrar) {
  if (!ci || !ci->imdb[0]) return;
  gravarLista(ci, entrar);
  ilhasalvar_aviso(ci, entrar);
}

static void concluir(int escolha /* AJ_SALVOS_* ou -1 = manter o padrao */) {
  perguntaAberta = 0;
  if (escolha == AJ_SALVOS_LOCAL || escolha == AJ_SALVOS_TRAKT || escolha == AJ_SALVOS_SIMKL)
    ajustes_definir_salvos_destino(escolha);
  dados_gravar(ARQ_PERGUNTADO, "1\n");
  printf("[ilhasalvar] pergunta respondida: destino %d\n", escolha);
  ilhasalvar_executar(&pendente, pendenteEntrar);
}

int ilhasalvar_perguntar(const CatItem *ci, int entrar) {
  static IlhaModal m;
  IlhaAvisoEx e;
  int i;
  if (!ci || !ci->imdb[0] || !entrar || perguntaAberta) return perguntaAberta;
  if (jaFoiPerguntado()) return 0;
  // Sem pasta de dados nao ha como gravar a marca: perguntaria a cada "+".
  if (!dados_dir()[0]) return 0;
  nOpcao = 0;
  opcao[nOpcao++] = AJ_SALVOS_LOCAL;
  if (trakt_ativo()) opcao[nOpcao++] = AJ_SALVOS_TRAKT;
  if (simkl_ativo()) opcao[nOpcao++] = AJ_SALVOS_SIMKL;
  memset(&m, 0, sizeof m);
  snprintf(m.kicker, sizeof m.kicker, "%s", i18n("Primeira vez na lista"));
  snprintf(m.titulo, sizeof m.titulo, "%s", i18n("Onde o + salva?"));
  // Com conta, a Lista do Nuvio tambem vai para o perfil (contapend.c).
  if (sessao_logada())
    snprintf(m.texto, sizeof m.texto, "%s", nOpcao > 1
             ? i18n("A Lista do Nuvio fica nesta TV e no seu perfil da conta. O Trakt e o Simkl guardam também nas contas deles. Dá para mudar em Ajustes.")
             : i18n("O título fica na Lista do Nuvio, nesta TV e no seu perfil da conta."));
  else
  snprintf(m.texto, sizeof m.texto, "%s", nOpcao > 1
           ? i18n("A Lista do Nuvio fica só nesta TV. O Trakt e o Simkl guardam na sua conta, e a lista desta TV também é gravada. Dá para mudar em Ajustes.")
           : i18n("O título fica na Lista do Nuvio, nesta TV. Conecte o Trakt ou o Simkl em Ajustes para guardar também na sua conta."));
  snprintf(m.icone, sizeof m.icone, "aj_bookmark");
  m.tipo = ILHA_ACENTO;
  m.nBotoes = nOpcao > 1 ? nOpcao : 1;
  for (i = 0; i < nOpcao; i++) {
    const char *r = opcao[i] == AJ_SALVOS_LOCAL ? (nOpcao > 1 ? i18n("Lista do Nuvio") : i18n("Salvar na Lista do Nuvio"))
                  : opcao[i] == AJ_SALVOS_TRAKT ? i18n("Trakt") : i18n("Simkl");
    snprintf(m.botao[i], sizeof m.botao[i], "%s", r);
    // World 03/12 (Grupo 5 · 4): com mais de uma opcao, ladrilhos que dizem
    // o que acontece.
    snprintf(m.botaoIcone[i], sizeof m.botaoIcone[i], "%s", opcao[i] == AJ_SALVOS_LOCAL ? "aj_bookmark" : "aj_link");
    snprintf(m.botaoDesc[i], sizeof m.botaoDesc[i], "%s",
             opcao[i] == AJ_SALVOS_LOCAL ? i18n("Guarda nos Salvos do Nuvio")
             : opcao[i] == AJ_SALVOS_TRAKT ? i18n("Guarda na sua conta do Trakt") : i18n("Guarda na sua conta do Simkl"));
  }
  m.ladrilhos = nOpcao > 1;
  snprintf(m.rodape, sizeof m.rodape, "%s", i18n("Voltar mantém o padrão."));
  memset(&e, 0, sizeof e);
  e.chave = CHAVE_ONDE; e.tipo = ILHA_ACENTO; e.icone = "aj_bookmark";
  e.texto = i18n("Onde o + salva?"); e.ms = 60000u; e.modal = &m; e.abrir = 1;
  ilha_avisar_ex(&e);
  pendente = *ci;
  pendenteEntrar = entrar;
  perguntaAberta = 1;
  perguntaDesde = SDL_GetTicks();
  printf("[ilhasalvar] primeira vez: pergunta na ilha (%d opcoes)\n", nOpcao);
  return 1;
}

void ilhasalvar_acao(const char *chave, int botao) {
  if (!chave || strcmp(chave, CHAVE_ONDE) || !perguntaAberta) return;
  // Com uma opcao so o botao confirma o padrao: nao troca o que esta em Ajustes
  // (o padrao e o Trakt, que sem conta cai na lista local e segue valendo
  // quando ela for ligada).
  concluir(nOpcao > 1 && botao >= 1 && botao <= nOpcao ? opcao[botao - 1] : -1);
}

void ilhasalvar_passo(Uint32 agora) {
  // VOLTAR: o modal recolheu sem entregar botao. Mantem o padrao e salva.
  if (perguntaAberta && agora - perguntaDesde > 600u && !ilha_tem(CHAVE_ONDE) &&
      !ilha_modal_aberto() && !ilha_modal_visivel())
    concluir(-1);
#ifdef NV_ANDROID
  ilhasalvar_remocao_passo();
#endif
}

#ifdef NV_ANDROID
// ---- T015 (Salvos, qrp Q3 estado `rem`): o DESFAZER da remocao feita pelo painel ----
// O menu preso guarda o que vai sair ANTES de remover (posicao na lista local, data, categoria);
// o painel mostra o aviso "Removido dos Salvos · CH+ desfaz" enquanto `ilhasalvar_remocao_ativa`
// e CH+ chama `ilhasalvar_remocao_desfazer`: o titulo volta pelo MESMO caminho de gravacao da
// remocao (lista local e conta, Trakt/Simkl, marca do catalogo), na mesma posicao e categoria.
//
// Com Trakt/Simkl a remocao ainda esta no ar (pendente) quando o CH+ chega: a escrita seguinte seria
// recusada (uma por vez) e o espelho do 2xx da remocao tiraria a marca de um titulo ja salvo. Entao o
// CH+ e ACEITO e GUARDADO (`ped`) e o desfazer so roda quando a remocao terminou em todos os lados
// (confirmou ou falhou): `ilhasalvar_remocao_passo`, a cada quadro.

void ilhasalvar_remocao_guardar(const CatItem *ci) {
  const SalvoItem *s;
  memset(&rem, 0, sizeof rem);
  desfeitoImdb[0] = 0;
  if (!ci || !ci->imdb[0]) return;
  // O mesmo titulo removido de novo enquanto um desfazer espera: o dono mudou de ideia, o pedido cai
  // (senao ele voltaria a salvar um titulo que acabou de sair).
  if (ped.ativo && !strcmp(ped.ci.imdb, ci->imdb)) {
    printf("[ilhasalvar] desfazer cancelado: %s foi removido de novo\n", ci->imdb);
    fflush(stdout);
    ped.ativo = 0;
  }
  rem.ci = *ci;
  rem.indice = salvos_indice(ci->imdb);
  s = salvos_item(rem.indice);
  if (s) rem.salvo = *s;
  rem.cat = sorg_categoria_de(ci->imdb);
  rem.ativo = 1;
  remSerie++;
}

unsigned ilhasalvar_remocao_ativa(void) { return rem.ativo ? remSerie : 0; }
const char *ilhasalvar_remocao_imdb(void) { return rem.ativo ? rem.ci.imdb : ""; }

void ilhasalvar_remocao_soltar(void) { rem.ativo = 0; }   // o aviso; um CH+ ja aceito (`ped`) segue

int ilhasalvar_remocao_pedida(void) { return ped.ativo; }

// Alguma escrita de lista ainda no ar: a do menu (que espelha o 2xx no quadro em que a ve), Trakt, Simkl.
static int redeViva(void) { return trakt_operacao_estado(1) == 1 || simkl_lista_estado() == SMK_OP_PENDENTE; }
static int escritaViva(void) { return redeViva() || ctx_lista_pendente(); }

// So na espera da rede (o local ja voltou): o titulo segue salvo? Quem estava na lista local: a lista
// local. Quem so a conta/o catalogo tinha voltou sem entrar na local: vale a marca do catalogo.
static int estaSalvo(void) {
  return salvos_tem(ped.ci.imdb) || (ped.indice < 0 && cat_imdb_na_lista_fonte(ped.ci.imdb));
}

static void remExecutar(void) {
  // Ja de volta (outro caminho o salvou de novo): so a categoria, sem repetir a gravacao.
  if (!ped.localFeito) {
    int jaTem = salvos_tem(ped.ci.imdb), rede = 1;
    if (!jaTem) rede = gravarListaEm(&ped.ci, 1, ped.indice, &ped.salvo, ped.indice < 0);
    ped.localFeito = 1;
    if (ped.cat) sorg_mover(ped.ci.imdb, ped.cat);
    snprintf(voltouImdb, sizeof voltouImdb, "%s", ped.ci.imdb);
    snprintf(desfeitoImdb, sizeof desfeitoImdb, "%s", ped.ci.imdb);
    if (!rede) {
      if (redeViva()) { ped.localFeito = 2; return; }   // recusado por escrita viva: tenta de novo quando liberar
      printf("[ilhasalvar] desfazer: o servico recusou o pedido de %s\n", ped.ci.imdb);
    }
  } else if (ped.localFeito == 2) {
    // So a rede: o local, a conta e a marca ja voltaram. Se o titulo saiu de novo nesse meio tempo,
    // nao ha o que repetir.
    if (!estaSalvo()) {
      printf("[ilhasalvar] desfazer cancelado: %s nao esta mais salvo\n", ped.ci.imdb);
      fflush(stdout);
      ped.ativo = 0;
      return;
    }
    if (!gravarRede(&ped.ci, 1)) {
      if (redeViva()) return;
      printf("[ilhasalvar] desfazer: o servico recusou o pedido de %s\n", ped.ci.imdb);
    }
  }
  printf("[ilhasalvar] remocao desfeita: %s (posicao %d, categoria %d)\n", ped.ci.imdb, ped.indice, ped.cat);
  fflush(stdout);
  ped.ativo = 0;
}

void ilhasalvar_remocao_passo(void) {
  if (!ped.ativo) return;
  // Teto absoluto: nada fica guardado para sempre; o CH+ volta a fechar o painel normalmente.
  if (SDL_GetTicks() - ped.desde > 90000u) {
    printf("[ilhasalvar] desfazer desistiu: %s (mais de 90 s sem a escrita terminar)\n", ped.ci.imdb);
    fflush(stdout);
    ped.ativo = 0;
    return;
  }
  // Uma escrita presa nao segura o desfazer para sempre (o pedido de rede tem 20 s de limite).
  if (escritaViva() && SDL_GetTicks() - ped.desde < 45000u) return;
  remExecutar();
}

int ilhasalvar_remocao_desfazer(void) {
  if (ped.ativo) return 1;   // ja aceito
  if (!rem.ativo) return 0;
  ped.ativo = 1; ped.localFeito = 0; ped.desde = SDL_GetTicks();
  ped.ci = rem.ci; ped.indice = rem.indice; ped.cat = rem.cat; ped.salvo = rem.salvo;
  rem.ativo = 0;
  if (escritaViva()) {
    printf("[ilhasalvar] desfazer aceito: espera a remocao de %s confirmar\n", ped.ci.imdb);
    fflush(stdout);
  } else remExecutar();
  return 1;
}

// 1 se a remocao de `imdb` pelo painel foi DESFEITA (o titulo esta salvo de novo, mesmo que so na conta
// ou no catalogo): o espelho do 2xx da remocao (ctxmenu.c) nao pode tirar a marca dele.
int ilhasalvar_remocao_desfeita(const char *imdb) {
  return desfeitoImdb[0] && imdb && salvos_mesmo_titulo(desfeitoImdb, imdb);
}

// O titulo que acabou de voltar (uma vez); o painel leva o foco a ele.
const char *ilhasalvar_remocao_voltou(void) {
  static char s[24];
  if (!voltouImdb[0]) return NULL;
  snprintf(s, sizeof s, "%s", voltouImdb);
  voltouImdb[0] = 0;
  return s;
}
#endif
