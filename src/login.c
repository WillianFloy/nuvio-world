#include "login.h"
#include "iconeapp.h"
#include "logoapp.h"
#include "sessao.h"
#include "nuvem.h"
#include "qrtex.h"
#include "gfx.h"
#include "text.h"
#include "anim.h"
#include "layout.h"
#include "teclado.h"
#include "ponteiro.h"
#include "ajustes.h"
#include "idioma.h"
#include "idiomacod.h"
#include "tex_cache.h"
#include "descoberta.h"
#include "js.h"
#include "rede.h"
#include "plrui.h"
#include <SDL2/SDL_image.h>
#include <math.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// ENTRAR NA CONTA, composicao "A · Cartaz" (World 03/12/2026, Etapa 11;
// aprovada em 03/12 12:36, prototipo /home/claude/login). A esquerda, a coluna:
// logo, "Entrar na sua conta", a frase e o PAINEL com o seletor Codigo QR |
// E-mail e senha, cujo conteudo desliza para o lado sem trocar de tela. Atras,
// a arte dos titulos em alta (ou o simbolo, ou grafite liso: Ajustes ›
// Aparencia › Tela de entrada). Parada por um tempo, a coluna se recolhe e a
// arte toma a tela; qualquer tecla volta com o mesmo codigo. Ao entrar, as
// pecas saem e o simbolo fica no centro ate a escolha de perfil.
//
// A AUTENTICACAO E A MESMA de antes (sessao.c): o QR leva ao site da conta
// (o codigo tem 32 digitos hexadecimais e a URL ~63 caracteres — ninguem
// transcreve isso da TV, por isso o QR e o caminho principal), e o e-mail e a
// senha abrem o teclado do app (teclado.h), com ditado e o celular.
//
// UNICA ALTERACAO PEDIDA sobre o prototipo: sem o contorno de validade em
// volta do QR.

// --- medidas (1080p, as do prototipo) -------------------------------------------
#define LG_X          96.0f    // a coluna
#define LG_W         820.0f    // o painel
#define LG_QR_LADO   300.0f    // o QR dentro do ladrilho
#define LG_QR_PAD     24.0f    // 8% do lado: a zona clara em volta
#define LG_SEG_Y     500.0f
#define LG_SEG_H      72.0f
#define LG_CONT_Y    612.0f    // o conteudo do painel (seletor + 40)
#define LG_CAMPO_H    78.0f
#define LG_BOTAO_H    76.0f
#define LG_SAIDA_MS  1700u     // do "Pronto." ate a escolha de perfil
#define LG_ARTE_TROCA 7000u
#ifdef NV_ANDROID
#define LG_ARTE_FUSAO 1600.0f   // prototipo: transition:opacity 1.6s (app.css:38)
#else
#define LG_ARTE_FUSAO 1400.0f
#endif
#define LG_ARTE_MAX   6

// O e-mail: minusculas (o servidor compara sem caixa), digitos e o que um
// endereco usa. A senha: todo ASCII imprimivel, com espaco — e a senha que a
// pessoa criou no site, nao uma que o app escolhe.
static const char *ALFA_EMAIL = "abcdefghijklmnopqrstuvwxyz0123456789@._-+";
static const char *ALFA_SENHA =
  "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789"
  " .,_-@!#$%&*+=?/\\:;'\"()[]{}<>^~`|";

// --- o estado da sessao (com gancho para o teste de captura) ---------------------
#ifdef NV_LOGIN_TESTE
SesEstado   login_teste_estado = SES_AGUARDANDO;
int         login_teste_logada, login_teste_nuvem = 1;
const char *login_teste_url = "https://nuvio.tv/tv-login?code=4f9a2c7e81d04b6a9e3f5c21d7a8b904";
const char *login_teste_erro = "";
const char *login_teste_erro_email = "";
static SesEstado lgEstado(void) { return login_teste_estado; }
static int lgLogada(void) { return login_teste_logada; }
static int lgNuvem(void) { return login_teste_nuvem; }
static const char *lgUrl(void) { return login_teste_url; }
static const char *lgErro(void) { return login_teste_erro; }
static const char *lgErroEmail(void) { return login_teste_erro_email; }
static void lgComecar(void) {}
static void lgEmail(const char *e, const char *s) { (void)e; (void)s; }
static void lgPasso(unsigned t) { (void)t; }
#else
static SesEstado lgEstado(void) { return sessao_estado(); }
static int lgLogada(void) { return sessao_logada(); }
static int lgNuvem(void) { return nuvem_pronta(); }
static const char *lgUrl(void) { return sessao_url_login(); }
static const char *lgErro(void) { return sessao_erro(); }
static const char *lgErroEmail(void) { return sessao_erro_email(); }
static void lgComecar(void) { sessao_login_comecar(); }
static void lgEmail(const char *e, const char *s) { sessao_login_email(e, s); }
static void lgPasso(unsigned t) { sessao_passo(t); }
#endif

// --- foco ---------------------------------------------------------------------
// O SELETOR e um alvo de foco nos dois modos: ← → (ou OK) trocam o metodo.
// No QR, abaixo dele so ha botao no erro ("Tentar de novo") ou com o codigo
// vencido ("Gerar outro código"). No e-mail: e-mail, senha (com Mostrar a
// direita) e Entrar.
enum { LG_QR = 0, LG_EMAIL };
enum { LE_SEG = 0, LE_EMAIL, LE_SENHA, LE_MOSTRAR, LE_ENTRAR, LE_N };
static int modo, foco, focoQr;           // focoQr: 0 seletor, 1 botao
static int campoAberto = -1;
static char email[TECLADO_LONGO + 1], senha[TECLADO_LONGO + 1];
static char aviso[160];                  // erro local ("preencha..."), traduzido no desenho
static float animFoco[LE_N], animFocoQr[2];
static int esperando;                    // pedido de e-mail saiu, resposta ainda nao veio
static int senhaVisivel;                 // "Mostrar" na senha (campo e modal)
static int tinhaBotao;
static float slide;                      // 0 QR .. 1 e-mail (o trilho e o seletor)
static float pulso;

// Entrada, saida e a tela parada.
static Uint32 entradaDesde;              // 1o quadro da tela (as pecas entram em sequencia)
static int    telaAtiva;                 // a tela esta de pe (login_concluido espera a saida)
static Uint32 saidaDesde;                // entrou: o "Pronto." e as pecas saindo
static Uint32 ultimaTecla;
static int    ocioso;                    // alvo da tela parada
static float  animOcioso;

static void apagarTexto(char *p, size_t n) { volatile char *v = p; while (n--) *v++ = 0; }

static int codigoVencido(void) {
  return lgEstado() == SES_ERRO && strstr(lgErro(), "expirou") != NULL;
}
// "Tentar de novo" (erro) ou "Gerar outro código" (vencido): so ai ha botao.
static int temBotaoQr(void) {
  SesEstado st = lgEstado();
  return lgNuvem() && (st == SES_ERRO || st == SES_DESLOGADO);
}

static void abrirEmail(void) {
  if (modo == LG_EMAIL) return;
  modo = LG_EMAIL; foco = LE_SEG; aviso[0] = 0;
}
static void voltarQr(void) {
  modo = LG_QR; focoQr = 0; aviso[0] = 0;
  apagarTexto(senha, sizeof senha);
  if (!lgLogada() && lgEstado() != SES_AGUARDANDO &&
      lgEstado() != SES_PEDINDO && lgEstado() != SES_EMAIL)
    lgComecar();
}
static void abrirCampo(int c) {
  campoAberto = c;
  if (c == LE_EMAIL) {
    teclado_abrir_com("E-mail", "O e-mail da sua conta Nuvio.", 120, ALFA_EMAIL, email);
    teclado_tipo(TECLADO_TIPO_EMAIL);
  } else {
    // A senha VOLTA para a modal (em pontos): errar uma letra no fim de uma
    // senha longa nao pode obrigar a redigitar tudo no D-pad.
    teclado_abrir_com("Senha", "A senha da sua conta Nuvio. Ela não aparece na tela.", 128, ALFA_SENHA, senha);
    teclado_tipo(TECLADO_TIPO_SENHA);
    teclado_mascarar(!senhaVisivel);
  }
}
static void enviar(void) {
  if (lgEstado() == SES_EMAIL) return;
  if (!email[0] || !senha[0]) {
    snprintf(aviso, sizeof aviso, "%s", "Preencha o e-mail e a senha.");
    foco = email[0] ? LE_SENHA : LE_EMAIL;
    return;
  }
  aviso[0] = 0;
  lgEmail(email, senha);
  esperando = lgEstado() == SES_EMAIL;
  // A senha sai da memoria da tela ja: errada, a pessoa digita de novo.
  apagarTexto(senha, sizeof senha);
}
static void okEmail(void) {
  switch (foco) {
    case LE_SEG: voltarQr(); break;
    case LE_EMAIL: case LE_SENHA: abrirCampo(foco); break;
    case LE_MOSTRAR: senhaVisivel = !senhaVisivel; break;
    case LE_ENTRAR: enviar(); break;
  }
}

