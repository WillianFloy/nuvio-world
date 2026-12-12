// Subtitle selector and second subtitle drawing. See legendasui.h.
#include "legendasui.h"
#include "legenda2.h"
#include "legenda.h"
#include "faixas.h"
#include "idioma.h"
#include "linguas.h"
#include "player.h"
#include "plrui.h"
#include "plrilha.h"
#include "addonlogo.h"
#include "text.h"
#include "ajustes.h"
#include "rede.h"
#include "escala.h"
#include "catalogo.h"
#include "legauto.h"
#include "video.h"
#include "ponteiro.h"
#include "ctxmenu.h"
#include "anim.h"
#include "rolagemtoque.h"
#include "telefoneui.h"
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <ctype.h>
#include "bidi.h"
#include "layout.h"
#include "textvar_m.h"   // T006 2c: familia por tela (so Android)
#ifdef NV_ANDROID
#include "v7.h"
#endif

// --- identity -------------------------------------------------------------------
// FNV-1a 64 over the fields that identify a candidate within one media session.
// The addon URL takes part (it is what tells two files of the same provider
// apart) but only as hash input: the result is opaque and never reversible to
// the URL, so it can be logged/handed to AutoSync safely.
static unsigned long long fnv(unsigned long long h, const char *s) {
  for (; s && *s; s++) { h ^= (unsigned char)*s; h *= 1099511628211ULL; }
  h ^= 0x1f; h *= 1099511628211ULL;   // field separator
  return h;
}
static void hexId(char tipo, unsigned long long h, char out[24]) {
  snprintf(out, 24, "%c%016llx", tipo, h);
}
void legendasui_id_embutida(const VideoFaixa *f, char out[24]) {
  char n[16];
  // The TV's track number: stable for one media session, unlike the list
  // index (tracks can be re-listed after the MKV probe) and unlike the
  // language (the LG reports "(null)" until the probe fills it).
  snprintf(n, sizeof n, "%d", f ? f->numero : -1);
  hexId('e', fnv(14695981039346656037ULL, n), out);
}
void legendasui_id_addon(const Legenda *l, char out[24]) {
  unsigned long long h = 14695981039346656037ULL;
  h = fnv(h, l ? l->provedor : "");
  h = fnv(h, l ? l->url : "");
  hexId('a', h, out);
}

// Format only when it is actually known: the Matroska CodecID, or the file
// extension in the release name / URL path. Never guessed from the provider.
static void formatoDaExtensao(const char *s, char out[8]) {
  const char *fim, *p;
  char ext[8];
  size_t n, i;
  out[0] = 0;
  if (!s || !*s) return;
  fim = s + strcspn(s, "?#");
  for (p = fim; p > s && p[-1] != '.' && p[-1] != '/'; p--) {}
  if (p == s || p[-1] != '.') return;
  n = (size_t)(fim - p);
  if (n == 0 || n >= sizeof ext) return;
  for (i = 0; i < n; i++) ext[i] = (char)tolower((unsigned char)p[i]);
  ext[n] = 0;
  if (!strcmp(ext, "srt")) snprintf(out, 8, "SRT");
  else if (!strcmp(ext, "vtt")) snprintf(out, 8, "VTT");
  else if (!strcmp(ext, "ass") || !strcmp(ext, "ssa")) snprintf(out, 8, "ASS");
}
static void formatoDoCodec(const char *c, char out[8]) {
  out[0] = 0;
  if (!c || !*c) return;
  if (!strncmp(c, "S_TEXT/ASS", 10) || !strncmp(c, "S_TEXT/SSA", 10)) snprintf(out, 8, "ASS");
  else if (!strncmp(c, "S_TEXT/UTF8", 11)) snprintf(out, 8, "SRT");
  else if (!strncmp(c, "S_TEXT/WEBVTT", 13)) snprintf(out, 8, "VTT");
  else if (!strncmp(c, "S_HDMV/PGS", 10)) snprintf(out, 8, "PGS");
  else if (!strncmp(c, "S_VOBSUB", 8)) snprintf(out, 8, "VobSub");
}

int legendasui_montar(const VideoFaixa *const *emb, int nEmb,
                      const Legenda *add, int nAdd, LegUiCand *out, int max) {
  int n = 0, passo, i;
  // Dialogue tracks first, then signs/forced ones (the order faixas.c uses).
  for (passo = 0; passo < 2; passo++)
    for (i = 0; i < nEmb && n < max; i++) {
      const VideoFaixa *f = emb[i];
      LegUiCand *c;
      if (!f || (f->letreiro ? 1 : 0) != passo) continue;
      c = &out[n++];
      memset(c, 0, sizeof *c);
      legendasui_id_embutida(f, c->id);
      c->embutida = 1; c->indice = i; c->letreiro = f->letreiro;
      // #287: the kind from the track; a forced/signs flag without kind (a
      // platform that only knows the flag) reads as signs, as before.
      c->tipo = f->tipoLeg ? f->tipoLeg : f->letreiro ? LING_LEG_LETREIROS : LING_LEG_COMUM;
      snprintf(c->idioma, sizeof c->idioma, "%s", f->idioma);
      snprintf(c->rotulo, sizeof c->rotulo, "%s", f->rotulo);
      snprintf(c->nome, sizeof c->nome, "%s", f->nome);
      snprintf(c->codec, sizeof c->codec, "%s", f->codec);
      formatoDoCodec(f->codec, c->formato);
    }
  for (i = 0; i < nAdd && n < max; i++) {
    LegUiCand *c = &out[n++];
    memset(c, 0, sizeof *c);
    c->leg = add[i];
    legendasui_id_addon(&add[i], c->id);
    c->indice = i;
    snprintf(c->idioma, sizeof c->idioma, "%s", add[i].idioma);
    snprintf(c->rotulo, sizeof c->rotulo, "%s", add[i].rotulo);
    snprintf(c->origem, sizeof c->origem, "%s", add[i].provedor);
    snprintf(c->arquivo, sizeof c->arquivo, "%s", add[i].arquivo);
    formatoDaExtensao(add[i].arquivo, c->formato);
    if (!c->formato[0]) formatoDaExtensao(add[i].url, c->formato);
  }
  // #287: a plain embedded track next to a forced one of the same language is
  // the full one. Saying so is what tells "Embutida" from "Embutida" apart.
  { int a, b;
    for (a = 0; a < n; a++) {
      if (!out[a].embutida || out[a].tipo != LING_LEG_COMUM) continue;
      for (b = 0; b < n; b++)
        if (out[b].embutida && (out[b].tipo == LING_LEG_FORCADA || out[b].tipo == LING_LEG_LETREIROS) &&
            out[a].idioma[0] && ling_casa(out[b].idioma, out[a].idioma) && ling_casa(out[a].idioma, out[b].idioma))
          out[a].completaPar = 1;
    }
  }
  return n;
}

const char *legendasui_tipo_rotulo(const LegUiCand *c) {
  if (!c || !c->embutida) return NULL;
  if (c->tipo == LING_LEG_COMUM) return c->completaPar ? i18n("Legenda completa") : NULL;
  { const char *r = ling_tipo_legenda_rotulo(c->tipo); return r ? i18n(r) : NULL; }
}

int legendasui_cand_secundaria_ok(const LegUiCand *c) {
  return c && !c->embutida && strcmp(c->formato, "ASS") != 0;
}

// --- the live snapshot -------------------------------------------------------------
static LegUiCand cand[LEGUI_MAX_CAND];
static int nCand;

static int nEmbVivo(void) { int n = video_n_legenda(); return n > NV_FAIXA_MAX ? NV_FAIXA_MAX : n < 0 ? 0 : n; }
static void capturar(void) {
  const VideoFaixa *emb[NV_FAIXA_MAX];
  Legenda *add = NULL;
  int nE = nEmbVivo(), nA = 0, i;
  for (i = 0; i < nE; i++) emb[i] = video_legenda(i);
  // Live channels have no addon subtitles (faixas.c, tests/faixas_canal).
  if (!player_id_canal()[0] && (add = malloc(sizeof *add * LEG_MAX)))
    nA = addons_legendas_copiar(add, LEG_MAX, NULL, NULL);
  nCand = legendasui_montar(emb, nE, add, nA, cand, LEGUI_MAX_CAND);
  free(add);
}

static void idPrimario(char out[24]) {
  const char *x = faixas_legenda_externa_id();
  int i;
  out[0] = 0;
  if (x && x[0]) { snprintf(out, 24, "%s", x); return; }
  i = faixas_legenda_ativa();
  if (i >= 0 && i < nEmbVivo()) legendasui_id_embutida(video_legenda(i), out);
}

const char *legendasui_slot_identidade(int slot) {
  static char p[24];
  if (slot == 1) return legenda2_estado() == LEG2_ATIVA ? legenda2_identidade() : "";
  idPrimario(p);
  return p;
}

static const LegendasSyncProvider *sync;
static LegendasSyncProvider syncCopia;
void legendasui_definir_sync(const LegendasSyncProvider *p) {
  if (p) { syncCopia = *p; sync = &syncCopia; } else sync = NULL;
}

// --- rows --------------------------------------------------------------------------
typedef enum { LR_CAND, LR_NENHUMA, LR_MAIS, LR_SYNC, LR_ALVO, LR_ATRASO, LR_PAR } LuiTipo;
typedef struct {
  LuiTipo tipo;
  int slot, cand;
  char chave[96];
} LuiLinha;
#define LUI_MAX_LINHAS (LEGUI_MAX_CAND + 8)
static LuiLinha linhas[LUI_MAX_LINHAS];
static int nLinhasV;

static int mais, alvo, aberto;
static int menu, menuFoco, okPendente, okLongo;
static Uint32 okDesde;
static char menuVolta[96], verIdioma[16];
static LuiLinha okLinha;
static LegUiCand okCand;
static LegUiCand menuCand; // snapshot: late addon responses cannot change the action
static int menuTipo, menuRecomendada;
static float menuT, menuFocoA[3];   // molas do dropdown (abertura e foco por linha)
static void abrirMenu(void);
static int menuTiraSecundaria(void);
// Language drilldown returns to the row that opened it.
static int ver;
static char verGrupo[96];
static char focoChave[96];
static int foco, rolagem, syncAcao;
#ifdef NV_TOUCH_UI
static ToqueRolagem toqueLegendas;
static float toqueLegendasOffset;
static int toqueLegendasRolar(const PonteiroRolagem *e) {
  if (!aberto || faixas_estilo_topo()) return 0;
  return toquerol_evento(&toqueLegendas, e);
}
#endif
static void rolagemZerar(void) {
  rolagem = 0;
#ifdef NV_TOUCH_UI
  toqueLegendasOffset = 0; toquerol_limpar(&toqueLegendas);
#endif
}
static char aviso[128];
static Uint32 avisoAte;

static const char *prefLinha(int slot) {
  const char *p = slot ? ling_legenda2() : ling_legenda();
  if (!p || !strcasecmp(p, "none")) return "";
  return p;
}

// Translated language name. Also part of the row key: the UI language cannot
// change while the player panel is open, so the key stays stable.
static const char *nomeIdioma(const char *cod) { return cod && cod[0] ? i18n(ling_nome(cod)) : "?"; }
static void linhaFixa(LuiTipo t, int slot, const char *chave) {
  if (nLinhasV >= LUI_MAX_LINHAS) return;
  linhas[nLinhasV].tipo = t; linhas[nLinhasV].slot = slot;
  linhas[nLinhasV].cand = -1;
  snprintf(linhas[nLinhasV].chave, sizeof linhas[nLinhasV].chave, "%s", chave);
  nLinhasV++;
}

static const char *estadoSync(int slot) {
  const char *s = sync && sync->estado ? sync->estado(slot, sync->u) : NULL;
  return s && s[0] ? s : NULL;
}

// Reuse the automatic language/type and release rules, without changing the
// playback startup decision. The secondary action only considers drawable files.
static int recomendada(const char *pref, int secundaria) {
  const char *emb[LEGUI_MAX_CAND];
  int tipos[LEGUI_MAX_CAND], mapa[LEGUI_MAX_CAND], ne = 0, i, r;
  Legenda *add;
  int na = 0;
  if (!pref || !*pref || !strcasecmp(pref, "none") || !strcmp(pref, "forced")) return -1;
  if (!secundaria) {
    for (i = 0; i < nCand; i++) if (cand[i].embutida) {
      emb[ne] = cand[i].idioma; tipos[ne] = cand[i].tipo; mapa[ne++] = i;
    }
    r = ling_legenda_auto_tipo(pref, "", 0, emb, tipos, ne, 1, NULL, 0, 1);
    if (r >= 0) return mapa[r];
  }
  add = malloc(sizeof *add * LEG_MAX);
  if (!add) return -1;
  for (i = 0; i < nCand && na < LEG_MAX; i++)
    if (!cand[i].embutida && (!secundaria || legendasui_cand_secundaria_ok(&cand[i]))) {
      add[na] = cand[i].leg; mapa[na++] = i;
    }
  r = legauto_escolher(add, na, pref, legauto_midia(video_url_atual()), NULL, 0, 0);
  free(add);
  return r >= 0 ? mapa[r] : -1;
}

