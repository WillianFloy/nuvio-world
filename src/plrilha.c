// A ilha do relogio dentro do player — ver plrilha.h.
//
// CUSTO, a mesma regra da ilha.c: uma sombra do tamanho da ilha, o miolo, a
// luz de canto, o texto do cabecalho e o corpo de quem pediu. Nada de tela
// cheia (o veu de cima do aviso sozinho e o unico, e so sem o OSD).
#include "central.h"
#include "horafmt.h"
#include "plrilha.h"
#include "plrui.h"
#include "ajustes.h"
#include "anim.h"
#include "idioma.h"
#include "layout.h"
#include "text.h"
#include "relogiofim.h"
#include "desempenho.h"
#include "velocidade.h"
#include "ponteiro.h"
#include "v7.h"
#define NV_ESCALA_TELA   // o arquivo inteiro mede pela tela virtual (escala.h)
#include "escala.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "textvar_m.h"   // T006 2c: familia por tela (so Android)

// A mola da ilha (ilha.c, ILHA_MOLA_W/Z; o Spotlight usa a mesma, SP_MOLA).
#define MOLA_W 10.0f
#define MOLA_Z 0.72f
// Mesma margem e mesmo topo da ilha da Home (dono, 12/10: simetrica com os
// selos do lado oposto em player.c, que seguem a mesma margem).
// T007 (Android): a mesma ancora da ilha de fora, 46/56 em px reais (layout.h).
// D11: a ilha do player desenha em escala 1,0 (px reais); so o corpo (folha) e o
// cartao do centro ficam na escala da interface.
#ifdef NV_ANDROID
#define X_ESQ   NV_ILHA_DIR_R
#define Y_TOPO  NV_ILHA_TOPO_R
#define CAB_H   (64.0f * gfx_escala_ui())   // cabecalho do corpo: 64 NA ESCALA DA FOLHA (streams.c FOLHA_ILHA_CAB)
#define ESC_PED gfx_escala_ui()             // ped.w / ped.h chegam na escala da interface
#define TELA_ILHA_W NV_LAYOUT_REAL_W
#else
#define X_ESQ   NV_ILHA_MARGEM_D
#define Y_TOPO  NV_ILHA_Y
#define CAB_H   64.0f      // cabecalho do corpo = a pilula aberta
#define ESC_PED 1.0f
#define TELA_ILHA_W NV_TELA_W
#endif
#define PIL_H   56.0f
#define RAIO_CORPO 20.0f   // World 03/12: 14 na linha, 20 no corpo (Grupo 3/4)
// A frase do aviso no player: mais larga que a da ilha de fora (760), porque
// os avisos de fonte do player sao frases inteiras e nao ha nada ao lado.
#define PLR_TEXTO_MAX 1300.0f

static PlrIlhaPedido gav;   // a gaveta World (gavetaDesenhar)
static char gavT[200], gavD[80], gavI[32];
static int temGav, gavQuer, emGaveta, gavAberta;
#ifdef NV_ANDROID
static int gavAba = -1;   // T009: abas "Faixas | Estilo" no cabecalho da gaveta (plrui_gv_abas); -1 = o titulo do filme
#endif
static PlrIlhaPedido ped, ult;      // o deste quadro e o ultimo com corpo
static int temPed, temUlt, escondida;
static char pedTexto[200], pedDir[80], pedIcone[32];
static char ultTexto[200], ultDir[80], ultIcone[32];
static float relA;                  // opacidade do OSD neste quadro
static double falta = -1.0;
// #202: a velocidade da reproducao (centesimos); fora de 1x vai na pilula,
// depois do "termina as", no acento.
static int velCent = VEL_NORMAL;
static float W, vW, H, vH, A, corpoA, textoA = 1.0f, slDx;
static GfxRect ultRect;
static int ultOk;
static Uint32 ultQuadro;
static int dir;
// MEDIDOR DE DESEMPENHO (desempenho.h): so na pilula da HORA sozinha (sem
// pedido nem corpo saindo). dsP = a forma deste quadro; dsA = o corpo dele.
static int dsP;
static float dsA;
#ifdef NV_SHOT_HOOKS
static time_t horaFixa;
void plrilha_shot_hora(time_t t) { horaFixa = t; }
static GfxRect shotCentro;
int plrilha_shot_centro(GfxRect *r) { *r = shotCentro; return r->w > 0; }
static float shotTxtX, shotFimX;
static int shotTemFim;
void plrilha_shot_linha(float *t, float *f, int *tf) { *t = shotTxtX; *f = shotFimX; *tf = shotTemFim; }
#endif

static float mola(float *v, float x, float alvo, float dt) {
  int k;
  if (anim_politica_reduzida || ajustes_animacoes_reduzidas()) { *v = 0.0f; return alvo; }
  if (dt > 0.05f) dt = 0.05f;
  for (k = 0; k < 4; k++) {
    float h = dt * 0.25f, ac = MOLA_W * MOLA_W * (alvo - x) - 2.0f * MOLA_Z * MOLA_W * (*v);
    *v += ac * h;
    x += *v * h;
  }
  return x;
}

static void copiar(PlrIlhaPedido *d, const PlrIlhaPedido *s, char *t, char *dr, char *ic) {
  *d = *s;
  snprintf(t, 200, "%s", s->texto ? s->texto : "");
  snprintf(dr, 80, "%s", s->direita ? s->direita : "");
  snprintf(ic, 32, "%s", s->icone ? s->icone : "");
  d->texto = t[0] ? t : NULL;
  d->direita = dr[0] ? dr : NULL;
  d->icone = ic[0] ? ic : NULL;
}

