// Ver plrguia.h.
#include "plrguia.h"
#include "plrilha.h"
#include "parental.h"
#include "anim.h"
#include "idioma.h"
#include "text.h"
#include "gfx.h"
#include "layout.h"
#define NV_ESCALA_TELA   // desenha na tela virtual (escala.h)
#include "escala.h"
#include <stdio.h>
#include <string.h>

#include "v7.h"
#include <math.h>

// WORLD 03/12/2026 (Grupo 4, refeito e aprovado em 29/11 19:25): o guia deixa
// de ser um cartao na ilha. No comeco do filme ou do episodio, o canto
// superior esquerdo ganha um veu discreto na cor da classificacao (sem fundo
// solido), um fio vertical de 4 px, o selo de 76 px com a faixa etaria e, ao
// lado, "CLASSIFICACAO INDICATIVA", a frase e os temas em linha. Entra em
// ~1,6 s (fio -> selo -> texto -> temas), fica e sai suave na ordem inversa,
// dentro da janela de PG_SEG_TOTAL (6 s) do player. Cores do padrao
// brasileiro: L verde, 10 azul, 12 amarelo (texto escuro), 14 laranja, 16
// vermelho, 18 preto com contorno; outra classificacao, selo neutro.
#define PG_TOTAL 6.0f

static float fr(float t, float a, float d) { float f = (t - a) / d; return f < 0.0f ? 0.0f : f > 1.0f ? 1.0f : f; }
static float ease(float t) { return v7_bezier(0.4f, 0.0f, 0.2f, 1.0f, t); }

typedef struct { const char *cod; float r, g, b; int escuro; int contorno; int idade; } Faixa;
static const Faixa FAIXAS[] = {
  { "L",  0x0B / 255.0f, 0xA1 / 255.0f, 0x4B / 255.0f, 0, 0, 0 },
  { "10", 0x0A / 255.0f, 0x8F / 255.0f, 0xD1 / 255.0f, 0, 0, 10 },
  { "12", 0xF2 / 255.0f, 0xC2 / 255.0f, 0x00 / 255.0f, 1, 0, 12 },
  { "14", 0xEE / 255.0f, 0x7A / 255.0f, 0x1F / 255.0f, 0, 0, 14 },
  { "16", 0xD9 / 255.0f, 0x16 / 255.0f, 0x1C / 255.0f, 0, 0, 16 },
  { "18", 0x11 / 255.0f, 0x11 / 255.0f, 0x11 / 255.0f, 0, 1, 18 },
};
static const Faixa *faixaDe(const char *c) {
  size_t i;
  if (!c || !c[0]) return NULL;
  if (!strcmp(c, "Livre") || !strcmp(c, "AL")) c = "L";
  for (i = 0; i < sizeof FAIXAS / sizeof *FAIXAS; i++)
    if (!strcmp(c, FAIXAS[i].cod)) return &FAIXAS[i];
  return NULL;
}