// montarLinhas roda TODO QUADRO (legendasui_corpo) e pedia a mesma decisao
// duas vezes — malloc de LEG_MAX legendas + ling/legauto — sempre com o
// mesmo resultado. Cache por assinatura dos candidatos (e das entradas que
// entram na decisao: preferencias, idiomas, tipos e a fonte atual).
static uint64_t recHashStr(uint64_t h, const char *s) { while (*s) h = h * 33u + (unsigned char)*s++; return h; }
static uint64_t recAssinatura(void) {
  uint64_t h = 5381u;
  int i;
  h = recHashStr(h, prefLinha(0)); h = recHashStr(h, prefLinha(1));
  h = recHashStr(h, legauto_midia(video_url_atual()));
  h = h * 33u + (uint64_t)nCand;
  for (i = 0; i < nCand; i++) {
    h = h * 33u + (uint64_t)(cand[i].embutida ? 1 : 0) * 3u + (uint64_t)(cand[i].tipo + 1);
    h = recHashStr(h, cand[i].idioma); h = recHashStr(h, cand[i].id);
    if (!cand[i].embutida) {
      h = recHashStr(h, cand[i].leg.url); h = recHashStr(h, cand[i].leg.arquivo);
      h = recHashStr(h, cand[i].formato);
    }
  }
  return h;
}
static int recP = -2, recQ = -2;   // cache de montarLinhas; -2 = nunca calculado
static uint64_t recAssin;

static int temPreferencia(void) {
  const char *p = prefLinha(0);
  return p[0] && strcmp(p, "forced") && strcmp(p, "*");
}

static void linhaCandidata(int i, int slot, const char *chave) {
  linhaFixa(LR_CAND, slot, chave);
  linhas[nLinhasV - 1].cand = i;
}

static void montarLinhas(void) {
  char prim[24];
  const char *sec = legenda2_identidade();
  int i, slot;
  capturar();
  idPrimario(prim);
  nLinhasV = 0;
  if (!mais && !ver) {
    uint64_t assin = recAssinatura();
    int p, q, ativa = -1;
    if (assin != recAssin) {
      recP = recomendada(prefLinha(0), 0); recQ = recomendada(prefLinha(1), 0); recAssin = assin;
    }
    p = recP; q = recQ;
    linhaFixa(LR_NENHUMA, 0, "p|-");
    if (p >= 0) linhaCandidata(p, 0, "rec|p");
    if (q >= 0 && q != p) linhaCandidata(q, 0, "rec|s");
    // A principal ATIVA que nao e nenhuma das recomendadas (escolha manual,
    // idioma fora da preferencia) e nao tem linha em "par" (sem segunda
    // legenda) ficava SEM linha — e o foco ao abrir caia em "Desligada".
    // Linha propria, marcada pelo ativoNoSlot de sempre.
    for (i = 0; i < nCand; i++) if (prim[0] && !strcmp(prim, cand[i].id)) ativa = i;
    if (ativa >= 0 && ativa != p && ativa != q && !sec[0]) linhaCandidata(ativa, 0, "rec|a");
    if (sec[0]) {
      linhaFixa(LR_PAR, 0, "par");
      for (i = 0; i < nCand; i++) if (!strcmp(prim, cand[i].id)) linhas[nLinhasV - 1].cand = i;
    }
    for (slot = 0; slot < 2; slot++)
      if (estadoSync(slot)) linhaFixa(LR_SYNC, slot, slot ? "sync|s" : "sync|p");
    linhaFixa(LR_MAIS, 0, "mais");
  } else {
    // Same full list and per-slot delay controls as before; the language
    // submenu merely filters this list, without introducing another screen.
    linhaFixa(LR_ALVO, alvo, "m|alvo");
    linhaFixa(LR_ATRASO, alvo, "m|atraso");
    linhaFixa(LR_NENHUMA, alvo, "m|-");
    // Sem idioma preferido (ou com "mostrar todas") o painel abre direto aqui
    // e a linha do AutoSync, que so existia em Recomendadas, sumia.
    if (!ver && estadoSync(alvo)) linhaFixa(LR_SYNC, alvo, alvo ? "m|sync|s" : "m|sync|p");
    // Dono, 11/10: a lista junta as do MESMO idioma (as embutidas e as dos
    // addons chegavam intercaladas). Os idiomas da preferencia primeiro, os
    // outros na ordem em que aparecem; dentro do grupo, a ordem de sempre.
    { int ordem[LEGUI_MAX_CAND], usado[LEGUI_MAX_CAND] = { 0 }, n = 0, j, g;
      const char *pref[2] = { prefLinha(0), prefLinha(1) };
      // Sem preferencia, o idioma da legenda ATIVA abre a lista.
      if (!pref[0][0]) for (i = 0; i < nCand; i++)
        if (prim[0] && !strcmp(prim, cand[i].id) && cand[i].idioma[0]) { pref[0] = cand[i].idioma; break; }
      for (g = 0; g < 3; g++)
        for (i = 0; i < nCand; i++) {
          if (usado[i] || (g < 2 && !ling_casa(cand[i].idioma, pref[g]))) continue;
          for (j = i; j < nCand; j++)
            if (!usado[j] && (cand[i].idioma[0] ? cand[j].idioma[0] && ling_casa(cand[j].idioma, cand[i].idioma)
                                                : !cand[j].idioma[0])) { usado[j] = 1; ordem[n++] = j; }
        }
      for (j = 0; j < n && nLinhasV < LUI_MAX_LINHAS; j++) {
        char k[96];
        i = ordem[j];
        if (ver && !ling_casa(cand[i].idioma, verIdioma)) continue;
        snprintf(k, sizeof k, "m|%s", cand[i].id);
        linhaCandidata(i, alvo, k);
      } }
  }
  // FOCUS BY IDENTITY: find the row with the remembered key; if it vanished
  // (a list was replaced), stay at the same position and adopt that row.
  for (i = 0; i < nLinhasV; i++) if (!strcmp(linhas[i].chave, focoChave)) break;
  if (i < nLinhasV) foco = i;
  else {
    if (foco >= nLinhasV) foco = nLinhasV - 1;
    if (foco < 0) foco = 0;
    if (nLinhasV) snprintf(focoChave, sizeof focoChave, "%s", linhas[foco].chave);
  }
}

static void focar(int i) {
  if (i < 0 || i >= nLinhasV) return;
  foco = i; syncAcao = 0;
  snprintf(focoChave, sizeof focoChave, "%s", linhas[i].chave);
}

static void avisar(const char *s) {
  snprintf(aviso, sizeof aviso, "%s", s);
  avisoAte = SDL_GetTicks() + 2600u;
}

void legendasui_abrir(void) {
  char prim[24];
  int i;
  aberto = 1; mais = ajustes_legendas_todas() || !temPreferencia(); ver = 0; menu = okPendente = okLongo = 0; alvo = 0; rolagemZerar(); aviso[0] = 0;
  focoChave[0] = 0; foco = 0;
  montarLinhas();
  // Open on the row of the active primary, else on the first row.
  idPrimario(prim);
  for (i = 0; i < nLinhasV; i++)
    if ((linhas[i].tipo == LR_CAND || linhas[i].tipo == LR_PAR) && linhas[i].slot == 0 && linhas[i].cand >= 0 &&
        !strcmp(cand[linhas[i].cand].id, prim)) break;
  if (i == nLinhasV && !prim[0])
    for (i = 0; i < nLinhasV; i++) if (linhas[i].tipo == LR_NENHUMA && linhas[i].slot == 0) break;
  focar(i < nLinhasV ? i : 0);
}

int legendasui_mais(void) { return aberto && mais; }
int legendasui_versoes(void) { return aberto && ver; }

void legendasui_reiniciar(void) {
  legenda2_reiniciar();
  aberto = menu = okPendente = okLongo = 0;
  mais = 0; ver = 0; alvo = 0; focoChave[0] = 0; foco = 0; rolagemZerar(); aviso[0] = 0;
}

// --- choosing ----------------------------------------------------------------------
// Re-resolves an embedded candidate against the LIVE track list by identity:
// the snapshot index may have shifted if tracks were re-listed meanwhile.
static int embutidaViva(const LegUiCand *c) {
  int i, n = nEmbVivo();
  char id[24];
  for (i = 0; i < n; i++) {
    legendasui_id_embutida(video_legenda(i), id);
    if (!strcmp(id, c->id)) return i;
  }
  return -1;
}

// OK SEGURADO (#370). O firmware da TV entrega a tecla segurada como KEYDOWNs
// SEPARADOS, cada um com repeat=0 (ver app.c, alternarSalvos): sem esta guarda
// cada um deles recarregava a MESMA legenda (download, SubRip, libass e o plano
// do AutoSync desde o zero) — no log do #370, 9 recargas em 2,3 s. O relogio
// anda a cada toque, entao uma segurada inteira e UMA escolha; soltar e apertar
// de novo (retentar a mesma legenda) passa.
#define LU_REPETE_MS 600u
static int repeticao(int slot, const LegUiCand *c) {
  static char ultId[24]; static int ultSlot = -1; static Uint32 ultMs;
  Uint32 agora = SDL_GetTicks();
  int igual = ultSlot == slot && !strcmp(ultId, c->id) && (Sint32)(agora - ultMs) < (Sint32)LU_REPETE_MS && (Sint32)(agora - ultMs) >= 0;
  ultSlot = slot; ultMs = agora;
  snprintf(ultId, sizeof ultId, "%s", c->id);
  return igual;
}

static void escolher(int slot, const LegUiCand *c) {
  char prim[24];
  if (c && repeticao(slot, c)) return;
  if (slot == 0) {
    if (!c) { faixas_escolher_embutida(-1); return; }
    if (c->embutida) { int i = embutidaViva(c); if (i >= 0) faixas_escolher_embutida(i); }
    else faixas_escolher_externa(&c->leg);
    return;
  }
  if (!c) { legenda2_desligar(); return; }
  if (c->embutida) { avisar(i18n("Embutida como secundária: indisponível")); return; }
  if (!legendasui_cand_secundaria_ok(c)) { avisar(i18n("ASS como secundária: indisponível")); return; }
  if (!(rede_pedido_capacidades() & REDE_CAP_CORPO)) {
    avisar(i18n("Secundária indisponível nesta plataforma"));
    return;
  }
  idPrimario(prim);
  if (!strcmp(prim, c->id)) { avisar(i18n("Já é a principal")); return; }
  legenda2_escolher(c->id, c->leg.url, c->idioma, c->origem);
}

static int ativoNoSlot(int slot, const LegUiCand *c) {
  char prim[24];
  if (!c) return 0;
  if (slot) return !strcmp(legenda2_identidade(), c->id);
  idPrimario(prim);
  return !strcmp(prim, c->id);
}

// ATRASO EM REGUA (pedido de usuario, 05/10): era um botao de 0,25 s por
// toque. Agora cada toque anda 0,1 s e SEGURAR a seta anda 0,5 s por
// repeticao; limite compartilhado com a barra de estilo.
#define LU_ATRASO_MAX LEGUI_ATRASO_MAX
static void mudarAtraso(int passo) {
  if (alvo == 0) {
    VideoLegendaEstilo *e = player_leg_estilo();
    e->atrasoMs += passo;
    if (e->atrasoMs > LU_ATRASO_MAX) e->atrasoMs = LU_ATRASO_MAX;
    if (e->atrasoMs < -LU_ATRASO_MAX) e->atrasoMs = -LU_ATRASO_MAX;
    player_leg_estilo_mudou();
  } else {
    int v = legenda2_offset_manual() + passo;
    legenda2_definir_offset_manual(v > LU_ATRASO_MAX ? LU_ATRASO_MAX : v < -LU_ATRASO_MAX ? -LU_ATRASO_MAX : v);
  }
}

