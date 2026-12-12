// Pecas do player no Glass UI — ver plrui.h.
#include "plrui.h"
#include "ajustes.h"
#include "anim.h"
#include "idioma.h"
#include "idiomacod.h"
#include "layout.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "textvar_m.h"   // T006 2c: familia por tela (so Android)
#ifdef NV_ANDROID
#include "v7.h"
#include "esmaecer.h"   // T009 R1c: esmaecer_brilho_base
#endif

static float raioDe(GfxRect r, float px) {
  float m = r.h > 1.0f ? r.h : 1.0f, f = px / m;
  return f > 0.5f ? 0.5f : f;
}

void plrui_material(GfxRect r, float raioPx, int modal, float a) {
  plrui_material_s(r, raioPx, modal, a, 0);
}

void plrui_material_s(GfxRect r, float raioPx, int modal, float a, int semSombra) {
  float raio = raioDe(r, raioPx);
  if (r.w <= 0.0f || r.h <= 0.0f || a <= 0.002f) return;
  if (ajustes_vidro()) {
    // box-shadow 0 14 40 rgba(0,0,0,.36): caida, nunca halo.
    if (!semSombra) gfx_rect((GfxRect){ r.x - 20.0f, r.y - 6.0f, r.w + 40.0f, r.h + 40.0f }, 0, GFX_SOMBRA,
             1.0f, 0, 0, 0.5f, 0, 0, 0, 0.36f * a);
    gfx_vidro_material(r, raio, modal ? GFX_VIDRO_DENS_MODAL : GFX_VIDRO_DENS, a);   // + gfx_vidro_luz
  } else {
    if (!semSombra) gfx_sombra_sob((GfxRect){ r.x - 16.0f, r.y - 4.0f, r.w + 32.0f, r.h + 30.0f }, 1.0f, 0, 0.5f,
                   0, 0, 0, 0.45f * a, r, raio * r.h, a);
    gfx_cor(r, raio, 0.082f, 0.086f, 0.102f, a);
  }
}

// Same material as the title-page cards (detail.c cartaoVidro): the shared
// glass at GFX_VIDRO_DENS with the island drop shadow. Frost only where the
// glass samples it; glass off keeps the solid #15161A of plrui_material.
void plrui_cartao(GfxRect r, float raioPx, float a) {
  float raio = raioDe(r, raioPx);
  if (!ajustes_vidro()) { plrui_material(r, raioPx, 1, a); return; }
  if (r.w <= 0.0f || r.h <= 0.0f || a <= 0.002f) return;
  gfx_rect((GfxRect){ r.x - 20.0f, r.y - 6.0f, r.w + 40.0f, r.h + 40.0f }, 0, GFX_SOMBRA,
           1.0f, 0, 0, 0.5f, 0, 0, 0, 0.36f * a);
  gfx_vidro_material(r, raio, GFX_VIDRO_DENS, a);
}

void plrui_linha_foco(GfxRect r, float raioPx, float a) {
  float raio = raioDe(r, raioPx);
  if (a <= 0.002f) return;
  if (ajustes_vidro()) { gfx_cor(r, raio, 1, 1, 1, 0.12f * a); return; }
  gfx_rect((GfxRect){ r.x - 14.0f, r.y - 2.0f, r.w + 28.0f, r.h + 30.0f }, 0, GFX_SOMBRA,
           1.0f, 0, 0, 0.5f, 0, 0, 0, 0.40f * a);
  gfx_cor(r, raio, 0.169f, 0.176f, 0.204f, a);
  // inset 0 1px 0 rgba(255,255,255,.06): o filete claro de cima.
  gfx_brilho_topo(r, raio, 2.0f / (r.h > 2.0f ? r.h : 2.0f), 1, 1, 1, 0.06f * a);
}

static void pilulaFoco(GfxRect r, float a, int video);
void plrui_pilula_foco(GfxRect r, float a) {
  pilulaFoco(r, a, 0);
}
void plrui_pilula_foco_video(GfxRect r, float a) {
  pilulaFoco(r, a, 1);
}
static void pilulaFoco(GfxRect r, float a, int video) {
  float ar, ag, ab;
  if (a <= 0.002f) return;
  ajustes_acento(&ar, &ag, &ab);
  gfx_rect((GfxRect){ r.x - 22.0f, r.y - 4.0f, r.w + 44.0f, r.h + 40.0f }, 0, GFX_SOMBRA,
           1.0f, 0, 0, 0.5f, ar, ag, ab, 0.42f * a);
  if (video && !ajustes_vidro())
    gfx_cor(r, 0.5f, ar, ag, ab, (0.30f + 0.45f * ajustes_vidro_opacidade()) * a);
  else gfx_cor(r, 0.5f, ar, ag, ab, a);
}

void plrui_botao_repouso(GfxRect r, float a) {
  if (ajustes_vidro()) { gfx_vidro_painel(r, 0.5f, 0.55f, a); return; }
  gfx_cor(r, 0.5f, 0.141f, 0.149f, 0.173f, a);
}

void plrui_botao_repouso_video(GfxRect r, float a) {
  if (ajustes_vidro()) plrui_botao_repouso(r, a);
  else plrui_disco_osd(r, a);
}