// CARTAO CENTRAL (dono, 03/10: "ao abrir o filme pode deixar o componente de
// opening source no meio da tela, centralizado, mesmo sem o relogio"): o
// pedido com `centro` nao passa pela ilha do canto. Vira um cartao no mesmo
// material, so com o corpo, no centro, que entra e sai por alfa.
static PlrIlhaPedido cen, cenUlt;
static char cenT[200], cenD[80], cenI[32], cenUT[200], cenUD[80], cenUI[32];
static int temCen;
static float cenA, cenCorpoA, cenW, cenH, cenVW, cenVH;
static Uint32 cenQuadro;
// Quanto a pilula da HORA segura depois que um corpo com `voltaRelogio` acaba,
// antes de encolher e sair (o corpo vira o relogio e ai some).
#define HORA_SEGURA_MS 800u
static Uint32 horaAte;
static int prevVolta;

void plrilha_pedir(const PlrIlhaPedido *p) {
  if (p->gaveta) {   // a gaveta mora fora da ilha (gavetaDesenhar)
    copiar(&gav, p, gavT, gavD, gavI);
    temGav = 1; gavQuer = 1;
#ifdef NV_ANDROID
    gavAba = plrui_gv_abas_tomar();
#endif
    return;
  }
  if (p->centro && p->w > 0.0f && p->h > 0.0f) {
    copiar(&cen, p, cenT, cenD, cenI);
    temCen = 1;
    return;
  }
  // BAIXA PRIORIDADE (guia parental): nunca derruba um pedido que ja esta no
  // quadro, e qualquer outro pedido a derruba, venha antes ou depois dela.
  if (p->baixa && temPed) return;
  if (temPed && ped.baixa) temPed = 0;
  // Quem tem corpo vence quem e so aviso: a lista aberta nao vira toast.
  if (temPed && ped.w > 0.0f && p->w <= 0.0f) return;
  copiar(&ped, p, pedTexto, pedDir, pedIcone);
  temPed = 1;
}

void plrilha_relogio(float a, double f) {
  if (a > relA) relA = a;
  falta = f;
}

void plrilha_velocidade(int cent) { velCent = cent > 0 ? cent : VEL_NORMAL; }

static char titulo[256];
void plrilha_titulo(const char *t) { snprintf(titulo, sizeof titulo, "%s", t ? t : ""); }

// Sem pedido com corpo NO QUADRO o ultimo nao vale mais (ver plrilha_desenhar):
// quem esconde a ilha antes dos pedidos (estatisticas) impediria ate a troca
// de um corpo pelo outro — a ilha nova nasceria com o cabecalho dela sobre o
// corpo antigo um quadro inteiro.
void plrilha_esconder(void) { escondida = 1; temUlt = 0; corpoA = 0.0f; }

int plrilha_direita(void) {
  return 1;   // sempre a direita (dono, 03/10)
}

int plrilha_rect(GfxRect *r) {
  if (!ultOk || !r) return ultOk;
  *r = ultRect;
#ifdef NV_ANDROID
  // D11: ultRect e em px reais (escala 1,0); quem consome mede na escala da interface.
  { float e = gfx_escala_ui() > 0.0f ? gfx_escala_ui() : 1.0f;
    r->x /= e; r->y /= e; r->w /= e; r->h /= e; }
#endif
  return ultOk;
}
float plrilha_corpo_alfa(void) { return temUlt ? corpoA : 0.0f; }

// --- a linha da pilula ------------------------------------------------------------
typedef struct {
  TxtLinha txt, hora, fim, dir, vel, sub;
  float w;                 // largura do conteudo (sem o recuo)
  float ds;                // o trecho do medidor no fim da linha (0 = nada)
  int temIcone, temTxt, temFim, temVel;
} Linha;

static void horaAgora(char *h, size_t n, char *fim, size_t nf) {
  time_t t = time(NULL);
  struct tm lt;
#ifdef NV_SHOT_HOOKS
  if (horaFixa) t = horaFixa;
#endif
  localtime_r(&t, &lt);
  hora_tela(h, n, &lt);
  fim[0] = 0;
  if (falta >= 0.0) relogio_fim_ilha(fim, nf, t, falta);
}

