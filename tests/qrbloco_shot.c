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

#include "qrbloco.h"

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

static int fase;
static void cena(Uint32 agora) {
  QrBloco b;
  (void)agora;
  memset(&b, 0, sizeof b);
  b.texto = "http://192.168.0.42:48213/k7f2m9qa";
  if (fase == 0) {
    b.estado = QRB_ESPERANDO; b.passo = 0; b.validade = 0.72f; b.largura = 520;
    b.frase = "Esperando o celular. Mesma rede Wi-Fi, vale por 5 minutos.";
    qrbloco_desenhar(&b, 120, 120, 300, 1.0f);
    b.estado = QRB_CONECTADO; b.passo = 1; b.validade = 0.4f;
    b.frase = "Celular conectado. Digite e envie.";
    qrbloco_desenhar(&b, 760, 120, 300, 1.0f);
    b.estado = QRB_ATENCAO; b.passo = 1; b.validade = 0.12f; b.largura = 300;
    b.frase = "Menos de um minuto.";
    qrbloco_desenhar(&b, 1400, 120, 300, 1.0f);
  } else {
    memset(&b, 0, sizeof b);
    b.texto = "https://github.com/WillianFloy/nuvio-world/releases"; b.compacto = 1; b.validade = -1;
    b.frase = "Aponte a câmera para abrir as notas da versão no celular.";
    qrbloco_desenhar(&b, 120, 120, 240, 1.0f);
  }
}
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
    cena(agora);
    (void)direita;
    if (i == n - 1 && nome) captura(nome);
    SDL_GL_SwapWindow(win);
    SDL_Delay(16);
  }
}



int main(int argc, char **argv) {
  const char *dir = getenv("NUVIO_DADOS");
  char ajustes[700];
  SDL_GLContext gl;
  FILE *f;
  base = argc > 1 ? argv[1] : nvt("/nuvio-qrbloco");
  assert(dir && *dir);
  snprintf(ajustes, sizeof ajustes, "%s/ajustes.txt", dir);
  f = fopen(ajustes, "w"); assert(f); fprintf(f, "idioma 0\n"); fclose(f);
  ajustes_dir(dir);
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
  IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
  win = SDL_CreateWindow("Nuvio: bloco do QR", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 1920, 1080, SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN);
  assert(win); gl = SDL_GL_CreateContext(win); assert(gl);
  glViewport(0, 0, 1920, 1080); gfx_tamanho_alvo(1920, 1080);
  assert(gfx_iniciar()); assert(txt_iniciar("deploy/app", 1)); tex_iniciar(64);
  gfx_icones_dir("deploy/app/art");
  fase = 0; quadros(6, "1-estados", 0);
  fase = 1; quadros(6, "2-compacto", 0);
  tex_encerrar(); txt_encerrar(); gfx_encerrar();
  SDL_GL_DeleteContext(gl); SDL_DestroyWindow(win); SDL_Quit();
  puts("PASS: bloco do QR (estados e compacto).");
  return 0;
}
