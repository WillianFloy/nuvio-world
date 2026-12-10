// Ver v7.h.
#include "v7.h"
#include "ajustes.h"
#include "anim.h"
#include "gl_compat.h"
#include "tex_cache.h"
#include "idioma.h"
#include "text.h"
#include "horafmt.h"
#include "escala.h"
#include <time.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// ---------------------------------------------------------------- tom
static const unsigned char SUP[2][5][3] = {
  { { 0x16, 0x16, 0x1a }, { 0x1f, 0x1f, 0x24 }, { 0x28, 0x28, 0x2e }, { 0x2a, 0x2a, 0x30 }, { 0x34, 0x34, 0x3b } },
#ifdef NV_ANDROID
  // T023 (D15): `--sfl` do Preto puro = #26262a nos prototipos (CSS :44). Os aneis (gfx_anel/v7_anel)
  // nao passam por gfx_tema_cor (so GFX_COR passa): o valor da tabela e o pixel.
  { { 0x00, 0x00, 0x00 }, { 0x0b, 0x0b, 0x0c }, { 0x14, 0x14, 0x16 }, { 0x12, 0x12, 0x14 }, { 0x26, 0x26, 0x2a } },
#else
  { { 0x00, 0x00, 0x00 }, { 0x0b, 0x0b, 0x0c }, { 0x14, 0x14, 0x16 }, { 0x12, 0x12, 0x14 }, { 0x1f, 0x1f, 0x22 } },
#endif
};
void v7_sup(int nivel, float *r, float *g, float *b) {
  int t = ajustes_tema_preto() ? 1 : 0;
  if (nivel < 0 || nivel > 4) nivel = 0;
  *r = SUP[t][nivel][0] / 255.0f; *g = SUP[t][nivel][1] / 255.0f; *b = SUP[t][nivel][2] / 255.0f;
}
#ifdef NV_ANDROID
// Inverso de temaV (gfx.c): v' = F + v x (T - F) / T, F = 0,051 e T = 0,20; so para o que temaV muda
// (0 < v' < T). Dentro do player gfx_rect multiplica a cor por gfx_osd_mult (m) ANTES do tema, e os
// aneis (sem tema) saem alvo x m; entao devolve p tal que temaV(p x m) = alvo x m: p = pre-imagem de
// (alvo x m) / m. Ex.: #26262a, m = 1: (0,1620; 0,1620; 0,1737) -> pixel (38,38,42); m = 0,8: pixel
// (30,30,34), igual ao anel. m >= 0,999 (fora do player) ou <= 0: m = 1.
void v7_sup_cor(int nivel, float *r, float *g, float *b) {
  float *c[3] = { r, g, b }, m = gfx_osd_mult;
  int i;
  v7_sup(nivel, r, g, b);
  if (!ajustes_tema_preto()) return;
  if (!(m > 0.0f) || m >= 0.999f) m = 1.0f;
  for (i = 0; i < 3; i++) {
    float t = *c[i] * m;
    if (t > 0.0f && t < 0.20f) {
      float p = (0.051f + t * (0.20f - 0.051f) / 0.20f) / m;
      *c[i] = p > 1.0f ? 1.0f : p;
    }
  }
}
// T023 (rodada 3): linha de 1 unidade alinhada a grade de pixels do DISPOSITIVO, com 1 px no minimo.
// A 1280 uma unidade vale 0,667 px (pu = gfx_px_por_unidade() * gfx_escala()); a linha caia entre dois
// pixels e sumia na TCL. As bordas sao arredondadas para o pixel mais proximo (a posicao do prototipo)
// e a largura nunca fica abaixo de 1 px. Com pu >= 1 (1920, ou camada ampliada) a unidade ja cobre um
// pixel inteiro: devolve `r` sem mudar (nada muda em 1080p).
GfxRect v7_linha_px(GfxRect r) {
  float pu = gfx_px_por_unidade() * gfx_escala(), x0, y0, x1, y1;
  if (!(pu > 0.01f) || pu >= 0.999f) return r;
  x0 = floorf(r.x * pu + 0.5f);
  y0 = floorf(r.y * pu + 0.5f);
  x1 = floorf((r.x + r.w) * pu + 0.5f); if (x1 < x0 + 1.0f) x1 = x0 + 1.0f;
  y1 = floorf((r.y + r.h) * pu + 0.5f); if (y1 < y0 + 1.0f) y1 = y0 + 1.0f;
  r.x = x0 / pu; r.y = y0 / pu; r.w = (x1 - x0) / pu; r.h = (y1 - y0) / pu;
  return r;
}
#endif
void v7_ac(float *r, float *g, float *b) { ajustes_acento(r, g, b); }
void v7_acx(float *r, float *g, float *b) {
  float a[3], t = ajustes_acento_tinta(&a[0], &a[1], &a[2]);
  *r = *g = *b = t;
}

