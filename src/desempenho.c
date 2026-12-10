// Ver desempenho.h.
#include "desempenho.h"
#include "ajustes.h"
#include "gfx.h"
#include "text.h"
#include "idioma.h"
#include "idiomacod.h"
#include "tex_cache.h"
#include "cacheboost.h"
#include "memlog.h"
#include "video.h"
#include <stdio.h>
#include <string.h>

#define DS_N 36   // 36 amostras de 3 s: os ultimos 1 min 48 s

static float piorSerie[DS_N];
static int   nSerie;
static float uFps, uPior, uTelaMb, uRss;
static long uLivre = -1;
static int   uJanks, uTela, uFila, uDesp, uDespTela, temAmostra, trailerTocando;
#ifdef DESEMPENHO_TESTE
static int formaFixa = -1;
void desempenho_teste_forma(int forma) { formaFixa = forma; }
#endif

void desempenho_amostra(float fps, float piorMs, int janks, int texTela, float texTelaMb,
                        int filaTex, int despejos, int despejosTela, float rssMb) {
  if (nSerie == DS_N) { memmove(piorSerie, piorSerie + 1, sizeof piorSerie - sizeof *piorSerie); nSerie--; }
  piorSerie[nSerie++] = piorMs;
  uFps = fps; uPior = piorMs; uJanks = janks; uTela = texTela; uTelaMb = texTelaMb;
  uFila = filaTex; uDesp = despejos; uDespTela = despejosTela; uRss = rssMb;
  uLivre = video_ativo() ? memlog_livre_mb() : -1;
  temAmostra = 1;
}

void desempenho_trailer(int tocando) { trailerTocando = tocando; }

int desempenho_forma(void) {
  int f = ajustes_medidor_desempenho();
#ifdef DESEMPENHO_TESTE
  if (formaFixa >= 0) f = formaFixa;
#endif
  if (!temAmostra || trailerTocando || f < DS_MINIMO || f > DS_GRANDE) return DS_DESLIGADO;
  return f;
}

#define DS_TX 243, 242, 239
#define DS_AMBAR 0.910f, 0.722f, 0.290f
#define DS_VERDE 0.298f, 0.765f, 0.541f
#define DS_VAO   14.0f     // o CT_VAO da ilha: hora | fio | conteudo
#define DS_PONTO 9.0f
static int lento(void) { return uFps < 45.0f; }
static void num(char *d, size_t t, double v, int casas) {
  char *p;
  snprintf(d, t, "%.*f", casas, v);
  if ((p = strchr(d, '.')) != NULL) *p = idioma_ponto_decimal(ajustes_idioma()) ? '.' : ',';
}
#ifndef NV_ANDROID
static TxtLinha dsT(TxtEstilo e, const char *s) { return txt_linha(e, s, DS_TX, 255); }
#endif