// Post-play / error islands: live video behind the GL plane (same reasoning
// as plrui_disco_osd). Glass off = the same see-through tint, not the opaque
// island material, so an idle button in it has no opaque parent.
void plrui_material_video(GfxRect r, float raioPx, float a) {
  float raio = raioDe(r, raioPx);
  if (ajustes_vidro()) { plrui_material(r, raioPx, 0, a); return; }
  if (r.w <= 0.0f || r.h <= 0.0f || a <= 0.002f) return;
  gfx_sombra_sob((GfxRect){ r.x - 16.0f, r.y - 4.0f, r.w + 32.0f, r.h + 30.0f }, 1.0f, 0, 0.5f,
                 0, 0, 0, 0.45f * a, r, raio * r.h, a);
  gfx_cor(r, raio, 0.082f, 0.086f, 0.102f, (0.30f + 0.45f * ajustes_vidro_opacidade()) * a);
}

// The OSD discs float over the live video (hardware plane under an alpha-0
// hole): nothing to sample, so glass off is the same see-through tint glass on
// uses there (gfx_vidro: 0.30 + 0.45 t), never the opaque #15161A, plus a rim.
void plrui_disco_osd(GfxRect r, float a) {
  if (ajustes_vidro()) { gfx_vidro_material(r, 0.5f, 0.52f, a); return; }
  gfx_cor(r, 0.5f, 0.082f, 0.086f, 0.102f, (0.30f + 0.45f * ajustes_vidro_opacidade()) * a);
  gfx_anel(r, 0.5f, 1.0f, 1.0f, 1.0f, 1.0f, 0.14f * a);
}

int plrui_tinta(void) { return ajustes_tinta_foco(); }

void plrui_decimal(char *s) {
  idioma_decimal_texto(s, ajustes_idioma());
}

#define BT_H     60.0f
#define BT_PAD   28.0f
#define BT_ICONE 22.0f
#define BT_VAO   12.0f
float plrui_botao_largura(const char *rotulo, const char *icone) {
  float w = (float)txt_largura(TXT_G21B, i18n(rotulo)) + BT_PAD * 2.0f;
  if (icone) w += BT_ICONE + BT_VAO;
  return w;
}
static float botao(float x, float y, const char *rotulo, const char *icone, float foco, float a, int video) {
  float w = plrui_botao_largura(rotulo, icone);
  GfxRect r = { x, y, w, BT_H };
  int c = 225;
  float f = anim_clamp(foco, 0.0f, 1.0f), tx = x + BT_PAD;
  // O FOCO E UMA MOLA, nao um limiar: quem chama ja anima o 0..1 (ilha.c,
  // reacao.c) e os que ainda passam 0/1 cravado simplesmente param nos extremos.
  // Repouso esvai enquanto a pilula do acento cresce; o TEXTO rasterizado nao
  // pode trocar de cor a cada passo (cache), entao a tinta troca no ponto medio.
  if (f > 0.005f) {
    if (video) plrui_pilula_foco_video(r, a * f);
    else plrui_pilula_foco(r, a * f);
  }
  if (f < 0.995f) {
    if (video) plrui_botao_repouso_video(r, a * (1.0f - f));
    else plrui_botao_repouso(r, a * (1.0f - f));
  }
  if (f > 0.5f) c = plrui_tinta();
  if (icone) {
    float k = c / 255.0f;
    gfx_icone((GfxRect){ tx, y + (BT_H - BT_ICONE) * 0.5f, BT_ICONE, BT_ICONE }, icone, k, k, k, a);
    tx += BT_ICONE + BT_VAO;
  }
  { TxtLinha l = txt_linha(TXT_G21B, rotulo, c, c, c, 255);
    txt_desenhar_alpha(l, tx, y + (BT_H - (float)l.h) * 0.5f, a); }
  return w;
}

float plrui_botao(float x, float y, const char *rotulo, const char *icone, float foco, float a) {
  return botao(x, y, rotulo, icone, foco, a, 0);
}
float plrui_botao_video(float x, float y, const char *rotulo, const char *icone, float foco, float a) {
  return botao(x, y, rotulo, icone, foco, a, 1);
}

float plrui_kicker(const char *s, float x, float y, int r, int g, int b, float a) {
  char up[200];
  idioma_maiusc(up, sizeof up, i18n(s));
  if (x < 0.0f) return txt_tracking(TXT_MINI, up, r, g, b, -10000.0f, y, 0.0f, 2.1f);
  return txt_tracking(TXT_MINI, up, r, g, b, x, y, a, 2.1f);
}