void v7_cor(GfxRect r, float raioPx, float cr, float cg, float cb, float a) {
  int tp = gfx_tema_preto;
  if (a <= 0.0f || r.w <= 0.0f || r.h <= 0.0f) return;
  gfx_tema_preto = 0;
  gfx_cor(r, raioPx > 0.0f ? raioPx / r.h : 0.0f, cr, cg, cb, a);
  gfx_tema_preto = tp;
}
void v7_anel(GfxRect r, float raioPx, float espPx, float cr, float cg, float cb, float a) {
  int tp = gfx_tema_preto;
  if (a <= 0.0f || r.w <= 0.0f || r.h <= 0.0f) return;
  gfx_tema_preto = 0;
  gfx_anel(r, raioPx > 0.0f ? raioPx / r.h : 0.0f, espPx, cr, cg, cb, a);
  gfx_tema_preto = tp;
}
void v7_sup_ret(GfxRect r, float raioPx, int nivel, float a) {
  float c[3];
  v7_sup(nivel, &c[0], &c[1], &c[2]);
  v7_cor(r, raioPx, c[0], c[1], c[2], a);
}

// ---------------------------------------------------------------- texturas
// Rampas lineares (256 passos) e a mancha radial: alfa puro sobre branco,
// tingidas pelo GFX_MARCA. Criadas na primeira vez.
static GLuint texRampaH, texRampaV, texRadial;
static GLuint texBranca(int w, int h, const unsigned char *alfa) {
  GLuint t = 0;
  unsigned char *px = (unsigned char *)malloc((size_t)w * h * 4);
  int i;
  if (!px) return 0;
  for (i = 0; i < w * h; i++) { px[i * 4] = px[i * 4 + 1] = px[i * 4 + 2] = 255; px[i * 4 + 3] = alfa[i]; }
  glGenTextures(1, &t);
  glBindTexture(GL_TEXTURE_2D, t);
  glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, px);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  gfx_tex_esquecer(0);
  free(px);
  return t;
}
static void texturas(void) {
  static int feitas;
  unsigned char a[256], r[128 * 128];
  int i, x, y;
  if (feitas) return;
  feitas = 1;
  // O texel i cobre [i/256, (i+1)/256): o centro dele e que tem o valor da
  // conta, e as pontas da rampa ficam no meio do primeiro e do ultimo texel.
  for (i = 0; i < 256; i++) a[i] = (unsigned char)lrintf(255.0f * (1.0f - ((float)i + 0.5f) / 256.0f));
  texRampaH = texBranca(256, 1, a);   // cheio na esquerda
  texRampaV = texBranca(1, 256, a);   // cheio em cima
  for (y = 0; y < 128; y++)
    for (x = 0; x < 128; x++) {
      float dx = ((float)x + 0.5f) / 64.0f - 1.0f, dy = ((float)y + 0.5f) / 64.0f - 1.0f;
      float d = sqrtf(dx * dx + dy * dy);
      r[y * 128 + x] = (unsigned char)lrintf(255.0f * (d >= 1.0f ? 0.0f : 1.0f - d));
    }
  texRadial = texBranca(128, 128, r);
}
static void marca(GfxRect r, GLuint t, float cr, float cg, float cb, float a) {
  int tp = gfx_tema_preto;
  if (!t || a <= 0.0f) return;
  gfx_tema_preto = 0;
  gfx_tex_aspect_atual = 0.0f;
  gfx_rect(r, t, GFX_MARCA, 0, 0, 0, 0.0f, cr, cg, cb, a);
  gfx_tema_preto = tp;
}
void v7_degrade(GfxRect r, int cheio, float cr, float cg, float cb, float a) {
  texturas();
  if (cheio == 2) { marca(r, texRampaH, cr, cg, cb, a); return; }
  if (cheio == 1) { marca(r, texRampaV, cr, cg, cb, a); return; }
  // Os lados de baixo e da direita: a mesma rampa, espelhada pelo retangulo
  // de largura/altura negativa — o gfx_rect nao espelha, entao giramos 180.
  gfx_girar((float)M_PI, r.x + r.w * 0.5f, r.y + r.h * 0.5f);
  marca(r, cheio == 0 ? texRampaV : texRampaH, cr, cg, cb, a);
  gfx_sem_girar();
}

void v7_traco(float x1, float y1, float x2, float y2, float w, int redondo,
              float cr, float cg, float cb, float a) {
  float dx = x2 - x1, dy = y2 - y1, L = sqrtf(dx * dx + dy * dy);
  float cx = (x1 + x2) * 0.5f, cy = (y1 + y2) * 0.5f, comp = redondo ? L + w : L;
  GfxRect r = { cx - comp * 0.5f, cy - w * 0.5f, comp, w };
  int tp = gfx_tema_preto;
  if (a <= 0.0f || w <= 0.0f) return;
  gfx_tema_preto = 0;
  if (fabsf(dy) > 1e-4f) gfx_girar(atan2f(dy, dx), cx, cy);
  gfx_cor(r, redondo ? 0.5f : 0.0f, cr, cg, cb, a);
  if (fabsf(dy) > 1e-4f) gfx_sem_girar();
  gfx_tema_preto = tp;
}

// ---------------------------------------------------------------- cenas
int v7_cena_da_chave(const char *chave) {
  static const struct { const char *chave; int cena; } M[] = {
    { "brilhoPlayerLocal", V7C_BRI }, { "animacoes", V7C_MOV }, { "vidroLocal", V7C_VID },
    { "trailerAuto", V7C_TRL }, { "qualidade", V7C_QUA }, { "legendaSyncAudioLocal", V7C_SYN },
    { "relogioTelaLocal", V7C_HORA }, { "corDestaque", V7C_COR }, { "editar", V7C_EDI },
  };
  size_t i;
  if (!chave) return V7C_GEN;
  for (i = 0; i < sizeof M / sizeof *M; i++) if (!strcmp(M[i].chave, chave)) return M[i].cena;
  return V7C_GEN;
}