// --- a linha da hora ---------------------------------------------------------------
// Numeros em mono (tabulares): o trecho nao danca de largura a cada amostra.
#ifndef NV_ANDROID
static void memoria(char *s, size_t n) {
  if (uLivre >= 0 && video_ativo())
    snprintf(s, n, i18n("%.0f MB · %ld livre"), uRss, uLivre);
  else snprintf(s, n, "%.0f MB", uRss);
}
#endif
typedef struct { TxtLinha fps, pior, ram; } Linha;
#ifdef NV_ANDROID
// T020 (D13, redesign-v3 `.ln`, `.ln .m`, `.fio`, `.dot`): "60 fps" em Montserrat 600 23
// (#f2f2f4; ambar #f5b942 abaixo de 45), meta "21 ms · 152 MB" em Montserrat 500 21
// (#a9a9b1), tudo numa linha flex com gap 14: hora | fio 1x24 #34343b | ponto 10 | fps | meta.
// A meta e UMA linha de texto so (o "·" e parte dela); sem "UI" e sem "livre".
#define DSV3_GAP   14.0f
#define DSV3_FIO_W 1.0f
#define DSV3_FIO_H 24.0f
#define DSV3_PONTO 10.0f
static float montar(int forma, Linha *L) {
  char a[24], b[24], c[96], d[24];
  float w;
  num(a, sizeof a, uFps, 0);
  snprintf(b, sizeof b, "%s fps", a);
  L->fps = lento() ? txt_linha(TXT_RM_23S, b, 245, 185, 66, 255) : txt_linha(TXT_RM_23S, b, 242, 242, 244, 255);
  w = DSV3_GAP + DSV3_FIO_W + DSV3_GAP + DSV3_PONTO + DSV3_GAP + (float)L->fps.w;
  L->pior.w = L->ram.w = 0;
  if (forma == DS_MINIMO) {
    num(d, sizeof d, uPior, 0);
    snprintf(c, sizeof c, "%s ms · %.0f MB", d, uRss);
    L->pior = txt_linha(TXT_R8_21M, c, 169, 169, 177, 255);
    w += DSV3_GAP + (float)L->pior.w;
  }
  return w;
}
#else
static float montar(int forma, Linha *L) {
  char a[24], b[24], c[96];
  float w;
  num(a, sizeof a, uFps, 0);
  snprintf(b, sizeof b, "%s UI fps", a);
  L->fps = lento() ? txt_linha(TXT_MONO18B, b, 232, 184, 74, 255) : dsT(TXT_MONO18B, b);
  w = DS_VAO + 1.5f + DS_VAO + DS_PONTO + 10.0f + (float)L->fps.w;
  L->pior.w = L->ram.w = 0;
  if (forma == DS_MINIMO) {
    num(a, sizeof a, uPior, 0);
    snprintf(b, sizeof b, "%s ms", a);
    memoria(c, sizeof c);
    L->pior = dsT(TXT_MONO16, b);
    L->ram = dsT(TXT_MONO16, c);
    w += 16.0f + (float)L->pior.w + 14.0f + (float)L->ram.w;
  }
  return w;
}
#endif

float desempenho_linha_w(int forma) {
  Linha L;
  if (forma <= DS_DESLIGADO || !temAmostra) return 0.0f;
  return montar(forma, &L);
}