static float montar(const PlrIlhaPedido *p, Linha *L) {
  char h[16], fim[RELOGIO_FIM_MAX];
  float w = 0.0f;
  memset(L, 0, sizeof *L);
  horaAgora(h, sizeof h, fim, sizeof fim);
  L->temIcone = p && p->icone;
  L->temTxt = p && p->texto;
  L->temFim = (!p || !p->semFim) && fim[0];
#ifdef NV_ANDROID
  // T007 (rodada 4): a hora do player e a da ilha padrao da Home -- o mesmo estilo
  // tabular (TXT_RELOGIO_G3, Montserrat 700 26, text.c), entao "11:11" e "10:08"
  // medem igual e o centro vertical sai da mesma altura de linha.
  L->hora = txt_linha(TXT_RELOGIO_G3, h, 243, 242, 239, 255);
#else
  L->hora = txt_linha(TXT_ILHA_NOME, h, 243, 242, 239, 255);
#endif
  // ALERTA (World 03/12): duas linhas -- o que aconteceu e, em cinza, o que
  // fazer. Sem a hora: a linha e so o alerta.
  if (p && p->sub && p->texto) {
    L->temIcone = p->icone != NULL;
    L->txt = txt_linha_corta(TXT_ILHA_NOME, p->texto, 243, 242, 239, 255, PLR_TEXTO_MAX);
    L->sub = txt_linha_corta(TXT_G19M, p->sub, 169, 169, 177, 255, PLR_TEXTO_MAX);
    L->temTxt = 1; L->temFim = 0;
    w = (L->temIcone ? 32.0f + 16.0f : 0.0f) + (float)(L->txt.w > L->sub.w ? L->txt.w : L->sub.w);
    L->w = w;
    return w;
  }
  if (L->temIcone) w += 32.0f + 14.0f;
  if (p && p->respira) w += 10.0f + 14.0f;
  if (L->temTxt) {
    if (p->tituloLeve) L->txt = txt_linha_corta(PLR_TIT_ESTILO, p->texto, PLR_TIT_R, PLR_TIT_G, PLR_TIT_B, 255, PLR_TEXTO_MAX);
    else L->txt = txt_linha_corta(TXT_ILHA_NOME, p->texto, 243, 242, 239, 255, PLR_TEXTO_MAX);
    w += (float)L->txt.w + 12.0f;
  }
  if (p && p->pontos > 0) w += 4.0f + p->pontos * 8.0f + (p->pontos - 1) * 7.0f + 12.0f;
  if (L->temTxt || (p && p->pontos > 0)) w += 1.0f + 12.0f;   // separador
  w += (float)L->hora.w;
  if (L->temFim) {
    L->fim = txt_linha(TXT_G19M, fim, 243, 242, 239, 153);
    w += 12.0f + 1.0f + 12.0f + (float)L->fim.w;
  }
  if (velCent != VEL_NORMAL) {
    char v[16];
    float ar, ag, ab;
    vel_rotulo(v, sizeof v, velCent);
    plrui_decimal(v);
    ajustes_acento(&ar, &ag, &ab);
    L->vel = txt_linha(TXT_G19M, v, (int)(ar * 255.0f), (int)(ag * 255.0f), (int)(ab * 255.0f), 255);
    L->temVel = 1;
    w += 12.0f + 1.0f + 12.0f + (float)L->vel.w;
  }
  if (p && p->direita) L->dir = txt_linha(TXT_G19M, p->direita, 243, 242, 239, 140);
  L->ds = dsP ? desempenho_linha_w(dsP) : 0.0f;
  w += L->ds;
  L->w = w;
  return w;
}

// tOff/tK: o texto sai da linha (#205, `insetEsq`): ele desenha em x+tOff e
// abre mao do seu espaco na razao tK (1 = fora da linha; o resto encolhe para
// a direita, onde o relogio continua encostado).
static void desenharLinha(const PlrIlhaPedido *p, const Linha *L, float x, float yc, float a, float tOff, float tK) {
  float cr = 1, cg = 1, cb = 1;
  if (a < 0.01f) return;
  if (p && p->sub && p->texto) {   // o alerta de duas linhas
    float s3[3], ar = 0.961f, ag = 0.725f, ab = 0.259f, th = (float)L->txt.h + 4.0f + (float)L->sub.h;
    if (p->corIcone == 0) ar = ag = ab = 1.0f;
    else if (p->corIcone == 2) ajustes_acento(&ar, &ag, &ab);
    if (L->temIcone) {
      v7_sup(V7_SF3, &s3[0], &s3[1], &s3[2]);
      gfx_cor((GfxRect){ x, yc - 16.0f, 32.0f, 32.0f }, 9.0f / 32.0f, s3[0], s3[1], s3[2], a);
      gfx_icone((GfxRect){ x + 7.0f, yc - 9.0f, 18.0f, 18.0f }, p->icone, ar, ag, ab, a);
      x += 32.0f + 16.0f;
    }
    txt_desenhar_alpha(L->txt, x, yc - th * 0.5f, a);
    txt_desenhar_alpha(L->sub, x, yc - th * 0.5f + (float)L->txt.h + 4.0f, a);
    (void)tOff; (void)tK;
    return;
  }
  if (L->temIcone) {
    // World 03/12: o icone num quadrado de 32 (raio 9, sf3); a cor so nele.
    float s3[3];
    if (p->corIcone == 1) { cr = 0.961f; cg = 0.725f; cb = 0.259f; }
    else if (p->corIcone == 2) ajustes_acento(&cr, &cg, &cb);
    v7_sup(V7_SF3, &s3[0], &s3[1], &s3[2]);
    gfx_cor((GfxRect){ x, yc - 16.0f, 32.0f, 32.0f }, 9.0f / 32.0f, s3[0], s3[1], s3[2], a);
    gfx_icone((GfxRect){ x + 7.0f, yc - 9.0f, 18.0f, 18.0f }, p->icone, cr, cg, cb, a);
    x += 32.0f + 14.0f;
  }
  if (p && p->respira) {
    plrui_respira(x + 5.0f, yc, 10.0f, SDL_GetTicks(), a);
    x += 10.0f + 14.0f;
  }
  if (L->temTxt) {
    txt_desenhar_alpha(L->txt, x + tOff, yc - (float)L->txt.h * 0.5f, a);
#ifdef NV_SHOT_HOOKS
    shotTxtX = x + tOff;
#endif
    x += ((float)L->txt.w + 12.0f) * (1.0f - tK);
  }
  if (p && p->pontos > 0) {
    float ar, ag, ab;
    int i;
    ajustes_acento(&ar, &ag, &ab);
    x += 4.0f;
    for (i = 0; i < p->pontos; i++) {
      GfxRect d = { x, yc - 4.0f, 8.0f, 8.0f };
      if (i == p->ponto) gfx_cor(d, 0.5f, ar, ag, ab, a);
      else gfx_cor(d, 0.5f, 1, 1, 1, 0.25f * a);
      x += 8.0f + 7.0f;
    }
    x += 12.0f - 7.0f;
  }
  if (L->temTxt || (p && p->pontos > 0)) { plrui_sep(x, yc, a); x += 1.0f + 12.0f; }
  txt_desenhar_alpha(L->hora, x, yc - (float)L->hora.h * 0.5f, a);
  x += (float)L->hora.w;
  if (L->temFim) {
    x += 12.0f;
    plrui_sep(x, yc, a);
    x += 1.0f + 12.0f;
    txt_desenhar_alpha(L->fim, x, yc - (float)L->fim.h * 0.5f + 1.0f, a);
    x += (float)L->fim.w;
  }
  if (L->temVel) {
    x += 12.0f;
    plrui_sep(x, yc, a);
    x += 1.0f + 12.0f;
    txt_desenhar_alpha(L->vel, x, yc - (float)L->vel.h * 0.5f + 1.0f, a);
    x += (float)L->vel.w;
  }
  if (L->ds > 0.0f) desempenho_linha(dsP, x, yc, a);
#ifdef NV_SHOT_HOOKS
  shotFimX = x; shotTemFim = L->temFim;
#endif
}