// Ponteiro e dedo: o alvo poe o foco; o OK (do ponteiro) faz o resto.
static void ptFocoEmail(int i, int b) { (void)b; if (modo == LG_EMAIL) foco = i; }
static void ptFocoQr(int i, int b) { (void)b; if (modo == LG_QR) focoQr = i; }
static void ptSeg(int i, int b) {
  (void)b;
  if (i == 1) abrirEmail(); else if (modo == LG_EMAIL) voltarQr();
  if (modo == LG_EMAIL) foco = LE_SEG; else focoQr = 0;
}

// --- texturas -------------------------------------------------------------------
static GLuint texQr;
static char   qrDe[512];

// FUNDO DE RESERVA (1.7.2): a arte das listras, a mesma familia do splash. A
// abertura dissolve o logo por cima dela (abertura_fundo_fica), entao a tela
// nasce do splash sem corte; a arte em alta entra por cima quando chega.
static char   fundoCam[600];
static GLuint texFundo;
static int    tentouFundo;

void login_recursos(const char *dirArte) {
  snprintf(fundoCam, sizeof fundoCam, "%s/marcas/login-fundo.jpg", dirArte ? dirArte : ".");
}

static void carregarFundo(void) {
  SDL_Surface *s, *c;
  tentouFundo = 1;
  if (!fundoCam[0]) return;
  s = IMG_Load(fundoCam);
  if (!s) { printf("[login] sem o fundo (%s)\n", fundoCam); return; }
  c = SDL_ConvertSurfaceFormat(s, SDL_PIXELFORMAT_ABGR8888, 0);   // RGBA em bytes
  SDL_FreeSurface(s);
  if (!c) return;
  glGenTextures(1, &texFundo);
  glBindTexture(GL_TEXTURE_2D, texFundo);
  glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, c->w, c->h, 0, GL_RGBA, GL_UNSIGNED_BYTE, c->pixels);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  gfx_tex_esquecer(0);   // o gfx guarda a ultima textura ligada
  SDL_FreeSurface(c);
}

