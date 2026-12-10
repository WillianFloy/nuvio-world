// Ver gavdestr.h.
#include "gavdestr.h"
#include "ajustes.h"
#include "anim.h"
#include "gfx.h"
#include "horafmt.h"
#include "idioma.h"
#include "layout.h"
#include "text.h"
#include "v7.h"
#define NV_ESCALA_TELA   // desenha na tela virtual (escala.h)
#include "escala.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

#define GD_W      760.0f
#define GD_ABRE   450.0f
#define GD_FECHA  320.0f
#define GD_SEGURA 1200u
#define GD_BT_H   64.0f

static struct {
  int aberta, foco, feito;
  Uint32 abriu, fechou, segura, feitoEm, ultimoOk;
  char cab[96], titulo[160], fica[200], some[200], acao[96], ok[96];
  void (*confirmar)(void *u);
  void *u;
} G;

static float fr(float t, float d) { float f = t / d; return f < 0.0f ? 0.0f : f > 1.0f ? 1.0f : f; }
static int reduz(void) { return anim_politica_reduzida || ajustes_animacoes_reduzidas(); }

void gavdestr_abrir(const GavDestr *g) {
  memset(&G, 0, sizeof G);
  snprintf(G.cab, sizeof G.cab, "%s", g->cab ? g->cab : "");
  snprintf(G.titulo, sizeof G.titulo, "%s", g->titulo ? g->titulo : "");
  snprintf(G.fica, sizeof G.fica, "%s", g->fica ? g->fica : "");
  snprintf(G.some, sizeof G.some, "%s", g->some ? g->some : "");
  snprintf(G.acao, sizeof G.acao, "%s", g->acao ? g->acao : "");
  snprintf(G.ok, sizeof G.ok, "%s", g->feito ? g->feito : "");
  G.confirmar = g->confirmar; G.u = g->u;
  G.aberta = 1; G.foco = 0;            // o foco comeca em Cancelar
  G.abriu = SDL_GetTicks();
  if (!G.abriu) G.abriu = 1;
}

static void fechar(void) { if (G.aberta && !G.fechou) { G.fechou = SDL_GetTicks(); if (!G.fechou) G.fechou = 1; } G.segura = 0; }

int gavdestr_aberta(void) {
  if (!G.aberta) return 0;
  if (G.fechou && (reduz() || SDL_GetTicks() - G.fechou >= (Uint32)GD_FECHA)) { G.aberta = 0; return 0; }
  return 1;
}

static int ehOk(SDL_Keycode k) { return k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SELECT; }
static int ehVoltar(SDL_Keycode k) { return k == SDLK_ESCAPE || k == SDLK_BACKSPACE || k == SDLK_AC_BACK; }

int gavdestr_evento(const SDL_Event *e) {
  if (!gavdestr_aberta()) return 0;
  if (G.fechou || G.feito) return e->type == SDL_KEYDOWN || e->type == SDL_KEYUP;   // saindo: nada passa
  if (e->type == SDL_KEYUP) {
    if (ehOk(e->key.keysym.sym)) G.segura = 0;   // soltou antes de 1,2 s: desiste
    return 1;
  }
  if (e->type != SDL_KEYDOWN) return 0;
  { SDL_Keycode k = e->key.keysym.sym;
    if (ehVoltar(k)) { fechar(); return 1; }
    // A repeticao do OK prova que ele continua seguro (se o KEYUP se perder
    // no caminho, a falta de repeticao desiste sozinha: ver desenhar).
    if (e->key.repeat) { if (ehOk(k) && G.segura) G.ultimoOk = SDL_GetTicks(); return 1; }
    if (k == SDLK_UP || k == SDLK_DOWN) { G.foco = k == SDLK_DOWN; G.segura = 0; return 1; }
    if (ehOk(k)) {
      if (!G.foco) fechar();
      else { G.segura = SDL_GetTicks(); if (!G.segura) G.segura = 1; G.ultimoOk = G.segura; }
      return 1;
    }
    return 1; }
}

static void horaAgora(char *b, size_t n) {
  time_t t = time(NULL);
  struct tm lt;
  localtime_r(&t, &lt);
  hora_tela(b, n, &lt);
}