static void ajustarRolagem(int vis) {
  if (vis < 1) return;
  if (foco < rolagem) rolagem = foco;
  else if (foco >= rolagem + vis) rolagem = foco - vis + 1;
  if (rolagem > nLinhasV - vis) rolagem = nLinhasV - vis;
  if (rolagem < 0) rolagem = 0;
}

static int nAcoes(int slot, const char **rot, int max) {
  int n = sync && sync->acoes ? sync->acoes(slot, rot, max, sync->u) : 0;
  return n < 0 ? 0 : n > max ? max : n;
}

static int temMenu(const LuiLinha *l) {
  return l && (l->tipo == LR_CAND || l->tipo == LR_NENHUMA || l->tipo == LR_PAR);
}

static void abrirMenu(void) {
  const LuiLinha *l = nLinhasV ? &linhas[foco] : NULL;
  if (!temMenu(l)) return;
  menu = 1; menuFoco = 0; menuTipo = l->tipo;
  menuT = 0.0f; menuFocoA[0] = menuFocoA[1] = menuFocoA[2] = 0.0f;
  menuRecomendada = !mais && !ver;
  memset(&menuCand, 0, sizeof menuCand);
  if (okPendente) {
    menuTipo = okLinha.tipo; menuCand = okCand;
  } else if (l->cand >= 0) menuCand = cand[l->cand];
  snprintf(menuVolta, sizeof menuVolta, "%s", l->chave);
}

void legendasui_atualizar(float dt) {
  // Molas do dropdown, por quadro (faixas_atualizar): abertura e foco por linha.
  menuT = anim_mola(menuT, menu ? 1.0f : 0.0f, dt, NV_MOLA_TELA);
  for (int i = 0; i < 3; i++) menuFocoA[i] = anim_mola(menuFocoA[i], menu && i == menuFoco ? 1.0f : 0.0f, dt, NV_MOLA_FOCO);
  if (aberto && !menu && okPendente && !okLongo && SDL_GetTicks() - okDesde >= NV_HOLD_MS) {
    okLongo = 1;
    abrirMenu();
  }
}

static void menuEscolher(void) {
  int acao = menuFoco;
  if (acao == 1 && menuTiraSecundaria()) { menu = 0; escolher(1, NULL); return; }
  menu = 0;
  if (acao == 2) {
    if (!menuCand.id[0]) return;
    snprintf(verGrupo, sizeof verGrupo, "%s", menuVolta);
    snprintf(verIdioma, sizeof verIdioma, "%s", menuCand.idioma);
    ver = 1; alvo = 0; rolagem = foco = 0; focoChave[0] = 0;
    montarLinhas(); focar(nLinhasV > 3 ? 3 : 0);
  } else if (menuTipo == LR_NENHUMA) {
    escolher(acao, NULL);
  } else if (menuCand.id[0]) {
    // On a recommendation the secondary action picks the best drawable file
    // of that language. In the full list it uses the exact selected file.
    int i = acao == 1 && menuRecomendada ? recomendada(menuCand.idioma, 1) : -1;
    escolher(acao, i >= 0 ? &cand[i] : &menuCand);
  }
}

int legendasui_evento(const SDL_Event *e) {
#ifdef NV_TOUCH_UI
  if (telefoneui_ativo() && toquerol_navegacao(e)) {
    rolagem = (int)(toqueLegendasOffset / 92.0f);
    toquerol_limpar(&toqueLegendas);
  }
#endif
  SDL_Keycode k;
  LuiLinha *l;
  int ok;
  if (!aberto || (e->type != SDL_KEYDOWN && e->type != SDL_KEYUP)) return LEGUI_NADA;
  montarLinhas();
  k = e->key.keysym.sym;
  ok = k == SDLK_RETURN || k == SDLK_KP_ENTER;
  l = nLinhasV ? &linhas[foco] : NULL;
  if (ok && e->type == SDL_KEYUP) {
    int pendente = okPendente;
    legendasui_atualizar(0.0f);
    okPendente = 0;
    if (okLongo) { okLongo = 0; return LEGUI_TRATADO; }
    if (!pendente) return LEGUI_TRATADO;
    if (!menu) {
      // Apply the identity captured on keydown, even if addons arrived meanwhile.
      if (okLinha.tipo == LR_CAND) escolher(okLinha.slot, &okCand);
      else if (okLinha.tipo == LR_NENHUMA) escolher(okLinha.slot, NULL);
      return LEGUI_TRATADO;
    }
  } else if (e->type == SDL_KEYUP) return LEGUI_NADA;
  else if (ok && (temMenu(l) || menu)) {
    if (!okPendente) {
      okPendente = 1; okDesde = SDL_GetTicks(); okLongo = 0;
      if (l) { okLinha = *l; memset(&okCand, 0, sizeof okCand);
        if (l->cand >= 0) okCand = cand[l->cand]; }
    }
    if (!menu) legendasui_atualizar(0.0f);
    return LEGUI_TRATADO;
  } else { okPendente = okLongo = 0; }
  if (menu) {
    if (k == SDLK_LEFT || k == SDLK_AC_BACK || k == SDLK_ESCAPE || k == SDLK_BACKSPACE) menu = 0;
    else if (k == SDLK_UP && menuFoco > 0) menuFoco--;
    else if (k == SDLK_DOWN && menuFoco < (menuCand.id[0] ? 2 : 1)) menuFoco++;
    else if (ok) menuEscolher();
    return LEGUI_TRATADO;
  }
  if (k == SDLK_AC_BACK || k == SDLK_ESCAPE || k == SDLK_BACKSPACE) {
    if (ver) { ver = 0; rolagemZerar(); snprintf(focoChave, sizeof focoChave, "%s", verGrupo); montarLinhas(); return LEGUI_TRATADO; }
    if (mais && temPreferencia() && !ajustes_legendas_todas()) { mais = 0; snprintf(focoChave, sizeof focoChave, "mais"); rolagemZerar(); montarLinhas(); return LEGUI_TRATADO; }
    aberto = 0;
    return LEGUI_FECHAR;
  }
  if (k == SDLK_UP)   { if (foco > 0) focar(foco - 1); return LEGUI_TRATADO; }
  if (k == SDLK_DOWN) { if (foco < nLinhasV - 1) focar(foco + 1); return LEGUI_TRATADO; }
  if (k == SDLK_LEFT || k == SDLK_RIGHT) {
    int d = k == SDLK_RIGHT ? 1 : -1;
    if (l && l->tipo == LR_ALVO) { alvo = d > 0; return LEGUI_TRATADO; }
    if (l && l->tipo == LR_ATRASO) { mudarAtraso((e->key.repeat ? 500 : 100) * d); return LEGUI_TRATADO; }
    if (l && l->tipo == LR_SYNC) {
      const char *rot[4];
      int n = nAcoes(l->slot, rot, 4);
      if (n > 0 && syncAcao + d >= 0 && syncAcao + d < n) { syncAcao += d; return LEGUI_TRATADO; }
    }
    if (d > 0 || (d < 0 && foco == 0)) return LEGUI_ESTILO;
    return LEGUI_TRATADO;
  }
  if (ok) {
    if (!l) return LEGUI_TRATADO;
    switch (l->tipo) {
      case LR_MAIS:
        mais = 1; alvo = 0; rolagemZerar(); focoChave[0] = 0; foco = 0;
        montarLinhas(); focar(nLinhasV > 3 ? 3 : 0);
        break;
      case LR_NENHUMA: escolher(l->slot, NULL); break;
      case LR_PAR: // already playing: keep the current pair without reloading
        break;
      case LR_CAND: escolher(l->slot, l->cand >= 0 ? &cand[l->cand] : NULL); break;
      case LR_ALVO: alvo = !alvo; break;
      case LR_ATRASO: break;
      case LR_SYNC: {
        const char *rot[4];
        int n = nAcoes(l->slot, rot, 4);
        if (n > 0 && sync && sync->executar) sync->executar(l->slot, syncAcao < n ? syncAcao : 0, sync->u);
        break; }
    }
    return LEGUI_TRATADO;
  }
  return LEGUI_NADA;
}

// --- drawing the panel ---------------------------------------------------------------
#define LU_PAD_X   18.0f
#define LU_PAD_Y   22.0f
#define LU_TIT_H   42.0f   // heading only: the title already sits in the header by the clock
#define LU_LN_H    84.0f   // World 03/12: linhas de 84 na gaveta
#define LU_LN_VAO   4.0f
#define LU_PE_H    47.0f
// PONTEIRO (#99). A linha sob o cursor ganha o foco pela mesma focar() das
// setas (idempotente: a linha ja focada nao zera a acao da sincronia); o OK do
// clique segue por legendasui_evento. O que o OK nao faz e ESQUERDA/DIREITA
// faz vira clique proprio: os segmentos Principal/Secundaria do "Usar como",
// os discos < > da acao da sincronia, a regua do Atraso (metade esquerda
// adianta, direita atrasa: o passo de 0,1 s da seta) e a aba "Estilo".
// `pont` = a ilha esta assentada neste quadro (alvos so entao).
static int pont;
static int ponteiroAqui(int i) {
  return aberto && !menu && !faixas_estilo_topo() && i >= 0 && i < nLinhasV;
}
static void ponteiroLinha(int i, int b) {
  (void)b;
  if (!ponteiroAqui(i) || i == foco) return;
  okPendente = okLongo = 0;
  focar(i);
}
static void ponteiroAlvoSeg(int i, int seg) {
  if (!ponteiroAqui(i) || linhas[i].tipo != LR_ALVO) return;
  ponteiroLinha(i, 0);
  alvo = seg ? 1 : 0;
}
static void ponteiroSyncPasso(int i, int d) {
  const char *rot[4];
  int n;
  if (!ponteiroAqui(i) || linhas[i].tipo != LR_SYNC) return;
  ponteiroLinha(i, 0);
  n = nAcoes(linhas[i].slot, rot, 4);
  if (syncAcao + d >= 0 && syncAcao + d < n) syncAcao += d;
}
// `cx` = o meio da regua na tela real (a do ponteiro).
static void ponteiroAtraso(int i, int cx) {
  if (!ponteiroAqui(i) || linhas[i].tipo != LR_ATRASO) return;
  ponteiroLinha(i, 0);
  mudarAtraso(ponteiro_x() < (float)cx ? -100 : 100);
}
static void ponteiroAbaEstilo(int a, int b) { (void)a; (void)b; if (aberto) faixas_aba_estilo(1); }

int legendasui_teste_foco(int *alvoOut, int *syncOut) {
  if (alvoOut) *alvoOut = alvo;
  if (syncOut) *syncOut = syncAcao;
  return aberto ? foco : -1;
}

static int luVis(void) {
  int n;
  // GAVETA WORLD (World 03/12): na TV, a altura da tela inteira (plrilha.h).
  if (!telefoneui_ativo()) {
#ifdef NV_ANDROID
    // T009 R1: as abas foram para o cabecalho. Da area (ate 14 acima do rodape) saem 68: a lista de "Todas as legendas"
    // comeca em 18 e leva 50 do rotulo de secao antes da 1a legenda (a de Recomendadas comeca em 52, com folga).
    n = (int)((NV_TELA_H - PLR_GAV_CAB - 1.0f - LU_PAD_Y - LU_PE_H - 14.0f - 68.0f + LU_LN_VAO) / (LU_LN_H + LU_LN_VAO));
#else
    n = (int)((NV_TELA_H - PLR_GAV_CAB - LU_PAD_Y - 54.0f - 14.0f - 14.0f - LU_PE_H - LU_PAD_Y + LU_LN_VAO) / (LU_LN_H + LU_LN_VAO));
#endif
    return n < 2 ? 2 : n;
  }
  n = (int)((NV_VTELA_H - 48.0f - 40.0f - 60.0f - 183.0f + 4.0f) / (LU_LN_H + LU_LN_VAO));
  return n > 7 ? 7 : n < 2 ? 2 : n;
}

float legendasui_altura(void) {
  int n;
  montarLinhas();
  n = nLinhasV < luVis() ? nLinhasV : luVis();
  return LU_PAD_Y + LU_TIT_H + 14.0f + n * LU_LN_H + (n > 0 ? (n - 1) * LU_LN_VAO : 0.0f) +
         14.0f + LU_PE_H + LU_PAD_Y;
}