// O MATERIAL WORLD (03/12, Grupos 3 e 4): a superficie do tom com fio de 1 px
// e sombra caida, igual a ilha de fora (acabou o vidro/cinza do player nos
// paineis que nascem daqui).
static void materialWorld(GfxRect r, float raioPx, float a, int semSombra, float fora) {
  float sf[3], sl[3], raio;
  if (r.w <= 0.0f || r.h <= 0.0f || a <= 0.002f) return;
  raio = raioPx / (r.h > 1.0f ? r.h : 1.0f);
  if (raio > 0.5f) raio = 0.5f;
  v7_sup(V7_SF, &sf[0], &sf[1], &sf[2]);
  v7_sup(V7_SFL, &sl[0], &sl[1], &sl[2]);
  if (!semSombra) gfx_sombra_sob((GfxRect){ r.x - 16.0f, r.y + 2.0f, r.w + 32.0f, r.h + 30.0f }, 1.0f, 0, 0.5f,
                                 0, 0, 0, 0.45f * a, r, raio * r.h, a);
#ifdef NV_ANDROID
  // T007: como a ilha de fora (ilha.c): a linha em repouso tem fundo opaco e o fio
  // de 1 px POR FORA (box-shadow 0 0 0 1px do prototipo); `fora` (1 -> 0) leva o
  // fio para dentro conforme a forma vira corpo.
  gfx_cor(r, raio, sf[0], sf[1], sf[2], (0.96f + 0.04f * fora) * a);
  gfx_anel((GfxRect){ r.x - fora, r.y - fora, r.w + 2.0f * fora, r.h + 2.0f * fora },
           (raio * r.h + fora) / (r.h + 2.0f * fora), 1.0f, sl[0], sl[1], sl[2], a);
#else
  (void)fora;
  gfx_cor(r, raio, sf[0], sf[1], sf[2], 0.96f * a);
  gfx_anel(r, raio, 1.0f, sl[0], sl[1], sl[2], a);
#endif
}

