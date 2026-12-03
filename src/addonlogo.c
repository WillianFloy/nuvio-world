// Ver addonlogo.h.
#include "addonlogo.h"
#include "addons.h"
#include "ajustes.h"
#include "tex_cache.h"
#include "text.h"
#include <SDL2/SDL.h>
#include <string.h>

// A fusao: quando cada logo ficou pronto pela primeira vez (poucos addons).
#define AL_N 24
static struct { char url[160]; Uint32 pronto; } chegou[AL_N];
static int nChegou;

static float fusao(const char *url) {
  int i;
  Uint32 t = SDL_GetTicks();
  for (i = 0; i < nChegou; i++)
    if (!strncmp(chegou[i].url, url, sizeof chegou[i].url - 1)) {
      float f = (float)(t - chegou[i].pronto) / 350.0f;
      return f > 1.0f ? 1.0f : f;
    }
  i = nChegou < AL_N ? nChegou++ : (int)(t % AL_N);
  snprintf(chegou[i].url, sizeof chegou[i].url, "%s", url);
  chegou[i].pronto = t;
  return 0.0f;
}

// A inicial: a primeira letra (UTF-8 inteiro) em caixa alta quando ASCII.
static void inicial(const char *nome, char *o) {
  const unsigned char *s = (const unsigned char *)(nome ? nome : "");
  int n = 1;
  while (*s && !((*s >= '0' && *s <= '9') || (*s >= 'A' && *s <= 'Z') || (*s >= 'a' && *s <= 'z') || *s >= 0xC0)) s++;
  if (*s >= 0xF0) n = 4; else if (*s >= 0xE0) n = 3; else if (*s >= 0xC0) n = 2;
  if (!*s) { o[0] = '?'; o[1] = 0; return; }
  memcpy(o, s, (size_t)n); o[n] = 0;
  if (o[0] >= 'a' && o[0] <= 'z') o[0] = (char)(o[0] - 32);
}

float addonlogo_desenhar(float x, float y, float d, const char *nome, float a) {
  const char *logo;
  GLuint t = 0;
  float f = 0.0f, raio = (d * 0.3f) / d;
  if (!ajustes_addon_logos()) return 0.0f;
  if (x < -9000.0f || a < 0.01f) return d;
  logo = addons_logo_por_nome(nome);
  if (logo && logo[0] && !tex_falhou(logo)) {
    t = tex_obter_larg(logo, d);
    if (t) f = fusao(logo);
  }
  gfx_cor((GfxRect){ x, y, d, d }, raio, 0.165f, 0.165f, 0.188f, a);   // o quadrado neutro (#2a2a30)
  if (f < 1.0f) {
    char ini[8];
    TxtEstilo e = d >= 40.0f ? TXT_G20B : TXT_G16B;
    TxtLinha l;
    inicial(nome, ini);
    l = txt_linha(e, ini, 236, 236, 239, 255);
    txt_desenhar_alpha(l, x + (d - (float)l.w) * 0.5f, y + (d - (float)l.h) * 0.5f, a * (1.0f - f));
  }
  if (t && f > 0.0f) {
    float pad = d * 0.12f;
    gfx_tex_aspect_atual = tex_aspecto(logo);
    gfx_rect((GfxRect){ x + pad, y + pad, d - pad * 2.0f, d - pad * 2.0f }, t, GFX_CARD, 0, 0, 0, raio * 0.6f, 0, 0, 0, a * f);
    gfx_tex_aspect_atual = 0;
  }
  return d;
}