// O desenho da proposta (cena(k) em parte4.js): a arte de cada opcao fica num
// grupo transform="translate(330,74) scale(.56)" sobre a base #101014, e por
// cima de tudo os degrades de baixo (fd) e da esquerda (lf).
#define AX(x) (330.0f + 0.56f * (x))
#define AY(y) (74.0f + 0.56f * (y))
#define AS(v) (0.56f * (v))
static float pxU;   // pixels do alvo por unidade, para os tracos finos

// Um traco com menos de 1 px de largura: o navegador o pinta com a cobertura
// parcial. Aqui sai com 1 px e o alfa na mesma proporcao.
static void fino(float *w, float *a) {
  float px = *w * pxU;
  if (px < 1.0f && px > 0.0f) { *a *= px; *w = 1.0f / pxU; }
}
static void circulo(float cx, float cy, float r, float cr, float cg, float cb, float a) {
  v7_cor((GfxRect){ AX(cx - r), AY(cy - r), AS(2 * r), AS(2 * r) }, AS(r), cr, cg, cb, a);
}
static void linha(float x1, float y1, float x2, float y2, float w, int red,
                  float cr, float cg, float cb, float a) {
  float ww = AS(w);
  fino(&ww, &a);
  v7_traco(AX(x1), AY(y1), AX(x2), AY(y2), ww, red, cr, cg, cb, a);
}
static void ret(float x, float y, float w, float h, float rx, float cr, float cg, float cb, float a) {
  v7_cor((GfxRect){ AX(x), AY(y), AS(w), AS(h) }, AS(rx), cr, cg, cb, a);
}
// O contorno do SVG fica CENTRADO no caminho: metade por fora. `soFora`
// desenha so a metade de fora (a de dentro ja esta coberta pelo
// preenchimento do mesmo elemento, como nos paineis do Vidro).
static void contorno(float x, float y, float w, float h, float rx, float sw, int soFora,
                     float cr, float cg, float cb, float a) {
  float e = AS(sw), ex = soFora ? e * 0.5f : e;
  GfxRect r = { AX(x) - e * 0.5f, AY(y) - e * 0.5f, AS(w) + e, AS(h) + e };
  fino(&ex, &a);
  v7_anel(r, AS(rx) + e * 0.5f, ex, cr, cg, cb, a);
}
static void brilho(void) {
  // radialGradient cx .78 cy .25 r .7 em objectBoundingBox do retangulo de
  // 760 x 380 de dentro do grupo: uma elipse, branca a .35 no centro.
  GfxRect r = { AX(760.0f * 0.78f - 760.0f * 0.7f), AY(380.0f * 0.25f - 380.0f * 0.7f),
                AS(2 * 760.0f * 0.7f), AS(2 * 380.0f * 0.7f) };
  gfx_recorte(AX(0), AY(0), AS(760), AS(380));
  marca(r, texRadial, 1, 1, 1, 0.35f);
  gfx_sem_recorte();
}

// O contorno do "4K" (Inter ExtraBold, 190 px, x 420, linha de base 250),
// tirado da fonte por tools/v7 (fontTools) e com a curva do K em seis passos.
typedef struct { int n; float p[19][2]; } Contorno;
static const Contorno K4[] = {
  { 11, {{428.63f, 226.90f}, {495.24f, 226.90f}, {495.24f, 250.00f}, {526.69f, 250.00f}, {526.69f, 226.90f}, {543.30f, 226.90f}, {543.30f, 201.02f}, {526.69f, 201.02f}, {526.69f, 111.77f}, {485.41f, 111.77f}, {428.63f, 201.29f}} },
  { 5, {{495.98f, 201.02f}, {461.19f, 201.02f}, {461.19f, 199.90f}, {494.87f, 146.65f}, {495.98f, 146.65f}} },
  { 19, {{561.57f, 250.00f}, {594.32f, 250.00f}, {594.32f, 212.89f}, {611.95f, 192.94f}, {648.04f, 250.00f}, {686.54f, 250.00f}, {634.49f, 171.42f}, {684.59f, 111.77f}, {645.25f, 111.77f}, {614.45f, 149.53f}, {610.07f, 155.09f}, {606.16f, 160.25f}, {602.65f, 165.12f}, {599.46f, 169.82f}, {596.52f, 174.45f}, {593.76f, 179.12f}, {594.32f, 145.72f}, {594.32f, 111.77f}, {561.57f, 111.77f}} },
};

