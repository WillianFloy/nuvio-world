// CAPTURA DA ILHA WORLD (03/12/2026, Grupo 3): S1 Capsula e S2 Hora livre em
// repouso, aviso crescendo da hora, erro, atividade com e sem numero, e o
// relogio desligado: o aviso entrando e saindo pela direita.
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

#include "../src/avisos.c"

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
    avisos_atualizar(1.0f / 60.0f, agora);
    tex_novo_quadro();
    tex_bombear(3);
    glClearColor(0.05f, 0.05f, 0.055f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    fundo = tex_obter("deploy/app/art/00.jpg");
    if (fundo) gfx_rect((GfxRect){ 0, 0, 1920, 1080 }, fundo, GFX_SNAP, 0, 0, 0, 0, 1, 1, 1, 1);
    avisos_desenhar(agora);
    ilha_relogio_visivel(ajustes_relogio_ligado());
    if (direita == 2) ilha_posicionar(0);   // escolha de Ajustes (relogio na tela / posicao)
    else if (direita) ilha_ancorar(1920 - 64, 36, 1);
    ilha_desenhar(agora);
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
  base = argc > 1 ? argv[1] : nvt("/nuvio-ilha-world");
  assert(dir && *dir);
  snprintf(ajustes, sizeof ajustes, "%s/ajustes.txt", dir);
  f = fopen(ajustes, "w"); assert(f);
  fprintf(f, "idioma 0\nselected_theme %s\n", getenv("NUVIO_SHOT_THEME") ? getenv("NUVIO_SHOT_THEME") : "2");
  fclose(f);
  ajustes_dir(dir);

  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
  IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
  win = SDL_CreateWindow("Nuvio: ilha World", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                         1920, 1080, SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN);
  assert(win);
  gl = SDL_GL_CreateContext(win);
  assert(gl);
  SDL_GL_SetSwapInterval(0);
  glViewport(0, 0, 1920, 1080);
  gfx_tamanho_alvo(1920, 1080);
  assert(gfx_iniciar());
  assert(txt_iniciar("deploy/app", 1));
  tex_iniciar(64);
  gfx_icones_dir("deploy/app/art");

  // WORLD 03/12 (Grupo 3): S1 e S2 em repouso; aviso, erro, atividade com e
  // sem progresso crescendo da hora; relogio desligado entrando e saindo pela direita.
  quadros(40, "w01-s1-repouso", 0);
  ilha_avisar("av", ILHA_INFO, NULL, "Ana recomendou Fallout", 2500, 0);
  quadros(6, "w02-aviso-crescendo-100ms", 0);
  quadros(40, "w03-aviso", 0);
  ilha_retirar("av");
  ilha_avisar("erro", ILHA_ERRO, NULL, "Não foi possível tocar. A fonte saiu do ar.", 4000, 0);
  quadros(40, "w04-erro", 0);
  ilha_retirar("erro");
  { int i;
    for (i = 0; i < 50; i++) { ilha_atividade("Baixando a atualização", 0.42f); quadros(1, i == 49 ? "w05-atividade" : NULL, 0); }
    for (i = 0; i < 50; i++) { ilha_atividade("Sincronizando a conta", -1.0f); quadros(1, i == 49 ? "w06-atividade-sem-numero" : NULL, 0); } }
  quadros(60, NULL, 0);
  f = fopen(ajustes, "w"); assert(f);
  fprintf(f, "idioma 0\nselected_theme 2\nrelogioRepousoLocal 1\n"); fclose(f); ajustes_dir(dir);
  assert(ajustes_relogio_livre());
  quadros(40, "w07-s2-repouso", 0);
  ilha_avisar("av2", ILHA_OK, NULL, "Atualizado para a 1.7.2", 2500, 0);
  quadros(40, "w08-s2-aviso", 0);
  ilha_retirar("av2");
  quadros(60, NULL, 0);
  f = fopen(ajustes, "w"); assert(f);
  fprintf(f, "idioma 0\nselected_theme 2\nrelogioTelaLocal 1\n"); fclose(f); ajustes_dir(dir);
  assert(!ajustes_relogio_ligado());
  quadros(30, "w09-sem-relogio-repouso", 0);
  ilha_avisar("av3", ILHA_INFO, NULL, "Ana recomendou Fallout", 1500, 0);
  quadros(7, "w10-sem-relogio-entrando-110ms", 0);
  quadros(40, "w11-sem-relogio-aviso", 0);
  ilha_retirar("av3");
  quadros(9, "w12-sem-relogio-saindo-150ms", 0);
  quadros(40, "w13-sem-relogio-saiu", 0);
  // World 03/12 (Grupo 5 · 4): a pergunta "Onde reproduzir?" em ladrilhos.
  { static IlhaModal m; IlhaAvisoEx e;
    memset(&m, 0, sizeof m);
    snprintf(m.kicker, sizeof m.kicker, "Player");
    snprintf(m.titulo, sizeof m.titulo, "Onde reproduzir?");
    snprintf(m.icone, sizeof m.icone, "aj_circle-play");
    m.tipo = ILHA_ACENTO; m.nBotoes = 2; m.ladrilhos = 1;
    snprintf(m.botao[0], 40, "Interno"); snprintf(m.botao[1], 40, "Externo");
    snprintf(m.botaoIcone[0], 32, "aj_circle-play"); snprintf(m.botaoIcone[1], 32, "aj_tv-minimal-play");
    snprintf(m.botaoDesc[0], 96, "Toca no player do Nuvio, com legendas e fontes");
    snprintf(m.botaoDesc[1], 96, "Abre o link no outro player instalado nesta TV");
    memset(&e, 0, sizeof e);
    e.chave = "perg"; e.tipo = ILHA_ACENTO; e.icone = "aj_circle-play";
    e.texto = "Onde reproduzir?"; e.ms = 60000u; e.modal = &m; e.abrir = 1;
    ilha_avisar_ex(&e);
    quadros(60, "w14-ladrilhos-player", 0); }
  tex_encerrar(); txt_encerrar(); gfx_encerrar();
  SDL_GL_DeleteContext(gl); SDL_DestroyWindow(win); SDL_Quit();
  puts("PASS: capturas da ilha gravadas.");
  return 0;
}