#define KBD_H   30.0f
static float dicas(const char *const *teclas, const char *const *rotulos, int n,
                   float x, float yc, int alinhaDir, float a, int video) {
  float tot = 0.0f, xx;
  int i, pass;
#ifdef NV_ANDROID
  int claro = video == 2;   // T009: sobre a pilula branca da gaveta (plrui_gv_dicas)
  if (claro) video = 0;
#endif
  for (pass = 0; pass < 2; pass++) {
    xx = pass == 0 ? 0.0f : (alinhaDir ? x - tot : x);
    for (i = 0; i < n; i++) {
#ifdef NV_ANDROID
      TxtLinha k = claro ? txt_linha(TXT_G14B, teclas[i], 34, 34, 34, 255) : txt_linha(TXT_G14B, teclas[i], 209, 207, 204, 255);
      TxtLinha l = claro ? txt_linha(TXT_ILHA_APOIO, rotulos[i], 85, 85, 85, 255) : txt_linha(TXT_ILHA_APOIO, rotulos[i], 128, 128, 126, 255);
#else
      TxtLinha k = txt_linha(TXT_G14B, teclas[i], 209, 207, 204, 255);
      TxtLinha l = txt_linha(TXT_ILHA_APOIO, rotulos[i], 128, 128, 126, 255);
#endif
      float kw = (float)k.w + 18.0f;
      if (kw < 34.0f) kw = 34.0f;
      if (pass == 1) {
        GfxRect kr = { xx, yc - KBD_H * 0.5f, kw, KBD_H };
#ifdef NV_ANDROID
        if (claro) v7_cor(kr, KBD_H * 0.5f, 228.0f / 255.0f, 228.0f / 255.0f, 228.0f / 255.0f, a);
        else
#endif
        if (ajustes_vidro()) gfx_cor(kr, 0.5f, 1, 1, 1, 0.09f * a);
        else if (video) gfx_cor(kr, 0.5f, 0.082f, 0.086f, 0.102f,
                                (0.30f + 0.45f * ajustes_vidro_opacidade()) * a);
        else gfx_cor(kr, 0.5f, 0.141f, 0.149f, 0.173f, a);
        txt_desenhar_alpha(k, xx + (kw - (float)k.w) * 0.5f, yc - (float)k.h * 0.5f, a);
        txt_desenhar_alpha(l, xx + kw + 9.0f, yc - (float)l.h * 0.5f, a);
      }
      xx += kw + 9.0f + (float)l.w + (i + 1 < n ? 22.0f : 0.0f);
    }
    if (pass == 0) tot = xx;
  }
  return tot;
}

float plrui_dicas(const char *const *teclas, const char *const *rotulos, int n,
                  float x, float yc, int alinhaDir, float a) {
  return dicas(teclas, rotulos, n, x, yc, alinhaDir, a, 0);
}
float plrui_dicas_video(const char *const *teclas, const char *const *rotulos, int n,
                        float x, float yc, int alinhaDir, float a) {
  return dicas(teclas, rotulos, n, x, yc, alinhaDir, a, 1);
}

#define SEG_PAD  5.0f
#define SEG_VAO  4.0f
#define SEG_IH  44.0f
// A PILULA DE FOCO ENTRE OS CHIPS, na posicao fracionaria `sel`: desliza de
// chip em chip em vez de acender no lugar. Pura (sem desenho), com teste em
// tests/animacoes205.c; `sel` < 0 = nada selecionado/focado.
static GfxRect segPilulaRect(const float *w, int n, float sel, float x, float y) {
  float xs[8], xx = x + SEG_PAD;
  int i, lo, hi;
  float t;
  if (n <= 0 || sel < 0.0f) return (GfxRect){ 0, 0, 0, 0 };
  if (sel > (float)(n - 1)) sel = (float)(n - 1);
  lo = (int)floorf(sel); hi = lo + 1;
  t = sel - (float)lo;
  if (hi > n - 1) { hi = n - 1; lo = n - 1; t = 0.0f; }
  for (i = 0; i < n; i++) { xs[i] = xx; xx += w[i] + SEG_VAO; }
  { GfxRect r = { anim_mistura(xs[lo], xs[hi], t), y + SEG_PAD,
                  anim_mistura(w[lo], w[hi], t), SEG_IH };
    return r; }
}
float plrui_seg(const char *const *rotulos, const int *contagem, int n, float sel, float ed,
                float x, float y, float a) {
  float w[8], tot = SEG_PAD * 2.0f, xx;
  TxtLinha t[8], c[8];
  int i, vid = ajustes_vidro(), tinta = plrui_tinta();
  // `sel` e `ed` podem ser FRACIONARIOS: quem chama anima (mola) e a pilula
  // desliza/esmaece entre os chips em vez de saltar. Inteiros cravados
  // continuam desenhando exatamente como antes.
  float pos = sel, fEd = anim_clamp(ed, 0.0f, 1.0f);
  int selI = pos < 0.0f ? -1 : (int)(pos + 0.5f);
  if (n > 8) n = 8;
  for (i = 0; i < n; i++) {
    int s = i == selI, f = s && fEd > 0.5f;
    int cor = f ? tinta : 243;
    t[i] = txt_linha(TXT_ILHA_SEG, rotulos[i], cor, cor, cor, f || s ? 255 : 140);
    memset(&c[i], 0, sizeof c[i]);
    w[i] = (float)t[i].w + 40.0f;
    if (contagem && contagem[i] >= 0) {
      char b[16];
      int cc = f ? tinta : 243;
      snprintf(b, sizeof b, "%d", contagem[i]);
      c[i] = txt_linha(TXT_ILHA_NUM, b, cc, cc, cc, f ? 150 : 89);
      w[i] += 9.0f + (float)c[i].w;
    }
    tot += w[i] + (i ? SEG_VAO : 0.0f);
  }
  if (x < 0.0f) return tot;
  { GfxRect tr = { x, y, tot, SEG_IH + SEG_PAD * 2.0f };
    if (vid) gfx_vidro_folha(tr, 0.5f, a);
    else gfx_cor(tr, 0.5f, 0.114f, 0.118f, 0.137f, a); }
  xx = x + SEG_PAD;
  for (i = 0; i < n; i++) {
    GfxRect ir = { xx, y + SEG_PAD, w[i], SEG_IH };
    // A pilula de foco desliza entre os chips (posicao fracionaria) e esmaece
    // ao entrar/sair do segmentado; o realce de SELECAO fica no chip inteiro.
    if (i == selI) {
      if (fEd < 0.5f) {
        if (vid) gfx_cor(ir, 0.5f, 1, 1, 1, 0.14f * a);
        else gfx_cor(ir, 0.5f, 0.204f, 0.212f, 0.243f, a);
      } else if (fEd < 0.995f) {
        if (vid) gfx_cor(ir, 0.5f, 1, 1, 1, 0.14f * (1.0f - fEd) * a);
        else gfx_cor(ir, 0.5f, 0.204f, 0.212f, 0.243f, (1.0f - fEd) * a);
      }
    }
    xx += w[i] + SEG_VAO;
  }
  // Pilula antes do texto: o acento nao pode cobrir os rotulos durante a mola.
  if (fEd > 0.005f && selI >= 0)
    plrui_pilula_foco(segPilulaRect(w, n, pos, x, y), a * fEd);
  xx = x + SEG_PAD;
  for (i = 0; i < n; i++) {
    float yb = y + SEG_PAD + (SEG_IH - (float)t[i].h) * 0.5f;
    txt_desenhar_alpha(t[i], xx + 20.0f, yb, a);
    if (c[i].w) txt_desenhar_alpha(c[i], xx + 20.0f + (float)t[i].w + 9.0f,
                                   yb + (float)t[i].h - (float)c[i].h - 1.0f, a);
    xx += w[i] + SEG_VAO;
  }
  return tot;
}