static void rosto(GfxRect r, const char *idioma, const char *icone, int sel, float a) {
  // World 03/12 (cores refinadas): so o idioma do perfil muda o fundo, verde-agua.
  const char *pref = ling_legenda();
  if (!icone && idioma && idioma[0] && pref && pref[0] && strcmp(pref, "none") && ling_casa(idioma, pref))
    gfx_cor(r, 16.0f / r.h, 0.059f, 0.435f, 0.388f, a);
  else if (ajustes_vidro()) gfx_cor(r, 16.0f / r.h, 1, 1, 1, (sel ? 0.12f : 0.07f) * a);
  else if (sel) gfx_cor(r, 16.0f / r.h, 0.22f, 0.227f, 0.259f, a);
  else gfx_cor(r, 16.0f / r.h, 0.125f, 0.129f, 0.153f, a);
  if (icone) {
    gfx_icone((GfxRect){ r.x + 15.0f, r.y + 15.0f, 22.0f, 22.0f }, icone, 1, 1, 1, (sel ? 1.0f : 0.7f) * a);
  } else if (idioma && idioma[0]) {
    // "PT-BR", "PT", "EN": a familia, e nao as 2 primeiras letras do codigo ("por" virava "PO").
    const char *c = ling_selo(idioma);
    int k = sel ? 255 : 178;
    TxtLinha l = txt_linha(strlen(c) > 3 ? TXT_ILHA_APOIO : TXT_G16B, c, k, k, k, 255);
    txt_desenhar_alpha(l, r.x + (r.w - (float)l.w) * 0.5f, r.y + (r.h - (float)l.h) * 0.5f, a);
  }
}

// Slot marker pill at the right edge; returns its width.
static float pilulaSlot(int slot, float xDir, float yc, int sel, float a) {
#ifdef NV_ANDROID
  int claro = sel && plrilha_em_gaveta();   // T009 R1: sobre a pilula branca, chip claro e texto escuro
  TxtLinha t = claro ? txt_linha(TXT_ILHA_APOIO, slot ? "Secundária" : "Principal", 34, 34, 34, 255)
                     : txt_linha(TXT_ILHA_APOIO, slot ? "Secundária" : "Principal", 243, 242, 239, sel ? 230 : 150);
#else
  TxtLinha t = txt_linha(TXT_ILHA_APOIO, slot ? "Secundária" : "Principal", 243, 242, 239, sel ? 230 : 150);
#endif
  float w = (float)t.w + 24.0f, h = (float)t.h + 10.0f;
  GfxRect r = { xDir - w, yc - h * 0.5f, w, h };
#ifdef NV_ANDROID
  if (claro) gfx_cor(r, 0.5f, 0.894f, 0.894f, 0.894f, a); else
#endif
  gfx_cor(r, 0.5f, 1, 1, 1, (slot ? 0.06f : 0.10f) * a);
  txt_desenhar_alpha(t, r.x + 12.0f, yc - (float)t.h * 0.5f, a);
  return w;
}

#define LU_SEP "  \xc2\xb7  "
static void juntar(char *dst, size_t n, const char *parte) {
  size_t l = strlen(dst);
  if (!parte || !parte[0] || l + 1 >= n) return;
  snprintf(dst + l, n - l, "%s%s", l ? LU_SEP : "", parte);
}

// ROW TITLE (#511). The track name ("Full", "Signs & Songs", an add-on's
// file label) is what tells two tracks of one language apart; the language
// alone made them identical. Names that say nothing fall back to the language:
// empty, the language itself, a codec id, the kind already shown below.
static int nomeInutil(const LegUiCand *c, const char *nome) {
  static const char *const lixo[] = { "srt", "ass", "ssa", "vtt", "pgs", "subrip", "webvtt", "utf-8",
    "utf8", "vobsub", "hdmv_pgs_subtitle", "dvd_subtitle", "mov_text", "subtitle", "subtitles", "sub", NULL };
  const char *t = legendasui_tipo_rotulo(c);
  int i;
  if (!nome[0] || !strcasecmp(nome, c->idioma) || !strcasecmp(nome, nomeIdioma(c->idioma))) return 1;
  if (ling_do_nome(nome) && !strchr(nome, ' ')) return 1;          // a lone language word
  if (!strncmp(nome, "S_", 2) || !strcasecmp(nome, c->formato) || (t && !strcasecmp(nome, t))) return 1;
  for (i = 0; lixo[i]; i++) if (!strcasecmp(nome, lixo[i])) return 1;
  if (!strncasecmp(nome, "track ", 6) && !nome[6 + strspn(nome + 6, "0123456789")]) return 1;
  return 0;
}
// Copies `src` into `out` (<= 40 bytes + index), cutting on a UTF-8 boundary with "…".
static void corteLimpo(char *out, size_t sz, const char *src) {
  size_t n = strlen(src), max = 40;
  if (max >= sz) max = sz - 1;
  if (n > max) {
    n = max - 3;
    while (n && ((unsigned char)src[n] & 0xC0) == 0x80) n--;
    snprintf(out, sz, "%.*s\xe2\x80\xa6", (int)n, src);
  } else snprintf(out, sz, "%s", src);
}
// Title of candidate `i` among `cs[0..n)`: its name, else its language; equal
// titles of one language get " (k)". Returns 1 when the title is a name.
int legendasui_titulo(const LegUiCand *cs, int n, int i, char *out, size_t sz) {
  const LegUiCand *c = &cs[i];
  const char *nome = c->embutida ? (c->nome[0] ? c->nome : strstr(c->rotulo, LU_SEP)) : (c->arquivo[0] ? c->arquivo : c->rotulo);
  int j, dup = 0, pos = 0, nomeado;
  char outro[96];
  if (c->embutida && !c->nome[0] && nome) nome += strlen(LU_SEP);
  nomeado = nome && !nomeInutil(c, nome);
  corteLimpo(out, sz, nomeado ? nome : c->idioma[0] ? nomeIdioma(c->idioma) : c->rotulo);
  for (j = 0; j < n; j++) {
    const char *on = cs[j].embutida ? (cs[j].nome[0] ? cs[j].nome : strstr(cs[j].rotulo, LU_SEP)) : (cs[j].arquivo[0] ? cs[j].arquivo : cs[j].rotulo);
    if (j == i || cs[j].embutida != c->embutida || cs[j].tipo != c->tipo || !ling_casa(cs[j].idioma, c->idioma) || !ling_casa(c->idioma, cs[j].idioma)) continue;
    if (cs[j].embutida && !cs[j].nome[0] && on) on += strlen(LU_SEP);
    corteLimpo(outro, sizeof outro, on && !nomeInutil(&cs[j], on) ? on : nomeIdioma(cs[j].idioma));
    if (strcmp(outro, out)) continue;
    dup = 1;
    if (j < i) pos++;
  }
  if (dup) { size_t l = strlen(out); snprintf(out + l, sz - l, " (%d)", pos + 1); }
  return nomeado;
}

// State of the second subtitle for the row that holds the active selection.
static const char *estadoSecundaria(void) {
  switch (legenda2_estado()) {
    case LEG2_CARREGANDO:    return i18n("Carregando…");
    case LEG2_FALHOU:        return i18n("Não carregou");
    case LEG2_NAO_SUPORTADA: return i18n("ASS como secundária: indisponível");
    default:                 return NULL;
  }
}

static const char *nomeSecundario(void) {
  for (int i = 0; i < nCand; i++)
    if (!strcmp(cand[i].id, legenda2_identidade())) return nomeIdioma(cand[i].idioma);
  return i18n("Secundária");
}

static void textoLinha(const LuiLinha *l, char *nome, size_t tn, char *sub, size_t ts,
                       const char **idioma, const char **icone, int *ativo, int *apagada) {
  const LegUiCand *c = l->cand >= 0 ? &cand[l->cand] : NULL;
  nome[0] = sub[0] = 0; *idioma = NULL; *icone = NULL; *ativo = 0; *apagada = 0;
  switch (l->tipo) {
    case LR_PAR:
      snprintf(nome, tn, "%s + %s", c ? nomeIdioma(c->idioma) : i18n("Desligada"), nomeSecundario());
      snprintf(sub, ts, "%s", i18n("Combinação atual"));
      *icone = "pl_captions"; *ativo = 1;
      break;
    case LR_NENHUMA:
      snprintf(nome, tn, "%s", i18n(l->slot ? "Sem segunda legenda" : "Desligada"));
      snprintf(sub, ts, "%s", i18n("Sem legenda"));
      *icone = "pl_eye-off";
      *ativo = l->slot ? !legenda2_identidade()[0] : !legendasui_slot_identidade(0)[0];
      break;
    case LR_MAIS:
      snprintf(nome, tn, "%s", i18n("Todas as legendas"));
      snprintf(sub, ts, "%s", i18n("Todas as legendas, com detalhes"));
      *icone = "pl_layers";
      break;
    case LR_SYNC: {
      // Title + the provider's state below; the chosen action is drawn
      // between < > on the right when the row has focus (desenharLinha).
      const char *s = estadoSync(l->slot);
      snprintf(nome, tn, "%s", i18n("Sincronização automática"));
      snprintf(sub, ts, "%s", s ? s : "");
      *icone = "aj_wand";
      break; }
    case LR_ALVO:
      snprintf(nome, tn, "%s", i18n("Usar como"));
      *icone = "pl_captions";
      break;
    case LR_ATRASO: {
      int v = l->slot ? legenda2_offset_manual() : player_leg_estilo()->atrasoMs;
      snprintf(nome, tn, "%s", i18n("Atraso"));
      if (!v) snprintf(sub, ts, "0 s");
      else { snprintf(sub, ts, "%+.2f s", v / 1000.0f); plrui_decimal(sub); }
      *icone = "aj_clock";
      break; }
    case LR_CAND:
      if (!c) break;
      *idioma = c->idioma;
      *ativo = ativoNoSlot(l->slot, c) && (l->slot == 0 || legenda2_estado() == LEG2_ATIVA);
      { int nomeado = legendasui_titulo(cand, nCand, l->cand, nome, tn);
        if (nomeado) juntar(sub, ts, nomeIdioma(c->idioma));   // language is secondary
        if (!c->embutida && strcmp(c->rotulo, c->arquivo) && !nomeInutil(c, c->rotulo)) juntar(sub, ts, c->rotulo);
        if (!mais && !ver) {
          juntar(sub, ts, c->embutida ? i18n("Embutida") : c->origem);
          juntar(sub, ts, legendasui_tipo_rotulo(c));
        } else {
        const char *marca = c->embutida ? faixas_legenda_marca(c->indice) : NULL;
        juntar(sub, ts, c->embutida ? i18n("Embutida") : c->origem);
        juntar(sub, ts, c->formato);
        { const char *t = legendasui_tipo_rotulo(c);
          if (t && !strstr(nome, t)) juntar(sub, ts, t); }
        juntar(sub, ts, c->arquivo);
        if (l->slot == 0 && marca) juntar(sub, ts, marca);
        }
      }
      if (l->slot == 1 && !legendasui_cand_secundaria_ok(c)) {
        sub[0] = 0;
        juntar(sub, ts, c->embutida ? i18n("Embutida como secundária: indisponível")
                                    : i18n("ASS como secundária: indisponível"));
        *apagada = 1;
      } else if (l->slot == 1 && ativoNoSlot(1, c) && estadoSecundaria()) {
        char b[160];
        snprintf(b, sizeof b, "%s", estadoSecundaria());
        sub[0] = 0; juntar(sub, ts, b);
      }
      break;
  }
}