static void plrilha_desenharCorpo_(Uint32 agora);
// Camada ampliada (escala.h): o corpo desenha na tela virtual.
// --- GAVETA WORLD (ver plrilha.h) ---------------------------------------------
static float gavW;
static Uint32 gavT0;
int plrilha_em_gaveta(void) { return emGaveta; }
int plrilha_gaveta_aberta(void) { return gavAberta; }
static void gavetaDesenhar(Uint32 agora) {
  float f, k, x, sf[3], sl[3];
  static int vis;
  char h[16], fim[64];
  if (gavQuer && !vis) { vis = 1; gavT0 = agora ? agora : 1u; }
  if (!gavQuer && vis) { vis = 0; gavT0 = agora ? agora : 1u; }
  f = gavT0 ? (float)(Sint32)(agora - gavT0) / (vis ? 520.0f : 360.0f) : 1.0f;
  f = anim_clamp(f, 0.0f, 1.0f);
  if (anim_politica_reduzida || ajustes_animacoes_reduzidas()) f = 1.0f;
  k = vis ? v7_bezier(0.2f, 0.0f, 0.0f, 1.0f, f) : 1.0f - v7_bezier(0.4f, 0.0f, 1.0f, 1.0f, f);
  gavQuer = 0;
  gavAberta = vis || k > 0.01f;
  if (!temGav || k < 0.005f) { if (!vis) temGav = 0; gavAberta = vis; return; }
  if (gav.w > 0.0f) gavW = gav.w;
  x = NV_TELA_W - gavW * k;
  v7_sup(V7_SF, &sf[0], &sf[1], &sf[2]);
#ifdef NV_ANDROID
  v7_sup_cor(V7_SFL, &sl[0], &sl[1], &sl[2]);   // T023: desenhado com gfx_cor (passa por gfx_tema_cor)
#else
  v7_sup(V7_SFL, &sl[0], &sl[1], &sl[2]);
#endif
  { GfxRect R = { x, 0.0f, gavW, NV_TELA_H };
    float ca = anim_clamp(k * 1.4f - 0.2f, 0.0f, 1.0f);
    gfx_sombra_sob((GfxRect){ R.x - 60.0f, R.y, R.w + 60.0f, R.h }, 1.0f, 0, 0.5f, 0, 0, 0, 0.55f * k, R, 0.0f, k);
    gfx_cor(R, 0.0f, sf[0], sf[1], sf[2], 1.0f);
#ifdef NV_ANDROID
    gfx_cor(v7_linha_px((GfxRect){ R.x, R.y, 1.0f, R.h }), 0.0f, sl[0], sl[1], sl[2], 1.0f);   // T023: 1 px do dispositivo
#else
    gfx_cor((GfxRect){ R.x, R.y, 1.0f, R.h }, 0.0f, sl[0], sl[1], sl[2], 1.0f);
#endif
    gfx_recorte(R.x, R.y, R.w, R.h);
    // O cabecalho: hora | nome  contagem ............ TITULO
    { float yc = PLR_GAV_CAB * 0.5f, xx = R.x + 32.0f, dirX = R.x + R.w - 32.0f;
#ifndef NV_ANDROID
      TxtLinha lh;
#endif
#ifdef NV_ANDROID
      // T009 R1 (redesign-v8 g9.js gavHTML): hora e nome 700 26 #f2f2f4, fio 1 x 24, vao 14, contagem 500 21
      // #a9a9b1; a direita as abas Faixas | Estilo (Legendas) ou o titulo do filme (.kick 700 16, 2,4, #8d8d96).
      horaAgora(h, sizeof h, fim, sizeof fim);
      xx += plrui_gv_hora(h, xx, yc, ca) + 14.0f;   // numerais tabulares, como o prototipo
      gfx_cor(v7_linha_px((GfxRect){ xx, yc - 12.0f, 1.0f, 24.0f }), 0.0f, sl[0], sl[1], sl[2], ca);
      xx += 15.0f;
      if (gav.texto && gav.texto[0]) {
        TxtLinha ln = txt_linha(TXT_GV_26B, gav.texto, 242, 242, 244, 255);
        txt_desenhar_alpha(ln, xx, yc - (float)ln.h * 0.5f - 1.0f, ca);
        xx += (float)ln.w + 14.0f;
      }
      if (gav.direita && gav.direita[0]) {
        TxtLinha ld = txt_linha(TXT_GV_21M, gav.direita, 169, 169, 177, 255);
        txt_desenhar_alpha(ld, xx, yc - (float)ld.h * 0.5f - 1.0f, ca);
        xx += (float)ld.w + 14.0f;
      }
      if (gavAba >= 0) plrui_gv_seg("Faixas", "Estilo", gavAba, 0, dirX, yc, ca);
      else if (titulo[0]) plrui_gv_kicker(titulo, dirX, xx, yc, ca);
#else
      horaAgora(h, sizeof h, fim, sizeof fim);
      lh = txt_linha(TXT_M_G23B_B, h, 243, 242, 239, 255);
      txt_desenhar_alpha(lh, xx, yc - (float)lh.h * 0.5f, ca);
      xx += (float)lh.w + 14.0f;
      gfx_cor((GfxRect){ xx, yc - 15.0f, 1.0f, 30.0f }, 0.0f, 1, 1, 1, 0.18f * ca);
      xx += 15.0f;
      if (gav.texto && gav.texto[0]) {
        TxtLinha ln = txt_linha(TXT_M_G23B_B, gav.texto, 243, 242, 239, 255);
        txt_desenhar_alpha(ln, xx, yc - (float)ln.h * 0.5f, ca);
        xx += (float)ln.w + 14.0f;
      }
      if (gav.direita && gav.direita[0]) {
        TxtLinha ld = txt_linha(TXT_G19M, gav.direita, 141, 141, 150, 255);
        txt_desenhar_alpha(ld, xx, yc - (float)ld.h * 0.5f + 1.0f, ca);
        xx += (float)ld.w + 14.0f;
      }
      if (titulo[0] && dirX - xx > 80.0f) {
        char up[256];
        size_t i;
        for (i = 0; titulo[i] && i + 1 < sizeof up; i++)
          up[i] = (titulo[i] >= 'a' && titulo[i] <= 'z') ? (char)(titulo[i] - 32) : titulo[i];
        up[i] = 0;
        { TxtLinha lt = txt_linha_corta(TXT_G16B, up, 141, 141, 150, 255, dirX - xx - 24.0f);
          txt_desenhar_alpha(lt, dirX - (float)lt.w, yc - (float)lt.h * 0.5f, ca); }
      }
#endif
#ifdef NV_ANDROID
      gfx_cor(v7_linha_px((GfxRect){ R.x, PLR_GAV_CAB, R.w, 1.0f }), 0.0f, sl[0], sl[1], sl[2], ca); }
#else
      gfx_cor((GfxRect){ R.x, PLR_GAV_CAB, R.w, 1.0f }, 0.0f, sl[0], sl[1], sl[2], ca); }
#endif
    if (gav.corpo) {
      emGaveta = 1;
      gav.corpo((GfxRect){ R.x, PLR_GAV_CAB + 1.0f, R.w, NV_TELA_H - PLR_GAV_CAB - 1.0f }, ca, gav.u);
      emGaveta = 0;
    }
    gfx_sem_recorte(); }
}

