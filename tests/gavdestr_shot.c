// CAPTURA DA GAVETA DESTRUTIVA (World 03/12, Grupo 5 · 2). Era: CAPTURA DA ILHA DO RELOGIO (ilha.h) sobre uma arte de destaque: relogio em
// repouso, a pilula no meio da mola, o toast da central ja aberto, um erro,
// uma atividade com barra e a ilha ancorada a direita (layout Dinamica).
//
// NAO ENTRA NA SUITE (*_shot.sh): precisa de janela GL e de olho humano. Inclui
// avisos.c como avisos_toast_shot, para acionar o toast de verdade.
#include "avisos.h"
#include "nvtmp.h"
#include "ilha.h"
#include "ajustes.h"
#include "gfx.h"
#include "text.h"
#include "tex_cache.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "gavdestr.h"

static SDL_Window *win;
static const char *base;

static void captura(const char *nome) {
  unsigned char *pix = malloc(1920 * 1080 * 4);
  SDL_Surface *s;
  char cam[700];
  int y;
  assert(pix);
  glReadPixels(0, 0, 1920, 1080, GL_RGBA, GL_UNSIGNED_BYTE, pix);
  s = SDL_CreateRGBSurfaceWithFormat(0, 1920, 1080, 32, SDL_PIXELFORMAT_RGBA32);
  assert(s);
  for (y = 0; y < 1080; y++)
    memcpy((char *)s->pixels + y * s->pitch, pix + (1079 - y) * 1920 * 4, 1920 * 4);
  snprintf(cam, sizeof cam, "%s-%s.bmp", base, nome);
  assert(SDL_SaveBMP(s, cam) == 0);
  SDL_FreeSurface(s);
  free(pix);
  printf("captura: %s\n", cam);
}

// Roda `n` quadros; captura o ultimo se `nome`.
static void quadros(int n, const char *nome, int direita) {
  int i;
  for (i = 0; i < n; i++) {
    Uint32 agora = SDL_GetTicks();
    GLuint fundo;
    tex_novo_quadro();
    tex_bombear(3);
    glClearColor(0.05f, 0.05f, 0.055f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    fundo = tex_obter("deploy/app/art/00.jpg");
    if (fundo) gfx_rect((GfxRect){ 0, 0, 1920, 1080 }, fundo, GFX_SNAP, 0, 0, 0, 0, 1, 1, 1, 1);
    gavdestr_desenhar(agora);
    (void)direita;
    if (i == n - 1 && nome) captura(nome);
    SDL_GL_SwapWindow(win);
    SDL_Delay(16);
  }
}

static void tecla(SDL_Keycode k, int tipo, int rep) {
  SDL_Event e; memset(&e, 0, sizeof e); e.type = tipo; e.key.keysym.sym = k; e.key.repeat = rep; gavdestr_evento(&e);
}
static int confirmou;
static void conf(void *u) { (void)u; confirmou++; }
int main(int argc, char **argv) {
  const char *dir = getenv("NUVIO_DADOS");
  char ajustes[700];
  SDL_GLContext gl;
  FILE *f;
  GavDestr g;
  base = argc > 1 ? argv[1] : nvt("/nuvio-gavdestr");
  assert(dir && *dir);
  snprintf(ajustes, sizeof ajustes, "%s/ajustes.txt", dir);
  f = fopen(ajustes, "w"); assert(f); fprintf(f, "idioma 0\n"); fclose(f);
  ajustes_dir(dir);
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
  IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
  win = SDL_CreateWindow("Nuvio: gaveta destrutiva", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 1920, 1080, SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN);
  assert(win); gl = SDL_GL_CreateContext(win); assert(gl);
  glViewport(0, 0, 1920, 1080); gfx_tamanho_alvo(1920, 1080);
  assert(gfx_iniciar()); assert(txt_iniciar("deploy/app", 1)); tex_iniciar(64);
  gfx_icones_dir("deploy/app/art");
  memset(&g, 0, sizeof g);
  g.cab = "Conta Nuvio"; g.titulo = "Sair da conta nesta TV?";
  g.fica = "Addons, Salvos e progresso continuam na conta"; g.some = "Esta TV volta para a tela de entrada";
  g.acao = "Segure OK para sair"; g.feito = "Saindo"; g.confirmar = conf;
  gavdestr_abrir(&g);
  quadros(14, "1-entrando", 0);
  quadros(30, "2-foco-cancelar", 0);
  /* OK curto na acao: nao confirma (soltou antes) */
  tecla(SDLK_DOWN, SDL_KEYDOWN, 0);
  tecla(SDLK_RETURN, SDL_KEYDOWN, 0); quadros(10, NULL, 0); tecla(SDLK_RETURN, SDL_KEYUP, 0);
  quadros(90, "3-soltou-antes", 0);
  assert(confirmou == 0);
  /* OK curto sem KEYUP: a falta de repeticao desiste */
  tecla(SDLK_RETURN, SDL_KEYDOWN, 0); quadros(100, NULL, 0);
  assert(confirmou == 0);
  /* segurando: repeticao a cada 50 ms */
  { Uint32 t0 = SDL_GetTicks();
  tecla(SDLK_RETURN, SDL_KEYDOWN, 0);
  { int i; for (i = 0; i < 40; i++) { quadros(1, NULL, 0);   /* sem captura aqui: gravar o BMP para o relogio > 700 ms */ if (i % 3 == 0) tecla(SDLK_RETURN, SDL_KEYDOWN, 1); } }
  { int i; for (i = 0; i < 40 && !confirmou; i++) { quadros(1, NULL, 0); if (i % 3 == 0) tecla(SDLK_RETURN, SDL_KEYDOWN, 1); } }
  printf("segurou %u ms, confirmou %d\n", SDL_GetTicks() - t0, confirmou); fflush(stdout); }
  quadros(10, "5-feito", 0);
  assert(confirmou == 1);
  quadros(80, "6-saiu", 0);
  assert(!gavdestr_aberta());
  tex_encerrar(); txt_encerrar(); gfx_encerrar();
  SDL_GL_DeleteContext(gl); SDL_DestroyWindow(win); SDL_Quit();
  puts("PASS: gaveta destrutiva");
  return 0;
}