// O TRIANGULO DO PLAY (M456 160 v48 l40-24 z): o gfx nao tem triangulo; e uma
// mascara rasterizada aqui, com 4 x 4 amostras por pixel, no tamanho real.
static GLuint texTri;
static float triEsc;
static GLuint triangulo(float esc) {
  int w, h, x, y, sx, sy;
  unsigned char *m;
  const float P[3][2] = { { 0, 0 }, { 0, 48 }, { 40, 24 } };
  if (texTri && fabsf(triEsc - esc) < 1e-3f) return texTri;
  if (texTri) { glDeleteTextures(1, &texTri); gfx_tex_esquecer(texTri); texTri = 0; }
  triEsc = esc;
  w = (int)ceilf(AS(40) * esc) + 2; h = (int)ceilf(AS(48) * esc) + 2;
  m = (unsigned char *)calloc((size_t)w * h, 1);
  if (!m) return 0;
  for (y = 0; y < h; y++)
    for (x = 0; x < w; x++) {
      int dentro = 0;
      for (sy = 0; sy < 4; sy++)
        for (sx = 0; sx < 4; sx++) {
          // pixel -> unidades da arte (com 1 px de margem)
          float u = (((float)x - 1.0f + ((float)sx + 0.5f) / 4.0f) / esc) / 0.56f;
          float v = (((float)y - 1.0f + ((float)sy + 0.5f) / 4.0f) / esc) / 0.56f;
          int i, ok = 1;
          for (i = 0; i < 3 && ok; i++) {
            const float *a = P[i], *b = P[(i + 1) % 3];
            if ((b[0] - a[0]) * (v - a[1]) - (b[1] - a[1]) * (u - a[0]) > 0.0f) ok = 0;
          }
          dentro += ok;
        }
      m[y * w + x] = (unsigned char)(dentro * 255 / 16);
    }
  texTri = texBranca(w, h, m);
  free(m);
  return texTri;
}