#ifdef NV_ANDROID
void desempenho_linha(int forma, float x, float yc, float a) {
  Linha L;
  if (forma <= DS_DESLIGADO || !temAmostra || a < 0.01f) return;
  montar(forma, &L);
  x += DSV3_GAP;
  // .fio: 1x24, var(--sfl) = #34343b. Alinhado a grade de pixels do DISPOSITIVO e com 1 px do
  // dispositivo no minimo (rodada 2, item 1): a TCL desenha em 1280 (0,67 px por unidade), e a linha
  // de 1 unidade, com o x fracionario, caia entre dois pixels e sumia em 7 de 10 quadros.
  { float pu = gfx_px_por_unidade() * gfx_escala(), fx = x, fy = yc - DSV3_FIO_H * 0.5f, fw = DSV3_FIO_W, fh = DSV3_FIO_H;
    if (pu > 0.01f) {
      fx = floorf(x * pu + 0.5f) / pu;
      fy = floorf(fy * pu + 0.5f) / pu;
      fw = floorf(DSV3_FIO_W * pu + 0.5f); if (fw < 1.0f) fw = 1.0f; fw /= pu;
      fh = floorf(DSV3_FIO_H * pu + 0.5f); if (fh < 1.0f) fh = 1.0f; fh /= pu;
    }
    // Rodada 3 (item 2): no player o brilho da interface (gfx_osd_mult, 0,80 por padrao) multiplica a
    // cor de todo GFX_COR, e depois gfx_tema_cor (Preto puro) toma o fio ja escurecido (0,16 < 0,20) por
    // SUPERFICIE neutra e o rebaixa de novo: (52,52,59) saia (38,38,46) (0,204 x 0,8 = 0,163 ->
    // (0,163-0,051) x 0,20/0,149 = 0,150 = 38; 0,231 x 0,8 = 0,185 -> 0,180 = 46, medido na TCL). O texto
    // da linha nao passa por esse brilho (o tint do GFX_TEXTO e branco). O fio e um filete fixo do
    // medidor (#34343b, claro o bastante para o tema nao o tocar, 0,231 > 0,20): sai sem o brilho.
    // Rodada 2 (T022, item 2): `--sfl` do v3 e #34343b no Grafite e #26262a no Preto puro (CSS :44). No
    // Preto puro gfx_tema_cor rebaixa o cinza escuro (temaV), entao o fio entrega a PRE-IMAGEM de
    // #26262a (38,38,42): v' = 0,051 + v x 0,149 / 0,20 = (0,1620; 0,1620; 0,1737). Grafite fica
    // como estava (0,231 > 0,20: o tema nao toca).
    { float osd = gfx_osd_mult;
      gfx_osd_mult = 1.0f;
      if (gfx_tema_preto) gfx_cor((GfxRect){ fx, fy, fw, fh }, 0.0f, 0.1620f, 0.1620f, 0.1737f, a);
      else gfx_cor((GfxRect){ fx, fy, fw, fh }, 0.0f, 0.204f, 0.204f, 0.231f, a);
      gfx_osd_mult = osd; } }
  x += DSV3_FIO_W + DSV3_GAP;
  // .dot: 10x10 redondo, #6fdc9b (ambar #f5b942 abaixo de 45 fps)
  // Rodada 2 (T022, item 1): no player o brilho da interface (gfx_osd_mult) escurecia o ponto a 75%
  // ((83,164,116) em vez de (111,220,155)); como o fio, sai sem o brilho.
  { float osd = gfx_osd_mult;
    gfx_osd_mult = 1.0f;
    if (lento()) gfx_cor((GfxRect){ x, yc - DSV3_PONTO * 0.5f, DSV3_PONTO, DSV3_PONTO }, 0.5f, 0.961f, 0.725f, 0.259f, a);
    else gfx_cor((GfxRect){ x, yc - DSV3_PONTO * 0.5f, DSV3_PONTO, DSV3_PONTO }, 0.5f, 0.435f, 0.863f, 0.608f, a);
    gfx_osd_mult = osd; }
  x += DSV3_PONTO + DSV3_GAP;
  txt_desenhar_alpha(L.fps, x, yc - (float)L.fps.h * 0.5f, a);
  x += (float)L.fps.w;
  if (forma == DS_MINIMO) {
    x += DSV3_GAP;
    txt_desenhar_alpha(L.pior, x, yc - (float)L.pior.h * 0.5f, a);
  }
}
#else
void desempenho_linha(int forma, float x, float yc, float a) {
  Linha L;
  if (forma <= DS_DESLIGADO || !temAmostra || a < 0.01f) return;
  montar(forma, &L);
  x += DS_VAO;
  // O fio entre a hora e o medidor: o mesmo do cartao ao lado do relogio.
  gfx_cor((GfxRect){ x, yc - 13.0f, 1.5f, 26.0f }, 0.0f, 1.0f, 1.0f, 1.0f, 0.22f * a);
  x += 1.5f + DS_VAO;
  if (lento()) gfx_cor((GfxRect){ x, yc - DS_PONTO * 0.5f, DS_PONTO, DS_PONTO }, 0.5f, DS_AMBAR, a);
  else gfx_cor((GfxRect){ x, yc - DS_PONTO * 0.5f, DS_PONTO, DS_PONTO }, 0.5f, DS_VERDE, a);
  x += DS_PONTO + 10.0f;
  txt_desenhar_alpha(L.fps, x, yc - (float)L.fps.h * 0.5f, a);
  x += (float)L.fps.w;
  if (forma == DS_MINIMO) {
    x += 16.0f;
    txt_desenhar_alpha(L.pior, x, yc - (float)L.pior.h * 0.5f, a * 0.7f);
    x += (float)L.pior.w + 14.0f;
    txt_desenhar_alpha(L.ram, x, yc - (float)L.ram.h * 0.5f, a * 0.7f);
  }
}
#endif

