// CAPTURAS DOS SALVOS C (versao 7, salvos_c.inc): a cortina abrindo e a
// pilula virando cabecalho, a capa trocando com o foco, a lista rolando ate o
// fim com a folga de 48 px, as abas e o "Ordenar", a aba vazia e o fechamento.
//   v7_salvos_shot <prefixo> [relogio 0/1] [preto 0/1] [cor]
// Nao entra na suite (*_shot): olho humano.
#include "salvospainel.h"
#include "salvos.h"
#include "avisos.h"
#include "dados.h"
#include "ajustes.h"
#include "gfx.h"
#include "text.h"
#include "tex_cache.h"
#include "ilha.h"
#include "gl_compat.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static const char *pref;
static int nCap;
static Uint32 relogio;

static void tecla(SDL_Keycode k) {
  SDL_Event e;
  memset(&e, 0, sizeof e);
  e.type = SDL_KEYDOWN; e.key.keysym.sym = k;
  spainel_evento(&e);
  e.type = SDL_KEYUP;
  spainel_evento(&e);
}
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
static void quadros(int n) {
  int i;
  for (i = 0; i < n; i++) {
    float recuo = 0;
    if (!relogio) relogio = SDL_GetTicks();
    relogio += 16u;
    while ((Sint32)(SDL_GetTicks() - relogio) < 0) SDL_Delay(1);
    SDL_PumpEvents();
    txt_novo_quadro(); tex_novo_quadro(); tex_bombear(6);
    spainel_atualizar(0.016f, relogio);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, 1920, 1080);
    glClearColor(0.025f, 0.025f, 0.03f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    spainel_gaveta_home(&recuo, NULL, NULL);
    gfx_deslocar_base(-30.0f * recuo);
    ajustes_ui_fundo();
    gfx_deslocar_base(0.0f);
    if (spainel_visivel()) spainel_desenhar(relogio);
    ilha_coberta(spainel_da_ilha());
    ilha_relogio_visivel(ajustes_relogio_ligado());
    ilha_posicionar(1);
    { float ix = 0, iy = 0, iw = 0, ih = 0;
      int ok = ajustes_relogio_ligado() && ilha_rect(&ix, &iy, &iw, &ih);
      spainel_recolher_para(ok, ix, iy, iw, ih); }
    ilha_desenhar(relogio);
  }
}
static void cap(const char *nome, int n) { quadros(n); salvar(nome); }

int main(int argc, char **argv) {
  const char *dir = getenv("NUVIO_DADOS");
  static const char *TIT[] = { "Duna: Parte Dois", "Slow Horses", "Pobres Criaturas", "Ruptura",
                               "Dexter: Ressurreição", "O Urso", "Oppenheimer", "Andor" };
  char arq[700];
  FILE *f;
  SDL_Window *w;
  int i, rel = argc > 2 ? atoi(argv[2]) : 1, preto = argc > 3 ? atoi(argv[3]) : 0;
  long long agora = (long long)time(NULL);
  pref = argc > 1 ? argv[1] : "/tmp/v7s";
  assert(dir);
  dados_iniciar(dir);
  snprintf(arq, sizeof arq, "%s/salvos.txt", dir);
  f = fopen(arq, "wb");
  fprintf(f, "# nuvio salvos v1\n");
  for (i = 0; i < 8; i++)
    fprintf(f, "tt00000%02d\t%s\t%lld\t8%d\t20%02d\tdeploy/app/art/0%d.jpg\t%s\n",
            10 + i, i % 3 ? "movie" : "series", agora - 3600 * (i + 1), i, 18 + i, i % 8, TIT[i]);
  fclose(f);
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
  w = SDL_CreateWindow("v7 salvos", 0, 0, 1920, 1080, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
  SDL_GL_CreateContext(w);
  gfx_tamanho_alvo(1920, 1080);
  assert(gfx_iniciar());
  assert(txt_iniciar("deploy/app", 1));
  ajustes_recursos("deploy/app/art");
  gfx_icones_dir("deploy/app/art");
  ajustes_ui_arte(21);
  tex_iniciar(64);
  salvos_iniciar();
  if (argc > 4)
    for (i = 0; i < ajustes_rapido_cor_n(); i++)
      if (!strcmp(ajustes_rapido_cor_nome(i), argv[4])) { ajustes_rapido_cor_definir(i); break; }
  quadros(40);
  cap("repouso", 20);
  { float ix, iy, iw, ih;
    if (ajustes_relogio_ligado() && ilha_rect(&ix, &iy, &iw, &ih)) spainel_abrir_de(ix, iy, iw, ih);
    else spainel_abrir(); }
  if (spainel_aba_atual() != 0) spainel_ir_aba(0);
  cap("abrindo-100ms", 6);
  cap("abrindo-250ms", 9);
  cap("abrindo-440ms", 12);
  cap("aberta", 60);
  tecla(SDLK_DOWN);
  cap("capa-trocando-120ms", 7);
  cap("segundo", 40);
  for (i = 0; i < 3; i++) tecla(SDLK_DOWN);
  cap("quarto", 40);
  for (i = 0; i < 6; i++) tecla(SDLK_DOWN);
  cap("fim-da-lista", 50);
  for (i = 0; i < 10; i++) tecla(SDLK_UP);
  cap("abas", 30);
  tecla(SDLK_RIGHT);
  cap("aba-2", 40);
  for (i = 0; i < 6; i++) { tecla(SDLK_RIGHT); quadros(2); }
  cap("ultima-aba-ou-ordenar", 40);
  for (i = 0; i < 3; i++) { tecla(SDLK_LEFT); quadros(1); }   // volta a Salvos (sem sair pela borda)
  tecla(SDLK_DOWN); tecla(SDLK_UP);                               // da lista sobe ao "Ordenar"
  cap("ordenar-focado", 30);
  tecla(SDLK_RETURN);
  cap("ordenar-escolha", 30);
  tecla(SDLK_ESCAPE);
  quadros(10);
  tecla(SDLK_ESCAPE);
  cap("fechando-120ms", 7);
  cap("fechando-300ms", 12);
  cap("fechada", 50);
  puts("PASS");
  return 0;
}