static void arte(int k, Uint32 agora, const float ac[3], const char *icone, float esc) {
  int i;
  float b0 = 0x10 / 255.0f, b1 = 0x14 / 255.0f;
  ret(0, 0, 760, 380, 0, b0, b0, b1, 1.0f);   // a base de dentro do grupo
  switch (k) {
  case V7C_BRI:
    brilho();
    circulo(590, 110, 70, 1, 1, 1, 0.85f);
    for (i = 0; i < 12; i++) {
      float a = (float)i * (float)M_PI / 6.0f, c = cosf(a), s = sinf(a);
      linha(590 + c * 100, 110 + s * 100, 590 + c * 170, 110 + s * 170, 8, 1, 1, 1, 1, 0.35f);
    }
    ret(0, 300, 760, 80, 0, 0x22 / 255.0f, 0x22 / 255.0f, 0x22 / 255.0f, 0.6f);
    break;
  case V7C_MOV: {
    // <animate attributeName="x" values="a;b;a" dur=...>: ida e volta linear.
    const float Y[5] = { 60, 110, 160, 210, 260 };
    int red = anim_politica_reduzida;
    for (i = 0; i < 5; i++) {
      float dur = 2.4f + 0.3f * (float)i, t = red ? 0.0f : fmodf((float)agora / 1000.0f, dur) / dur;
      float a0 = 80.0f + 40.0f * (float)i, a1 = 170.0f + 40.0f * (float)i;
      float x = t < 0.5f ? a0 + (a1 - a0) * t * 2.0f : a1 + (a0 - a1) * (t - 0.5f) * 2.0f;
      ret(x, Y[i], 520.0f - 60.0f * (float)i, 18, 9, 1, 1, 1, 0.12f + 0.12f * (float)i);
    }
    circulo(660, 170, 34, ac[0], ac[1], ac[2], 1.0f);
    break; }
  case V7C_VID: {
    const float R[3][5] = { { 330, 40, 260, 190, 0.10f }, { 420, 100, 260, 190, 0.16f }, { 510, 160, 200, 150, 0.22f } };
    const float SO[3] = { 0.35f, 0.45f, 0.60f };
    brilho();
    for (i = 0; i < 3; i++) {
      // opacity do elemento inteiro: o preenchimento a `op` e a metade de
      // fora do contorno a op x stroke-opacity.
      ret(R[i][0], R[i][1], R[i][2], R[i][3], 22, 1, 1, 1, R[i][4]);
      contorno(R[i][0], R[i][1], R[i][2], R[i][3], 22, 1, 1, 1, 1, 1, R[i][4] * SO[i]);
    }
    break; }
  case V7C_TRL: {
    GLuint t;
    ret(0, 0, 760, 380, 0, 0.48f, 0.288f, 0.12f, 0.55f);   // hsl(28 60% 30%)
    ret(250, 60, 440, 248, 14, 0, 0, 0, 0.55f);
    for (i = 0; i < 9; i++) {
      ret(262.0f + 48.0f * (float)i, 40, 26, 12, 3, 1, 1, 1, 0.35f);
      ret(262.0f + 48.0f * (float)i, 316, 26, 12, 3, 1, 1, 1, 0.35f);
    }
    circulo(470, 184, 46, 1, 1, 1, 1.0f);
    t = triangulo(esc);
    if (t) {
      float px = 1.0f / esc;
      marca((GfxRect){ AX(456) - px, AY(160) - px, (float)(int)ceilf(AS(40) * esc + 2.0f) * px,
                       (float)(int)ceilf(AS(48) * esc + 2.0f) * px }, t, 0, 0, 0, 1.0f);
    }
    break; }
  case V7C_QUA: {
    float w, a;
    for (i = 0; i < 24; i++) {
      w = AS(1); a = 0.06f; fino(&w, &a);
      v7_traco(AX(280.0f + 20.0f * (float)i), AY(0), AX(280.0f + 20.0f * (float)i), AY(380), w, 0, 1, 1, 1, a);
    }
    for (i = 0; i < 19; i++) {
      w = AS(1); a = 0.06f; fino(&w, &a);
      v7_traco(AX(280), AY(20.0f * (float)i), AX(760), AY(20.0f * (float)i), w, 0, 1, 1, 1, a);
    }
    // stroke branco a .7, 3 de largura, sem preenchimento. Os segmentos com
    // ponta redonda fecham as juncoes; pintados OPACOS na cor ja composta
    // sobre a base, para a sobreposicao das pontas nao virar ponto claro.
    { float c0 = 0.7f + 0.3f * b0, c1 = 0.7f + 0.3f * b1;
      size_t q;
      for (q = 0; q < sizeof K4 / sizeof *K4; q++) {
        int n = K4[q].n, j;
        for (j = 0; j < n; j++) {
          const float *p = K4[q].p[j], *r = K4[q].p[(j + 1) % n];
          linha(p[0], p[1], r[0], r[1], 3, 1, c0, c0, c1, 1.0f);
        }
      } }
    break; }
  case V7C_SYN:
    for (i = 0; i < 30; i++) {
      float h = 30.0f + fabsf(sinf((float)i * 0.7f)) * 150.0f;
      ret(250.0f + 16.0f * (float)i, 190.0f - h * 0.5f, 8, h, 4, 1, 1, 1, 0.35f);
    }
    linha(560, 40, 560, 340, 4, 0, ac[0], ac[1], ac[2], 1.0f);
    circulo(560, 40, 10, ac[0], ac[1], ac[2], 1.0f);
    break;
  case V7C_HORA: {
    float e = AS(3), aa = 0.25f;
    GfxRect r = { AX(560 - 150) - e * 0.5f, AY(180 - 150) - e * 0.5f, AS(300) + e, AS(300) + e };
    fino(&e, &aa);
    v7_anel(r, r.h * 0.5f, e, 1, 1, 1, aa);
    for (i = 0; i < 12; i++) {
      float a = (float)i * (float)M_PI / 6.0f, c = cosf(a), s = sinf(a);
      linha(560 + c * 128, 180 + s * 128, 560 + c * 142, 180 + s * 142, 4, 1, 1, 1, 1, 0.5f);
    }
    linha(560, 180, 560, 80, 8, 1, 1, 1, 1, 1.0f);
    linha(560, 180, 630, 210, 8, 1, ac[0], ac[1], ac[2], 1.0f);
    circulo(560, 180, 10, 1, 1, 1, 1.0f);
    break; }
  case V7C_COR: {
    const float C[5][3] = { { 1, 1, 1 }, { 0.924f, 0.5997f, 0.316f }, { 0x5a / 255.0f, 0xa9 / 255.0f, 1.0f },
                            { 0xf5 / 255.0f, 0xb9 / 255.0f, 0x42 / 255.0f }, { 0x5f / 255.0f, 0xd3 / 255.0f, 0x8d / 255.0f } };
    for (i = 0; i < 5; i++) circulo(330.0f + 95.0f * (float)i, 150.0f + (float)(i % 2) * 60.0f, 58, C[i][0], C[i][1], C[i][2], 0.9f);
    break; }
  case V7C_EDI:
    for (i = 0; i < 12; i++) {
      float x = 300.0f + (float)(i % 4) * 104.0f, y = 50.0f + (float)(i / 4) * 96.0f;
      if (i == 6) continue;   // opacity 0: o lugar vazio do bloco que saiu
      ret(x, y, 88, 80, 14, 1, 1, 1, 0.1f);
      contorno(x, y, 88, 80, 14, 1, 1, 1, 1, 1, 0.1f * 0.25f);
    }
    gfx_girar(-8.0f * (float)M_PI / 180.0f, AX(574), AY(210));
    { int tp = gfx_tema_preto; gfx_tema_preto = 0;
      gfx_cor((GfxRect){ AX(530), AY(170), AS(88), AS(80) }, AS(14) / AS(80), ac[0], ac[1], ac[2], 1.0f);
      gfx_tema_preto = tp; }
    gfx_sem_girar();
    break;
  default:
    // Atalho sem cena desenhada na proposta: a mesma base e o mesmo brilho,
    // com o icone do atalho grande no lugar da arte.
    brilho();
    if (icone && icone[0]) gfx_icone((GfxRect){ AX(560 - 120), AY(190 - 120), AS(240), AS(240) }, icone, 1, 1, 1, 0.85f);
    break;
  }
}

static unsigned pinturas;
unsigned v7_cena_pinturas(void) { return pinturas; }

