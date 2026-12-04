// Ver qrbloco.h.
#include "qrbloco.h"
#include "ajustes.h"
#include "celular.h"
#include "idioma.h"
#include "qr.h"
#include "text.h"
#include <SDL2/SDL.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "textvar_i.h"   // T006 2c: familia por tela (so Android)

// QR como TEXTURA, como celbotao/login: quatro guardadas (poucos QR por tela).
#define QRB_TEX 4
static struct { GLuint t; char de[512]; Uint32 uso; } tex[QRB_TEX];
static GLuint qrTextura(const char *u) {
  int i, v = 0;
  Qr q;
  int lado, x, y;
  unsigned char *px;
  if (!u || !u[0]) return 0;
  for (i = 0; i < QRB_TEX; i++)
    if (tex[i].t && !strncmp(tex[i].de, u, sizeof tex[i].de - 1)) { tex[i].uso = SDL_GetTicks(); return tex[i].t; }
  for (i = 1; i < QRB_TEX; i++) if (tex[i].uso < tex[v].uso) v = i;
  if (!qr_gerar(&q, u)) return 0;
  lado = q.lado;
  px = (unsigned char *)malloc((size_t)lado * lado * 3);
  if (!px) return 0;
  memset(px, 255, (size_t)lado * lado * 3);
  for (y = 0; y < q.lado; y++)
    for (x = 0; x < q.lado; x++)
      if (qr_modulo(&q, x, y)) { size_t k = ((size_t)y * lado + x) * 3; px[k] = px[k + 1] = px[k + 2] = 0; }
  if (!tex[v].t) glGenTextures(1, &tex[v].t);
  glBindTexture(GL_TEXTURE_2D, tex[v].t);
  glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, lado, lado, 0, GL_RGB, GL_UNSIGNED_BYTE, px);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  free(px);
  snprintf(tex[v].de, sizeof tex[v].de, "%s", u);
  tex[v].uso = SDL_GetTicks();
  return tex[v].t;
}

const char *qrbloco_passo_rotulo(int i) {
  static const char *P[3] = { "Aponte a câmera", "Digite no celular", "Pronto na TV" };
  return i >= 0 && i < 3 ? P[i] : "";
}

void qrbloco_de_celular(int ce, int con, int *est, int *passo) {
  *est = ce == CEL_RECEBIDO ? QRB_OK : ce == CEL_EXPIROU ? QRB_ATENCAO : ce == CEL_FALHOU ? QRB_ERRO
       : con ? QRB_CONECTADO : QRB_ESPERANDO;
  *passo = ce == CEL_RECEBIDO ? 2 : con ? 1 : 0;
}

static void corEstado(int e, float *r, float *g, float *b) {
  switch (e) {
    case QRB_CONECTADO: *r = 0.55f; *g = 0.64f; *b = 0.74f; break;
    case QRB_OK:        *r = 0.43f; *g = 0.86f; *b = 0.61f; break;
    case QRB_ATENCAO:   *r = 0.96f; *g = 0.73f; *b = 0.26f; break;
    case QRB_ERRO:      *r = 1.0f;  *g = 0.42f; *b = 0.42f; break;
    default:            *r = 0.95f; *g = 0.95f; *b = 0.94f; break;
  }
}

float qrbloco_passos(int passo, float x, float y, float w, float a) {
  int i, pilha;
  float xx = x, yy = y, tot = 0.0f, lw[3];
  for (i = 0; i < 3; i++) {
    lw[i] = (float)txt_largura(TXT_G18R, i18n(qrbloco_passo_rotulo(i)));
    tot += 38.0f + lw[i] + (i < 2 ? 24.0f : 0.0f);
  }
  pilha = tot > w;   // estreito: um passo por linha
  if (x < -9000.0f) return pilha ? 3.0f * 28.0f + 2.0f * 8.0f : 28.0f;
  for (i = 0; i < 3; i++) {
    int on = i == passo, feito = i < passo;
    char n[4];
    TxtLinha nl, tl;
    snprintf(n, sizeof n, "%d", i + 1);
    if (on) gfx_cor((GfxRect){ xx, yy, 28.0f, 28.0f }, 0.5f, 1, 1, 1, a);
    else if (feito) gfx_cor((GfxRect){ xx, yy, 28.0f, 28.0f }, 0.5f, 0.43f, 0.86f, 0.61f, a);
    else gfx_anel((GfxRect){ xx, yy, 28.0f, 28.0f }, 0.5f, 1.5f, 1, 1, 1, 0.3f * a);
    nl = txt_linha(TXT_G16B, n, on ? 17 : 243, on ? 17 : 242, on ? 19 : 239, 255);
    txt_desenhar_alpha(nl, xx + (28.0f - (float)nl.w) * 0.5f, yy + (28.0f - (float)nl.h) * 0.5f, a);
    tl = txt_linha(TXT_G18R, i18n(qrbloco_passo_rotulo(i)), 243, 242, 239, on ? 255 : 130);
    txt_desenhar_alpha(tl, xx + 38.0f, yy + (28.0f - (float)tl.h) * 0.5f, a);
    if (pilha) yy += 36.0f; else xx += 38.0f + lw[i] + 24.0f;
  }
  return pilha ? 3.0f * 28.0f + 2.0f * 8.0f : 28.0f;
}