void plrui_barra(float x, float y, float w, float frac, float buf, int foco,
                 const float *caps, int nCaps, float a) {
  float ar, ag, ab, h = foco ? 10.0f : 6.0f, yy = foco ? y - 2.0f : y;
  int i;
  if (a <= 0.002f) return;
  if (frac < 0.0f) frac = 0.0f;
  if (frac > 1.0f) frac = 1.0f;
  ajustes_acento(&ar, &ag, &ab);
  gfx_cor((GfxRect){ x, yy, w, h }, 0.5f, 1, 1, 1, 0.20f * a);
  if (buf > frac + 0.002f) {
    if (buf > 1.0f) buf = 1.0f;
    gfx_cor((GfxRect){ x, yy, w * buf, h }, 0.5f, 1, 1, 1, 0.30f * a);
  }
  // Mesmo o primeiro pixel aparece: o raio 0,5 vale para qualquer largura >= h.
  if (w * frac > 0.5f) {
    float fw = w * frac;
    if (fw < h) gfx_cor((GfxRect){ x, yy, fw, h }, 0.0f, ar, ag, ab, a);
    else gfx_cor((GfxRect){ x, yy, fw, h }, 0.5f, ar, ag, ab, a);
  }
  for (i = 0; i < nCaps; i++)
    gfx_cor((GfxRect){ x + w * caps[i] - 1.5f, yy - 4.0f, 3.0f, h + 8.0f }, 0.5f, 1, 1, 1, 0.55f * a);
  if (foco) {
    float cx = x + w * frac, cy = yy + h * 0.5f;
    gfx_rect((GfxRect){ cx - 26.0f, cy - 20.0f, 52.0f, 56.0f }, 0, GFX_SOMBRA, 1.0f, 0, 0, 0.5f,
             0, 0, 0, 0.5f * a);
    gfx_cor((GfxRect){ cx - 13.0f, cy - 13.0f, 26.0f, 26.0f }, 0.5f, 1, 1, 1, a);
  }
}

void plrui_trilho(GfxRect r, float frac, float cr, float cg, float cb, float a) {
  if (cr < 0.0f) ajustes_acento(&cr, &cg, &cb);
  if (ajustes_vidro()) gfx_vidro_chip(r, 0.5f, 0.55f, a);
  else gfx_cor(r, 0.5f, 1, 1, 1, 0.16f * a);
  if (frac > 1.0f) frac = 1.0f;
  if (frac > 0.0f && r.w * frac > 0.5f)
    gfx_cor((GfxRect){ r.x, r.y, r.w * frac, r.h }, r.w * frac >= r.h ? 0.5f : 0.0f, cr, cg, cb, a);
}