// --- Menor: a segunda linha --------------------------------------------------------
#ifdef NV_ANDROID
// T020 (D13, redesign-v3 :260): ilha de largura FIXA (w 470; 380 com o relogio desligado) e 100 de
// altura. A 2a linha e `.L` em top:56, left/right:0 (sem padding), centrada, `font:500 19px Montserrat`
// inline (zera o line-height para `normal`: Montserrat Medium 19 = 23 px medidos no Chromium com o
// Montserrat-Medium.ttf do app, ascent 18 + descent 5), #a9a9b1, "pior 21 ms · 0 janks · 152 MB"
// (sem texturas, sem "livre"). O corpo (abaixo da linha de 56) fica com 100 - 56 = 44, e o centro da
// linha em 23 / 2 = 11,5 do topo dele.
#define MN_W_REL  470.0f
#define MN_W_SEMREL 380.0f
#define MN_H   44.0f
#define MN_YC  11.5f
static TxtLinha linhaMenor(void) {
  char p[16], s[256], q[48];
  num(p, sizeof p, uPior, 0);
  snprintf(q, sizeof q, i18n("pior %s ms"), p);
  snprintf(s, sizeof s, "%s · %d %s · %.0f MB", q, uJanks, i18n("janks"), uRss);
  return txt_linha(TXT_RM_19M, s, 169, 169, 177, 255);
}
#else
#define MN_PAD 24.0f
#define MN_H   38.0f
static TxtLinha linhaMenor(void) {
  char p[16], s[256], q[48], t[48], m[96];
  num(p, sizeof p, uPior, 0);
  snprintf(q, sizeof q, i18n("pior %s ms"), p);
  snprintf(t, sizeof t, i18n("%d texturas"), uTela);
  memoria(m, sizeof m);
  snprintf(s, sizeof s, "%s · %d %s · %s · %s", q, uJanks, i18n("janks"), m, t);
  return dsT(TXT_MONO16, s);
}
#endif

// --- Grande: o painel ---------------------------------------------------------------
#ifdef NV_ANDROID
// T022 (D13, redesign-v3 :261 e CSS :60-70): a ilha Grande mede 540 x 320 (escala 1,0). A linha de
// cima (0..56) e a do Minimo sem a meta (desempenho_linha); o corpo comeca em 56 (ilha.c e plrilha.c
// passam r.y = topo da ilha + 56) e leva, em coordenadas do prototipo (topo da ilha = 0):
//   grafico  left 22, top 64, 496 x 118, raio 10, fundo --sf2, padding 10, 36 barras de gap 4
//            (largura (476 - 35 x 4) / 36), raio 2, alinhadas embaixo; #4a4a52, ambar #f5b942;
//   estatisticas left 22, top 198, grade 1fr 1fr, gap 8 (linhas) x 24 (colunas), Montserrat 500 19
//            #a9a9b1 (rotulo) e `<b>` Montserrat 700 19 #fff (valor), separados por um espaco.
// A linha de 19 px de line-height `normal` mede 23 (Montserrat: ascent 18 + descent 5 no Chromium,
// o mesmo da 2a linha do Menor); o centro da linha fica em 11,5 do topo dela.
#define GR_W     540.0f
#define GR_CAB   56.0f
#define GR_H     (320.0f - GR_CAB)
#define GR_PAD   22.0f
#define GR_GX_TOP 64.0f
#define GR_GX_H  118.0f
#define GR_GX_PAD 10.0f
#define GR_GX_GAP 4.0f
#define GR_ST_TOP 198.0f
#define GR_ST_LH  23.0f
#define GR_ST_GAP_L 8.0f
#define GR_ST_GAP_C 24.0f
#define GR_ESPACO 5.0f      // o avanco do espaco da Montserrat 500 19 (5 px inteiros no Chromium)
// Escala vertical das barras (escolha do implementador, T022): a barra cheia e 3 x o limiar de
// "lento" (3 x 22,2 = 66,7 ms, 15 fps); o limiar fica a 1/3 da altura. Piso de 4 px (barra com
// raio 2 inteiro).
#define GR_MS_LENTO (1000.0f / 45.0f)
#define GR_MS_CHEIA (3.0f * GR_MS_LENTO)
#define GR_BARRA_MIN 4.0f