float qrbloco_estado(int e, const char *frase, float x, float y, float w, float a) {
  float r, g, b, pulsa = 1.0f, h;
  corEstado(e, &r, &g, &b);
  if (e == QRB_ESPERANDO) pulsa = 0.45f + 0.55f * (0.5f + 0.5f * sinf((float)SDL_GetTicks() * 0.004f));
  gfx_cor((GfxRect){ x, y + 9.0f, 10.0f, 10.0f }, 0.5f, r, g, b, a * pulsa);
  h = txt_bloco(TXT_G18R, frase ? frase : "", 214, 214, 220, x + 22.0f, y, w - 22.0f, 26.0f, a, 3);
  return h > 28.0f ? h : 28.0f;
}

float qrbloco_desenhar(const QrBloco *b, float x, float y, float lado, float a) {
  float pad = lado * 0.06f, y0 = y, ac;
  const char *end = b->endereco;
  TxtLinha le;
  if (!end) {
    end = b->texto ? b->texto : "";
    if (!strncmp(end, "https://", 8)) end += 8; else if (!strncmp(end, "http://", 7)) end += 7;
  }
  if (x > -9000.0f) {
    GLuint t = qrTextura(b->texto);
    // O anel de validade: esvazia com o tempo; ambar no ultimo minuto (20% de 5 min).
    if (!b->compacto && b->validade >= 0.0f) {
      float v = b->validade > 1.0f ? 1.0f : b->validade, cr = 1, cg = 1, cb = 1;
      GfxRect o = { x - 8.0f, y - 8.0f, lado + 16.0f, lado + 16.0f };
      int k, n = 480;
      if (v < 0.2f) { cr = 0.96f; cg = 0.73f; cb = 0.26f; }
      gfx_anel(o, 26.0f / o.h, 2.0f, 1, 1, 1, 0.14f * a);
      // O perimetro em pontos, de cima no sentido horario, ate a fracao que resta.
      for (k = 0; k < n; k++) {
        float f = (float)k / (float)n, per = 2.0f * (o.w + o.h), d = f * per, px, py;
        if (f > v) break;
        if (d < o.w) { px = o.x + d; py = o.y; }
        else if (d < o.w + o.h) { px = o.x + o.w; py = o.y + (d - o.w); }
        else if (d < 2.0f * o.w + o.h) { px = o.x + o.w - (d - o.w - o.h); py = o.y + o.h; }
        else { px = o.x; py = o.y + o.h - (d - 2.0f * o.w - o.h); }
        if (px < o.x + 14.0f && py < o.y + 14.0f) continue;   // os cantos arredondados ficam limpos
        if (px > o.x + o.w - 14.0f && py < o.y + 14.0f) continue;
        if (px > o.x + o.w - 14.0f && py > o.y + o.h - 14.0f) continue;
        if (px < o.x + 14.0f && py > o.y + o.h - 14.0f) continue;
        gfx_cor((GfxRect){ px - 1.5f, py - 1.5f, 3.0f, 3.0f }, 0.5f, cr, cg, cb, 0.9f * a);
      }
    }
    gfx_cor((GfxRect){ x, y, lado, lado }, 18.0f / lado, 0.96f, 0.96f, 0.95f, a);
    if (t) { gfx_tex_aspect_atual = 0; gfx_rect((GfxRect){ x + pad, y + pad, lado - 2 * pad, lado - 2 * pad }, t, GFX_SNAP, 0, 0, 0, 0, 0, 0, 0, a); }
  }
  y += lado + (b->compacto || b->validade < 0.0f ? 14.0f : 22.0f);
  le = txt_linha_corta(TXT_QR_END, end, 232, 236, 244, 255, b->largura > 0.0f ? b->largura : lado + 200.0f);
  if (x > -9000.0f) txt_desenhar_alpha(le, x, y, a);
  y += (float)le.h + 14.0f;
  ac = a;
  if (b->compacto) {
    if (b->frase && b->frase[0]) {
      float h = txt_bloco(TXT_G18R, b->frase, 190, 192, 200, x > -9000.0f ? x : 0, y, b->largura > 0.0f ? b->largura : lado + 120.0f, 26.0f, x > -9000.0f ? ac : 0.0f, 3);
      y += h;
    }
    return y - y0;
  }
  if (!b->semPassos) {
    float ph = qrbloco_passos(b->passo, x > -9000.0f ? x : -9999.0f, y, b->largura > 0.0f ? b->largura : lado, ac);
    y += ph + 14.0f;
  }
  if (b->frase && b->frase[0]) {
    float ww = b->largura > 0.0f ? b->largura : lado + 160.0f;
    float h = x > -9000.0f ? qrbloco_estado(b->estado, b->frase, x, y, ww, ac) : txt_bloco(TXT_G18R, b->frase, 0, 0, 0, 0, 0, ww - 22.0f, 26.0f, 0.0f, 3);
    if (h < 28.0f) h = 28.0f;
    y += h;
  }
  return y - y0;
}