static void cartaoCentro(Uint32 agora) {
  float dt = cenQuadro ? (float)(agora - cenQuadro) / 1000.0f : 1.0f / 60.0f;
  int quer = temCen;
  cenQuadro = agora;
  if (dt > 0.1f) dt = 0.1f;
  if (temCen) copiar(&cenUlt, &cen, cenUT, cenUD, cenUI);
  // A SAIDA E A DA ILHA: a mesma mola (MOLA_W/MOLA_Z, mola()) leva a forma ao
  // disco de PIL_H*0.6 e o alfa cai com a mesma taxa (12) de quando a ilha some.
  // O corpo sai antes da forma encolher (26, a taxa do corpo da ilha).
  { float alvoW = quer ? cenUlt.w : PIL_H * 0.6f, alvoH = quer ? cenUlt.h : PIL_H * 0.6f;
    if (cenW <= 0.0f) { cenW = alvoW; cenH = alvoH; }
    cenW = mola(&cenVW, cenW, alvoW, dt);
    cenH = mola(&cenVH, cenH, alvoH, dt); }
  if (anim_politica_reduzida || ajustes_animacoes_reduzidas()) {
    cenA = quer ? 1.0f : 0.0f; cenCorpoA = cenA;
  } else {
    cenA = anim_mola(cenA, quer ? 1.0f : 0.0f, dt, quer ? 10.0f : 12.0f);
    cenCorpoA = anim_mola(cenCorpoA, quer ? 1.0f : 0.0f, dt, quer ? 10.0f : 26.0f);
  }
  temCen = 0;
#ifdef NV_SHOT_HOOKS
  shotCentro = (GfxRect){0};
#endif
  if (cenA < 0.01f) { cenA = cenCorpoA = 0.0f; cenW = cenH = 0.0f; cenVW = cenVH = 0.0f; return; }
  { const PlrIlhaPedido *c = &cenUlt;
    float w = cenW < 8.0f ? 8.0f : cenW, h = cenH < 8.0f ? 8.0f : cenH;
    GfxRect R = { (NV_TELA_W - w) * 0.5f, (NV_TELA_H - h) * 0.5f, w, h };
    GfxRect F = { (NV_TELA_W - c->w) * 0.5f, (NV_TELA_H - c->h) * 0.5f, c->w, c->h };
#ifdef NV_SHOT_HOOKS
    shotCentro = R;
#endif
    if (c->ancoraTopo) F.y = R.y;   // o conteudo desce/sobe com a forma (nao salta para o centro novo)
    // O raio acompanha a forma como na ilha: da pilula (meia altura) ao do corpo.
    float raio = h > 70.0f ? RAIO_CORPO : 14.0f;
    if (raio > h * 0.5f) raio = h * 0.5f;
    if (raio > w * 0.5f) raio = w * 0.5f;
    materialWorld(R, raio, cenA, c->semSombra, 0.0f);
    gfx_recorte(R.x, R.y, R.w, R.h);
    // O corpo fica no tamanho final e o recorte da forma o corta (centrado, ou
    // preso ao topo da forma com `ancoraTopo`).
    if (c->corpo && cenCorpoA > 0.01f) c->corpo(F, cenCorpoA * cenA, c->u);
    gfx_sem_recorte(); }
}