void v7_cena_preparar(V7Cena *c, int cena, const char *icone, Uint32 agora, float escala) {
  float ac[3], esc = gfx_px_por_unidade() * (escala > 0.0f ? escala : 1.0f);
  int preto = ajustes_tema_preto() ? 1 : 0, w, h, refazer;
  if (!c) return;
  v7_ac(&ac[0], &ac[1], &ac[2]);
  if (!icone) icone = "";
  w = (int)ceilf(V7_CENA_W * esc); h = (int)ceilf(V7_CENA_H * esc);
  refazer = !c->pronta || c->cena != cena || c->preto != preto || fabsf(c->esc - esc) > 1e-3f ||
            fabsf(c->ac[0] - ac[0]) > 0.004f || fabsf(c->ac[1] - ac[1]) > 0.004f || fabsf(c->ac[2] - ac[2]) > 0.004f ||
            (cena == V7C_GEN && strcmp(c->icone, icone)) || (cena == V7C_MOV && !anim_politica_reduzida) ||
            c->faltou;   // o icone grande ainda nao tinha subido: pinta de novo
  if (!refazer) return;
  if (!c->m.fbo || c->m.w != w || c->m.h != h) {
    if (!gfx_mini_alvo(&c->m, w, h)) { c->pronta = 0; return; }
  }
  texturas();
  pxU = esc;
  { unsigned f0 = tex_n_falta;
  gfx_mini_comecar(&c->m, 0.0f, 0.0f, esc);
  { float b0 = 0x10 / 255.0f, b1 = 0x14 / 255.0f;
    v7_cor((GfxRect){ 0, 0, V7_CENA_W, V7_CENA_H }, 0, b0, b0, b1, 1.0f); }
  arte(cena, agora, ac, icone, esc);
  // fd: transparente ate 55 % da altura, preto .9 embaixo; lf: preto .75 na
  // esquerda, transparente a partir de 60 % da largura.
  v7_degrade((GfxRect){ 0, V7_CENA_H * 0.55f, V7_CENA_W, V7_CENA_H * 0.45f }, 0, 0, 0, 0, 0.9f);
  v7_degrade((GfxRect){ 0, 0, V7_CENA_W * 0.6f, V7_CENA_H }, 2, 0, 0, 0, 0.75f);
  gfx_mini_terminar();
  c->faltou = tex_n_falta != f0; }
  c->cena = cena; c->preto = preto; c->esc = esc; c->pronta = 1;
  memcpy(c->ac, ac, sizeof ac);
  snprintf(c->icone, sizeof c->icone, "%s", icone);
  pinturas++;
}

void v7_cena_desenhar(const V7Cena *c, GfxRect r, float a) {
  if (!c || !c->pronta || a <= 0.0f) return;
  gfx_mini_desenhar(&c->m, r, 0.0f, a);
}

void v7_cena_liberar(V7Cena *c) {
  if (!c) return;
  gfx_mini_liberar(&c->m);
  memset(c, 0, sizeof *c);
}

// ---------------------------------------------------------------- curvas
float v7_bezier(float x1, float y1, float x2, float y2, float t) {
  float lo = 0.0f, hi = 1.0f, u = t;
  int i;
  if (t <= 0.0f) return 0.0f;
  if (t >= 1.0f) return 1.0f;
  // x(u) = t por bissecao (monotona para x1, x2 em 0..1), depois y(u).
  for (i = 0; i < 24; i++) {
    float m = 1.0f - u, x = 3.0f * m * m * u * x1 + 3.0f * m * u * u * x2 + u * u * u;
    if (x < t) lo = u; else hi = u;
    u = (lo + hi) * 0.5f;
  }
  { float m = 1.0f - u; return 3.0f * m * m * u * y1 + 3.0f * m * u * u * y2 + u * u * u; }
}
float v7_sai(float t)   { return v7_bezier(0.2f, 0.8f, 0.2f, 1.0f, t); }
float v7_fecha(float t) { return v7_bezier(0.55f, 0.0f, 0.8f, 0.4f, t); }
float v7_ease(float t)  { return v7_bezier(0.25f, 0.1f, 0.25f, 1.0f, t); }
float v7_fracao(Uint32 agora, Uint32 t0, float ms) {
  float f;
  if (!t0) return 0.0f;
  if ((Sint32)(agora - t0) <= 0) return 0.0f;
  if (ms <= 0.0f || anim_politica_reduzida) return 1.0f;
  f = (float)(agora - t0) / ms;
  return f > 1.0f ? 1.0f : f;
}
float v7_trans(const V7Trans *v, Uint32 agora) {
  float f;
  if (!v->t0 || v->ms <= 0.0f) return v->para;
  f = v7_fracao(agora, v->t0, v->ms);
  if (f >= 1.0f) return v->para;
  return v->de + (v->para - v->de) * (v->curva ? v->curva(f) : f);
}
void v7_trans_ir(V7Trans *v, float para, Uint32 agora, float ms, float (*curva)(float)) {
  if (v->para == para && v->t0) return;
  v->de = v7_trans(v, agora);
  v->para = para; v->t0 = agora ? agora : 1; v->ms = ms; v->curva = curva;
}
void v7_trans_ja(V7Trans *v, float valor) { v->de = v->para = valor; v->t0 = 0; }