static void ponteiroMenuAbrir(int i, int b);
static void desenharLinha(const LuiLinha *l, int idx, int sel, float x, float y, float w, float a) {
  char nome[96], sub[256];
  const char *idioma, *icone;
  int ativo, apagada;
  float dir = x + w - 22.0f, aL = a;
  GfxRect lr = { x, y, w, LU_LN_H };
  textoLinha(l, nome, sizeof nome, sub, sizeof sub, &idioma, &icone, &ativo, &apagada);
  if (apagada) aL = a * 0.55f;
  if (sel) plrui_linha_foco(lr, 22.0f, a);
  if (pont) ponteiro_alvo(x, y, w, LU_LN_H, ponteiroLinha, NULL, idx, 0);
  rosto((GfxRect){ x + 22.0f, y + (LU_LN_H - 52.0f) * 0.5f, 52.0f, 52.0f }, idioma, icone, sel, aL);
  if (ativo) {
    float ar, ag, ab;
    ajustes_acento(&ar, &ag, &ab);
    gfx_icone((GfxRect){ dir - 28.0f, y + (LU_LN_H - 28.0f) * 0.5f, 28.0f, 28.0f }, "pl_check", ar, ag, ab, a);
    dir -= 28.0f + 12.0f;
  }
  if (l->tipo == LR_ALVO) {
    const char *rot[2] = { "Principal", "Secundária" };
    int cont[2] = { -1, -1 };
    float sw = plrui_seg(rot, cont, 2, alvo, sel, -1.0f, 0, a);
    plrui_seg(rot, cont, 2, alvo, sel, dir - sw, y + (LU_LN_H - 54.0f) * 0.5f, a);
    if (pont) {   // o primeiro segmento mede o que mede o segmentado de um so
      float w0 = plrui_seg(rot, cont, 1, alvo, sel, -1.0f, 0, a);
      ponteiro_alvo(dir - sw, y + (LU_LN_H - 54.0f) * 0.5f, w0, 54.0f, ponteiroLinha, ponteiroAlvoSeg, idx, 0);
      ponteiro_alvo(dir - sw + w0, y + (LU_LN_H - 54.0f) * 0.5f, sw - w0, 54.0f, ponteiroLinha, ponteiroAlvoSeg, idx, 1);
    }
    dir -= sw + 12.0f;
  } else if (!mais && !ver && (l->tipo == LR_CAND || l->tipo == LR_NENHUMA)) {
    // (No pill on the AutoSync row: only the primary syncs, and the title
    // needs the width next to the < action > discs.)
    // In "Mais opções" the slot is the "Usar como" row at the top: no pill per
    // row, so the details (release name) get the width.
    if (ativo) dir -= pilulaSlot(l->slot, dir, y + LU_LN_H * 0.5f, sel, aL) + 12.0f;
  }
  // O chevron diz "tem mais atras deste OK" (o das Ajustes): a linha com acoes
  // (segure OK) e "Todas as legendas". Mesmo icone do resto do app.
  if (!mais && !ver && (temMenu(l) || l->tipo == LR_MAIS)) {
    gfx_icone((GfxRect){ dir - 24.0f, y + (LU_LN_H - 24.0f) * 0.5f, 24.0f, 24.0f }, "pl_chevron-right", 1, 1, 1, (sel ? 0.9f : 0.5f) * aL);
    if (pont && l->tipo != LR_MAIS) ponteiro_alvo(dir - 40.0f, y, 40.0f, LU_LN_H, ponteiroLinha, ponteiroMenuAbrir, idx, 0);
    dir -= 24.0f + 10.0f;
    // Dono, 11/10: a linha em foco diz que segurar abre mais ("hold to more"),
    // na mesma pilula de tecla do rodape.
    if (sel && !menu && l->tipo != LR_MAIS) {
      const char *k[1] = { "Segure OK" }, *r[1] = { "Mais opções" };
      dir -= plrui_dicas(k, r, 1, dir, y + LU_LN_H * 0.5f, 1, 0.8f * aL) + 12.0f;
    }
  } else if ((mais || ver) && sel && !menu && l->tipo == LR_CAND) {
    // Na lista inteira o segurar tambem abre o menu da linha: a mesma dica.
    const char *k[1] = { "Segure OK" }, *r[1] = { "Mais opções" };
    dir -= plrui_dicas(k, r, 1, dir, y + LU_LN_H * 0.5f, 1, 0.8f * aL) + 12.0f;
  }
  if (l->tipo == LR_SYNC && sel) {
    // The chosen action between < > discs; a disc dims with nothing beyond it.
    const char *rot[4];
    int n = nAcoes(l->slot, rot, 4);
    if (n == 1) {
      // R4: a unica acao (Desfazer) e um botao, nao um seletor com setas.
      TxtLinha t = txt_linha(TXT_G16B, rot[0], 243, 242, 239, 255);
      float cy = y + LU_LN_H * 0.5f, bw = (float)t.w + 28.0f;
      dir -= bw;
      gfx_cor((GfxRect){ dir, cy - 15.0f, bw, 30.0f }, 0.5f, 1, 1, 1, 0.10f * a);
      txt_desenhar_alpha(t, dir + 14.0f, cy - (float)t.h * 0.5f, a);
      dir -= 12.0f;
    } else if (n > 1) {
      int k = syncAcao < n ? syncAcao : 0;
      TxtLinha t = txt_linha(TXT_G16B, rot[k], 243, 242, 239, 255);
      float cy = y + LU_LN_H * 0.5f, dw = 30.0f, ad = k < n - 1 ? 1.0f : 0.3f, ae = k > 0 ? 1.0f : 0.3f;
      dir -= dw; gfx_cor((GfxRect){ dir, cy - 15.0f, dw, 30.0f }, 0.5f, 1, 1, 1, 0.10f * ad * a);
      gfx_icone((GfxRect){ dir + 6.0f, cy - 9.0f, 18.0f, 18.0f }, "pl_chevron-right", 1, 1, 1, ad * a);
      if (pont) ponteiro_alvo(dir - 6.0f, cy - 21.0f, dw + 12.0f, 42.0f, ponteiroLinha, ponteiroSyncPasso, idx, 1);
      dir -= 10.0f + (float)t.w;
      txt_desenhar_alpha(t, dir, cy - (float)t.h * 0.5f, a);
      dir -= 10.0f + dw; gfx_cor((GfxRect){ dir, cy - 15.0f, dw, 30.0f }, 0.5f, 1, 1, 1, 0.10f * ae * a);
      gfx_icone((GfxRect){ dir + 6.0f, cy - 9.0f, 18.0f, 18.0f }, "pl_chevron-left", 1, 1, 1, ae * a);
      if (pont) ponteiro_alvo(dir - 6.0f, cy - 21.0f, dw + 12.0f, 42.0f, ponteiroLinha, ponteiroSyncPasso, idx, -1);
      dir -= 12.0f;
    }
  }
  if (l->tipo == LR_ATRASO) {
    // Regua: trilho de -60 a +60 s, marca no zero, preenchido do zero ate o
    // valor na cor de destaque; o botao so aparece com a linha em foco.
    int v = l->slot ? legenda2_offset_manual() : player_leg_estilo()->atrasoMs;
    float tw = 260.0f, tx = dir - tw - 6.0f, cy = y + LU_LN_H * 0.5f;
    float k = (float)v / (float)LU_ATRASO_MAX, px, ar, ag, ab, al = (sel ? 1.0f : 0.55f) * a;
    k = k < -1.0f ? -1.0f : k > 1.0f ? 1.0f : k;
    px = tx + tw * 0.5f + k * tw * 0.5f;
    ajustes_acento_marca(&ar, &ag, &ab);
    gfx_cor((GfxRect){ tx, cy - 3.0f, tw, 6.0f }, 0.5f, 1, 1, 1, 0.14f * al);
    if (v) gfx_cor((GfxRect){ v > 0 ? tx + tw * 0.5f : px, cy - 3.0f, fabsf(px - (tx + tw * 0.5f)), 6.0f }, 0.5f, ar, ag, ab, al);
    gfx_cor((GfxRect){ tx + tw * 0.5f - 1.0f, cy - 9.0f, 2.0f, 18.0f }, 0, 1, 1, 1, 0.38f * al);
    if (sel) {
      gfx_cor((GfxRect){ px - 12.0f, cy - 12.0f, 24.0f, 24.0f }, 0.5f, 0.055f, 0.059f, 0.071f, a);
      gfx_cor((GfxRect){ px - 9.0f, cy - 9.0f, 18.0f, 18.0f }, 0.5f, 0.953f, 0.949f, 0.937f, a);
    } else gfx_cor((GfxRect){ px - 6.0f, cy - 6.0f, 12.0f, 12.0f }, 0.5f, 0.953f, 0.949f, 0.937f, al);
    if (pont) ponteiro_alvo(tx - 12.0f, y, tw + 24.0f, LU_LN_H, ponteiroLinha, ponteiroAtraso, idx,
                            (int)((tx + tw * 0.5f) * gfx_escala()));
    dir = tx - 18.0f;
  }
  { float tx = x + 22.0f + 52.0f + 18.0f, tw = dir - tx, lgw = 0.0f;
    int c = sel ? 255 : 219, cs = 122;
    // World 03/12: a legenda de addon leva o logo dele (ou a inicial) antes da
    // linha de baixo; addonlogo_desenhar devolve 0 com o ajuste desligado.
    const char *org = (l->tipo == LR_CAND || l->tipo == LR_PAR) && l->cand >= 0 && l->cand < nCand ? cand[l->cand].origem : "";
    if (org[0] && sub[0]) lgw = addonlogo_desenhar(-9999.0f, 0, 22.0f, org, aL);
    TxtLinha ln = txt_linha_corta(TXT_M_ILHA_FORTE_M, nome, c, c, c - 2, 255, tw);
    TxtLinha ls = txt_linha_corta(TXT_ILHA_GENERO, sub, cs, cs, cs - 2, 255, tw - (lgw > 0 ? lgw + 8.0f : 0.0f));
    float th = (float)ln.h + (sub[0] ? 5.0f + (float)ls.h : 0.0f), ty = y + (LU_LN_H - th) * 0.5f;
    txt_desenhar_alpha(ln, tx, ty, aL);
    if (sub[0]) {
      float ys = ty + (float)ln.h + 5.0f;
      if (lgw > 0.0f) { addonlogo_desenhar(tx, ys + ((float)ls.h - 22.0f) * 0.5f, 22.0f, org, aL); tx += lgw + 8.0f; }
      txt_desenhar_alpha(ls, tx, ys, aL);
    } }
}