// Cor de SUPERFICIE do prototipo (--sf2) e de barra: gfx_cor passa a cor pelo brilho do player
// (gfx_osd_mult) e, no Preto puro, por gfx_tema_cor (que rebaixa o cinza escuro). Como o fio da
// linha de cima, o painel sai sem o brilho; e no Preto puro entrega a PRE-IMAGEM de gfx_tema_cor
// (temaV: v' = (v - 0,051) x 0,20 / 0,149) do --sf2 do Preto puro (#0b0b0c), para o pixel final
// ser exatamente o do prototipo.
static void gCor(GfxRect r, float raio, float cr, float cg, float cb, float a) {
  float osd = gfx_osd_mult;
  gfx_osd_mult = 1.0f;
  gfx_cor(r, raio, cr, cg, cb, a);
  gfx_osd_mult = osd;
}
static float snapU(float v) { return floorf(v + 0.5f); }

// Uma estatistica: rotulo (TXT_RL_19, Montserrat 500 19, #a9a9b1), espaco, valor (TXT_RB_19, 700 19, #fff).
static void statG(const char *k, const char *v, float x, float y, float a) {
  TxtLinha lk = txt_linha(TXT_RL_19, k, 169, 169, 177, 255), lv = txt_linha(TXT_RB_19, v, 255, 255, 255, 255);
  // Rodada 2 (T022, item 3): centrar a textura (yc - h/2) punha a linha de base 1 unidade abaixo da do
  // Chromium (textura de 24 unidades, linha de base em 19,5 a 2/3 ou 19 a 1,0; no CSS a base fica a 18 do
  // topo da linha de 23). A 1280 isso e +0,67 px em todas as linhas e, com o encaixe do texto no pixel,
  // dava +0,3 / +0,7 / +1,0 px nas linhas 1 / 2 / 3 (medido na TCL: +0,4 / +0,9 / +1,6 a 1920). Com a base
  // a 18 do topo o erro cai a +0,3 / -0,3 / 0,0 px (so o arredondamento do encaixe).
  float yt = y + GR_ST_LH * 0.5f - (float)lk.h * 0.5f + (gfx_px_por_unidade() * gfx_escala() < 0.99f ? -1.0f : -0.5f);
  txt_desenhar_alpha(lk, x, yt, a);
  txt_desenhar_alpha(lv, x + (float)lk.w + GR_ESPACO, yt, a);
}

