// CAPTURA DA TELA ENTRAR NA CONTA (World 03/12/2026, Etapa 11, "A · Cartaz"):
// cada estado do prototipo com o estado da sessao forcado (NV_LOGIN_TESTE em
// login.c) e a arte do prototipo no lugar do TMDB (NUVIO_LOGIN_ARTE).
//
//   NUVIO_LOGIN_ARTE=/pasta/com/b15.jpg... ./login_shot /tmp/nuvio-login
#include "ajustes.h"
#include "nvtmp.h"
#include "gfx.h"
#include "login.h"
#include "logoapp.h"
#include "sessao.h"
#include "text.h"
#include "tex_cache.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern SesEstado login_teste_estado;
extern int login_teste_logada;
extern const char *login_teste_erro, *login_teste_erro_email;
extern void ajustes_teste_login(int fundo, int parado);

static void grava(const char *nome) {
  unsigned char *pix = malloc(1920 * 1080 * 4);
  SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, 1920, 1080, 32, SDL_PIXELFORMAT_RGBA32);
  assert(pix && s);
  glReadPixels(0, 0, 1920, 1080, GL_RGBA, GL_UNSIGNED_BYTE, pix);
  for (int y = 0; y < 1080; y++)
    memcpy((char *)s->pixels + y * s->pitch, pix + (1079 - y) * 1920 * 4, 1920 * 4);
  assert(IMG_SavePNG(s, nome) == 0);
  SDL_FreeSurface(s); free(pix);
  printf("captura: %s\n", nome);
}
static void tecla(SDL_Keycode k) {
  SDL_Event e; memset(&e, 0, sizeof e);
  e.type = SDL_KEYDOWN; e.key.keysym.sym = k;
  login_evento(&e);
}
static void quadros(SDL_Window *w, int n, const char *nome) {
  for (int i = 0; i < n; i++) {
    SDL_PumpEvents();
    txt_novo_quadro(); tex_novo_quadro(); tex_bombear(6);
    login_atualizar(1.0f / 60.0f, SDL_GetTicks());
    glClearColor(0, 0, 0, 1); glClear(GL_COLOR_BUFFER_BIT);
    login_desenhar(SDL_GetTicks());
    if (i == n - 1 && nome) grava(nome);
    SDL_GL_SwapWindow(w);
  }
}
int main(int argc, char **argv) {
  const char *saida = argc > 1 ? argv[1] : nvt("/nuvio-login");
  char nome[600];
#define CAP(n, s) do { snprintf(nome, sizeof nome, "%s-%s.png", saida, s); quadros(w, n, nome); } while (0)
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
  IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
  SDL_Window *w = SDL_CreateWindow("Nuvio: entrar", 0, 0, 1920, 1080, SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN);
  assert(w);
  SDL_GLContext gl = SDL_GL_CreateContext(w);
  assert(gl);
  glViewport(0, 0, 1920, 1080);
  gfx_tamanho_alvo(1920, 1080);
  assert(gfx_iniciar());
  assert(txt_iniciar("deploy/app", 1));
  tex_iniciar(64);
  gfx_icones_dir("deploy/app/art");
  ajustes_iniciar();
  logoapp_iniciar("deploy/app/art");
  login_recursos("deploy/app/art");
  ajustes_teste_login(0, 2);

  login_teste_estado = SES_PEDINDO;
  login_iniciar();
  CAP(90, "prep");
  login_teste_estado = SES_AGUARDANDO;
  CAP(40, "qr");
  tecla(SDLK_RIGHT);
  CAP(50, "mail");
  tecla(SDLK_DOWN);
  CAP(30, "mail-campo");
  login_teste_erro_email = "E-mail ou senha incorretos.";
  login_teste_estado = SES_ERRO;
  tecla(SDLK_DOWN); tecla(SDLK_DOWN);
  CAP(30, "mail-erro");
  tecla(SDLK_UP); tecla(SDLK_UP); tecla(SDLK_UP); tecla(SDLK_LEFT);
  login_teste_erro = "Não consegui falar com o servidor.";
  CAP(50, "erro");
  login_teste_erro = "o código expirou";
  CAP(30, "expirou");
  login_teste_erro = ""; login_teste_estado = SES_TROCANDO;
  CAP(30, "autorizado");
  // Tela parada (fundo arte, 30 s): forcada pelo tempo.
  login_teste_estado = SES_AGUARDANDO;
  ajustes_teste_login(0, 0);
  login_iniciar();
  SDL_Delay(30200);
  CAP(80, "parado");
  tecla(SDLK_DOWN);
  CAP(60, "volta");
  ajustes_teste_login(1, 2); CAP(20, "fundo-simbolo");
  ajustes_teste_login(2, 2); CAP(20, "fundo-grafite");
  ajustes_teste_login(0, 2);
  login_teste_logada = 1; login_teste_estado = SES_LOGADO;
  assert(!login_concluido());
  CAP(30, "pronto");
  CAP(60, "saida");
  SDL_Delay(400);
  assert(login_concluido());
  puts("PASS: capturas da tela Entrar na conta gravadas.");
  return 0;
}