#ifdef NV_ANDROID
// T009 R1 (redesign-v8 g9.js plL): a linha da gaveta de Legendas. Pilula branca no foco, sigla no quadrado de 48,
// nome 600 24 e linha de baixo 500 19, ✓ na cor de destaque. Os controles da direita seguem as mesmas
// funcoes de antes (Usar como, atraso, AutoSync, menu); no foco as tintas viram escuras.
static void gvDesenharLinha(const LuiLinha *l, int idx, int sel, float x, float y, float w, float a) {
  char nome[96], sub[256], sg[8];
  const char *idioma, *icone, *sigla = NULL, *pref = ling_legenda();
  int ativo, apagada, teal;
  float dir = x + w - 20.0f, aL = a, yc = y + GV_LN_H * 0.5f;
  GfxRect lr = { x, y, w, GV_LN_H };
  textoLinha(l, nome, sizeof nome, sub, sizeof sub, &idioma, &icone, &ativo, &apagada);
  if (apagada) aL = a * 0.55f;
  if (sel) plrui_gv_foco(lr, a);
  if (pont) ponteiro_alvo(x, y, w, GV_LN_H, ponteiroLinha, NULL, idx, 0);
  if (l->tipo == LR_ALVO) { snprintf(sg, sizeof sg, "CC"); sigla = sg; icone = NULL; }   // `.lg` "CC" do "Usar como"
  else if (!icone && !(idioma && idioma[0])) { snprintf(sg, sizeof sg, "CC"); sigla = sg; }
  teal = !icone && !sigla && idioma && idioma[0] && pref && pref[0] && strcmp(pref, "none") && ling_casa(idioma, pref);
  plrui_gv_face((GfxRect){ x + 20.0f, y + (GV_LN_H - GV_FACE) * 0.5f, GV_FACE, GV_FACE },
                sigla ? sigla : (idioma && idioma[0] ? ling_selo(idioma) : NULL), icone, teal, sel, aL);
  if (ativo) {
    plrui_gv_check(lr, sel, aL);
    dir = x + w - 56.0f;
  }
  if (l->tipo == LR_ALVO) {
    float sw = plrui_gv_seg("Principal", "Secundária", alvo, sel, dir, yc, a);
    if (pont) {
      GfxRect i0 = plrui_gv_seg_item("Principal", "Secundária", dir, yc, 0), i1 = plrui_gv_seg_item("Principal", "Secundária", dir, yc, 1);
      ponteiro_alvo(i0.x, i0.y, i0.w, i0.h, ponteiroLinha, ponteiroAlvoSeg, idx, 0);
      ponteiro_alvo(i1.x, i1.y, i1.w, i1.h, ponteiroLinha, ponteiroAlvoSeg, idx, 1);
    }
    dir -= sw + 12.0f;
  } else if (!mais && !ver && (l->tipo == LR_CAND || l->tipo == LR_NENHUMA)) {
    if (ativo) dir -= pilulaSlot(l->slot, dir, yc, sel, aL) + 12.0f;
  }
  if (!mais && !ver && l->tipo == LR_MAIS) {
    dir -= plrui_gv_seta(dir, yc, aL) + 10.0f;   // "›" 600 26 #8d8d96 (g9.js:254)
  } else if (!mais && !ver && temMenu(l)) {
    // O chevron diz "tem mais atras deste OK" (segure OK): cinza (#8d8d96) para valer sobre o claro e o escuro.
    gfx_icone((GfxRect){ dir - 24.0f, y + (GV_LN_H - 24.0f) * 0.5f, 24.0f, 24.0f }, "pl_chevron-right",
              0.553f, 0.553f, 0.588f, (sel ? 1.0f : 0.7f) * aL);
    if (pont) ponteiro_alvo(dir - 40.0f, y, 40.0f, GV_LN_H, ponteiroLinha, ponteiroMenuAbrir, idx, 0);
    dir -= 24.0f + 10.0f;   // a dica "Segure OK · Mais opcoes" mora no rodape (g9.js :255 `.hint`), nao na linha
  }
  if (l->tipo == LR_SYNC && sel) {
    const char *rot[4];
    int n = nAcoes(l->slot, rot, 4);
    if (n == 1) {
      TxtLinha t = txt_linha(TXT_G16B, rot[0], 34, 34, 34, 255);
      float bw = (float)t.w + 28.0f;
      dir -= bw;
      gfx_cor((GfxRect){ dir, yc - 15.0f, bw, 30.0f }, 0.5f, 0, 0, 0, 0.10f * a);
      txt_desenhar_alpha(t, dir + 14.0f, yc - (float)t.h * 0.5f, a);
      dir -= 12.0f;
    } else if (n > 1) {
      int k = syncAcao < n ? syncAcao : 0;
      TxtLinha t = txt_linha(TXT_G16B, rot[k], 34, 34, 34, 255);
      float dw = 30.0f, ad = k < n - 1 ? 1.0f : 0.3f, ae = k > 0 ? 1.0f : 0.3f;
      dir -= dw; gfx_cor((GfxRect){ dir, yc - 15.0f, dw, 30.0f }, 0.5f, 0, 0, 0, 0.10f * ad * a);
      gfx_icone((GfxRect){ dir + 6.0f, yc - 9.0f, 18.0f, 18.0f }, "pl_chevron-right", 0.13f, 0.13f, 0.13f, ad * a);
      if (pont) ponteiro_alvo(dir - 6.0f, yc - 21.0f, dw + 12.0f, 42.0f, ponteiroLinha, ponteiroSyncPasso, idx, 1);
      dir -= 10.0f + (float)t.w;
      txt_desenhar_alpha(t, dir, yc - (float)t.h * 0.5f, a);
      dir -= 10.0f + dw; gfx_cor((GfxRect){ dir, yc - 15.0f, dw, 30.0f }, 0.5f, 0, 0, 0, 0.10f * ae * a);
      gfx_icone((GfxRect){ dir + 6.0f, yc - 9.0f, 18.0f, 18.0f }, "pl_chevron-left", 0.13f, 0.13f, 0.13f, ae * a);
      if (pont) ponteiro_alvo(dir - 6.0f, yc - 21.0f, dw + 12.0f, 42.0f, ponteiroLinha, ponteiroSyncPasso, idx, -1);
      dir -= 12.0f;
    }
  }
  if (l->tipo == LR_ATRASO) {
    // `.sld`: trilho 200 x 4 (#34343b; no foco #ccc), marcador de 20 (#a9a9b1; no foco #000). A faixa preenchida e a
    // marca do zero seguem como antes (mostram o sinal e o tamanho do atraso).
    int v = l->slot ? legenda2_offset_manual() : player_leg_estilo()->atrasoMs;
    float tw = 200.0f, tx = dir - tw, k = (float)v / (float)LU_ATRASO_MAX, px, ar, ag, ab, sf[3];
    k = k < -1.0f ? -1.0f : k > 1.0f ? 1.0f : k;
    px = tx + tw * 0.5f + k * tw * 0.5f;
    ajustes_acento_marca(&ar, &ag, &ab);
    v7_sup(V7_SFL, &sf[0], &sf[1], &sf[2]);
    if (sel) v7_cor((GfxRect){ tx, yc - 2.0f, tw, 4.0f }, 2.0f, 0.8f, 0.8f, 0.8f, aL);
    else v7_cor((GfxRect){ tx, yc - 2.0f, tw, 4.0f }, 2.0f, sf[0], sf[1], sf[2], aL);
    if (v) v7_cor((GfxRect){ v > 0 ? tx + tw * 0.5f : px, yc - 2.0f, fabsf(px - (tx + tw * 0.5f)), 4.0f }, 2.0f, ar, ag, ab, aL);
    if (sel) v7_cor((GfxRect){ px - 10.0f, yc - 10.0f, 20.0f, 20.0f }, 10.0f, 0, 0, 0, a);
    else v7_cor((GfxRect){ px - 10.0f, yc - 10.0f, 20.0f, 20.0f }, 10.0f, 0.663f, 0.663f, 0.694f, aL);
    if (pont) ponteiro_alvo(tx - 12.0f, y, tw + 24.0f, GV_LN_H, ponteiroLinha, ponteiroAtraso, idx,
                            (int)((tx + tw * 0.5f) * gfx_escala()));
    dir = tx - 18.0f;
  }
  { float lgw = 0.0f, ySub = 0.0f, hSub = 0.0f, tx;
    // World 03/12: a legenda de addon leva o logo dele (ou a inicial) antes da linha de baixo.
    const char *org = (l->tipo == LR_CAND || l->tipo == LR_PAR) && l->cand >= 0 && l->cand < nCand ? cand[l->cand].origem : "";
    if (org[0] && sub[0]) lgw = addonlogo_desenhar(-9999.0f, 0, 22.0f, org, aL);
    tx = plrui_gv_texto(lr, nome, sub, dir, sel, aL, lgw > 0.0f ? lgw + 8.0f : 0.0f, &ySub, &hSub);
    if (lgw > 0.0f && sub[0]) addonlogo_desenhar(tx, ySub + (hSub - 22.0f) * 0.5f, 22.0f, org, aL);
  }
}

// As linhas de Legendas > Faixas. O rotulo de secao "LEGENDAS" fica no alto (Recomendadas: 22, linhas a partir de
// 52) ou entre "Atraso" e a primeira legenda ("Todas as legendas": Usar como em 18, Atraso em 106, rotulo em 214,
// linhas em 244); rolada alem dele, o rotulo gruda no alto como em Recomendadas.
static int gvRotuloIdx(void) {
  int i;
  if (!(mais || ver)) return 0;
  for (i = 0; i < nLinhasV; i++) if (linhas[i].tipo == LR_NENHUMA) return i;
  return 0;
}
static float gvLinhaY(float cy, int i) {
  int li = gvRotuloIdx();
  if (!(mais || ver) || rolagem >= li) return cy + 52.0f + (float)(i - rolagem) * GV_LN_PASSO;
  return cy + 18.0f + (float)(i - rolagem) * GV_LN_PASSO + (i >= li ? 50.0f : 0.0f);
}
// Largura de um grupo de dicas de tecla, a mesma conta de plrui_dicas (tecla = texto + 18, no minimo 34; 9 ate o rotulo; 22 entre elas).
static float gvDicasLarg(const char *const *k, const char *const *r, int n) {
  float tot = 0.0f;
  int i;
  for (i = 0; i < n; i++) {
    float kw = (float)txt_largura(TXT_G14B, k[i]) + 18.0f;
    if (kw < 34.0f) kw = 34.0f;
    tot += kw + 9.0f + (float)txt_largura(TXT_ILHA_APOIO, r[i]) + (i + 1 < n ? 22.0f : 0.0f);
  }
  return tot;
}
// T009 R1c (v8 :858 `translateY(ko*214)`): o menu do segurar OK empurra as linhas de baixo (208 do painel + 6 do vao) e a
// linha perde a pilula enquanto ele esta aberto. Sem lugar abaixo do painel (o pe da gaveta) ele abre para cima e nada se mexe.
#define GV_MENU_H 208.0f
static int gvMenuPraCima(GfxRect c, float ry) { return ry + GV_LN_H + 6.0f + GV_MENU_H > c.y + c.h - LU_PAD_Y - LU_PE_H; }
static void gvLinhas(GfxRect c, float a, int vis) {
  int li = gvRotuloIdx(), fim, i;
  float limite = c.y + c.h - LU_PAD_Y - LU_PE_H - 14.0f;
  ajustarRolagem(vis);
  fim = rolagem + vis; if (fim > nLinhasV) fim = nLinhasV;
  plrui_gv_secao(c.x + 36.0f, (!(mais || ver) || rolagem >= li) ? c.y + 22.0f : gvLinhaY(c.y, li) - 30.0f, "Legendas", a);
  for (i = rolagem; i < fim; i++) {
    float ry = gvLinhaY(c.y, i);
    if (i > foco && (menu || menuT > 0.002f) && !gvMenuPraCima(c, gvLinhaY(c.y, foco)))
      ry += (GV_MENU_H + 6.0f) * (menuT > 1.0f ? 1.0f : menuT);
    if (ry + GV_LN_H > limite + 0.5f) break;
    gvDesenharLinha(&linhas[i], i, i == foco && !menu, c.x + GV_PAD, ry, c.w - GV_PAD * 2.0f, a);
  }
}
#endif

static void ponteiroMenu(int i, int b) { (void)b; if (menu) menuFoco = i; }
static void ponteiroMenuEscolher(int i, int b) { (void)b; if (menu) { menuFoco = i; menuEscolher(); } }
static void ponteiroMenuAbrir(int i, int b) { (void)b; if (ponteiroAqui(i)) { focar(i); abrirMenu(); } }

// O DROPDOWN do segure OK: a ilha e as linhas do menu do cartaz (ctxmenu.c),
// ancorado ABAIXO da linha focada. Sem lugar embaixo, abre acima dela.
#define LU_MENU_PAD 14.0f
static const CtxLinha menuLin[3] = {
  { "Usar como principal", "pl_captions" },
  { "Usar como segunda legenda (junto)", "pl_layers" },
  { "Ver todas deste idioma", "aj_list-video" },
};
// With a second subtitle on, the "second" action on its own row (or on the
// "Combinacao atual" pair) turns it off: once both were together the menu had
// no way back out except scrolling to the "Sem segunda legenda" row.
static int menuTiraSecundaria(void) {
  const char *sec = legenda2_identidade();
  int i;
  if (!sec[0] || menuTipo == LR_NENHUMA) return 0;
  if (menuTipo == LR_PAR || !strcmp(menuCand.id, sec)) return 1;
  i = menuRecomendada && menuCand.id[0] ? recomendada(menuCand.idioma, 1) : -1;
  return i >= 0 && !strcmp(cand[i].id, sec);
}
static const char *menuRot(int i) {
  return i18n(i == 1 && menuTiraSecundaria() ? "Sem segunda legenda" : menuLin[i].rot);
}
static const char *menuIcone(int i) { return i == 1 && menuTiraSecundaria() ? "pl_eye-off" : menuLin[i].icone; }
static GfxRect menuGeo(GfxRect c) {
  CtxLinha l[3];
  float ry = c.y + LU_PAD_Y + LU_TIT_H + 14.0f + (foco - rolagem) * (LU_LN_H + LU_LN_VAO);
#ifdef NV_ANDROID
  if (plrilha_em_gaveta()) ry = gvLinhaY(c.y, foco);   // T009: a mesma conta das linhas (rotulo de secao)
#endif
  float w = 0.0f, h = LU_MENU_PAD * 2.0f + 3 * ctx_menu_passo() - 4.0f, y;
  for (int i = 0; i < 3; i++) { l[i].rot = menuRot(i); l[i].icone = menuIcone(i); }
  w = ctx_menu_largura(l, 3);
  y = ry + LU_LN_H + 6.0f;
  if (y + h > NV_VTELA_H - 24.0f) y = ry - 6.0f - h;
  return (GfxRect){ c.x + c.w - LU_PAD_X - 8.0f - w, y, w, h };
}