static void painel(GfxRect r, float a) {
  float top = r.y - GR_CAB, gx = r.x + GR_PAD, gw = r.w - 2.0f * GR_PAD, gy = top + GR_GX_TOP;
  float ix = gx + GR_GX_PAD, iw = gw - 2.0f * GR_GX_PAD, ih = GR_GX_H - 2.0f * GR_GX_PAD;
  float bw = (iw - (float)(DS_N - 1) * GR_GX_GAP) / (float)DS_N, base = gy + GR_GX_H - GR_GX_PAD;
  float cw = (gw - GR_ST_GAP_C) * 0.5f, sy = top + GR_ST_TOP, c2 = gx + cw + GR_ST_GAP_C, l2 = sy + GR_ST_LH + GR_ST_GAP_L;
  float l3 = l2 + GR_ST_LH + GR_ST_GAP_L;
  int i, itens, pend, quentes;
  long bytes, bytesQ;
  char n1[32], n2[32], v[48];
  // --sf2: Grafite #1f1f24; Preto puro #0b0b0c (pre-imagem do tema, ver gCor).
  if (gfx_tema_preto) gCor((GfxRect){ gx, gy, gw, GR_GX_H }, 10.0f / GR_GX_H, 0.08314f, 0.08314f, 0.08606f, a);
  else gCor((GfxRect){ gx, gy, gw, GR_GX_H }, 10.0f / GR_GX_H, 0.122f, 0.122f, 0.141f, a);
  // Barras: uma por amostra (o pior quadro de cada 3 s), a mais nova a direita; bordas na grade de
  // 1 unidade, como o Chromium pinta a 1920.
  for (i = 0; i < nSerie; i++) {
    int slot = DS_N - nSerie + i;
    float ms = piorSerie[i], hh = ih * (ms / GR_MS_CHEIA), x0 = ix + (float)slot * (bw + GR_GX_GAP), x1 = x0 + bw, y0;
    if (hh > ih) hh = ih;
    if (hh < GR_BARRA_MIN) hh = GR_BARRA_MIN;
    y0 = snapU(base - hh); x0 = snapU(x0); x1 = snapU(x1);
    { float rw = x1 - x0, rh = base - y0, rd = 2.0f / rh;   // gfx_cor: o raio e fracao da ALTURA (m = raio * r.h)
      if (rd > 0.5f) rd = 0.5f;
      if (ms > GR_MS_LENTO) gCor((GfxRect){ x0, y0, rw, rh }, rd, 0.961f, 0.725f, 0.259f, a);   // #f5b942
      else gCor((GfxRect){ x0, y0, rw, rh }, rd, 0.290f, 0.290f, 0.322f, a); }                   // #4a4a52
  }
  tex_estatisticas(&itens, &pend, &bytes, &quentes, &bytesQ);
  num(n1, sizeof n1, uPior, 0); snprintf(v, sizeof v, "%s ms", n1);
  statG(i18n("Pior quadro"), v, gx, sy, a);
  snprintf(v, sizeof v, "%d", uJanks);
  statG(i18n("Janks"), v, c2, sy, a);
  snprintf(v, sizeof v, "%.0f MB", uRss);
  statG(i18n("Memória"), v, gx, l2, a);
  num(n2, sizeof n2, uTelaMb, 1); snprintf(v, sizeof v, "%s MB", n2);
  statG(i18n("Texturas"), v, c2, l2, a);
  snprintf(v, sizeof v, "%ld MB", bytes >> 20);
  statG(i18n("Cache"), v, gx, l3, a);
  snprintf(v, sizeof v, "%d", uFila);
  statG(i18n("Fila"), v, c2, l3, a);
}
#else
#define GR_W   520.0f
#define GR_PAD 28.0f
#define GR_STAT (1 + 11 + 20.6f + 11)
// F07: one more stat line ("Cache de seek") where the player has the cache.
#define GR_H   (18 + 22 + 14 + 96 + 30 + (4 + (cacheboost_suportado() ? 1 : 0)) * GR_STAT + 12 + 29 + 8 + 24)
static float stat(const char *k, const char *v, float x, float y, float w, float a) {
  TxtLinha lk = dsT(TXT_AJ_ESTADO, k), lv = dsT(TXT_AJ_ESTADO, v);
  gfx_cor((GfxRect){ x, y, w, 1 }, 0, 1, 1, 1, 0.07f * a);
  txt_desenhar_alpha(lk, x, y + 12, 0.45f * a);
  txt_desenhar_alpha(lv, x + w - lv.w, y + 12, 0.88f * a);
  return GR_STAT;
}

