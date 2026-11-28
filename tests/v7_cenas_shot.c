// CAPTURA DAS CENAS DA CENTRAL K (v7.h): as dez cenas lado a lado, no
// tamanho de layout (760 x 380) reduzido a metade, com o destaque e o tom
// do ajustes.txt de NUVIO_DADOS. Nao entra na suite (*_shot): olho humano.
//   v7_cenas_shot saida.bmp [acento] [preto]
#include "v7.h"
#include "ajustes.h"
#include "gfx.h"
#include "text.h"
#include "tex_cache.h"
#include "gl_compat.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void salvar(const char *nome, int W, int H) {
  unsigned char *pix = malloc((size_t)W * H * 4);
  SDL_Surface *s;
  int y;
  glFinish();
  glReadPixels(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, pix);
  s = SDL_CreateRGBSurfaceWithFormat(0, W, H, 32, SDL_PIXELFORMAT_RGBA32);
  for (y = 0; y < H; y++) memcpy((char *)s->pixels + y * s->pitch, pix + (size_t)(H - 1 - y) * W * 4, (size_t)W * 4);
  SDL_SaveBMP(s, nome);
  SDL_FreeSurface(s); free(pix);
  printf("captura: %s\n", nome);
}

int main(int argc, char **argv) {
  const char *dir = getenv("NUVIO_DADOS");
  char arq[600];
  FILE *f;
  int i, W = argc > 4 ? atoi(argv[4]) : 1920, H = W * 1080 / 1920;
  static V7Cena c[V7C_N];
  SDL_Window *w;
  assert(dir);
  snprintf(arq, sizeof arq, "%s/ajustes.txt", dir);
  f = fopen(arq, "w");
  fprintf(f, "idioma 0\nselected_theme %s\n%s", argc > 2 ? argv[2] : "0", argc > 3 && atoi(argv[3]) ? "temaFundoLocal 1\n" : "");
  fclose(f);
  ajustes_dir(dir);
  SDL_Init(SDL_INIT_VIDEO);
  IMG_Init(IMG_INIT_PNG);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
  w = SDL_CreateWindow("v7", 0, 0, W, H, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
  SDL_GL_CreateContext(w);
  gfx_tamanho_alvo(W, H);
  assert(gfx_iniciar());
  txt_iniciar("deploy/app", 1);
  gfx_icones_dir("deploy/app/art");
  tex_iniciar(64);
  for (int q = 0; q < 3; q++) {
    tex_novo_quadro(); tex_bombear(8);
    for (i = 0; i < V7C_N; i++) v7_cena_preparar(&c[i], i, "aj_sparkles", 1234, 1.0f);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, W, H);
    glClearColor(0.2f, 0.2f, 0.2f, 1); glClear(GL_COLOR_BUFFER_BIT);
    for (i = 0; i < V7C_N; i++)
      v7_cena_desenhar(&c[i], (GfxRect){ (float)(i % 2) * 960.0f + 10, (float)(i / 2) * 200.0f + 10, 380, 190 }, 1.0f);
  }
  salvar(argc > 1 ? argv[1] : "/tmp/v7cenas.bmp", W, H);
  printf("pinturas=%u\n", v7_cena_pinturas());
  return 0;
}