#ifdef NV_ANDROID
// T009 R1b (redesign-v8 g9.js :255, `.mo`/`.mr`): "Mais opcoes" na gaveta. Painel `--sf2` com aro `--sfl`, raio 16, a 16 das
// bordas da gaveta e a 6 da linha (top = linha + 90); linhas de 60 a cada 64, raio 12, padding 0 16, vao 16, quadrado
// de 32 (raio 9) com o icone e o rotulo 600 22; foco = pilula #fff com texto #000 (a mesma da gaveta). Abre crescendo
// a altura (o conteudo fica no lugar); sem lugar abaixo (nem o pe da gaveta) abre acima da linha.
static void gvDesenharMenu(GfxRect c, float a) {
  float ry = gvLinhaY(c.y, foco), sf[3], sl[3], k = menuT > 1.0f ? 1.0f : menuT;
  GfxRect m = { c.x + GV_PAD, ry + GV_LN_H + 6.0f, c.w - GV_PAD * 2.0f, GV_MENU_H }, clip;
  int i;
  if (gvMenuPraCima(c, ry)) m.y = ry - 6.0f - m.h;
  if (k <= 0.002f) return;
  v7_sup(V7_SF2, &sf[0], &sf[1], &sf[2]);
  v7_sup(V7_SFL, &sl[0], &sl[1], &sl[2]);
  clip = m; clip.h = m.h * k;
  if (m.y < ry) clip.y = m.y + m.h - clip.h;   // aberto para cima: cresce da linha
  gfx_recorte(clip.x - 1.0f, clip.y - 1.0f, clip.w + 2.0f, clip.h + 2.0f);
  v7_cor(m, 16.0f, sf[0], sf[1], sf[2], a);
  v7_anel(m, 16.0f, 1.0f, sl[0], sl[1], sl[2], a);
  if (menuT > 0.9f) ponteiro_camada();
  for (i = 0; i < 3; i++) {
    GfxRect r = { m.x + 8.0f, m.y + 8.0f + (float)i * 64.0f, m.w - 16.0f, 60.0f };
    int disponivel = i != 2 || menuCand.id[0];
    float ai = disponivel ? a : a * 0.35f, fk = menuFocoA[i], tx;
    int foc = fk > 0.5f, t = foc ? 0 : 242;
    GfxRect q = { r.x + 16.0f, r.y + 14.0f, 32.0f, 32.0f };
    TxtLinha l;
    plrui_gv_foco_r(r, 12.0f, fk * ai);
    if (foc) v7_cor(q, 9.0f, 0, 0, 0, ai);
    else { float s3[3]; v7_sup(V7_SF3, &s3[0], &s3[1], &s3[2]); v7_cor(q, 9.0f, s3[0], s3[1], s3[2], ai); }
    gfx_icone((GfxRect){ q.x + 7.0f, q.y + 7.0f, 18.0f, 18.0f }, menuIcone(i), foc ? 1.0f : 0.949f, foc ? 1.0f : 0.949f,
              foc ? 1.0f : 0.957f, ai);
    tx = q.x + q.w + 16.0f;
    l = txt_linha_corta(TXT_GV_22S, menuRot(i), t, t, foc ? 0 : 244, 255, r.x + r.w - 16.0f - tx);
    txt_desenhar_alpha(l, tx, r.y + (r.h - (float)l.h) * 0.5f, ai);
    if (disponivel && menuT > 0.9f) ponteiro_alvo(r.x, r.y, r.w, r.h, ponteiroMenu, ponteiroMenuEscolher, i, 0);
  }
}
#endif

static void desenharMenu(GfxRect c, float a) {
#ifdef NV_ANDROID
  if (plrilha_em_gaveta()) { gvDesenharMenu(c, a); return; }
#endif
  GfxRect m = menuGeo(c);
  m.y += (1.0f - menuT) * -10.0f;
  a *= menuT;
  gfx_cor(m, 32.0f / m.h, .071f, .075f, .086f, a);   // as linhas de baixo nao aparecem por tras
  ctx_menu_ilha(m, 32.0f, a);
  if (menuT > 0.9f) ponteiro_camada();
  for (int i = 0; i < 3; i++) {
    GfxRect r = { m.x + LU_MENU_PAD, m.y + LU_MENU_PAD + i * ctx_menu_passo(), m.w - LU_MENU_PAD * 2.0f, 60.0f };
    int disponivel = i != 2 || menuCand.id[0];
    ctx_menu_linha(r, menuRot(i), menuIcone(i), menuFocoA[i], disponivel ? a : a * 0.35f, -1.0f);
    if (disponivel && menuT > 0.9f) ponteiro_alvo(r.x, r.y, r.w, r.h, ponteiroMenu, ponteiroMenuEscolher, i, 0);
  }
}

void legendasui_corpo(GfxRect c, float a) {
  float x0 = c.x + LU_PAD_X, w = c.w - LU_PAD_X * 2.0f, y = c.y + LU_PAD_Y;
  int vis = luVis(), fim, i;
  montarLinhas();
  pont = !menu && a > 0.99f && ponteiro_ativo();
#ifdef NV_ANDROID
  if (plrilha_em_gaveta()) {
    // T009 R1: as abas Faixas | Estilo e a contagem moram no cabecalho (plrilha.c): aqui so o texto da contagem
    // (Recomendadas: "N faixas"; a lista inteira e a de um idioma dizem onde se esta) e o alvo do ponteiro da aba.
    char ct[64];
    if (ver) snprintf(ct, sizeof ct, "%s", nomeIdioma(verIdioma));
    else if (mais) snprintf(ct, sizeof ct, "%s", i18n("Todas as legendas"));
    else snprintf(ct, sizeof ct, i18n(nCand == 1 ? "%d faixa" : "%d faixas"), nCand);
    plrui_gv_cont_definir(ct);
    if (pont) {
      GfxRect ab = plrui_gv_seg_item("Faixas", "Estilo", c.x + c.w - 32.0f, PLR_GAV_CAB * 0.5f, 1);
      ponteiro_alvo(ab.x, ab.y, ab.w, ab.h, NULL, ponteiroAbaEstilo, 0, 0);
    }
  } else
#endif
  { TxtLinha t = txt_linha(TXT_ILHA_PERGUNTA, ver ? nomeIdioma(verIdioma) : mais ? "Todas as legendas" : "Recomendadas", 243, 242, 239, 255);
    float ty = y;
    const char *rot[2] = { "Faixas", "Estilo" };
    int cont[2] = { nCand, -1 };
    float sw = plrui_seg(rot, cont, 2, 0, 0, -1.0f, 0, a);
    if (plrilha_em_gaveta()) {
      // Na gaveta: o segmentado a esquerda e, a direita, o que a lista mostra.
      TxtLinha q = txt_linha(TXT_G19M, ver ? nomeIdioma(verIdioma) : mais ? "Todas as legendas" : "Recomendadas", 141, 141, 150, 255);
      plrui_seg(rot, cont, 2, 0, 0, x0 + 10.0f, ty, a);
      txt_desenhar_alpha(q, x0 + w - 10.0f - (float)q.w, ty + 27.0f - (float)q.h * 0.5f, a);
      if (pont) {
        float w0 = plrui_seg(rot, cont, 1, 0, 0, -1.0f, 0, a);
        ponteiro_alvo(x0 + 10.0f + w0, ty, sw - w0, 54.0f, NULL, ponteiroAbaEstilo, 0, 0);
      }
      t.h = 54 + (int)(LU_TIT_H - 54.0f);   // a linha do segmentado ocupa o titulo
      goto segFeito;
    }
    txt_desenhar_alpha(t, x0 + 10.0f, ty, a);
    plrui_seg(rot, cont, 2, 0, 0, x0 + w - 10.0f - sw, ty + (float)t.h - 54.0f, a);
    if (pont) {   // a aba "Estilo": o que sobra depois do primeiro segmento
      float w0 = plrui_seg(rot, cont, 1, 0, 0, -1.0f, 0, a);
      ponteiro_alvo(x0 + w - 10.0f - sw + w0, ty + (float)t.h - 54.0f, sw - w0, 54.0f, NULL, ponteiroAbaEstilo, 0, 0);
    }
  segFeito:; }
  y += (plrilha_em_gaveta() ? 54.0f : LU_TIT_H) + 14.0f;
#ifdef NV_ANDROID
  if (plrilha_em_gaveta()) { gvLinhas(c, a, vis); } else
#endif
#ifdef NV_TOUCH_UI
  if (telefoneui_ativo()) {
    if (!toquerol_livre(&toqueLegendas)) {
      ajustarRolagem(vis);
      toqueLegendasOffset = rolagem * (LU_LN_H + LU_LN_VAO);
    }
    { float passo = LU_LN_H + LU_LN_VAO;
    int n = nLinhasV < vis ? nLinhasV : vis;
    float area = n * passo - (n > 0 ? LU_LN_VAO : 0);
    GfxRect ilha;
    int ptr = pont;
    toquerol_vincular(&toqueLegendas, (GfxRect){x0, y, w, area}, gfx_escala(),
                     0, nLinhasV * passo - LU_LN_VAO - area, 1, &toqueLegendasOffset);
    if (aberto && a > 0.99f) ponteiro_rolagem(toqueLegendasRolar);
    gfx_recorte(x0, y, w, area);
    for (i = 0; i < nLinhasV; i++) {
      float ry = y + i * passo - toqueLegendasOffset;
      if (ry + LU_LN_H < y || ry > y + area) continue;
      pont = ptr && ry >= y && ry + LU_LN_H <= y + area;
      desenharLinha(&linhas[i], i, i == foco, x0, ry, w, a);
      if (ptr && !pont) ponteiro_alvo_faixa(x0, ry, w, LU_LN_H, y, y + area, ponteiroLinha, NULL, i, 0);
    }
    pont = ptr;
    if (plrilha_rect(&ilha)) gfx_recorte(ilha.x, ilha.y, ilha.w, ilha.h);
    else gfx_recorte(c.x, c.y, c.w, c.h);
    y += area + 14.0f;
    }
  } else
#endif
  {
    ajustarRolagem(vis);
    fim = rolagem + vis; if (fim > nLinhasV) fim = nLinhasV;
    for (i = rolagem; i < fim; i++)
      desenharLinha(&linhas[i], i, i == foco, x0, y + (i - rolagem) * (LU_LN_H + LU_LN_VAO), w, a);
    y += (fim - rolagem) * LU_LN_H + (fim - rolagem > 0 ? (fim - rolagem - 1) * LU_LN_VAO : 0.0f) + 14.0f;
  }
  if (plrilha_em_gaveta()) y = c.y + c.h - LU_PAD_Y - LU_PE_H;   // o rodape no pe da gaveta
  gfx_cor((GfxRect){ x0, y, w, 1.0f }, 0.0f, 1, 1, 1, 0.07f * a);
  { float yc = y + 16.0f + 15.0f;
    if (aviso[0] && (Sint32)(avisoAte - SDL_GetTicks()) > 0) {
      TxtLinha l = txt_linha_corta(TXT_ILHA_APOIO, aviso, 255, 214, 120, 255, w - 20.0f);
      txt_desenhar_alpha(l, x0 + 10.0f, yc - (float)l.h * 0.5f, a);
    } else {
      char q[32];
      // "Segure OK" saiu daqui: a linha em foco ja diz (Mais opcoes).
      const char *k[3] = { "OK", "\xe2\x86\x92", "Voltar" };
      const char *rt[3] = { "Usar", "Estilo", mais || ver ? "Voltar" : "Fechar" };
      const char *km[2] = { "OK", "Voltar" }, *rm[2] = { "Usar", "Fechar" };
      int naSync = nLinhasV && linhas[foco].tipo == LR_SYNC, nf = 0, pf = 0;
#ifdef NV_ANDROID
      // T009 R1b: "Voltar" so onde o Voltar de fato sobe um nivel (a lista de um idioma ou a Todas aberta a partir das
      // Recomendadas); onde ele fecha a gaveta (TESTES abre em Todas) o rotulo e "Fechar" (v8: "Voltar  Fechar").
      rt[2] = (ver || (mais && temPreferencia() && !ajustes_legendas_todas())) ? "Voltar" : "Fechar";
#endif
      // The AutoSync row is not a choice: it is left out of "N de M", which
      // disappears on it, and the hints say what OK does there.
      for (i = 0; i < nLinhasV; i++) if (linhas[i].tipo != LR_SYNC) { nf++; if (i <= foco) pf = nf; }
      if (!naSync) {
        snprintf(q, sizeof q, i18n("%d de %d"), nf ? pf : 0, nf);
#ifdef NV_ANDROID
        // T009 R1b/R3 (g9.js :255 `.hint`): a dica do segurar OK ocupa o lugar da contagem, a esquerda do rodape (no v8
        // `.hint` substitui `.pos`), so com o foco numa linha que abre o menu e se couber inteira antes das teclas da
        // direita (R2: com a contagem ao lado ela era cortada e ficava sob a pilula "OK Usar"). Nao cabendo, volta a contagem.
        float aCont = a;
        int comDica = 0;
        const char *kh[1] = { "Segure OK" }, *rh[1] = { "Mais opções" };
        if (plrilha_em_gaveta() && !menu && nLinhasV &&
            (linhas[foco].tipo == LR_CAND || (!mais && !ver && temMenu(&linhas[foco])))) {
          float dh = gvDicasLarg(kh, rh, 1), dd = gvDicasLarg(k, rt, 3);
          comDica = 10.0f + dh + 22.0f + dd + 10.0f <= w;
        }
        if (comDica) a = 0.0f;   // o contador cede o lugar
#endif
        { TxtLinha l = txt_linha(TXT_ILHA_APOIO, q, 243, 242, 239, 115);
          txt_desenhar_alpha(l, x0 + 10.0f, yc - (float)l.h * 0.5f, a); }
#ifdef NV_ANDROID
        a = aCont;
        if (comDica) plrui_dicas(kh, rh, 1, x0 + 10.0f, yc, 0, a);
#endif
        if (menu) plrui_dicas(km, rm, 2, x0 + w - 10.0f, yc, 1, a);
        else plrui_dicas(k, rt, 3, x0 + w - 10.0f, yc, 1, a);
      } else {
        const char *rot[4], *ks[3] = { "OK", "\xe2\x86\x90 \xe2\x86\x92", "Voltar" };
        int n = nAcoes(linhas[foco].slot, rot, 4);
        const char *rs[3] = { n ? rot[syncAcao < n ? syncAcao : 0] : "", "Op\xc3\xa7\xc3\xa3o", "Fechar" };
        if (n == 1) { const char *k2[2] = { "OK", "Voltar" }, *r2[2] = { rot[0], "Fechar" };
          plrui_dicas(k2, r2, 2, x0 + w - 10.0f, yc, 1, a); }
        else if (n) plrui_dicas(ks, rs, 3, x0 + w - 10.0f, yc, 1, a);
        else plrui_dicas(ks + 2, rs + 2, 1, x0 + w - 10.0f, yc, 1, a);
      }
    } }
  if (menu) {
    // The island clips its body; the side menu extends outside that rectangle.
    gfx_sem_recorte(); desenharMenu(c, a);
    gfx_recorte(c.x, c.y, c.w, c.h);
  }
}