static void painel(GfxRect r, float a) {
  float x = r.x + GR_PAD, cw = r.w - 2 * GR_PAD, y = r.y;
  char v[64], p[32];
  int i, itens, pend, quentes;
  long bytes, bytesQ, teto = tex_orcamento_bytes();
  tex_estatisticas(&itens, &pend, &bytes, &quentes, &bytesQ);
  // Fio sob a linha da hora: o cabecalho da ilha crescida (plrilha faz igual).
  gfx_cor((GfxRect){ r.x, r.y, r.w, 1 }, 0, 1, 1, 1, 0.07f * a);
  y += 18;
  // "pior 21 ms · 0 janks" a esquerda, numeros em branco forte; "a cada 3 s"
  // na ponta. A linha de texto perde os espacos das pontas quando tem acento
  // ou "·": os espacos entram a mao.
  { char nb[16], b[16];
    TxtLinha l1, l2, l3, l4, l5, d;
    float xd = x, base = y + 18, esp = (float)(txt_largura(TXT_AJ_ESTADO, "a a") - txt_largura(TXT_AJ_ESTADO, "aa"));
    num(nb, sizeof nb, uPior, 0); snprintf(p, sizeof p, "%s ms", nb);
    snprintf(b, sizeof b, "%d", uJanks);
    l1 = dsT(TXT_AJ_ESTADO, i18n("pior")); l2 = dsT(TXT_LOG_18B, p); l3 = dsT(TXT_AJ_ESTADO, "·");
    l4 = dsT(TXT_LOG_18B, b); l5 = dsT(TXT_AJ_ESTADO, i18n("janks"));
    d = dsT(TXT_G18M, i18n("a cada 3 s"));
    txt_desenhar_alpha(l1, xd, base - l1.h * 0.78f, 0.6f * a); xd += l1.w + esp;
    txt_desenhar_alpha(l2, xd, base - l2.h * 0.78f, a);        xd += l2.w + esp;
    txt_desenhar_alpha(l3, xd, base - l3.h * 0.78f, 0.6f * a); xd += l3.w + esp;
    txt_desenhar_alpha(l4, xd, base - l4.h * 0.78f, a);        xd += l4.w + esp;
    txt_desenhar_alpha(l5, xd, base - l5.h * 0.78f, 0.6f * a);
    txt_desenhar_alpha(d, x + cw - d.w, base - d.h * 0.78f, 0.5f * a);
    y += 22 + 14; }
  // grafico do pior quadro: uma barra por amostra, ambar acima de 33 ms
  { float gx = x + 10, gy = y + 10, gw = cw - 20, gh = 74, pw = gw / DS_N, ly = gy + gh * (1 - 33.0f / 70.0f), dx;
    gfx_cor((GfxRect){ x, y, cw, 90 }, 12.0f / 90, 0, 0, 0, 0.18f * a);
    for (i = 0; i < nSerie; i++) {
      float vv = piorSerie[i] / 70.0f, hh, bx = gx + gw - (nSerie - i) * pw;
      if (vv > 1) vv = 1;
      hh = gh * vv; if (hh < 3) hh = 3;
      if (piorSerie[i] > 33) gfx_cor((GfxRect){ bx, gy + gh - hh, pw - 2, hh }, 0, DS_AMBAR, 0.6f * a);
      else gfx_cor((GfxRect){ bx, gy + gh - hh, pw - 2, hh }, 0, 0.953f, 0.949f, 0.937f, 0.18f * a);
    }
    for (dx = 0; dx < gw; dx += 10) gfx_cor((GfxRect){ gx + dx, ly, 4, 1 }, 0, 1, 1, 1, 0.22f * a);
    { TxtLinha l = dsT(TXT_AJ_MINI12, "33 ms"); txt_desenhar_alpha(l, gx + 4, ly - 6 - l.h, 0.45f * a); }
    y += 90 + 6; }
  { char ha[48];
    TxtLinha la, lb;
    int seg = nSerie * 3;
    if (seg < 60) snprintf(ha, sizeof ha, i18n("pior quadro · há %d s"), seg);
    else snprintf(ha, sizeof ha, i18n("pior quadro · há %d min"), (seg + 30) / 60);
    la = dsT(TXT_AJ_MINI14, ha); lb = dsT(TXT_AJ_MINI14, i18n("agora"));
    txt_desenhar_alpha(la, x, y, 0.4f * a); txt_desenhar_alpha(lb, x + cw - lb.w, y, 0.4f * a);
    y += 16 + 14; }
  memoria(v, sizeof v);
  y += stat(i18n("Memória do app"), v, x, y, cw, a);
  snprintf(v, sizeof v, "%d · %.0f MB", uTela, uTelaMb);
  y += stat(i18n("Texturas na tela"), v, x, y, cw, a);
  snprintf(v, sizeof v, "%d", uFila);
  y += stat(i18n("Fila de texturas"), v, x, y, cw, a);
  snprintf(v, sizeof v, i18n("%d · %d da tela"), uDesp, uDespTela);
  y += stat(i18n("Despejadas"), v, x, y, cw, a);
  // F07: what the player's seek cache holds now / its effective limit, or why
  // it is off. Reported by the backend every 2 s; free to read here.
  if (cacheboost_suportado()) {
    char c[48];
    cacheboost_cache_texto(c, sizeof c);
    y += stat(i18n("Cache de seek"), i18n(c), x, y, cw, a);
  }
  gfx_cor((GfxRect){ x, y, cw, 1 }, 0, 1, 1, 1, 0.07f * a);
  y += 12;
  { TxtLinha k = dsT(TXT_ILHA_GENERO, i18n("Cache de imagens")), l;
    float fr = teto > 0 ? (float)bytes / (float)teto : 0;
    snprintf(v, sizeof v, "%ld / %ld MB", bytes >> 20, teto >> 20);
    l = dsT(TXT_ILHA_GENERO, v);
    txt_desenhar_alpha(k, x, y, 0.45f * a);
    txt_desenhar_alpha(l, x + cw - l.w, y, 0.88f * a);
    y += 20 + 9;
    if (fr > 1) fr = 1;
    gfx_cor((GfxRect){ x, y, cw, 8 }, 0.5f, 1, 1, 1, 0.07f * a);
    if (fr > 0.005f) gfx_cor((GfxRect){ x, y, cw * fr, 8 }, 0.5f, DS_VERDE, 0.8f * a); }
}

