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

#include "cartcentral.h"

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
    cartcentral_desenhar(agora);
    (void)direita;
    if (i == n - 1 && nome) captura(nome);
    SDL_GL_SwapWindow(win);
    SDL_Delay(16);
  }
}


static void tecla(SDL_Keycode k) {
  SDL_Event e; memset(&e, 0, sizeof e); e.type = SDL_KEYDOWN; e.key.keysym.sym = k; cartcentral_evento(&e);
}
static int ultimo = -1;
static void acao(int i, void *u) { (void)u; ultimo = i; }
int main(int argc, char **argv) {
  const char *dir = getenv("NUVIO_DADOS");
  char ajustes[700];
  SDL_GLContext gl;
  FILE *f;
  CartCentral c;
  base = argc > 1 ? argv[1] : nvt("/nuvio-cartcentral");
  assert(dir && *dir);
  snprintf(ajustes, sizeof ajustes, "%s/ajustes.txt", dir);
  f = fopen(ajustes, "w"); assert(f); fprintf(f, "idioma 0\n"); fclose(f);
  ajustes_dir(dir);
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
  IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
  win = SDL_CreateWindow("Nuvio: cartao central", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 1920, 1080, SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN);
  assert(win); gl = SDL_GL_CreateContext(win); assert(gl);
  glViewport(0, 0, 1920, 1080); gfx_tamanho_alvo(1920, 1080);
  assert(gfx_iniciar()); assert(txt_iniciar("deploy/app", 1)); tex_iniciar(64);
  gfx_icones_dir("deploy/app/art");
  memset(&c, 0, sizeof c);
  c.icone = "fluxo"; c.titulo = "O app fechou sozinho";
  c.texto = "Em 03/12 às 21:14 o Nuvio parou sem avisar. O registro daquela sessão (os últimos 200 KB do log, sem senhas nem chaves) ajuda a achar a causa. Quer enviar?";
  c.nBotoes = 2; c.botao[0] = "Enviar registro"; c.botao[1] = "Agora não"; c.acao = acao;
  cartcentral_abrir(&c);
  quadros(30, "1-pergunta", 0);
  tecla(SDLK_RETURN); assert(ultimo == 0);
  cartcentral_estado(CC_ENVIANDO, NULL, NULL, 0, 0);
  quadros(40, "2-enviando", 0);
  cartcentral_estado(CC_ERRO, "A conexão caiu no meio do envio", "O registro continua aqui. Tente de novo; se repetir, confira a rede da TV.", 1, 0);
  quadros(30, "3-erro", 0);
  tecla(SDLK_RETURN); assert(ultimo == CC_TENTAR);
  cartcentral_estado(CC_OK, "Registro enviado. Obrigado.", "", 0, 0);
  quadros(40, "4-sucesso", 0);
  quadros(70, NULL, 0);
  quadros(10, "5-fechou", 0);
  assert(!cartcentral_aberto() && ultimo == CC_FECHOU);
  memset(&c, 0, sizeof c);
  c.icone = "aj_download"; c.titulo = "Atualizado. Feche e abra o app para usar.";
  cartcentral_abrir(&c); cartcentral_estado(CC_OK, NULL, NULL, 0, 6000u);
  quadros(30, "6-atualizado", 0);
  tex_encerrar(); txt_encerrar(); gfx_encerrar();
  SDL_GL_DeleteContext(gl); SDL_DestroyWindow(win); SDL_Quit();
  puts("PASS: cartao central (pergunta, enviando, erro, tentar, sucesso que fecha, atualizacao).");
  return 0;
}