void plrilha_desenhar(Uint32 agora) {
  ESCALA_INI();
  gavetaDesenhar(agora);
  if (gavAberta) escondida = 1;   // a hora foi para o cabecalho da gaveta
#ifdef NV_ANDROID
  { float ant = gfx_escala();   // D11: a ilha do player em escala 1,0
    gfx_escala_sair(1.0f);
    plrilha_desenharCorpo_(agora);
    gfx_escala_sair(ant); }
#else
  plrilha_desenharCorpo_(agora);
#endif
  cartaoCentro(agora);
  ESCALA_FIM();
}
static void plrilha_desenharCorpo_(Uint32 agora) {
  float dt = ultQuadro ? (float)(agora - ultQuadro) / 1000.0f : 1.0f / 60.0f;
  const PlrIlhaPedido *p;
  PlrIlhaPedido vazio;
  Linha L;
  float alvoW, alvoH, pilH, pad, x, conteudoW, cresce;
  int corpo, quer;
#ifdef NV_ANDROID
  float cabDs;   // altura da linha de cima quando a ilha leva o corpo do medidor
  static int menorVivo;   // o medidor Menor esta (ou acabou de estar, ilha ainda visivel) na ilha
#endif
  ultQuadro = agora;
  if (dt > 0.1f) dt = 0.1f;
  memset(&vazio, 0, sizeof vazio);
  dir = plrilha_direita();

  if (temPed && ped.w > 0.0f) { copiar(&ult, &ped, ultTexto, ultDir, ultIcone); temUlt = 1; }
  else if (!corpoA) temUlt = 0;   // escondida neste quadro zerou o ultimo
  p = temPed ? &ped : &vazio;
  corpo = temPed && ped.w > 0.0f;
  // VOLTA AO RELOGIO: o corpo que pediu `voltaRelogio` acabou. Com o relogio
  // ligado a pilula da hora segura HORA_SEGURA_MS (o corpo encolhe ate ela) e so
  // depois sai pelo caminho de sempre (!quer). Desligado, nao ha pilula para a
  // qual voltar: encolhe e some no lugar, direto.
  if (prevVolta && !temPed && ajustes_relogio_ligado()) horaAte = agora + HORA_SEGURA_MS;
  prevVolta = temPed && ped.w > 0.0f && ped.voltaRelogio;
  if (temPed || !ajustes_relogio_ligado()) horaAte = 0;
  quer = !escondida && (temPed || relA > 0.01f || central_segurar_progresso(agora) > 0.0f ||
                       (horaAte && (int)(horaAte - agora) > 0));

  // O que a linha da pilula mostra: o pedido, ou (encolhendo depois de um
  // corpo) a linha dele ate o corpo apagar — a hora volta com a forma.
  if (!temPed && temUlt && corpoA > 0.02f) p = &ult;
  // O medidor entra so na hora sozinha: aviso, lista ou carregamento na ilha
  // o tiram (e ele volta quando ela fica so com a hora).
  dsP = p == &vazio && quer ? desempenho_forma() : DS_DESLIGADO;
#ifdef NV_ANDROID
  // T007: o aviso (pilula "aberta") tem a linha de 56 do prototipo; o cabecalho do
  // corpo segue CAB_H (64: streams.c, FOLHA_ILHA_CAB, mede a folha por ele).
  pilH = p->sub && p->texto && !corpo ? 88.0f : corpo ? CAB_H : p->aberta ? NV_ILHA_H_ABERTA : PIL_H;
#else
  pilH = p->sub && p->texto && !corpo ? 88.0f : p->aberta || corpo ? CAB_H : PIL_H;
#endif
#ifdef NV_ANDROID
  // T020 (rodada 2, R2): o corpo do medidor Menor do prototipo comeca na linha de 56 (a mesma
  // da Home), nao no CAB_H de 64 do corpo de folha: ilha de 56 + 44 = 100. O painel Grande
  // (T022) tambem: ilha de 56 + 264 = 320.
  // B4: na saida da ilha dsP volta a DS_DESLIGADO antes de a forma encolher; o cabecalho fica em 56
  // ate a ilha sumir (A) ou outro conteudo a assumir, sem saltar para 64 de uma vez.
  // T022: o Grande tem a mesma linha de 56, centrada, e o corpo (grafico e estatisticas) comeca nela.
  if (dsP == DS_MENOR || dsP == DS_GRANDE) menorVivo = 1;
  else if (dsP != DS_DESLIGADO || p != &vazio || corpo || A <= 0.01f) menorVivo = 0;
  cabDs = menorVivo ? PIL_H : CAB_H;
#endif
  pad = pilH > PIL_H + 0.5f ? 28.0f : 24.0f;
  conteudoW = montar(p, &L);
#ifdef NV_ANDROID
  // T007 (rodada 4): a pilula que COMECA na hora (sem icone, texto nem pontos) usa o
  // recuo da ilha padrao (ilha.c PAD_E/PAD_D = 22), nao os 24 do aviso.
  if (!corpo && pilH <= PIL_H + 0.5f && !L.temIcone && !L.temTxt && !(p && p->pontos > 0)) pad = 22.0f;
#endif
  alvoW = corpo ? ped.w * ESC_PED : conteudoW + pad * 2.0f;
  alvoH = corpo ? CAB_H + ped.h * ESC_PED : pilH;
  { float bw = 0.0f, bh = 0.0f;
    desempenho_corpo_tam(dsP, &bw, &bh);
#ifdef NV_ANDROID
    if (bh > 0.0f) { if (bw > alvoW) alvoW = bw; alvoH = cabDs + bh; }
#else
    if (bh > 0.0f) { if (bw > alvoW) alvoW = bw; alvoH = CAB_H + bh; }
#endif
    dsA = (anim_politica_reduzida || ajustes_animacoes_reduzidas()) ? (bh > 0.0f ? 1.0f : 0.0f)
        : anim_mola(dsA, bh > 0.0f && fabsf(H - alvoH) < 0.2f * alvoH ? 1.0f : 0.0f, dt, 12.0f); }
  // WORLD 03/12 (Grupos 3 e 4): a forma anda numa curva unica de 420 ms, sem
  // repique e sem a gota. Aparecendo do nada (OSD escondido), a linha entra
  // inteira pela direita (420 ms) e sai pela direita (300 ms) levando o que
  // tinha; com a hora na tela (OSD visivel), o aviso cresce dela e volta.
  if (!quer && W > 0.0f) { alvoW = W; alvoH = H; }
  { static float w0, h0, w1 = -1.0f, h1 = -1.0f;
    static Uint32 t0;
    float f, k;
    if (W <= 0.0f) { W = alvoW; H = alvoH; w1 = alvoW; h1 = alvoH; t0 = 0; }
    if (fabsf(alvoW - w1) > 0.5f || fabsf(alvoH - h1) > 0.5f) { w0 = W; h0 = H; w1 = alvoW; h1 = alvoH; t0 = agora ? agora : 1u; }
    f = t0 ? (float)(Sint32)(agora - t0) / 420.0f : 1.0f;
    if (f > 1.0f || f < 0.0f || anim_politica_reduzida || ajustes_animacoes_reduzidas()) f = 1.0f;
    k = v7_bezier(0.4f, 0.0f, 0.2f, 1.0f, f);
    W = w0 + (w1 - w0) * k; H = h0 + (h1 - h0) * k;
    if (f >= 1.0f) { W = w1; H = h1; }
    vW = vH = 0.0f; }
  { static int vis;
    static Uint32 tv;
    float f;
    if (quer && !vis) { vis = 1; tv = A > 0.5f ? 0 : (agora ? agora : 1u); }
    if (!quer && vis) { vis = 0; tv = agora ? agora : 1u; }
    f = tv ? (float)(Sint32)(agora - tv) / (vis ? 420.0f : 300.0f) : 1.0f;
    if (f < 0.0f) f = 0.0f;
    if (f > 1.0f) f = 1.0f;
    if (anim_politica_reduzida || ajustes_animacoes_reduzidas()) {
      A = anim_mola(A, quer ? 1.0f : 0.0f, dt, 14.0f); slDx = 0.0f;
    } else if (vis) { A = 1.0f; slDx = 1.0f - v7_bezier(0.4f, 0.0f, 0.2f, 1.0f, f); }
    else { slDx = v7_bezier(0.4f, 0.0f, 1.0f, 1.0f, f); A = f >= 1.0f ? 0.0f : 1.0f; } }
  // Corpo: entra quando a forma chegou perto do tamanho final, sai antes de ela
  // encolher (a lista nunca e espremida dentro da pilula).
  { float alvoC = 0.0f;
    if (corpo && fabsf(H - alvoH) < 0.35f * alvoH && fabsf(W - alvoW) < 0.35f * alvoW) alvoC = 1.0f;
    corpoA = (anim_politica_reduzida || ajustes_animacoes_reduzidas())
           ? alvoC : anim_mola(corpoA, alvoC, dt, alvoC > corpoA ? 10.0f : 26.0f);
    if (!corpo && corpoA < 0.02f) { corpoA = 0.0f; temUlt = 0; } }
  textoA = anim_mola(textoA, 1.0f, dt, 12.0f);

  temPed = 0; relA = 0.0f; escondida = 0;
  if (A < 0.01f) { ultOk = 0; W = H = 0.0f; vW = vH = 0.0f; return; }

  x = dir ? TELA_ILHA_W - X_ESQ : X_ESQ;
  if (slDx > 0.0f) x += (dir ? 1.0f : -1.0f) * slDx * (W + X_ESQ + 40.0f);
  { float w = (W < H && H <= CAB_H) ? H : W, h = H < 8.0f ? 8.0f : H;
    GfxRect R = { dir ? x - w : x, Y_TOPO, w, h };
    float raioPx = h > 70.0f ? RAIO_CORPO : 14.0f;
    cresce = anim_clamp((h - pilH) / 120.0f, 0.0f, 1.0f);
    if (raioPx > h * 0.5f) raioPx = h * 0.5f;
    ultRect = R; ultOk = 1;
    // PONTEIRO (#99): a pilula que pediu clique (ponteiroOk), so assentada —
    // sem corpo, opaca e no tamanho final. Sem camada propria: o alvo cai na
    // camada de quem estiver por cima no player, como a pilula cai na tela.
    // O corpo de uma folha (faixas, fontes, episodios) registra os seus alvos
    // ele mesmo, na camada da folha, quando a ilha o chama abaixo.
    if (p->ponteiroOk && !corpo && A > 0.99f && fabsf(W - alvoW) < 1.0f && fabsf(H - alvoH) < 1.0f)
      ponteiro_alvo(R.x, R.y, R.w, R.h, p->ponteiroOk, NULL, 0, 0);
    materialWorld(R, raioPx, A, temUlt ? ult.semSombra : 0, 1.0f - cresce);
    central_segurar_desenhar(R, raioPx / (R.h > 1.0f ? R.h : 1.0f), A, agora);
    gfx_recorte(R.x, R.y, R.w, R.h);
#ifdef NV_ANDROID
    { float cabH = p->sub && p->texto && !corpo ? h : h < cabDs ? h : cabDs;
#else
    { float cabH = p->sub && p->texto && !corpo ? h : h < CAB_H ? h : CAB_H;
#endif
      float yc = R.y + cabH * 0.5f;
      // A linha: centrada na pilula; com corpo, encostada a DIREITA do
      // cabecalho — dono, 11/10: o relogio do lado direito nos paineis que
      // nascem da ilha. `insetEsq` (#205) tira so o TEXTO da conta: ele fica
      // no recuo pedido, a esquerda, e o relogio (com o "termina as") continua
      // encostado a direita — a linha inteira caberia de menos no painel.
      float ie, k;
      { float lx = R.x + (R.w - L.w) * 0.5f;
        int ins = p->insetEsq > 0.0f && L.temTxt;
        float wAnc = L.w - (ins ? (float)L.txt.w + 12.0f : 0.0f);
        float ex = R.x + R.w - 28.0f - wAnc;
        ie = p->insetEsq > 0.0f ? p->insetEsq : 28.0f;
        k = anim_clamp((R.w - (wAnc + pad * 2.0f)) / 40.0f, 0.0f, 1.0f);
#ifdef NV_ANDROID
        // R1 (redesign-v3 :65 `.ln`, usado no Menor em :260): a linha do medidor Menor e CENTRADA
        // (justify-content:center, padding 0 22) e nao ha titulo a esquerda: sem ancora a direita.
        if (menorVivo) k = 0.0f;
#endif
        lx = lx + (ex - lx) * k;
        desenharLinha(p, &L, lx, yc, A * textoA, ins ? (R.x + ie - lx) * k : 0.0f, ins ? k : 0.0f); }
      if (p->direita && k > 0.0f)
        txt_desenhar_alpha(L.dir, R.x + ie, yc - (float)L.dir.h * 0.5f + 1.0f, A * k);
      // Sem `direita`, o lado esquerdo leva o titulo, cortado na largura
      // final do painel (a da mola mudaria a textura a cada quadro).
      else if (titulo[0] && k > 0.0f && !(p->insetEsq > 0.0f)) {
        float max = alvoW - L.w - 28.0f - ie - 24.0f;
        if (max > 40.0f) {
          TxtLinha t = txt_linha_corta(TXT_G19M, titulo, 243, 242, 239, 200, max);
          txt_desenhar_alpha(t, R.x + ie, yc - (float)t.h * 0.5f + 1.0f, A * k);
        }
      }
      // Fio de 1 px sob o cabecalho, so com o corpo de pe.
      if (h > CAB_H + 4.0f && dsP == DS_DESLIGADO)
        gfx_cor((GfxRect){ R.x, R.y + CAB_H, R.w, 1.0f }, 0.0f, 1, 1, 1, 0.07f * A * cresce); }
    if (temUlt && corpoA > 0.01f && ult.corpo && h > CAB_H + 4.0f) {
      GfxRect c = { R.x, R.y + CAB_H, R.w, h - CAB_H };
#ifdef NV_ANDROID
      // D11: o corpo (folha) e da escala da interface.
      { float e = gfx_escala_ui(), ant = gfx_escala_entrar();
        GfxRect ce = { c.x / e, c.y / e, c.w / e, c.h / e };
        ult.corpo(ce, A * corpoA, ult.u);
        gfx_escala_sair(ant); }
#else
      ult.corpo(c, A * corpoA, ult.u);
#endif
    }
#ifdef NV_ANDROID
    if (dsP != DS_DESLIGADO && dsA > 0.01f && h > cabDs + 4.0f)
      desempenho_corpo(dsP, (GfxRect){ R.x, R.y + cabDs, R.w, h - cabDs }, A * dsA);
#else
    if (dsP != DS_DESLIGADO && dsA > 0.01f && h > CAB_H + 4.0f)
      desempenho_corpo(dsP, (GfxRect){ R.x, R.y + CAB_H, R.w, h - CAB_H }, A * dsA);
#endif
    gfx_sem_recorte(); }
}