static void anelPontos(float cx, float cy, float d, int cinza, int sombra, Uint32 agora, float a);
void plrui_anel(float cx, float cy, float d, int cinza, Uint32 agora, float a) {
  anelPontos(cx, cy, d, cinza, 0, agora, a);
}
// O ANEL SOLTO: so os pontos girando, sem disco por tras (dono, 05/10: "tira o
// fundo cinza opaco"). Sem placa, o contraste sobre cena clara vem de uma
// sombra suave sob CADA ponto (um disco preto maior e fraco), nao de um fundo.
void plrui_anel_solto(float cx, float cy, float d, Uint32 agora, float a) {
  anelPontos(cx, cy, d, 0, 1, agora, a);
}
static void anelPontos(float cx, float cy, float d, int cinza, int sombra, Uint32 agora, float a) {
  float cr = 0.953f, cg = 0.949f, cb = 0.937f, rp = d / 14.0f, ra = d * 0.5f - 6.0f;
  int k, giro;
  if (!cinza && !sombra) ajustes_acento(&cr, &cg, &cb);   // solto: branco, o acento some em cena clara
  // Gira por passos de 1/12 (o desenho do mockup e parado; aqui a cauda anda).
  giro = ajustes_animacoes_reduzidas() ? 0 : (int)((agora / 83u) % 12u);
  for (k = 0; k < 12; k++) {
    float ang = (k / 12.0f) * 6.2831853f;
    int idade = ((12 - k) + giro) % 12;
    float op = 0.15f + 0.85f * (float)idade / 11.0f;
    float px = cx + sinf(ang) * ra, py = cy - cosf(ang) * ra;
    if (sombra) {
      float rs = rp + 3.0f;
      gfx_cor((GfxRect){ px - rs, py - rs + 1.0f, rs * 2.0f, rs * 2.0f }, 0.5f, 0, 0, 0, 0.30f * op * a);
    }
    gfx_cor((GfxRect){ px - rp, py - rp, rp * 2.0f, rp * 2.0f }, 0.5f, cr, cg, cb,
            op * a * (cinza ? 0.7f : 1.0f));
  }
}

void plrui_respira(float cx, float cy, float d, Uint32 agora, float a) {
  float cr, cg, cb, p;
  ajustes_acento(&cr, &cg, &cb);
  p = ajustes_animacoes_reduzidas() ? 1.0f
      : 0.70f + 0.30f * sinf((float)agora * (6.2831853f / 1200.0f));
  gfx_rect((GfxRect){ cx - d * 0.5f - 6.0f, cy - d * 0.5f - 6.0f, d + 12.0f, d + 12.0f }, 0,
           GFX_DISCO, 0, 0, 0, 0, cr, cg, cb, 0.22f * a * p);
  gfx_cor((GfxRect){ cx - d * 0.5f, cy - d * 0.5f, d, d }, 0.5f, cr, cg, cb, a);
}

void plrui_sep(float x, float yc, float a) {
  gfx_cor((GfxRect){ x, yc - 11.0f, 1.0f, 22.0f }, 0.0f, 1, 1, 1, 0.18f * a);
}

void plrui_tempo(char *b, size_t n, double seg) {
  int t = seg > 0.0 ? (int)(seg + 0.5) : 0, h = t / 3600, m = (t / 60) % 60, s = t % 60;
  if (h > 0) snprintf(b, n, "%d:%02d:%02d", h, m, s);
  else snprintf(b, n, "%d:%02d", m, s);
}

void plrui_limpar_sep(char *s) {
  static const char PONTO[] = "\xc2\xb7";
  char *r, *w, *p;
  int mudou = 1;
  if (!s) return;
  while (mudou) {
    size_t n;
    mudou = 0;
    // pontas: espacos e o ponto medio
    while (*s == ' ' || !strncmp(s, PONTO, 2)) { memmove(s, s + (*s == ' ' ? 1 : 2), strlen(s) - (*s == ' ' ? 1 : 2) + 1); mudou = 1; }
    n = strlen(s);
    while (n && (s[n - 1] == ' ' || (n >= 2 && !strncmp(s + n - 2, PONTO, 2)))) {
      n -= s[n - 1] == ' ' ? 1 : 2; s[n] = 0; mudou = 1;
    }
    // "· ·" (com espacos no meio) vira um so
    for (p = strstr(s, PONTO); p; p = strstr(p + 2, PONTO)) {
      char *q = p + 2;
      while (*q == ' ') q++;
      if (!strncmp(q, PONTO, 2)) { memmove(p, q, strlen(q) + 1); mudou = 1; break; }
    }
  }
  (void)r; (void)w;
}

#ifdef NV_ANDROID
// ---- GAVETA DO PLAYER NO PADRAO DO PROTOTIPO (T009 R1; ver plrui.h) -------------------------------------------
// Tudo medido no redesign-v8 (g9.css/g9.js) renderizado a 1920x1080.
static float gvFloat(int c) { return (float)c / 255.0f; }