void gavdestr_desenhar(Uint32 agora) {
  float kin, kout, k, X, sf[3], sl[3], s3[3], y, hold = 0.0f;
  if (!gavdestr_aberta()) return;
  // Segurando: ao completar 1,2 s, confirma uma vez e mostra o ✓.
  // Sem KEYUP nem repeticao do OK por 700 ms: o OK foi solto (a primeira
  // repeticao do controle chega em ~500 ms).
  if (G.segura && !G.feito && agora - G.ultimoOk > 700u) G.segura = 0;
  if (G.segura && !G.feito) {
    hold = fr((float)(agora - G.segura), (float)GD_SEGURA);
    if (hold >= 1.0f) {
      G.feito = 1; G.feitoEm = agora; G.segura = 0;
      if (G.confirmar) G.confirmar(G.u);
    }
  }
  if (G.feito && !G.fechou && agora - G.feitoEm >= 700u) fechar();
  kin = reduz() ? 1.0f : v7_bezier(0.4f, 0.0f, 0.2f, 1.0f, fr((float)(agora - G.abriu), GD_ABRE));
  kout = !G.fechou ? 0.0f : reduz() ? 1.0f : v7_bezier(0.4f, 0.0f, 1.0f, 1.0f, fr((float)(agora - G.fechou), GD_FECHA));
  k = kin * (1.0f - kout);
  ESCALA_INI();
  v7_sup(V7_SF, &sf[0], &sf[1], &sf[2]);
#ifdef NV_ANDROID
  v7_sup_cor(V7_SFL, &sl[0], &sl[1], &sl[2]);   // T023: desenhado com gfx_cor (passa por gfx_tema_cor)
#else
  v7_sup(V7_SFL, &sl[0], &sl[1], &sl[2]);
#endif
  v7_sup(V7_SF3, &s3[0], &s3[1], &s3[2]);
  gfx_cor((GfxRect){ 0, 0, NV_VTELA_W, NV_VTELA_H }, 0, 0, 0, 0, 0.5f * k);
  X = NV_VTELA_W - GD_W + (1.0f - kin) * (GD_W + 60.0f) + kout * (GD_W + 60.0f);
  gfx_rect((GfxRect){ X - 60.0f, -20.0f, 120.0f, NV_VTELA_H + 40.0f }, 0, GFX_SOMBRA, 1.0f, 0, 0, 0.5f, 0, 0, 0, 0.8f * k);
  gfx_cor((GfxRect){ X, 0, GD_W, NV_VTELA_H }, 0, sf[0], sf[1], sf[2], 1.0f);
  // Cabecalho: a hora (com o relogio ligado), o fio, o ✕ e o assunto.
  { float x = X + 32.0f, yc = 48.0f;
    if (ajustes_relogio_ligado()) {
      char h[16];
      TxtLinha th;
      horaAgora(h, sizeof h);
      th = txt_linha(TXT_RM_26B, h, 244, 245, 248, 255);
      txt_desenhar(th, x, yc - (float)th.h * 0.5f);
      x += (float)th.w + 14.0f;
#ifdef NV_ANDROID
      gfx_cor(v7_linha_px((GfxRect){ x, yc - 12.0f, 1.0f, 24.0f }), 0, sl[0], sl[1], sl[2], 1.0f);   // T023: 1 px do dispositivo
#else
      gfx_cor((GfxRect){ x, yc - 12.0f, 1.0f, 24.0f }, 0, sl[0], sl[1], sl[2], 1.0f);
#endif
      x += 1.0f + 14.0f;
    }
    gfx_cor((GfxRect){ x, yc - 16.0f, 32, 32 }, 9.0f / 32.0f, s3[0], s3[1], s3[2], 1.0f);
    gfx_icone((GfxRect){ x + 7.0f, yc - 9.0f, 18, 18 }, "aj_x", 1.0f, 0.42f, 0.42f, 1.0f);
    x += 32.0f + 14.0f;
    { TxtLinha tc = txt_linha_corta(TXT_RM_23S, G.cab, 243, 242, 239, 255, X + GD_W - 32.0f - x);
      txt_desenhar(tc, x, yc - (float)tc.h * 0.5f); } }
#ifdef NV_ANDROID
  gfx_cor(v7_linha_px((GfxRect){ X, 96.0f, GD_W, 1.0f }), 0, sl[0], sl[1], sl[2], 1.0f);   // T023: 1 px do dispositivo
#else
  gfx_cor((GfxRect){ X, 96.0f, GD_W, 1.0f }, 0, sl[0], sl[1], sl[2], 1.0f);
#endif
  // A pergunta e o que fica / o que some.
  y = 140.0f;
  y += txt_bloco(TXT_R8_44X, G.titulo, 255, 255, 255, X + 32.0f, y, GD_W - 64.0f, 52.0f, 1.0f, 3) + 30.0f;
  { const char *l[2] = { G.fica, G.some };
    int i;
    for (i = 0; i < 2; i++) {
      TxtLinha t;
      if (!l[i][0]) continue;
      gfx_cor((GfxRect){ X + 32.0f, y + 10.0f, 32, 32 }, 9.0f / 32.0f, s3[0], s3[1], s3[2], 1.0f);
      if (i == 0) gfx_icone((GfxRect){ X + 39.0f, y + 17.0f, 18, 18 }, "aj_check", 0.43f, 0.86f, 0.61f, 1.0f);
      else gfx_icone((GfxRect){ X + 39.0f, y + 17.0f, 18, 18 }, "aj_x", 1.0f, 0.54f, 0.54f, 1.0f);
      t = txt_linha_corta(TXT_RM_22M, l[i], 214, 214, 220, 255, GD_W - 64.0f - 48.0f);
      txt_desenhar(t, X + 32.0f + 48.0f, y + 26.0f - (float)t.h * 0.5f);
      y += 52.0f + 10.0f;
    } }
  // Os botoes, embaixo: Cancelar e a acao destrutiva (segure OK).
  { float bw = GD_W - 64.0f, by0 = NV_VTELA_H - 232.0f, by1 = by0 + GD_BT_H + 12.0f;
    GfxRect b0 = { X + 32.0f, by0, bw, GD_BT_H }, b1 = { X + 32.0f, by1, bw, GD_BT_H };
    TxtLinha tc, ta;
    int f0 = !G.foco && !G.feito, f1 = G.foco && !G.feito;
    gfx_cor(b0, 0.5f, f0 ? 1.0f : s3[0], f0 ? 1.0f : s3[1], f0 ? 1.0f : s3[2], 1.0f);
    tc = txt_linha(TXT_RM_23S, i18n("Cancelar"), f0 ? 17 : 243, f0 ? 17 : 242, f0 ? 19 : 239, 255);
    txt_desenhar(tc, b0.x + (b0.w - (float)tc.w) * 0.5f, b0.y + (b0.h - (float)tc.h) * 0.5f);
    if (G.feito) {
      gfx_cor(b1, 0.5f, s3[0], s3[1], s3[2], 1.0f);
      ta = txt_linha(TXT_RM_23S, G.ok[0] ? G.ok : i18n("Pronto"), 111, 220, 155, 255);
      gfx_icone((GfxRect){ b1.x + (b1.w - (float)ta.w) * 0.5f - 34.0f, b1.y + 20.0f, 24, 24 }, "aj_check", 0.43f, 0.86f, 0.61f, 1.0f);
      txt_desenhar(ta, b1.x + (b1.w - (float)ta.w) * 0.5f, b1.y + (b1.h - (float)ta.h) * 0.5f);
    } else {
      if (f1) gfx_cor(b1, 0.5f, 1, 1, 1, 1.0f);
      else gfx_cor(b1, 0.5f, s3[0], s3[1], s3[2], 1.0f);
      // O botao enche de vermelho enquanto o OK esta seguro.
      if (hold > 0.0f) {
        gfx_recorte_empilhar();
        gfx_recorte_cruzar(b1.x, b1.y, b1.w * hold, b1.h);
        gfx_cor(b1, 0.5f, 1.0f, 0.42f, 0.42f, 1.0f);
        gfx_recorte_desempilhar();
      }
      ta = txt_linha(TXT_RM_23S, G.acao, 255, 255, 255, 255);
      { float cr = f1 ? (hold > 0.5f ? 1.0f : 0.78f) : 1.0f, cg = f1 ? (hold > 0.5f ? 1.0f : 0.18f) : 0.54f,
              cb = f1 ? (hold > 0.5f ? 1.0f : 0.18f) : 0.54f;
        txt_desenhar_tom(ta, b1.x + (b1.w - (float)ta.w) * 0.5f, b1.y + (b1.h - (float)ta.h) * 0.5f, cr, cg, cb, 1.0f); }
    }
    { TxtLinha d = txt_linha(TXT_RM_19M, i18n("Soltar antes desiste"), 141, 141, 150, 255);
      txt_desenhar(d, b1.x + (b1.w - (float)d.w) * 0.5f, by1 + GD_BT_H + 16.0f); } }
  ESCALA_FIM();
}