#endif

void desempenho_corpo_tam(int forma, float *w, float *h) {
  float cw = 0.0f, ch = 0.0f;
#ifdef NV_ANDROID
  if (temAmostra && forma == DS_MENOR) { cw = ajustes_relogio_ligado() ? MN_W_REL : MN_W_SEMREL; ch = MN_H; }
#else
  if (temAmostra && forma == DS_MENOR) { TxtLinha l = linhaMenor(); cw = (float)l.w + 2 * MN_PAD; ch = MN_H; }
#endif
  else if (temAmostra && forma == DS_GRANDE) { cw = GR_W; ch = GR_H; }
  if (w) *w = cw;
  if (h) *h = ch;
}

void desempenho_corpo(int forma, GfxRect r, float a) {
  if (!temAmostra || a < 0.01f) return;
  if (forma == DS_MENOR) {
    TxtLinha l = linhaMenor();
    // A segunda linha fica sob a primeira, centrada na ilha, mais apagada.
#ifdef NV_ANDROID
    txt_desenhar_alpha(l, r.x + (r.w - (float)l.w) * 0.5f, r.y + MN_YC - (float)l.h * 0.5f, a);
#else
    txt_desenhar_alpha(l, r.x + (r.w - (float)l.w) * 0.5f, r.y + 12.0f - (float)l.h * 0.5f, 0.7f * a);
#endif
  } else if (forma == DS_GRANDE) painel(r, a);
}

#ifdef DESEMPENHO_TESTE
void desempenho_teste_serie(const float *pior, int n) { int i; nSerie = 0; for (i = 0; i < n && i < DS_N; i++) piorSerie[nSerie++] = pior[i]; }
#endif