// T009 R1b/R1c: o BRILHO DA INTERFACE DO PLAYER (gfx_osd_mult; gfx.c:2649) multiplica a cor de todo gfx_cor/gfx_texto/
// gfx_anel dentro do player: o branco do prototipo (#fff) saia 1,0 x 0,8 = (204,204,204) na TCL. As superficies claras da
// gaveta (pilula de foco, aba ativa, chip Principal, celula do Estilo, face em destaque, o check, o ponto e os check de
// Episodios) NORMALIZAM o brilho em vez de zera-lo: m = min(1, osd / brilho padrao). No padrao (0,80) o fator vira 1 e o
// pixel e o do CSS (255); com 65 % / 50 % ou o auto-escurecimento do player parado elas escurecem junto com o resto.
// (O brilho do UI em HDR, gfx_hdr_ui, segue valendo: e o escurecimento de proposito sobre video HDR.)
static float gvNormOsd(void) {
  float base = esmaecer_brilho_base(1), m = gfx_osd_mult / (base > 0.01f ? base : 0.80f);
  return m > 1.0f ? 1.0f : m < 0.0f ? 0.0f : m;
}
float plrui_gv_osd_ini(void) {
  float osd = gfx_osd_mult;
  gfx_osd_mult = gvNormOsd();
  return osd;
}
void plrui_gv_osd_fim(float guardado) { gfx_osd_mult = guardado; }
static void gvClaro(GfxRect r, float raioPx, float cr, float cg, float cb, float a) {
  float osd = plrui_gv_osd_ini();
  v7_cor(r, raioPx, cr, cg, cb, a);
  plrui_gv_osd_fim(osd);
}

float plrui_gv_dicas(const char *const *teclas, const char *const *rotulos, int n, float x, float yc,
                     int alinhaDir, float a) {
  return dicas(teclas, rotulos, n, x, yc, alinhaDir, a, 2);
}

void plrui_gv_foco_r(GfxRect r, float raioPx, float a) {
  if (a <= 0.002f) return;
  gvClaro(r, raioPx, 1, 1, 1, a);   // #fff opaco, sem o brilho do player (gvClaro)
}
void plrui_gv_foco(GfxRect r, float a) {
  plrui_gv_foco_r(r, GV_RAIO, a);   // .rw.f { background:#fff }
}

void plrui_gv_face(GfxRect r, const char *sigla, const char *icone, int teal, int foco, float a) {
  int cr, cg, cb;
  if (a <= 0.002f) return;
  // .lg: --sf3; .lg-l: rgba(111,209,193,.14); no foco: #000 (teal: #0f8a7a).
  if (foco) {
    if (teal) gvClaro(r, 12.0f, gvFloat(15), gvFloat(138), gvFloat(122), a);
    else v7_cor(r, 12.0f, 0, 0, 0, a);
    cr = cg = cb = 255;
  } else if (teal) {
    v7_cor(r, 12.0f, gvFloat(111), gvFloat(209), gvFloat(193), 0.14f * a);
    cr = 159; cg = 230; cb = 218;
  } else {
    float sf[3];
    v7_sup(V7_SF3, &sf[0], &sf[1], &sf[2]);
    v7_cor(r, 12.0f, sf[0], sf[1], sf[2], a);
    cr = 242; cg = 242; cb = 244;
  }
  if (icone) {
    gfx_icone((GfxRect){ r.x + (r.w - 22.0f) * 0.5f, r.y + (r.h - 22.0f) * 0.5f, 22.0f, 22.0f }, icone,
              gvFloat(cr), gvFloat(cg), gvFloat(cb), a);
  } else if (sigla && sigla[0]) {
    // 700 16; um codigo longo (mais de ~44 de largura) desce para o 600 15 dos chips.
    TxtEstilo e = (float)txt_largura(TXT_GV_16B, sigla) > r.w - 4.0f ? TXT_EP_15S : TXT_GV_16B;
    TxtLinha l = txt_linha(e, sigla, cr, cg, cb, 255);
    txt_desenhar_alpha(l, r.x + (r.w - (float)l.w) * 0.5f, r.y + (r.h - (float)l.h) * 0.5f + 1.0f, a);   // +1: o glifo fica 1 abaixo do centro da caixa do SDL_ttf
  }
}

void plrui_gv_secao(float x, float y, const char *rotulo, float a) {
  char up[160];
  if (a <= 0.002f || !rotulo) return;
  idioma_maiusc(up, sizeof up, i18n(rotulo));
  txt_tracking(TXT_EP_15S, up, 125, 125, 134, x, y - 1.0f, a, 2.4f);   // .sec: 600 15, 2.4px, #7d7d86 (-1: o glifo na caixa)
}

float plrui_gv_texto(GfxRect r, const char *nome, const char *sub, float xFim, int foco, float a,
                     float subDesloc, float *ySub, float *hSub) {
  float tx = r.x + 20.0f + GV_FACE + 18.0f, tw = xFim - tx, th, ty;
  int cn = foco ? 0 : 242, cs = foco ? 85 : 169;
  TxtLinha ln = txt_linha_corta(TXT_GV_24S, nome ? nome : "", cn, cn, foco ? 0 : 244, 255, tw);
  TxtLinha ls = { 0, 0, 0, 0, 0 };
  int temSub = sub && sub[0];
  if (temSub) ls = txt_linha_corta(TXT_GV_19M, sub, cs, cs, foco ? 85 : 177, 255, tw - subDesloc);
  // O bloco e o do CSS (nome, vao de 3, linha de baixo) centrado na linha. As caixas do SDL_ttf sao 1 px mais altas
  // que as do navegador (30 e 24 contra 29 e 23): o vao de 2 devolve a linha de baixo ao lugar do prototipo.
  th = (float)ln.h + (temSub ? 2.0f + (float)ls.h : 0.0f);
  ty = r.y + (r.h - th) * 0.5f;
  txt_desenhar_alpha(ln, tx, ty, a);
  if (temSub) txt_desenhar_alpha(ls, tx + subDesloc, ty + (float)ln.h + 2.0f, a);
  if (ySub) *ySub = ty + (float)ln.h + 2.0f;
  if (hSub) *hSub = (float)ls.h;
  return tx;
}