void v7_data_hoje(char *dst, size_t n) {
  static const char *DIA[7] = { "Dom.", "Seg.", "Ter.", "Qua.", "Qui.", "Sex.", "S\xc3\xa1" "b." };
  static const char *MES[12] = { "janeiro", "fevereiro", "mar\xc3\xa7o", "abril", "maio", "junho",
                                 "julho", "agosto", "setembro", "outubro", "novembro", "dezembro" };
  time_t t = time(NULL);
  struct tm tm;
  char dia[48];
  localtime_r(&t, &tm);
  if (!dst || !n) return;
  snprintf(dia, sizeof dia, i18n("%d de %s"), tm.tm_mday, idioma_mes_data(tm.tm_mon + 1, MES[tm.tm_mon]));
  snprintf(dst, n, "%s, %s", i18n(DIA[tm.tm_wday]), dia);
}

void v7_sombra(GfxRect r, float raioPx, float dy, float blur, float spread, float a) {
  GfxRect s = { r.x - spread - blur, r.y - spread - blur + dy, r.w + 2.0f * (spread + blur), r.h + 2.0f * (spread + blur) };
  float rs = raioPx + spread + blur;
  if (a <= 0.0f || s.w <= 0.0f || s.h <= 0.0f) return;
  gfx_sombra_sob(s, 1.0f, blur * 1.4f, rs / s.h, 0, 0, 0, a, r, raioPx, 1.0f);
}

// ---------------------------------------------------------------- gaveta World
static float v7gEq(float t)  { float m = 1.0f - t; return 1.0f - m * m * m * m; }   // desacelera (quarta)
static float v7gEo(float t)  { float m = 1.0f - t; return 1.0f - m * m * m; }       // desacelera (cubica)
static float v7gEio(float t) { return t < 0.5f ? 4.0f * t * t * t : 1.0f - powf(-2.0f * t + 2.0f, 3.0f) * 0.5f; }
static float v7gE(float t)   { return v7_bezier(0.4f, 0.0f, 0.2f, 1.0f, t); }
static float v7gFr(float p, float a, float b) { float f = (p - a) / (b - a); return f < 0.0f ? 0.0f : f > 1.0f ? 1.0f : f; }
static float v7gLerp(float a, float b, float t) { return a + (b - a) * t; }
static float v7gReduz(void) { return anim_politica_reduzida || ajustes_animacoes_reduzidas(); }

void v7g_abrir(V7Gaveta *g, Uint32 t, const GfxRect *capsula, float w, float h) {
  float p = v7g_visivel(g, t) ? v7g_p(g, t) : 0.0f;
  g->capsula = capsula != NULL;
  if (capsula) g->P = *capsula;
  g->dOk = 0;
  g->w = w; g->h = h;
  g->p0 = p;
  g->abriu = t ? t : 1u; g->fechou = 0;
}
void v7g_fechar(V7Gaveta *g, Uint32 t) {
  if (!g->abriu || g->fechou) return;
  g->p0 = v7g_p(g, t);
  g->fechou = t ? t : 1u;
}
float v7g_p(const V7Gaveta *g, Uint32 t) {
  float ab = g->capsula ? V7G_ABRE_A : V7G_ABRE_O3, fe = g->capsula ? V7G_FECHA_A : V7G_FECHA_O3, f;
  if (!g->abriu) return 0.0f;
  if (v7gReduz()) return g->fechou ? 0.0f : 1.0f;
  if (!g->fechou) {
    // abrindo de onde estava: o resto do caminho no tempo proporcional
    f = (float)(Sint32)(t - g->abriu) / (ab * (1.0f - g->p0) + 1.0f);
    f = f < 0.0f ? 0.0f : f > 1.0f ? 1.0f : f;
    return g->p0 + (1.0f - g->p0) * f;
  }
  f = (float)(Sint32)(t - g->fechou) / (fe * g->p0 + 1.0f);
  f = f < 0.0f ? 0.0f : f > 1.0f ? 1.0f : f;
  return g->p0 * (1.0f - f);
}
int v7g_visivel(const V7Gaveta *g, Uint32 t) {
  if (!g->abriu) return 0;
  if (!g->fechou) return 1;
  return v7g_p(g, t) > 0.0f;
}
int v7g_assentada(const V7Gaveta *g, Uint32 t) { return g->abriu && !g->fechou && v7g_p(g, t) >= 1.0f; }

// O3: a curva (.4,0,.2,1) abrindo; fechando, o mesmo tempo ao contrario
// (k = 1 - E(1 - p)), como o prototipo.
static float v7gK(const V7Gaveta *g, float p) { return g->fechou ? 1.0f - v7gE(1.0f - p) : v7gE(p); }

float v7g_veu(const V7Gaveta *g, Uint32 t) {
  float p = v7g_p(g, t);
  if (!g->capsula) return v7gK(g, p);
  { float q = p * 1.4f; return v7gEo(q > 1.0f ? 1.0f : q); }
}
float v7g_recuo(const V7Gaveta *g, Uint32 t) {
  if (g->capsula) return 0.0f;   // A: a Home fica parada, so escurece
  return v7gK(g, v7g_p(g, t));
}