// --- the second subtitle on screen ---------------------------------------------------
// TOP BAND. The primary keeps the bottom (where the person's position setting
// puts it, above the controls and the next-episode card). The second subtitle
// takes the top of the picture, the convention of mpv's secondary-sid: it
// never competes with a multi-line primary, with the progress bar, with the
// skip/next-episode buttons or with the OSD, which all live at the bottom.
// What does live at the top is the clock island (and the format badges next
// to it while the OSD is up): the band moves below them while the controls
// are up and squeezes to the side of a grown island (the subtitle panel).
#define LEG2_LINHAS 4
static float bandaFim;
static float larguraSecundaria(void) { return NV_TELA_W - 120.0f; }

static void corEstilo(int i, int *r, int *g, int *b) {
  static const unsigned char c[VIDEO_LEG_NCORES][3] = {
    {255,255,255},{255,222,48},{64,224,112},{78,156,255},{255,80,80},{18,18,18}};
  if (i < 0 || i >= VIDEO_LEG_NCORES) i = 0;
  *r = c[i][0]; *g = c[i][1]; *b = c[i][2];
}

typedef struct { TxtLinha cor, borda; } Leg2Linha;

// Arabic/Hebrew: shape + visual order of an already wrapped line (bidi.c),
// in place. Latin text is left byte-identical.
static void visualLinha(TxtFamilia fam, TxtEstilo est, char *linha) {
  char v[768];
  if (txt_bidi_legenda(fam, est, linha, v, sizeof v) > 0) memcpy(linha, v, strlen(v) + 1);
}

static int quebrar(const LegendaCue *c, const VideoLegendaEstilo *e, TxtEstilo est, int r, int g, int b, int borda, unsigned corBorda,
                   float maxW, Leg2Linha *out, int max) {
  char texto[768], *linha, *salva;
  TxtFamilia fam = (TxtFamilia)e->familia;
  int enf = (c->negrito || e->negrito ? TXT_ENF_NEGRITO : 0) | (c->italico ? TXT_ENF_ITALICO : 0);
  int n = 0;
  snprintf(texto, sizeof texto, "%s", c->texto);
  for (linha = strtok_r(texto, "\n", &salva); linha && n < max; linha = strtok_r(NULL, "\n", &salva)) {
    char atual[768] = "", tent[768], *pal, *sp;
    for (pal = strtok_r(linha, " ", &sp); pal; pal = strtok_r(NULL, " ", &sp)) {
      snprintf(tent, sizeof tent, "%s%s%s", atual, atual[0] ? " " : "", pal);
      if (atual[0] && txt_linha_corta_enfase(est, tent, r, g, b, 255, 1e9f, fam, enf).w > maxW) {
        if (n >= max) break;
        visualLinha(fam, est, atual);
        out[n].cor = txt_linha_corta_enfase(est, atual, r, g, b, 255, maxW, fam, enf);
        out[n].borda = borda ? txt_linha_corta_enfase(est, atual, (corBorda >> 16) & 255, (corBorda >> 8) & 255, corBorda & 255, 255, maxW, fam, enf) : (TxtLinha){0};
        n++;
        snprintf(atual, sizeof atual, "%s", pal);
      } else snprintf(atual, sizeof atual, "%s", tent);
    }
    if (atual[0] && n < max) {
      visualLinha(fam, est, atual);
      out[n].cor = txt_linha_corta_enfase(est, atual, r, g, b, 255, maxW, fam, enf);
      out[n].borda = borda ? txt_linha_corta_enfase(est, atual, (corBorda >> 16) & 255, (corBorda >> 8) & 255, corBorda & 255, 255, maxW, fam, enf) : (TxtLinha){0};
      n++;
    }
  }
  return n;
}

void legendasui_banda_zerar(void) { bandaFim = 0.0f; }

// Same eight vertical offsets as baseLegendaPrincipal. The player supplies its
// actual safe bottom anchor (controls, mobile transport and next-episode card).
// Remove the primary's offset before applying the independent secondary one.
static float deslocamentoPosicao(int posicao) {
  return posicao >= 3 ? -(posicao - 3) * 48.0f : (3 - posicao) * 20.0f;
}

// Estilo proprio da segunda legenda (Ajustes): cada campo "igual a principal"
// (0 / -1) segue o estilo da principal, como era antes.
static VideoLegendaEstilo estiloSecundario(const VideoLegendaEstilo *e, TxtEstilo *est, int *r, int *g, int *b,
                                           int *fundo, int *borda) {
  VideoLegendaEstilo secundario;
  int pct;
  ajustes_leg2_estilo(e, &secundario);
  pct = secundario.tamanho;
  if (pct < TXT_LEG_PCT_MIN) pct = TXT_LEG_PCT_MIN;
  if (pct > TXT_LEG_PCT_MAX) pct = TXT_LEG_PCT_MAX;
  pct = (pct / 10) * 10;
  *est = (TxtEstilo)(TXT_LEG_50 + (pct - TXT_LEG_PCT_MIN) / 10);
  corEstilo(secundario.cor, r, g, b);
  *fundo = secundario.fundo;
  *borda = secundario.borda;
  return secundario;
}

void legendasui_desenhar_secundaria(const LegendasGeo *g) {
  LegendaCue cues[LEGENDA_SIMULTANEAS];
  Leg2Linha ln[LEG2_LINHAS];
  const VideoLegendaEstilo *principal = player_leg_estilo();
  VideoLegendaEstilo secundario;
  const VideoLegendaEstilo *e = &secundario;
  int n, i, nl = 0, r, gg, b, fundo, borda, posicao = ajustes_leg2_posicao();
  float topo, x0 = 60.0f, x1 = 60.0f + larguraSecundaria(), alpha, y, altura = 0.0f;
  TxtEstilo est;
  GfxRect il;
  bandaFim = 0.0f;
  // Minimised player / window animation: the second line has nowhere honest
  // to go, and the primary still identifies the scene.
  if (!g || g->videoW < NV_TELA_W * 0.6f) return;
  if (posicao >= 0 && g->baseY <= 0.0f) return;   // explicit position needs the real safe anchor
  n = legenda2_cues(g->pos, cues, LEGENDA_SIMULTANEAS);
  if (n <= 0) return;
  secundario = estiloSecundario(principal, &est, &r, &gg, &b, &fundo, &borda);
  alpha = (e->opacidade == 3 ? .25f : e->opacidade == 2 ? .5f : e->opacidade == 1 ? .75f : 1.f) * g->alpha;
  topo = 48.0f + 72.0f * (g->osd < 0 ? 0 : g->osd > 1 ? 1 : g->osd);
  if (g->videoY > topo) topo = g->videoY + 24.0f;   // letterbox: start on the picture
  if (posicao < 0 && !g->junto && plrilha_rect(&il)) {
    float s = gfx_escala_ui();
    il.x *= s; il.y *= s; il.w *= s; il.h *= s;
    if (il.y < topo + 260.0f && il.y + il.h > topo) {
      if (il.y + il.h + 16.0f < topo + 120.0f) topo = il.y + il.h + 16.0f;   // small pill: go under it
      else if (il.x + il.w * 0.5f > NV_TELA_W * 0.5f) x1 = il.x - 32.0f;
      else x0 = il.x + il.w + 32.0f;
      if (x1 - x0 < 560.0f) { x0 = 60.0f; x1 = 60.0f + larguraSecundaria(); topo = il.y + il.h + 16.0f; }
    }
  }
  for (i = 0; i < n && nl < LEG2_LINHAS; i++)
    nl += quebrar(&cues[i], e, est, r, gg, b, borda, ajustes_leg_borda_rgb(e->corBorda), x1 - x0, ln + nl, LEG2_LINHAS - nl);
  if (g->junto || posicao >= 0) {
    // Stacked: the whole block ends just above the primary (2-line cues grow
    // upward, never over it) and stays inside the picture.
    for (i = 0; i < nl; i++) altura += (float)ln[i].cor.h + (i ? 5.0f : 0.0f);
    if (posicao >= 0)
      topo = g->baseY - deslocamentoPosicao(principal->posicao) + deslocamentoPosicao(posicao) - altura;
    else topo = g->baseY - 10.0f - altura;
    if (topo < 8.0f) topo = 8.0f;
  }
  y = topo;
  for (i = 0; i < nl; i++) {
    TxtLinha l = ln[i].cor;
    float x = (x0 + x1) * 0.5f - (float)l.w * 0.5f;
    if (fundo) gfx_cor((GfxRect){ x - 18, y - 6, (float)l.w + 36, (float)l.h + 12 }, .16f, 0, 0, 0, fundo * .16f * alpha);
    txt_desenhar_borda(ln[i].borda, x, y, borda, alpha);
    txt_desenhar_alpha(l, x, y, alpha);
    y += (float)l.h + 5.0f;
  }
  if (posicao < 0 && !g->junto) bandaFim = y;
}

// Altura do bloco da segunda legenda agora (0 = nada a mostrar). O player usa
// para abrir lugar EMBAIXO da principal no modo "Junto da principal".
float legendasui_altura_secundaria(const LegendasGeo *g) {
  LegendaCue cues[LEGENDA_SIMULTANEAS];
  Leg2Linha ln[LEG2_LINHAS];
  const VideoLegendaEstilo *principal = player_leg_estilo();
  VideoLegendaEstilo secundario;
  const VideoLegendaEstilo *e = &secundario;
  int n, i, nl = 0, r, gg, b, fundo, borda;
  float altura = 0.0f;
  TxtEstilo est;
  if (!g || g->videoW < NV_TELA_W * 0.6f) return 0.0f;
  if (ajustes_leg2_posicao() >= 0) return 0.0f;   // manual position overrides stacking
  n = legenda2_cues(g->pos, cues, LEGENDA_SIMULTANEAS);
  if (n <= 0) return 0.0f;
  secundario = estiloSecundario(principal, &est, &r, &gg, &b, &fundo, &borda);
  for (i = 0; i < n && nl < LEG2_LINHAS; i++)
    nl += quebrar(&cues[i], e, est, r, gg, b, borda, ajustes_leg_borda_rgb(e->corBorda), larguraSecundaria(), ln + nl, LEG2_LINHAS - nl);
  for (i = 0; i < nl; i++) altura += (float)ln[i].cor.h + (i ? 5.0f : 0.0f);
  return altura;
}

float legendasui_topo_livre(float minimo) {
  return bandaFim > 0.0f && bandaFim + 12.0f > minimo ? bandaFim + 12.0f : minimo;
}