void plrui_gv_check(GfxRect r, int foco, float a) {
  float ar, ag, ab;
  ajustes_acento(&ar, &ag, &ab);
  // Sobre a pilula branca um destaque quase branco some: cinza escuro (so o Branco).
  if (foco && 0.299f * ar + 0.587f * ag + 0.114f * ab > 0.80f) ar = ag = ab = 0.13f;
  // .chk do prototipo: o glifo "✓" 800 26 mede ~15 x 15 com o traco de ~2,8 e termina a 25 da borda direita da
  // linha (padding 20 + 5 de respiro do glifo). O icone pl_check (128 px, tinta de x 15..110, y 25..105) em caixa
  // de 22 da o mesmo tamanho; duas passadas a +-0,45 engrossam o traco (na TCL a 1280 ele saia com ~1,7 px) e
  // o destaque usa o brilho normalizado, como a pilula (gvClaro).
  {
    // R3: o glifo do v8 mede ~15 x 15 (a 1080p), o icone tem tinta de 95 x 80 em 128: caixa de 20,2 x 24 (escala 0,158 x
    // 0,1875) da 15 x 15 com o traco de ~2,3; as duas passadas a +-0,45 levam a ~2,7 (v8 ~2,6). Tinta a 25 da borda direita.
    float bx = r.x + r.w - 42.4f, by = r.y + r.h * 0.5f - 12.2f, osd = plrui_gv_osd_ini();
    gfx_icone((GfxRect){ bx - 0.45f, by, 20.2f, 24.0f }, "pl_check", ar, ag, ab, a);
    gfx_icone((GfxRect){ bx + 0.45f, by, 20.2f, 24.0f }, "pl_check", ar, ag, ab, a);
    plrui_gv_osd_fim(osd);
  }
}

// Largura de cada item do segmentado: texto + padding 14 de cada lado.
static void gvSegLarg(const char *r0, const char *r1, float *w0, float *w1) {
  *w0 = (float)txt_largura(TXT_GV_18S, r0) + 28.0f;
  *w1 = (float)txt_largura(TXT_GV_18S, r1) + 28.0f;
}
float plrui_gv_seg(const char *r0, const char *r1, int ativa, int foco, float xDir, float yc, float a) {
  float w0, w1, tot, x, y;
  const char *rot[2];
  float ws[2];
  int i;
  gvSegLarg(r0, r1, &w0, &w1);
  tot = w0 + w1 + 12.0f;   // padding 4 + item + vao 4 + item + padding 4
  if (xDir < 0.0f || a <= 0.002f) return tot;
  rot[0] = r0; rot[1] = r1; ws[0] = w0; ws[1] = w1;
  x = xDir - tot; y = yc - 21.0f;
  if (foco) gvClaro((GfxRect){ x, y, tot, 42.0f }, 12.0f, gvFloat(228), gvFloat(228), gvFloat(228), a);   // .rw.f .sg
  else { float sf[3]; v7_sup(V7_SF3, &sf[0], &sf[1], &sf[2]);
         v7_cor((GfxRect){ x, y, tot, 42.0f }, 12.0f, sf[0], sf[1], sf[2], a); }
  x += 4.0f;
  for (i = 0; i < 2; i++) {
    GfxRect it = { x, y + 4.0f, ws[i], 34.0f };
    int on = i == ativa, c = on ? 0 : 169;
    TxtLinha l = txt_linha(TXT_GV_18S, rot[i], c, c, on ? 0 : 177, 255);
    if (on) gvClaro(it, 9.0f, 1, 1, 1, a);
    txt_desenhar_alpha(l, it.x + 14.0f, it.y + (it.h - (float)l.h) * 0.5f, a);
    x += ws[i] + 4.0f;
  }
  return tot;
}
GfxRect plrui_gv_seg_item(const char *r0, const char *r1, float xDir, float yc, int i) {
  float w0, w1, tot, x;
  gvSegLarg(r0, r1, &w0, &w1);
  tot = w0 + w1 + 12.0f;
  x = xDir - tot + 4.0f;
  return i ? (GfxRect){ x + w0 + 4.0f, yc - 17.0f, w1, 34.0f } : (GfxRect){ x, yc - 17.0f, w0, 34.0f };
}