int login_fundo_desenhar(float alfa) {
  if (!tentouFundo) carregarFundo();
  if (!texFundo) return 0;
  gfx_tex_aspect_atual = 0.0f;
  gfx_rect((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, texFundo, GFX_TEXTO,
           0, 0, 0, 0.0f, 1, 1, 1, alfa);
  return 1;
}

void login_soltar(void) {
  if (texFundo) { gfx_tex_esquecer(texFundo); glDeleteTextures(1, &texFundo); texFundo = 0; }
  tentouFundo = 0;
}

// Sobe o simbolo como textura em vez de desenhar um retangulo por modulo: a
// versao 4 tem 33x33 = 1089 modulos, e mil chamadas de desenho por quadro
// custam mais que a tela inteira.
static void gerarTexQr(const char *texto) {
  if (!texto || !texto[0]) return;
  if (!strcmp(qrDe, texto) && texQr) return;
  if (!qr_textura(&texQr, texto)) { printf("[login] stage=qr class=capacity\n"); return; }
  snprintf(qrDe, sizeof qrDe, "%s", texto);
}

// --- a arte em alta (TMDB, sem conta) ----------------------------------------------
// Antes da conta nao ha catalogo da pessoa: a arte vem dos titulos em alta da
// semana no TMDB (a chave de reserva do app), com o logo de cada um. Um fio so,
// uma vez por abertura da tela; sem rede, fica o fundo de reserva.
static pthread_mutex_t arTrava = PTHREAD_MUTEX_INITIALIZER;
static char arFundo[LG_ARTE_MAX][200], arLogo[LG_ARTE_MAX][200], arNome[LG_ARTE_MAX][120];
static int  arN, arPedido;
#ifdef NV_ANDROID
// T003: login_iniciar roda em app_iniciar, ANTES de desc_tmdb ler a chave. O
// primeiro pedido sai sem chave e, com arPedido=1, nunca mais era refeito: a TV
// ficava nas listras. Aqui o pedido sem chave NAO sobe fio; guarda a falta e
// login_atualizar refaz UMA vez, quando a chave existir.
static int  arSemChave;
#endif

static void *arFio(void *arg) {
  const char *chave = desc_chave_tmdb_reserva();
  const char *iso = idioma_iso(ajustes_idioma());
  char api[400], fundo[LG_ARTE_MAX][200], logo[LG_ARTE_MAX][200], nome[LG_ARTE_MAX][120];
  long id[LG_ARTE_MAX];
  int serie[LG_ARTE_MAX], n = 0, i;
  char *resp;
  char lingua[8];
  (void)arg;
  snprintf(lingua, sizeof lingua, "%.2s", iso && iso[0] ? iso : "en");
  if (!chave[0]) return NULL;
  snprintf(api, sizeof api, "https://api.themoviedb.org/3/trending/all/week?api_key=%s&language=%s", chave, lingua);
  resp = rede_baixar(api, 8);
  if (!resp) { puts("[login] arte: sem resposta do TMDB"); return NULL; }
  { const char *p = js_array(resp, NULL, "results");
    while (p && n < LG_ARTE_MAX) {
      const char *f = js_fim(p);
      char bp[160] = "", tipo[16] = "", t[120] = "";
      js_texto(p, f, "backdrop_path", bp, sizeof bp);
      js_texto(p, f, "media_type", tipo, sizeof tipo);
      if (!js_texto(p, f, "title", t, sizeof t)) js_texto(p, f, "name", t, sizeof t);
      if (bp[0] == '/' && (!strcmp(tipo, "movie") || !strcmp(tipo, "tv"))) {
        snprintf(fundo[n], sizeof fundo[n], "https://image.tmdb.org/t/p/w1280%s", bp);
        snprintf(nome[n], sizeof nome[n], "%s", t);
        id[n] = (long)js_num(p, f, "id", 0.0);
        serie[n] = !strcmp(tipo, "tv");
        logo[n][0] = 0;
        n++;
      }
      p = js_prox(f);
    } }
  free(resp);
  // O logo de cada um (sem logo, o nome escrito).
  for (i = 0; i < n; i++) {
    const char *p;
    snprintf(api, sizeof api, "https://api.themoviedb.org/3/%s/%ld/images?api_key=%s&include_image_language=%s,en",
             serie[i] ? "tv" : "movie", id[i], chave, lingua);
    resp = rede_baixar(api, 8);
    if (!resp) continue;
    p = js_array(resp, NULL, "logos");
    if (p) {
      char fp[160] = "";
      js_texto(p, js_fim(p), "file_path", fp, sizeof fp);
      if (fp[0] == '/') snprintf(logo[i], sizeof logo[i], "https://image.tmdb.org/t/p/w500%s", fp);
    }
    free(resp);
  }
  pthread_mutex_lock(&arTrava);
  for (i = 0; i < n; i++) {
    snprintf(arFundo[i], sizeof arFundo[i], "%s", fundo[i]);
    snprintf(arLogo[i], sizeof arLogo[i], "%s", logo[i]);
    snprintf(arNome[i], sizeof arNome[i], "%s", nome[i]);
  }
  arN = n;
  pthread_mutex_unlock(&arTrava);
  printf("[login] arte: %d titulos em alta\n", n);
  return NULL;
}
static void arPedir(void) {
  pthread_t t;
  if (arPedido) return;
  arPedido = 1;
#ifdef NV_LOGIN_TESTE
  { const char *d = getenv("NUVIO_LOGIN_ARTE");   // pasta com b0.jpg.. e l0.png..
    int i;
    if (d && d[0]) {
      pthread_mutex_lock(&arTrava);
      for (i = 0; i < 3; i++) {
        static const int K[3] = { 15, 0, 12 };
        snprintf(arFundo[i], sizeof arFundo[i], "%s/b%d.jpg", d, K[i]);
        snprintf(arLogo[i], sizeof arLogo[i], "%s/l%d.png", d, K[i]);
        snprintf(arNome[i], sizeof arNome[i], "Titulo %d", i);
      }
      arN = 3;
      pthread_mutex_unlock(&arTrava);
    }
    return; }
#endif
#ifdef NV_ANDROID
  if (!desc_chave_tmdb_reserva()[0]) {
    arSemChave = 1;
    puts("[login] arte: sem chave do TMDB ainda, tenta de novo quando chegar");
    return;
  }
#endif
  if (pthread_create(&t, NULL, arFio, NULL) == 0) pthread_detach(t);
}
#ifdef NV_ANDROID
// Uma nova tentativa, so se o pedido anterior parou por falta de chave e ela
// ja chegou. arSemChave volta a 0 antes do pedido: no maximo uma vez por falta
// (se a chave sumir de novo, arPedir nem sobe fio). Falha de rede com chave
// NAO volta por aqui: continua a reserva em listras, como antes.
static void arRepetirSeChegouChave(void) {
  pthread_t t;
  if (!arSemChave || !desc_chave_tmdb_reserva()[0]) return;
  arSemChave = 0;
  puts("[login] arte: chave do TMDB chegou, novo pedido");
  if (pthread_create(&t, NULL, arFio, NULL) == 0) pthread_detach(t);
  else puts("[login] arte: novo pedido nao subiu");
}
#endif

// --- ciclo ----------------------------------------------------------------------
void login_iniciar(void) {
  pulso = 0.0f;
  modo = LG_QR; foco = LE_SEG; focoQr = 0; campoAberto = -1; aviso[0] = 0; esperando = 0;
  senhaVisivel = 0; slide = 0.0f; tinhaBotao = 0;
  entradaDesde = 0; saidaDesde = 0; telaAtiva = 1;
  ultimaTecla = SDL_GetTicks(); ocioso = 0; animOcioso = 0.0f;
  apagarTexto(senha, sizeof senha);
  // Pedir o codigo JA, sem esperar o OK: a pessoa que acabou de instalar o app
  // nao tem nada para decidir nesta tela, e um botao "entrar" antes do codigo
  // so acrescenta um toque e uns segundos de espera depois dele.
  if (!lgLogada()) lgComecar();
  if (ajustes_login_fundo() == 0) arPedir();
}

void login_evento(const SDL_Event *e) {
  SDL_Keycode k;
  int ok, voltar;
  if (e->type == SDL_KEYDOWN || e->type == SDL_MOUSEBUTTONDOWN || e->type == SDL_FINGERDOWN ||
      e->type == SDL_MOUSEMOTION) {
    ultimaTecla = SDL_GetTicks();
    // TELA PARADA: qualquer tecla so devolve a tela (com o mesmo codigo).
    if (ocioso || animOcioso > 0.05f) { ocioso = 0; return; }
  }
  if (teclado_aberto()) { teclado_evento(e); return; }
  if (e->type != SDL_KEYDOWN) return;
  if (saidaDesde) return;
  k = e->key.keysym.sym;
  ok = (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) && !e->key.repeat;
  voltar = k == SDLK_AC_BACK || k == SDLK_ESCAPE || e->key.keysym.scancode == NV_SCANCODE_BACK;
  if (!lgNuvem()) return;
  if (modo == LG_EMAIL) {
    if (voltar) { voltarQr(); return; }
    if (lgEstado() == SES_EMAIL) return;   // esperando o servidor
    if (foco == LE_SEG) {
      if (k == SDLK_LEFT || ok) voltarQr();
      else if (k == SDLK_DOWN) foco = LE_EMAIL;
      return;
    }
    // Mostrar fica a direita da senha: cima/baixo pulam ele.
    if (k == SDLK_UP)
      foco = foco == LE_ENTRAR ? LE_SENHA : foco == LE_SENHA ? LE_EMAIL : foco == LE_MOSTRAR ? LE_EMAIL : LE_SEG;
    else if (k == SDLK_DOWN)
      foco = foco == LE_EMAIL ? LE_SENHA : LE_ENTRAR;
    else if (k == SDLK_RIGHT && foco == LE_SENHA) foco = LE_MOSTRAR;
    else if (k == SDLK_LEFT && foco == LE_MOSTRAR) foco = LE_SENHA;
    else if (ok) okEmail();
    return;
  }
  if (focoQr == 0) {
    if (k == SDLK_RIGHT || ok) abrirEmail();
    else if (k == SDLK_DOWN && temBotaoQr()) focoQr = 1;
    return;
  }
  if (k == SDLK_UP) focoQr = 0;
  else if (ok && temBotaoQr()) lgComecar();
}

void login_atualizar(float dt, Uint32 agora) {
  int i, r;
#ifdef NV_ANDROID
  arRepetirSeChegouChave();
#endif
  lgPasso((unsigned)agora);
  pulso += dt;
  teclado_atualizar(dt, agora);
  r = teclado_resultado();
  if (r != TECLADO_NADA && campoAberto >= 0) {
    int seguir = 0;
    if (campoAberto == LE_SENHA) senhaVisivel = !teclado_mascarado();
    if (r == TECLADO_PRONTO) {
      // PRONTO/ENTER AVANCA (#216): do e-mail direto para a senha, da senha
      // para Entrar. So com o controle, sao dois OK a menos.
      if (campoAberto == LE_EMAIL) {
        snprintf(email, sizeof email, "%s", teclado_texto());
        foco = LE_SENHA;
        seguir = 1;
      } else {
        snprintf(senha, sizeof senha, "%s", teclado_texto());
        foco = LE_ENTRAR;
      }
      aviso[0] = 0;
    }
    teclado_esquecer();
    campoAberto = -1;
    if (seguir) abrirCampo(LE_SENHA);
  }
  // Falhou: o foco vai para onde a pessoa conserta.
  // (O estado muda no fio do pedido, entre quadros: por isso a bandeira.)
  if (esperando && lgEstado() != SES_EMAIL) {
    esperando = 0;
    if (modo == LG_EMAIL && !lgLogada()) foco = LE_SENHA;
  }
  // O botao do QR nasce em foco (erro, codigo vencido); some, o foco volta.
  { int tem = temBotaoQr();
    if (tem && !tinhaBotao && modo == LG_QR) focoQr = 1;
    if (!tem) focoQr = 0;
    tinhaBotao = tem; }
  // TELA PARADA: so com a arte atras, o QR de pe e ninguem digitando.
  { int ms = ajustes_login_parado_ms();
    int pode = ms > 0 && ajustes_login_fundo() == 0 && modo == LG_QR && !teclado_aberto() &&
               !saidaDesde && (lgEstado() == SES_AGUARDANDO || lgEstado() == SES_PEDINDO);
    if (pode && (Sint32)(agora - ultimaTecla) >= ms) ocioso = 1;
    if (!pode) ocioso = 0;
    animOcioso += (ocioso ? 1.0f : -1.0f) * dt / 0.8f;
    animOcioso = animOcioso < 0.0f ? 0.0f : animOcioso > 1.0f ? 1.0f : animOcioso; }
  slide = anim_mola(slide, modo == LG_EMAIL ? 1.0f : 0.0f, dt, NV_MOLA_FOCO);
  for (i = 0; i < LE_N; i++)
    animFoco[i] = anim_mola(animFoco[i], modo == LG_EMAIL && foco == i && !teclado_aberto() ? 1.0f : 0.0f,
                            dt, NV_MOLA_FOCO);
  for (i = 0; i < 2; i++)
    animFocoQr[i] = anim_mola(animFocoQr[i], modo == LG_QR && focoQr == i ? 1.0f : 0.0f, dt, NV_MOLA_FOCO);
}

// --- desenho ----------------------------------------------------------------------
static float sat(float v) { return v < 0.0f ? 0.0f : v > 1.0f ? 1.0f : v; }
static float suave(float t) { t = sat(t); return 1.0f - (1.0f - t) * (1.0f - t) * (1.0f - t); }

// A peca `k` entra 110 ms depois da anterior: sobe 24 px e acende em 0,7 s.
static float entrada(int k, Uint32 agora, float *dy) {
  float t = entradaDesde ? (float)(Sint32)(agora - entradaDesde) - 250.0f - 110.0f * (float)k : 0.0f;
  float e = suave(t / 700.0f);
  if (dy) *dy = 24.0f * (1.0f - e);
  return e;
}

static void textoEm(TxtEstilo est, const char *s, int r, int g, int b, float x, float y, float a) {
  TxtLinha l = txt_linha(est, s, r, g, b, 255);
  txt_desenhar_alpha(l, x, y, a);
}

#ifdef NV_ANDROID
// Ken Burns do prototipo (app.css:39): cada arte roda a propria animacao de
// 14 s, linear, que comeca quando ela entra: scale(1.04 -> 1.14) e
// translate(0 -> -1.5%, -1%) com origem em 60% 40%. tau = idade da animacao
// em ms. Na fusao a arte que sai continua do mesmo tau (7000 + t da fusao),
// entao a escala dela e continua: 1.09 ao sair, 1.0914 ao fim da fusao.
// CSS aplica scale(s) translate(d): ponto -> o + s*(p - o + d), e a esquerda do
// retangulo vira o*(1-s) + s*d, de largura s*W.
#define LG_KB_MS 14000.0f
#define LG_ARTE_ESPERA 8000u   // sem textura por tanto tempo: pula para a proxima arte
static GfxRect arteRect(float tau) {
  float k = tau / LG_KB_MS, s = 1.04f + 0.10f * k;
  float ox = 0.60f * NV_TELA_W, oy = 0.40f * NV_TELA_H;
  float dx = -0.015f * NV_TELA_W * k, dy = -0.010f * NV_TELA_H * k;
  return (GfxRect){ ox * (1.0f - s) + s * dx, oy * (1.0f - s) + s * dy, NV_TELA_W * s, NV_TELA_H * s };
}
// O relogio da arte (t de desenharFundo), para a barra do modo parado andar na
// mesma fase: 0 = a arte em tela acabou de entrar; LG_ARTE_TROCA = vai trocar.
static Uint32 arteFaseMs;
#endif

#ifdef NV_ANDROID
// A ARTE NA TV. Cada arte tem o PROPRIO relogio, que so comeca quando a textura
// dela existe (T019): a fusao de 1,6 s, o Ken Burns e a barra do modo parado
// contam daquele quadro. Antes, o relogio era o do ciclo e a textura chegava
// tarde: a arte nova entrava ja com parte da opacidade, de um quadro para o
// outro. Enquanto a nova nao chega, a anterior segue em tela, no zoom em que
// estava. Cada arte fica 7 s a partir do quadro em que entrou.
static int desenharArteTV(Uint32 agora, float a, int n) {
  static int iniciado, cur, ant, pronta, fadeBg;
  static Uint32 ini, iniAnt, ultQuadro, desdeCur;
  char u0[200], u1[200], un[200];
  GLuint t0 = 0, t1;
  float f, kn, ko;
  // Voltou de outra tela (ou de um engasgo longo): recomeca do 1.o quadro.
  if (!iniciado || (Sint32)(agora - ultQuadro) > 3000) {
    iniciado = 1; cur = 0; ant = -1; pronta = 0; fadeBg = 0; ini = iniAnt = 0; desdeCur = agora;
  }
  ultQuadro = agora;
  if (cur >= n) cur = 0;
  if (ant >= n) ant = -1;
  if (pronta && n > 1 && (Uint32)(agora - ini) >= LG_ARTE_TROCA) {
    ant = cur; iniAnt = ini; cur = (cur + 1) % n; pronta = 0; desdeCur = agora;
  } else if (!pronta && n > 1 && (Uint32)(agora - desdeCur) >= LG_ARTE_ESPERA) {
    // A textura de `cur` nao veio (404, decode, cache): pula para a proxima e
    // reinicia a espera. `ant` fica como esta, em tela, no zoom ja no limite.
    cur = (cur + 1) % n; desdeCur = agora;
  }
  pthread_mutex_lock(&arTrava);
  snprintf(u1, sizeof u1, "%s", arFundo[cur]);
  snprintf(u0, sizeof u0, "%s", ant >= 0 ? arFundo[ant] : "");
  snprintf(un, sizeof un, "%s", arFundo[(cur + 1) % n]);
  pthread_mutex_unlock(&arTrava);
  t1 = tex_obter_larg(u1, NV_TELA_W);
  if (t1 && !pronta) { pronta = 1; ini = agora; fadeBg = ant < 0; }
  arteFaseMs = pronta ? (Uint32)(agora - ini) : 0u;
  f = pronta ? sat((float)(Uint32)(agora - ini) / LG_ARTE_FUSAO) : 0.0f;
  // A proxima ja vai sendo pedida: o ponto de troca nao espera o decode.
  if (n > 1 && pronta && (Uint32)(agora - ini) >= 3000u) (void)tex_obter_larg(un, NV_TELA_W);
  if (ant >= 0) {
    t0 = tex_obter_larg(u0, NV_TELA_W);
    if (pronta && f >= 1.0f) ant = -1;   // a fusao acabou: solta a anterior
  }
  if (t0 && ant >= 0) {
    ko = (float)(Uint32)(agora - iniAnt);
    if (ko > LG_KB_MS) ko = LG_KB_MS;
    gfx_tex_aspect_atual = tex_aspecto(u0);
    gfx_rect(arteRect(ko), t0, GFX_CARD, 0, 0, 0, 0, 0, 0, 0, a);
    gfx_tex_aspect_atual = 0;
  }
  if (!t1) return t0 && ant >= 0 ? ant : -1;
  kn = (float)(Uint32)(agora - ini);
  if (kn > LG_KB_MS) kn = LG_KB_MS;
  gfx_tex_aspect_atual = tex_aspecto(u1);
  gfx_rect(arteRect(kn), t1, GFX_CARD, 0, 0, 0, 0, 0, 0, 0, a * (fadeBg || t0 ? f : 1.0f));
  gfx_tex_aspect_atual = 0;
  return cur;
}
#endif

// O FUNDO: arte em alta (fusao de 1,4 s a cada 7 s, zoom lento), o simbolo
// em grande escala, ou grafite liso. Devolve o indice da arte em tela (-1 sem).
static int desenharFundo(Uint32 agora, float a) {
  int tipo = ajustes_login_fundo(), n;
#ifndef NV_ANDROID
  int i1 = -1, i0;
#endif
  GfxRect tela = { 0, 0, NV_TELA_W, NV_TELA_H };
#ifdef NV_ANDROID
  arteFaseMs = 0;
#endif
  gfx_cor(tela, 0.0f, 0.027f, 0.027f, 0.035f, 1.0f);
  if (tipo == 2) {
    gfx_cor(tela, 0.0f, 0.075f, 0.075f, 0.086f, a);
    return -1;
  }
  if (tipo == 1) {
    const char *cam = logoapp_caminho(logoapp_atual(), LOGO_F_SIMBOLO);
    GLuint t = cam ? tex_obter_larg(cam, 1100.0f) : 0;
    float ciclo = (float)(agora % 40000u) / 40000.0f;
    float z = 1.0f + 0.06f * (0.5f - 0.5f * cosf(ciclo * 6.2831853f));
    gfx_cor(tela, 0.0f, 0.035f, 0.035f, 0.043f, a);
    if (t) {
      float asp = tex_aspecto(cam), h = 1030.0f * z, w = h * (asp > 0.0f ? asp : 1.0f);
      gfx_tex_aspect_atual = 0.0f;
      gfx_rect((GfxRect){ -150.0f - (w - 1030.0f) * 0.5f, 50.0f - (h - 1030.0f) * 0.5f, w, h }, t, GFX_TEXTO,
               0, 0, 0, 0.0f, 1, 1, 1, 0.12f * a);
    }
    return -1;
  }
  if (!login_fundo_desenhar(a)) gfx_cor(tela, 0.0f, NV_COR_FUNDO_R, NV_COR_FUNDO_G, NV_COR_FUNDO_B, a);
  pthread_mutex_lock(&arTrava);
  n = arN;
  pthread_mutex_unlock(&arTrava);
  if (!n) return -1;
#ifdef NV_ANDROID
  return desenharArteTV(agora, a, n);
#else
  { static Uint32 desde;
    Uint32 t;
    float f, z1;
    char u0[200], u1[200];
    GLuint t0, t1;
    if (!desde) desde = agora;
    t = agora - desde;
    i1 = (int)(t / LG_ARTE_TROCA) % n;
    i0 = (i1 + n - 1) % n;
    pthread_mutex_lock(&arTrava);
    snprintf(u0, sizeof u0, "%s", arFundo[i0]);
    snprintf(u1, sizeof u1, "%s", arFundo[i1]);
    pthread_mutex_unlock(&arTrava);
    f = sat((float)(t % LG_ARTE_TROCA) / LG_ARTE_FUSAO);
    z1 = 1.0f + 0.06f * (float)(t % LG_ARTE_TROCA) / (float)(LG_ARTE_TROCA + (Uint32)LG_ARTE_FUSAO);
    t1 = tex_obter_larg(u1, NV_TELA_W);
    t0 = t >= LG_ARTE_TROCA && n > 1 ? tex_obter_larg(u0, NV_TELA_W) : 0;
    if (t0 && f < 1.0f) {
      GfxRect r = { (NV_TELA_W - NV_TELA_W * 1.06f) * 0.5f, (NV_TELA_H - NV_TELA_H * 1.06f) * 0.5f, NV_TELA_W * 1.06f, NV_TELA_H * 1.06f };
      gfx_tex_aspect_atual = tex_aspecto(u0);
      gfx_rect(r, t0, GFX_CARD, 0, 0, 0, 0, 0, 0, 0, a);
      gfx_tex_aspect_atual = 0;
    }
    if (!t1) return t0 ? i0 : -1;
    {
      GfxRect r = { (NV_TELA_W - NV_TELA_W * z1) * 0.5f, (NV_TELA_H - NV_TELA_H * z1) * 0.5f, NV_TELA_W * z1, NV_TELA_H * z1 };
      gfx_tex_aspect_atual = tex_aspecto(u1);
      gfx_rect(r, t1, GFX_CARD, 0, 0, 0, 0, 0, 0, 0, a * (t < LG_ARTE_TROCA || t0 ? f : 1.0f));
      gfx_tex_aspect_atual = 0; }
  }
  return i1;
#endif
}

// O LOGO do titulo em tela (ou o nome escrito), alinhado a direita em xDir.
static float logoTitulo(int i, float xDir, float yBase, float h, float a) {
  char lg[200], nome[120];
  GLuint t;
  if (i < 0) return 0.0f;
  pthread_mutex_lock(&arTrava);
  snprintf(lg, sizeof lg, "%s", arLogo[i]);
  snprintf(nome, sizeof nome, "%s", arNome[i]);
  pthread_mutex_unlock(&arTrava);
  t = lg[0] ? tex_obter_larg(lg, 500.0f) : 0;
  if (t) {
    float asp = tex_aspecto(lg), w = h * (asp > 0.0f ? asp : 3.0f);
    if (w > 520.0f) { h *= 520.0f / w; w = 520.0f; }
    gfx_tex_aspect_atual = 0.0f;
    gfx_rect((GfxRect){ xDir - w, yBase - h, w, h }, t, GFX_TEXTO, 0, 0, 0, 0.0f, 1, 1, 1, a);
    return w;
  }
  if (nome[0]) {
    TxtLinha l = txt_linha_corta(TXT_R8_34B, nome, 243, 242, 239, 255, 520.0f);
    txt_desenhar_alpha(l, xDir - (float)l.w, yBase - (float)l.h, a);
    return (float)l.w;
  }
  return 0.0f;
}

// O SELETOR Codigo QR | E-mail e senha: trilho de vidro, a pilula clara anda
// entre os dois (slide) e ganha um halo quando o foco esta nele.
static void desenharSeletor(float x, float y, float kFoco, float a) {
  static const char *ROT[2] = { "Código QR", "E-mail e senha" };
  static const char *ICO[2] = { "aj_qr-code", "aj_mail" };
  float w[2], xs[2], ix, iw, tot;
  int i;
  for (i = 0; i < 2; i++) w[i] = 30.0f + 24.0f + 12.0f + (float)txt_largura(TXT_R8_23S, i18n(ROT[i])) + 30.0f;
  tot = 6.0f + w[0] + w[1] + 6.0f;
  xs[0] = x + 6.0f; xs[1] = xs[0] + w[0];
  gfx_cor((GfxRect){ x, y, tot, LG_SEG_H }, 0.5f, 1, 1, 1, 0.07f * a);
  gfx_anel((GfxRect){ x, y, tot, LG_SEG_H }, 0.5f, 1.0f, 1, 1, 1, 0.08f * a);
  ix = anim_mistura(xs[0], xs[1], slide);
  iw = anim_mistura(w[0], w[1], slide);
  if (kFoco > 0.01f)
    gfx_cor((GfxRect){ ix - 4.0f, y + 2.0f, iw + 8.0f, 68.0f }, 0.5f, 0.949f, 0.949f, 0.957f, 0.25f * kFoco * a);
  gfx_cor((GfxRect){ ix, y + 6.0f, iw, 60.0f }, 0.5f, 0.949f, 0.949f, 0.957f, a);
  for (i = 0; i < 2; i++) {
    float on = i == 0 ? 1.0f - slide : slide;
    int c = (int)anim_mistura(169.0f, 17.0f, on);
    float cf = (float)c / 255.0f;
    TxtLinha l = txt_linha(TXT_R8_23S, ROT[i], c, c, c + (on < 0.5f ? 8 : 0), 255);
    gfx_icone((GfxRect){ xs[i] + 30.0f, y + 24.0f, 24.0f, 24.0f }, ICO[i], cf, cf, cf, a);
    txt_desenhar_alpha(l, xs[i] + 30.0f + 24.0f + 12.0f, y + (LG_SEG_H - (float)l.h) * 0.5f, a);
    ponteiro_alvo(xs[i], y, w[i], LG_SEG_H, ptSeg, NULL, i, 0);
  }
}

// Os tres passos, empilhados: o atual aceso, os feitos com ✓ verde.
static float desenharPassos(int passo, float x, float y, float a) {
  static const char *P[3] = { "Aponte a câmera", "Confirme no celular", "Pronto na TV" };
  int i;
  for (i = 0; i < 3; i++) {
    int on = i == passo, feito = i < passo;
    float yy = y + (float)i * 54.0f;
    GfxRect d = { x, yy, 40.0f, 40.0f };
    char n[4];
    int c = on ? 242 : feito ? 201 : 141;
    if (on) gfx_cor(d, 0.5f, 0.949f, 0.949f, 0.957f, a);
    else if (feito) gfx_cor(d, 0.5f, 0.173f, 0.227f, 0.173f, a);
    else gfx_cor(d, 0.5f, 1, 1, 1, 0.10f * a);
    if (feito) gfx_icone((GfxRect){ x + 10.0f, yy + 10.0f, 20.0f, 20.0f }, "aj_check", 0.576f, 0.788f, 0.561f, a);
    else {
      TxtLinha nl;
      snprintf(n, sizeof n, "%d", i + 1);
      nl = txt_linha(TXT_R8_19B, n, on ? 17 : 169, on ? 17 : 169, on ? 17 : 177, 255);
      txt_desenhar_alpha(nl, x + (40.0f - (float)nl.w) * 0.5f, yy + (40.0f - (float)nl.h) * 0.5f, a);
    }
    { TxtLinha tl = txt_linha(TXT_R8_26M, P[i], c, c, c + 2 > 255 ? 255 : c + 2, 255);
      txt_desenhar_alpha(tl, x + 56.0f, yy + (40.0f - (float)tl.h) * 0.5f, a); }
  }
  return 3.0f * 40.0f + 2.0f * 14.0f;
}

// Anel de 12 pontos ESCUROS (sobre o ladrilho claro ou o botao claro).
static void anelEscuro(float cx, float cy, float d, Uint32 agora, float a) {
  int k, giro = (int)((agora / 83u) % 12u);
  for (k = 0; k < 12; k++) {
    float ang = (k / 12.0f) * 6.2831853f, rp = d / 12.0f, ra = d * 0.5f - rp;
    float op = 0.15f + 0.85f * (float)(((12 - k) + giro) % 12) / 11.0f;
    gfx_cor((GfxRect){ cx + sinf(ang) * ra - rp, cy - cosf(ang) * ra - rp, rp * 2.0f, rp * 2.0f }, 0.5f,
            0.067f, 0.067f, 0.067f, op * a);
  }
}

// A linha de estado: ponto (ou anel) e a frase.
static void linhaEstado(int tipo, const char *frase, float x, float y, float w, Uint32 agora, float a) {
  // tipo: 0 espera (pulsa), 1 andando (anel), 2 ok, 3 aviso, 4 erro
  float r = 0.949f, g = 0.949f, b = 0.957f, pul = 1.0f;
  int tr = 242, tg = 242, tb = 244;
  if (tipo == 1) plrui_anel_solto(x + 12.0f, y + 20.0f, 26.0f, agora, a);
  else {
    if (tipo == 0) pul = 0.4f + 0.6f * (0.5f + 0.5f * sinf(pulso * 3.14159f));
    if (tipo == 2) { r = 0.576f; g = 0.788f; b = 0.561f; }
    if (tipo == 3) { r = 0.902f; g = 0.765f; b = 0.416f; }
    if (tipo == 4) { r = 0.898f; g = 0.404f; b = 0.373f; tr = 255; tg = 179; tb = 173; }
    gfx_cor((GfxRect){ x + 5.0f, y + 13.0f, 14.0f, 14.0f }, 0.5f, r, g, b, pul * a);
  }
  txt_bloco(TXT_R8_26S, frase, tr, tg, tb, x + 38.0f, y + 2.0f, w - 38.0f, 34.0f, a, 2);
}

// Botao do painel: cheio e claro no foco, vidro fora dele.
static void botao(GfxRect r, const char *rot, float k, int andando, Uint32 agora, float a,
                  PonteiroFn focar, int i) {
  int tom = (int)anim_mistura(242.0f, 17.0f, k);
  TxtLinha t = txt_linha(TXT_R8_26B, rot, tom, tom, tom, 255);
  float c = anim_mistura(1.0f, 0.949f, k);
  gfx_cor(r, 0.5f, c, c, anim_mistura(1.0f, 0.957f, k), anim_mistura(0.10f, 1.0f, k) * a);
  if (andando) {
    float w = 34.0f + 14.0f + (float)t.w, x0 = r.x + (r.w - w) * 0.5f;
    if (k > 0.5f) anelEscuro(x0 + 17.0f, r.y + r.h * 0.5f, 30.0f, agora, a);
    else plrui_anel_solto(x0 + 17.0f, r.y + r.h * 0.5f, 30.0f, agora, a);
    txt_desenhar_alpha(t, x0 + 48.0f, r.y + (r.h - (float)t.h) * 0.5f, a);
  } else txt_desenhar_alpha(t, r.x + (r.w - (float)t.w) * 0.5f, r.y + (r.h - (float)t.h) * 0.5f, a);
  if (focar) ponteiro_alvo(r.x, r.y, r.w, r.h, focar, NULL, i, 0);
}

// O endereco em texto (saida de quem nao tem camera), quebrado por caractere:
// a URL nao tem espacos.
static void endereco(const char *url, float x, float y, float w, float a) {
  const char *s = url;
  char linha[128];
  int cw, por, n = 0;
  if (!strncmp(s, "https://", 8)) s += 8; else if (!strncmp(s, "http://", 7)) s += 7;
  cw = txt_largura(TXT_LOGIN_END, "0");
  por = cw > 0 ? (int)(w / (float)cw) : 40;
  if (por < 8) por = 8;
  if (por > (int)sizeof linha - 1) por = (int)sizeof linha - 1;
  while (*s && n < 3) {
    snprintf(linha, (size_t)por + 1, "%s", s);
    { TxtLinha l = txt_linha(TXT_LOGIN_END, linha, 154, 154, 163, 255);
      txt_desenhar_alpha(l, x, y + (float)n * 28.0f, a); }
    s += strlen(linha); n++;
  }
}

// O PAINEL DO QR: ladrilho a esquerda (sem o contorno de validade), passos,
// estado, endereco e o botao do erro a direita.
static void painelQr(float x, float y, Uint32 agora, float a) {
  SesEstado st = lgEstado();
  float T = LG_QR_LADO + 2.0f * LG_QR_PAD, xd = x + T + 44.0f, wd = LG_W - T - 44.0f, yd = y + 6.0f;
  GfxRect tile = { x, y, T, T };
  int passo = 0, tipo = 0;
  const char *frase = "Aguardando a autorização…";
  int vencido = codigoVencido(), erro = (st == SES_ERRO || st == SES_DESLOGADO) && !vencido;
  float okA = saidaDesde ? suave((float)(agora - saidaDesde) / 350.0f) : 0.0f;
  if (a <= 0.003f) return;
  if (st == SES_PEDINDO) { tipo = 1; frase = "Preparando o código…"; }
  else if (st == SES_TROCANDO) { tipo = 1; passo = 2; frase = "Autorizado. Entrando…"; }
  else if (st == SES_LOGADO || lgLogada()) { tipo = 2; passo = 3; frase = "Pronto."; }
  else if (vencido) { tipo = 3; frase = "O código expirou. OK gera outro."; }
  else if (erro) { tipo = 4; frase = lgErro()[0] ? lgErro() : "Não consegui falar com o servidor."; }
  // O ladrilho claro.
  gfx_cor(tile, 20.0f / T, 0.957f, 0.957f, 0.949f, (erro || st == SES_PEDINDO ? 0.96f : 1.0f) * a);
  if (st == SES_PEDINDO) anelEscuro(x + T * 0.5f, y + T * 0.5f, 52.0f, agora, a);
  else if (erro) gfx_icone((GfxRect){ x + T * 0.5f - 45.0f, y + T * 0.5f - 45.0f, 90.0f, 90.0f }, "aj_cloud-off",
                           0.416f, 0.416f, 0.447f, a);
  else {
    gerarTexQr(lgUrl());
    if (texQr) {
      gfx_tex_aspect_atual = 0.0f;   // 1:1, sem recorte
      gfx_rect((GfxRect){ x + LG_QR_PAD, y + LG_QR_PAD, LG_QR_LADO, LG_QR_LADO }, texQr, GFX_SNAP, 0,
               0.0f, 0.0f, 0.0f, 0, 0, 0, (vencido ? 0.18f : 1.0f) * a);
    }
    // Vencido: o QR some sob um veu claro (no prototipo, desfocado).
    if (vencido) gfx_cor(tile, 20.0f / T, 0.957f, 0.957f, 0.949f, 0.55f * a);
  }
  // ✓ sobre o QR ao entrar.
  if (okA > 0.0f || st == SES_LOGADO) {
    float k = saidaDesde ? okA : 1.0f;
    gfx_cor(tile, 20.0f / T, 0.957f, 0.957f, 0.949f, 0.94f * k * a);
    gfx_icone((GfxRect){ x + T * 0.5f - 60.0f, y + T * 0.5f - 60.0f, 120.0f, 120.0f }, "aj_check",
              0.067f, 0.067f, 0.067f, k * a);
  }
  // A coluna da direita.
  yd += desenharPassos(passo, xd, yd, a) + 28.0f;
  linhaEstado(tipo, frase, xd, yd, wd, agora, a);
  yd += 40.0f + 22.0f;
  if (!erro && st != SES_PEDINDO) { endereco(lgUrl(), xd, yd, wd, a); yd += 2.0f * 28.0f + 22.0f; }
  else yd += 0.0f;
  if (temBotaoQr())
    botao((GfxRect){ xd, yd, 340.0f, LG_BOTAO_H }, vencido ? "Gerar outro código" : "Tentar de novo",
          animFocoQr[1], 0, agora, a, ptFocoQr, 1);
}

// Campo do painel de e-mail: rotulo em cima, caixa com o valor (ou pontos).
static float campo(float x, float y, int i, const char *rotulo, const char *valor, const char *dica,
                   int oculto, float a) {
  float k = animFoco[i];
  GfxRect cx = { x, y + 29.0f, LG_W, LG_CAMPO_H };
  TxtLinha r = txt_linha(TXT_R8_19S, rotulo, 141, 141, 150, 255);
  txt_desenhar_alpha(r, x, y, a);
  gfx_cor(cx, 20.0f / LG_CAMPO_H, 1, 1, 1, anim_mistura(0.07f, 0.12f, k) * a);
  gfx_anel(cx, 20.0f / LG_CAMPO_H, anim_mistura(1.0f, 3.0f, k), 1, 1, 1, anim_mistura(0.12f, 0.95f, k) * a);
  ponteiro_alvo(cx.x, y, cx.w, cx.h + 29.0f, ptFocoEmail, NULL, i, 0);
  { float larg = cx.w - 52.0f - (i == LE_SENHA ? 150.0f : 0.0f);
    if (valor[0]) {
      char pontos[TECLADO_LONGO * 3 + 1];
      TxtLinha t;
      if (oculto) {
        size_t j, n = strlen(valor);
        for (j = 0; j < n && j < TECLADO_LONGO; j++) memcpy(pontos + j * 3, "\xE2\x80\xA2", 3);
        pontos[j * 3] = 0;
      }
      // O valor e da pessoa; txt_linha procura traducao, e um e-mail nunca casa.
      t = txt_linha(TXT_R8_26M, oculto ? pontos : valor, 242, 242, 244, 255);
      gfx_recorte_empilhar();
      gfx_recorte_cruzar(cx.x + 26.0f, cx.y, larg, cx.h);
      txt_desenhar_alpha(t, cx.x + 26.0f - (t.w > larg ? t.w - larg : 0.0f), cx.y + (cx.h - t.h) * 0.5f, a);
      gfx_recorte_desempilhar();
    } else {
      TxtLinha t = txt_linha(TXT_R8_26M, dica, 125, 125, 134, 255);
      txt_desenhar_alpha(t, cx.x + 26.0f, cx.y + (cx.h - t.h) * 0.5f, a);
    } }
  return 29.0f + LG_CAMPO_H + 18.0f;
}

static void painelEmail(float x, float y, Uint32 agora, float a) {
  SesEstado st = lgEstado();
  const char *falha = lgErroEmail();
  if (a <= 0.003f) return;
  y += campo(x, y, LE_EMAIL, "E-MAIL", email, "seu@email.com", 0, a);
  { float yS = y;
    y += campo(x, y, LE_SENHA, "SENHA", senha, "Senha", !senhaVisivel, a);
    // MOSTRAR/OCULTAR dentro do campo, a direita (como nos sites).
    { float k = animFoco[LE_MOSTRAR];
      TxtLinha t = txt_linha(TXT_R8_19S, senhaVisivel ? "Ocultar" : "Mostrar",
                             (int)anim_mistura(201, 17, k), (int)anim_mistura(201, 17, k), (int)anim_mistura(207, 17, k), 255);
      GfxRect b = { x + LG_W - 22.0f - (float)t.w - 32.0f, yS + 29.0f + (LG_CAMPO_H - 40.0f) * 0.5f, (float)t.w + 32.0f, 40.0f };
      gfx_cor(b, 0.5f, 1, 1, 1, anim_mistura(0.08f, 0.95f, k) * a);
      txt_desenhar_alpha(t, b.x + 16.0f, b.y + (b.h - (float)t.h) * 0.5f, a);
      ponteiro_alvo(b.x, b.y, b.w, b.h, ptFocoEmail, NULL, LE_MOSTRAR, 0); } }
  botao((GfxRect){ x, y, LG_W, LG_BOTAO_H }, st == SES_EMAIL ? "Entrando…" : "Entrar",
        st == SES_EMAIL ? 1.0f : animFoco[LE_ENTRAR], st == SES_EMAIL, agora, a, ptFocoEmail, LE_ENTRAR);
  y += LG_BOTAO_H + 18.0f;
  { const char *msg = aviso[0] ? aviso : (st != SES_EMAIL && falha[0] ? falha : NULL);
    if (msg) {
      gfx_icone((GfxRect){ x, y + 2.0f, 26.0f, 26.0f }, "aj_triangle-alert", 0.898f, 0.404f, 0.373f, a);
      // A falha do servidor ja vem traduzida de sessao.c; o aviso local passa
      // pela traducao em txt_bloco.
      txt_bloco(TXT_R8_22M, msg, 255, 179, 173, x + 40.0f, y, LG_W - 40.0f, 31.0f, a, 2);
    }
    y += 32.0f + 18.0f; }
  textoEm(TXT_R8_19M, "Os campos abrem o teclado da TV, com ditado e o celular.", 125, 125, 134, x, y, a);
}

// TELA PARADA: faixas de cinema, o logo do titulo com a barra do tempo dele e o
// cartao "Entrar no Nuvio World · Aperte qualquer tecla".
static void desenharParado(int i, Uint32 agora, float k) {
  float h = 96.0f * suave(k), e = suave((k - 0.35f) / 0.65f);
  if (k <= 0.0f) return;
  gfx_cor((GfxRect){ 0, 0, NV_TELA_W, h }, 0.0f, 0, 0, 0, 1.0f);
  gfx_cor((GfxRect){ 0, NV_TELA_H - h, NV_TELA_W, h }, 0.0f, 0, 0, 0, 1.0f);
  if (e <= 0.0f) return;
  { float yb = NV_TELA_H - 150.0f + 16.0f * (1.0f - e), x = LG_X;
#ifdef NV_ANDROID
    float fr = (float)(arteFaseMs % LG_ARTE_TROCA) / (float)LG_ARTE_TROCA;   // a fase da arte
#else
    float fr = (float)(agora % LG_ARTE_TROCA) / (float)LG_ARTE_TROCA;
#endif
    gfx_veu_css((GfxRect){ 0, NV_TELA_H * 0.45f, NV_TELA_W, NV_TELA_H * 0.55f }, 0, 0.0f, 1.0f, 0.55f * e);
    gfx_cor((GfxRect){ x, yb - 4.0f, 420.0f, 4.0f }, 0.5f, 1, 1, 1, 0.2f * e);
    gfx_cor((GfxRect){ x, yb - 4.0f, 420.0f * fr, 4.0f }, 0.5f, 0.949f, 0.949f, 0.957f, e);
    { char lg[200]; GLuint t;
      pthread_mutex_lock(&arTrava);
      snprintf(lg, sizeof lg, "%s", i >= 0 ? arLogo[i] : "");
      pthread_mutex_unlock(&arTrava);
      t = lg[0] ? tex_obter_larg(lg, 500.0f) : 0;
      if (t) {
        float asp = tex_aspecto(lg), lh = 110.0f, lw = lh * (asp > 0.0f ? asp : 3.0f);
        if (lw > 560.0f) { lh *= 560.0f / lw; lw = 560.0f; }
        gfx_tex_aspect_atual = 0.0f;
        gfx_rect((GfxRect){ x, yb - 22.0f - lh, lw, lh }, t, GFX_TEXTO, 0, 0, 0, 0.0f, 1, 1, 1, e);
        textoEm(TXT_R8_15B, "EM ALTA", 255, 255, 255, x, yb - 22.0f - lh - 30.0f, 0.7f * e);
      } else if (i >= 0) {
        char nome[120];
        TxtLinha l;
        pthread_mutex_lock(&arTrava);
        snprintf(nome, sizeof nome, "%s", arNome[i]);
        pthread_mutex_unlock(&arTrava);
        l = txt_linha_corta(TXT_R8_64X, nome, 243, 242, 239, 255, 900.0f);
        txt_desenhar_alpha(l, x, yb - 22.0f - (float)l.h, e);
        textoEm(TXT_R8_15B, "EM ALTA", 255, 255, 255, x, yb - 22.0f - (float)l.h - 30.0f, 0.7f * e);
      } } }
  { float e2 = suave((k - 0.6f) / 0.4f);
    TxtLinha t1 = txt_linha(TXT_R8_24B, "Entrar no Nuvio World", 242, 242, 244, 255);
    TxtLinha t2 = txt_linha(TXT_R8_19M, "Aperte qualquer tecla", 169, 169, 177, 255);
    float w = 18.0f + 56.0f + 20.0f + (float)(t1.w > t2.w ? t1.w : t2.w) + 26.0f, hh = 92.0f;
    GfxRect c = { NV_TELA_W - LG_X - w, NV_TELA_H - 130.0f - hh + 16.0f * (1.0f - e2), w, hh };
    if (e2 <= 0.0f) return;
    gfx_cor(c, 26.0f / hh, 0.055f, 0.055f, 0.063f, 0.82f * e2);
    gfx_anel(c, 26.0f / hh, 1.0f, 1, 1, 1, 0.10f * e2);
    { const char *cam = logoapp_caminho(logoapp_atual(), LOGO_F_SIMBOLO);
      GLuint t = cam ? tex_obter_larg(cam, 56.0f) : 0;
      if (t) { gfx_tex_aspect_atual = 0.0f;
        gfx_rect((GfxRect){ c.x + 18.0f, c.y + 18.0f, 56.0f, 56.0f }, t, GFX_TEXTO, 0, 0, 0, 0.0f, 1, 1, 1, e2); } }
    txt_desenhar_alpha(t1, c.x + 94.0f, c.y + 18.0f, e2);
    txt_desenhar_alpha(t2, c.x + 94.0f, c.y + 18.0f + (float)t1.h + 4.0f, e2); }
}

void login_desenhar(Uint32 agora) {
  int iArte;
  float aCol, sai = 0.0f, oc;
  if (!entradaDesde) entradaDesde = agora;
  if (saidaDesde) sai = suave(((float)(Sint32)(agora - saidaDesde) - 900.0f) / 500.0f);
  oc = suave(animOcioso);

  iArte = desenharFundo(agora, 1.0f);
  // O veu da coluna (e o de baixo, para a legenda): some quase todo parado.
  { GfxRect tela = { 0, 0, NV_TELA_W, NV_TELA_H };
    float v = (1.0f - 0.85f * oc);
    // Como no prototipo: ~90% ate um terco da tela, zerando perto de 80%.
    gfx_cor((GfxRect){ 0, 0, NV_TELA_W * 0.32f, NV_TELA_H }, 0.0f, 0.027f, 0.027f, 0.035f, 0.90f * v);
    gfx_veu_css((GfxRect){ NV_TELA_W * 0.32f - 1.0f, 0, NV_TELA_W * 0.48f, NV_TELA_H }, 2, 0.0f, 1.0f, 0.90f * v);
    gfx_veu_css(tela, 0, 0.0f, 0.35f, 0.70f * v);
    if (sai > 0.0f) gfx_cor(tela, 0.0f, 0.027f, 0.027f, 0.035f, sai); }
  // A tela inteira e a camada: nada de tras recebe toque.
  ponteiro_camada();
  ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, NULL, 0, 0);

  aCol = (1.0f - oc) * (1.0f - sai);
  { float dx = -60.0f * oc, dy, e;
    // Logo horizontal.
    e = entrada(0, agora, &dy);
    { const char *cam = logoapp_caminho(logoapp_atual(), LOGO_F_HORIZONTAL);
      GLuint t = cam ? tex_obter_larg(cam, 300.0f) : 0;
      if (t) {
        float asp = tex_aspecto(cam), w = 54.0f * (asp > 0.0f ? asp : 3.2f);
        gfx_tex_aspect_atual = 0.0f;
        gfx_rect((GfxRect){ LG_X + dx, 80.0f + dy, w, 54.0f }, t, GFX_TEXTO, 0, 0, 0, 0.0f, 1, 1, 1, e * aCol);
      } else logoapp_marca((GfxRect){ LG_X + dx, 72.0f + dy, 72.0f, 72.0f }, e * aCol); }
    e = entrada(1, agora, &dy);
    txt_bloco(TXT_R8_76X, "Entrar na sua conta", 255, 255, 255, LG_X + dx, 210.0f + dy, 470.0f, 80.0f, e * aCol, 2);
    e = entrada(2, agora, &dy);
    txt_bloco(TXT_R8_26M, "Seus Salvos, perfis e amigos, do jeito que você deixou.", 185, 185, 192,
              LG_X + dx, 392.0f + dy, 760.0f, 38.0f, e * aCol, 2);
    e = entrada(3, agora, &dy);
    if (!lgNuvem()) {
      // Este caso e de COMPILACAO, nao do usuario: o pacote saiu sem a
      // configuracao do servidor. Dizer "erro ao entrar" mandaria a pessoa tentar
      // de novo para sempre contra algo que nunca vai funcionar.
      textoEm(TXT_R8_30B, "Este pacote foi montado sem servidor.", 255, 179, 173, LG_X + dx, LG_SEG_Y + dy, e * aCol);
      txt_bloco(TXT_R8_24R, "Quem gerou o .ipk precisa informar a URL e a chave do projeto.", 185, 185, 192,
                LG_X + dx, LG_SEG_Y + 56.0f + dy, LG_W, 34.0f, e * aCol, 2);
    } else {
      float a = e * aCol, desl = slide * (LG_W + 80.0f);
      desenharSeletor(LG_X + dx, LG_SEG_Y + dy,
                      modo == LG_EMAIL ? animFoco[LE_SEG] : animFocoQr[0], a);
      gfx_recorte_empilhar();
      gfx_recorte_cruzar(LG_X + dx - 8.0f, LG_CONT_Y - 8.0f + dy, LG_W + 16.0f, NV_TELA_H - LG_CONT_Y);
      painelQr(LG_X + dx - desl, LG_CONT_Y + dy, agora, a * (1.0f - slide));
      painelEmail(LG_X + dx + (LG_W + 80.0f) - desl, LG_CONT_Y + dy, agora, a * slide);
      gfx_recorte_desempilhar();
    }
    // A legenda do titulo em tela, embaixo a direita.
    e = entrada(4, agora, &dy);
    if (iArte >= 0) {
      float aL = e * (1.0f - oc) * (1.0f - sai);
      if (logoTitulo(iArte, NV_TELA_W - LG_X, NV_TELA_H - 90.0f - 30.0f + dy, 64.0f, 0.92f * aL) > 0.0f) {
        TxtLinha l = txt_linha(TXT_R8_15B, "EM ALTA", 255, 255, 255, 255);
        txt_desenhar_alpha(l, NV_TELA_W - LG_X - (float)l.w, NV_TELA_H - 90.0f - 18.0f + dy, 0.6f * aL);
      }
    }
  }
  if (oc > 0.0f) desenharParado(iArte, agora, animOcioso);
  // A SAIDA: o simbolo volta ao centro e fica ate a escolha de perfil.
  if (sai > 0.0f) {
    const char *cam = logoapp_caminho(logoapp_atual(), LOGO_F_SIMBOLO);
    GLuint t = cam ? tex_obter_larg(cam, 220.0f) : 0;
    if (t) {
      float z = anim_mistura(1.25f, 1.0f, sai), l = 200.0f * z;
      gfx_tex_aspect_atual = 0.0f;
      gfx_rect((GfxRect){ (NV_TELA_W - l) * 0.5f, (NV_TELA_H - l) * 0.5f, l, l }, t, GFX_TEXTO, 0, 0, 0, 0.0f,
               1, 1, 1, sai);
    }
  }
  teclado_desenhar(agora);
}

// Entrou: a tela segura a troca ate a saida terminar ("Pronto." + simbolo).
int login_concluido(void) {
  if (!lgLogada()) return 0;
  if (!telaAtiva) return 1;
  if (!saidaDesde) { saidaDesde = SDL_GetTicks(); if (!saidaDesde) saidaDesde = 1; }
  if ((Sint32)(SDL_GetTicks() - saidaDesde) < (Sint32)LG_SAIDA_MS) return 0;
  telaAtiva = 0;
  return 1;
}
