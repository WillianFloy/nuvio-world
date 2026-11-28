// CAPTURAS DA CENTRAL K (versao 7, central_k.inc), sem rede e sem TV: a
// pilula, o segurar do CH+, a cortina abrindo e a pilula virando cabecalho,
// a troca do destaque por fusao, ligar/desligar, mudar valor, a cor de
// destaque mudando, a edicao e o fechamento. Relogio em passos fixos de 16 ms.
//   v7_central_shot <prefixo> [relogio 0/1] [preto 0/1]
// Nao entra na suite (*_shot): olho humano.
#include "central.h"
#include "ajustes.h"
#include "gfx.h"
#include "text.h"
#include "tex_cache.h"
#include "anim.h"
#include "ilha.h"
#include "gl_compat.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static Uint32 relogio;
static const char *pref;
static int nCap;

static void salvar(const char *nome) {
  unsigned char *pix = malloc(1920 * 1080 * 4);
  SDL_Surface *s;
  char arq[700];
  int y;
  glFinish();
  glReadPixels(0, 0, 1920, 1080, GL_RGBA, GL_UNSIGNED_BYTE, pix);
  s = SDL_CreateRGBSurfaceWithFormat(0, 1920, 1080, 32, SDL_PIXELFORMAT_RGBA32);
  for (y = 0; y < 1080; y++) memcpy((char *)s->pixels + y * s->pitch, pix + (1079 - y) * 1920 * 4, 1920 * 4);
  snprintf(arq, sizeof arq, "%s-%02d-%s.bmp", pref, ++nCap, nome);
  SDL_SaveBMP(s, arq);
  SDL_FreeSurface(s); free(pix);
  printf("captura: %s\n", arq);
}

static void tecla(SDL_Keycode k, int sobe) {
  SDL_Event e;
  memset(&e, 0, sizeof e);
  e.type = sobe ? SDL_KEYUP : SDL_KEYDOWN;
  e.key.keysym.sym = k;
  e.key.timestamp = relogio;
  if (k == SDLK_PAGEUP) { central_tecla(&e, 1); return; }
  if (!sobe) central_evento(&e);
}

static void quadros(int n) {
  int i;
  for (i = 0; i < n; i++) {
    float recuo = 0, veu = 0;
    if (!relogio) relogio = SDL_GetTicks();
    relogio += 16u;
    while ((Sint32)(SDL_GetTicks() - relogio) < 0) SDL_Delay(1);
    SDL_PumpEvents();
    txt_novo_quadro(); tex_novo_quadro(); tex_bombear(6);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, 1920, 1080);
    glClearColor(0.025f, 0.025f, 0.03f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    central_tecla_quadro(relogio, NULL);
    central_atualizar(0.016f, relogio);
    central_gaveta_home(&recuo, &veu, NULL);
    gfx_deslocar_base(-30.0f * recuo);
    ajustes_ui_fundo();
    gfx_deslocar_base(0.0f);
    central_gaveta_desenhar(relogio);
    ilha_coberta(central_gaveta_cobre_ilha());
    ilha_relogio_visivel(ajustes_relogio_ligado());
    ilha_posicionar(1);
    ilha_desenhar(relogio);
  }
}
static void cap(const char *nome, int n) { quadros(n); salvar(nome); }
// O controle manda KEYDOWNs repetidos enquanto a tecla esta segurada.
static void segurando(int n) { int i; for (i = 0; i < n; i++) { if (i % 3 == 0) tecla(SDLK_PAGEUP, 0); quadros(1); } }

int main(int argc, char **argv) {
  const char *dir = getenv("NUVIO_DADOS");
  char arq[600];
  FILE *f;
  SDL_Window *w;
  int rel = argc > 2 ? atoi(argv[2]) : 1, preto = argc > 3 ? atoi(argv[3]) : 0;
  pref = argc > 1 ? argv[1] : "/tmp/v7c";
  assert(dir);
  snprintf(arq, sizeof arq, "%s/ajustes.txt", dir);
  f = fopen(arq, "w");
  fprintf(f, "idioma 0\nselected_theme 0\nrelogioTelaLocal %d\ntemaFundoLocal %d\n", !rel, preto);
  fclose(f);
  ajustes_dir(dir);
  SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER);
  IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
  w = SDL_CreateWindow("v7 central", 0, 0, 1920, 1080, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
  SDL_GL_CreateContext(w);
  gfx_tamanho_alvo(1920, 1080);
  assert(gfx_iniciar());
  assert(txt_iniciar("deploy/app", 1));
  ajustes_recursos("deploy/app/art");
  gfx_icones_dir("deploy/app/art");
  ajustes_ui_arte(21);
  tex_iniciar(64);
  central_teste_lista("brilhoPlayerLocal\nanimacoes\nvidroLocal\ntrailerAuto\nqualidade\n"
                      "legendaSyncAudioLocal\nrelogioTelaLocal\ncorDestaque\n");
  if (argc > 4) {   // a cor de destaque pelo nome ("Azul", "Âmbar"...)
    int i;
    for (i = 0; i < ajustes_rapido_cor_n(); i++)
      if (!strcmp(ajustes_rapido_cor_nome(i), argv[4])) { ajustes_rapido_cor_definir(i); break; }
  }
  quadros(40);
  cap("repouso", 20);
  segurando(19); salvar("segurando-300ms");
  segurando(12); salvar("segurando-500ms");
  segurando(10);                     // passa dos 650 ms: abre
  cap("abrindo-100ms", 4);
  cap("abrindo-250ms", 9);
  cap("abrindo-440ms", 12);
  tecla(SDLK_PAGEUP, 1);
  cap("aberta", 60);
  tecla(SDLK_RIGHT, 0);
  cap("fusao-100ms", 6);
  cap("movimento", 40);
  tecla(SDLK_RIGHT, 0);
  cap("vidro", 40);
  tecla(SDLK_RETURN, 0);
  cap("vidro-ligado", 30);
  tecla(SDLK_DOWN, 0);
  cap("sincronia", 40);
  tecla(SDLK_RETURN, 0);
  cap("sincronia-valor", 30);
  tecla(SDLK_LEFT, 0);
  cap("qualidade", 40);
  tecla(SDLK_DOWN, 0);
  cap("cor", 40);
  tecla(SDLK_RETURN, 0);
  cap("cor-proxima", 40);
  tecla(SDLK_RIGHT, 0);
  cap("editar", 40);
  tecla(SDLK_RETURN, 0);
  cap("edicao", 40);
  tecla(SDLK_ESCAPE, 0);
  cap("de-volta", 30);
  tecla(SDLK_UP, 0); tecla(SDLK_UP, 0); tecla(SDLK_LEFT, 0); tecla(SDLK_LEFT, 0);
  cap("hora", 40);
  tecla(SDLK_ESCAPE, 0);
  cap("fechando-120ms", 7);
  cap("fechando-300ms", 12);
  cap("fechada", 50);
  ajustes_rapido_cor_definir(0);
  puts("PASS");
  return 0;
}