void v7g_superficie(const V7Gaveta *g, Uint32 t, float X, GfxRect *r, float *raio, float *cap) {
  float p = v7g_p(g, t);
  GfxRect F = { X, 0.0f, g->w, g->h }, P = (g->fechou && g->dOk) ? g->D : g->P;
  if (!g->capsula) {
    float dx = g->w * (1.0f - v7gK(g, p));
    *r = (GfxRect){ X + dx, 0.0f, g->w, g->h };
    *raio = 0.0f; *cap = 0.0f;
    return;
  }
  { float e = v7gEq(p), f = v7gEq(v7gFr(p, 0.04f, 1.0f)), a0, a1;
    r->x = v7gLerp(P.x, F.x, e); r->y = v7gLerp(P.y, F.y, e);
    r->w = v7gLerp(P.w, F.w, e); r->h = v7gLerp(P.h, F.h, f);
#ifdef NV_ANDROID
    // T007: a linha da ilha tem raio 14 fixo (redesign-v3 geo: r=14 ate 70 de altura).
    *raio = v7gLerp(14.0f, 0.0f, v7gEio(v7gFr(p, 0.35f, 1.0f)));
#else
    // A linha da ilha tem raio 14 em 60 de altura (World 03/12, Grupo 3).
    *raio = v7gLerp(P.h * (14.0f / 60.0f), 0.0f, v7gEio(v7gFr(p, 0.35f, 1.0f)));
#endif
    a0 = P.w * P.h; a1 = r->w * r->h;
    *cap = 1.0f - v7gFr(a1, a0, a0 * 5.0f); }
}

float v7g_conteudo_ini(const V7Gaveta *g, Uint32 t, float X) {
  GfxRect R;
  float raio, cap, p = v7g_p(g, t), o, sf[3];
  v7g_superficie(g, t, X, &R, &raio, &cap);
  v7_sup(V7_SF, &sf[0], &sf[1], &sf[2]);
  if (!g->capsula) {
    // O3: a gaveta inteira anda; o conteudo vai junto, sem escala.
    gfx_base_transformar(0.0f, 0.0f, 1.0f, R.x - X, 0.0f);
    gfx_recorte_limite(R.x, 0.0f, g->w, g->h);
    v7_cor(R, 0.0f, sf[0], sf[1], sf[2], 1.0f);
    return 1.0f;
  }
  // A: a linha da ilha ja e a superficie do tom com o fio (World 03/12), e
  // cresce nela mesma ate a gaveta; o fio some enquanto a area cresce. Na S2
  // (hora livre, sem fundo em repouso) o fundo aparece no comeco do caminho.
  { float fa = ajustes_relogio_livre() ? v7gEo(v7gFr(p, 0.0f, 0.25f)) : 1.0f, sl[3];
    v7_sup(V7_SFL, &sl[0], &sl[1], &sl[2]);
    v7_cor(R, raio, sf[0], sf[1], sf[2], fa);
    if (cap > 0.0f) gfx_anel(R, raio / (R.h > 1.0f ? R.h : 1.0f), 1.0f, sl[0], sl[1], sl[2], cap * fa); }
  o = v7gEo(v7gFr(p, 0.06f, 0.45f));
  if (p >= 1.0f) o = 1.0f;
  { float s = R.w / g->w;
    gfx_base_transformar(X, 0.0f, s, R.x - X, R.y);
    gfx_recorte_limite(R.x, R.y, R.w, R.h); }
  return o;
}
void v7g_conteudo_fim(void) {
  gfx_sem_base();
  gfx_sem_recorte_limite();
}

float v7g_relogio(const V7Gaveta *g, Uint32 t, float X, float hx, float hy, int desenhar) {
  char hh[16];
  struct tm tm;
  time_t now = time(NULL);
#ifdef NV_ANDROID
  float e = 1.0f, wr, p, k, x0, y0, x, y;   // D11: o relogio e sempre 1,0 (a ilha tambem)
#else
  float e = gfx_escala_ui(), wr, p, k, x0, y0, x, y;
#endif
  TxtLinha th;
  (void)X;
  localtime_r(&now, &tm);
  hora_tela(hh, sizeof hh, &tm);
#ifdef NV_ANDROID
  { float ant = gfx_escala();   // a linha nasce na escala 1,0, como a da ilha (mesma textura/camada)
    gfx_escala_sair(1.0f);
    th = txt_linha(TXT_RELOGIO_G3, hh, 244, 245, 248, 255);
    gfx_escala_sair(ant); }
#else
  th = txt_linha(TXT_RELOGIO_G3, hh, 244, 245, 248, 255);
#endif
  wr = (float)th.w * e;
  if (!desenhar || !g->capsula || !v7g_visivel(g, t)) return wr;
  { GfxRect P = (g->fechou && g->dOk) ? g->D : g->P;
    p = v7g_p(g, t);
    k = v7gEq(p);
    // na capsula a hora fica centrada (ilha.c, desenharConteudo)
    x0 = P.x + (P.w - wr) * 0.5f; y0 = P.y + P.h * 0.5f;
    x = v7gLerp(x0, hx, k); y = v7gLerp(y0, hy, k); }
  // Na escala da ilha (Tamanho da interface/texto): o mesmo texto, o mesmo tamanho.
#ifdef NV_ANDROID
  { float ant = gfx_escala();
    gfx_escala_sair(1.0f);
    txt_desenhar_alpha(th, x, y - (float)th.h * 0.5f, 1.0f);
    gfx_escala_sair(ant); }
#else
  { float ant = gfx_escala_entrar();
    txt_desenhar_alpha(th, x / e, y / e - (float)th.h * 0.5f, 1.0f);
    gfx_escala_sair(ant); }
#endif
  return wr;
}