float plrui_gv_passo(float xDir, float yc, const char *val, float anchoVal, int foco, int alerta, float a,
                     GfxRect *esq, GfxRect *dir) {
  // .stp: "‹ <b>1x</b> ›" em 600 22, cor herdada (#8d8d96; foco #000); o <b> tem margem de 6 de cada lado.
  float wL = (float)txt_largura(TXT_GV_22S, "\xe2\x80\xb9"), wR = (float)txt_largura(TXT_GV_22S, "\xe2\x80\xba"),
        wV = (float)txt_largura(TXT_GV_22B, val), wS,
        sp = (float)txt_largura(TXT_GV_22S, "\xe2\x80\xb9 \xe2\x80\xba") - wL - wR, tot, x;
  int c = foco ? 0 : 141;
  TxtLinha l, v, rr;
  wS = anchoVal > wV ? anchoVal : wV;
  tot = wL + sp + 6.0f + wS + 6.0f + sp + wR;
  if (a > 0.002f) {
    l = txt_linha(TXT_GV_22S, "\xe2\x80\xb9", c, c, foco ? 0 : 150, 255);
    rr = txt_linha(TXT_GV_22S, "\xe2\x80\xba", c, c, foco ? 0 : 150, 255);
    v = alerta ? txt_linha(TXT_GV_22B, val, 255, 90, 82, 255) : txt_linha(TXT_GV_22B, val, c, c, foco ? 0 : 150, 255);
    x = xDir - tot;
    txt_desenhar_alpha(l, x, yc - (float)l.h * 0.5f - 2.0f, a);   // -2: o glifo do prototipo sobe 2 contra o centro da caixa
    txt_desenhar_alpha(v, x + wL + sp + 6.0f + (wS - wV) * 0.5f, yc - (float)v.h * 0.5f - 2.0f, a);
    txt_desenhar_alpha(rr, xDir - wR, yc - (float)rr.h * 0.5f - 2.0f, a);
  }
  if (esq) *esq = (GfxRect){ xDir - tot - 10.0f, yc - 27.0f, wL + 20.0f, 54.0f };
  if (dir) *dir = (GfxRect){ xDir - wR - 10.0f, yc - 27.0f, wR + 20.0f, 54.0f };
  return tot;
}

float plrui_gv_seta(float xDir, float yc, float a) {
  float w = (float)txt_largura(TXT_GV_26S, "\xe2\x80\xba");
  if (a > 0.002f) {
    TxtLinha l = txt_linha(TXT_GV_26S, "\xe2\x80\xba", 141, 141, 150, 255);   // #8d8d96, tambem no foco (estilo inline)
    txt_desenhar_alpha(l, xDir - w, yc - (float)l.h * 0.5f, a);
  }
  return w;
}

static int gvAbaPend = -1;
void plrui_gv_abas(int ativa) { gvAbaPend = ativa; }
int plrui_gv_abas_tomar(void) { int v = gvAbaPend; gvAbaPend = -1; return v; }

void plrui_gv_kicker(const char *titulo, float xDir, float xEsq, float yc, float a) {
  char up[256];
  float max = xDir - xEsq - 24.0f, w, h;
  size_t n;
  if (!titulo || !titulo[0] || max < 80.0f || a <= 0.002f) return;
  idioma_maiusc(up, sizeof up, titulo);
  w = txt_tracking(TXT_GV_16B, up, 141, 141, 150, -1.0f, 0.0f, 0.0f, 2.4f);
  n = strlen(up);
  while (w > max && n > 1) {   // tira um caractere (fronteira UTF-8) e fecha com reticencias
    char t[264];
    n--;
    while (n > 1 && ((unsigned char)up[n] & 0xC0) == 0x80) n--;
    up[n] = 0;
    snprintf(t, sizeof t, "%s\xe2\x80\xa6", up);
    w = txt_tracking(TXT_GV_16B, t, 141, 141, 150, -1.0f, 0.0f, 0.0f, 2.4f);
    if (w <= max) { snprintf(up, sizeof up, "%s", t); break; }
  }
  h = (float)txt_linha(TXT_GV_16B, "M", 255, 255, 255, 255).h;
  txt_tracking(TXT_GV_16B, up, 141, 141, 150, xDir - w - 2.0f, yc - h * 0.5f, a, 2.4f);   // .kick: 700 16, 2.4px, #8d8d96 (o espacamento vai tambem depois da ultima letra)
}

float plrui_gv_hora(const char *h, float xEsq, float yc, float a) {
  float cel = 0.0f, x = xEsq, tot = 0.0f;
  const char *p;
  int d;
  for (d = 0; d < 10; d++) {
    char c[2] = { (char)('0' + d), 0 };
    float w = (float)txt_largura(TXT_GV_26B, c);
    if (w > cel) cel = w;
  }
  for (p = h; *p; p++) {
    char c[2] = { *p, 0 };
    float w = (float)txt_largura(TXT_GV_26B, c), adv = (*p >= '0' && *p <= '9') ? cel : w;
    if (xEsq >= 0.0f && a > 0.002f && *p != ' ') {
      TxtLinha l = txt_linha(TXT_GV_26B, c, 242, 242, 244, 255);
      txt_desenhar_alpha(l, x + (adv - w) * 0.5f, yc - (float)l.h * 0.5f - 1.0f, a);
    }
    x += adv; tot += adv;
  }
  return tot;
}

static char gvCont[96];
void plrui_gv_cont_definir(const char *s) { snprintf(gvCont, sizeof gvCont, "%s", s ? s : ""); }
const char *plrui_gv_cont(void) { return gvCont; }
#endif