void plrguia_pedir(float tg, float osd, const char *classificacao) {
  const Faixa *fx = faixaDe(classificacao);
  static const Faixa neutra = { "", 0.30f, 0.30f, 0.33f, 0, 0, -1 };
  char frase[96], temas[256];
  int np = parental_n(), i, temSelo = classificacao && classificacao[0];
  float sai = fr(tg, PG_TOTAL - 1.0f, 0.8f), kv, kf, kb, kx, kt, x0 = 72.0f, y0 = 76.0f, tx;
  (void)osd;
  if (np < 1 && !temSelo) return;
  if (!fx) fx = &neutra;
  // As fracoes da coreografia (o prototipo: fio 0, selo 0,3, texto 0,45,
  // temas 0,7 s; a saida na ordem inversa a partir de 1 s do fim).
  kv = ease(fr(tg, 0.0f, 0.6f)) * (1.0f - ease(sai));
  kf = ease(fr(tg, 0.0f, 0.4f)) * (1.0f - ease(fr(tg, PG_TOTAL - 0.5f, 0.4f)));
  kb = ease(fr(tg, 0.3f, 0.42f)) * (1.0f - ease(fr(tg, PG_TOTAL - 0.7f, 0.4f)));
  kx = ease(fr(tg, 0.45f, 0.42f)) * (1.0f - ease(fr(tg, PG_TOTAL - 0.8f, 0.4f)));
  kt = ease(fr(tg, 0.70f, 0.36f)) * (1.0f - ease(fr(tg, PG_TOTAL - 1.0f, 0.3f)));
  if (anim_politica_reduzida) { float k = tg < PG_TOTAL - 0.2f ? 1.0f : 0.0f; kv = kf = kb = kx = kt = k; }
  if (kv <= 0.0f && kf <= 0.0f) return;
  ESCALA_INI();
  // O veu do canto: a cor da classificacao e um escuro para o texto ler.
  gfx_rect((GfxRect){ -620.0f, -520.0f, 1700.0f, 1100.0f }, 0, GFX_SOMBRA, 1.0f, 0, 0, 0.5f, 0, 0, 0, 0.55f * kv);
  gfx_rect((GfxRect){ -560.0f, -480.0f, 1500.0f, 960.0f }, 0, GFX_SOMBRA, 1.0f, 0, 0, 0.5f, fx->r, fx->g, fx->b, 0.30f * kv);
  // O fio vertical de 4 px, crescendo de cima.
  if (kf > 0.0f)
    gfx_cor((GfxRect){ x0, y0, 4.0f, 76.0f * kf }, 2.0f / (76.0f * kf > 4.0f ? 76.0f * kf : 4.0f), fx == &neutra ? 0.75f : fx->r, fx == &neutra ? 0.75f : fx->g,
            fx == &neutra ? 0.78f : fx->b, 1.0f);
  tx = x0 + 28.0f;
  // O selo de 76 px com a faixa (escala 0,9 -> 1).
  if (temSelo && kb > 0.0f) {
    float s = 0.9f + 0.1f * kb, w = 76.0f * s, bx = tx + (76.0f - w) * 0.5f, by = y0 + (76.0f - w) * 0.5f;
    int tc = fx->escuro ? 17 : 255;
    TxtLinha tl = txt_linha(strlen(classificacao) > 2 ? TXT_R8_26X : TXT_RM_40X, fx == &neutra ? classificacao : fx->cod, tc, tc, tc, 255);
    gfx_rect((GfxRect){ bx - 10.0f, by + 4.0f, w + 20.0f, w + 20.0f }, 0, GFX_SOMBRA, 1.0f, 0, 0, 0.5f, 0, 0, 0, 0.45f * kb);
    gfx_cor((GfxRect){ bx, by, w, w }, 12.0f / w, fx->r, fx->g, fx->b, kb);
    if (fx->contorno) gfx_anel((GfxRect){ bx, by, w, w }, 12.0f / w, 2.0f, 1, 1, 1, 0.7f * kb);
    txt_desenhar_alpha(tl, bx + (w - (float)tl.w) * 0.5f, by + (w - (float)tl.h) * 0.5f, kb);
    tx += 76.0f + 24.0f;
  }
  // O texto: o rotulo em caixa alta, a frase e os temas em linha.
  if (fx->idade == 0) snprintf(frase, sizeof frase, "%s", i18n("Livre para todos os públicos"));
  else if (fx->idade > 0) snprintf(frase, sizeof frase, i18n("Não recomendado para menores de %d anos"), fx->idade);
  else snprintf(frase, sizeof frase, "%s", i18n("Guia parental"));
  temas[0] = 0;
  for (i = 0; i < np && i < 4; i++) {
    const char *r = parental_rotulo(i);
    if (!r || !r[0]) continue;
    if (temas[0]) strncat(temas, " \xc2\xb7 ", sizeof temas - strlen(temas) - 1);
    strncat(temas, r, sizeof temas - strlen(temas) - 1);
  }
  if (kx > 0.0f) {
    float dx = (1.0f - kx) * -14.0f, y = y0 - 2.0f;
    TxtLinha fl = txt_linha(TXT_R8_32S, frase, 255, 255, 255, 255);
    gfx_rect((GfxRect){ tx - 24.0f + dx, y - 10.0f, (float)fl.w + 48.0f, 120.0f }, 0, GFX_SOMBRA, 1.0f, 0, 0, 0.5f, 0, 0, 0, 0.30f * kx);
    txt_tracking(TXT_R8_16S, i18n("CLASSIFICAÇÃO INDICATIVA"), 255, 255, 255, tx + dx, y, 0.72f * kx, 2.5f);
    txt_desenhar_alpha(fl, tx + dx, y + 24.0f, kx);
    if (temas[0] && kt > 0.0f) {
      TxtLinha tm = txt_linha_corta(TXT_R8_21M, temas, 255, 255, 255, 255, 1100.0f);
      txt_desenhar_alpha(tm, tx + dx, y + 24.0f + (float)fl.h + 10.0f, 0.86f * kt);
    }
  }
  ESCALA_FIM();
}
