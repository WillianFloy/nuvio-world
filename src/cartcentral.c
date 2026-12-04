// Ver cartcentral.h.
#include "cartcentral.h"
#include "ajustes.h"
#include "anim.h"
#include "gfx.h"
#include "idioma.h"
#include "layout.h"
#include "ponteiro.h"
#include "text.h"
#include "v7.h"
#include "escala.h"
#include <stdio.h>
#include <string.h>

#define CC_W        980.0f
#define CC_PAD       48.0f
#define CC_ICO       72.0f
#define CC_RAIO      20.0f    // o raio dos cartoes World (ilha, modal)
#define CC_BT_H      64.0f
#define CC_ABRE     360.0f
#define CC_FECHA    260.0f
#define CC_OK_MS   1600u
#define CC_VISTO_MS 250u      // so come o teclado se foi desenhado agora ha pouco

static struct {
  int aberto, est, foco, podeTentar, avisouFim;
  Uint32 abriu, fechou, estDesde, okMs, desenhou;
  char icone[40], titulo[160], texto[420], botao[2][48];
  int nBotoes;
  void (*acao)(int i, void *u);
  void *u;
  float h;                    // altura animada (o cartao muda de tamanho no lugar)
} C;

static float fr(float t, float d) { float f = t / d; return f < 0.0f ? 0.0f : f > 1.0f ? 1.0f : f; }
static int reduz(void) { return anim_politica_reduzida || ajustes_animacoes_reduzidas(); }
static int ehOk(SDL_Keycode k) { return k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SELECT || k == SDLK_SPACE; }
static int ehVoltar(const SDL_Event *e) {
  SDL_Keycode k = e->key.keysym.sym;
  return k == SDLK_ESCAPE || k == SDLK_BACKSPACE || k == SDLK_AC_BACK || e->key.keysym.scancode == NV_SCANCODE_BACK;
}

void cartcentral_abrir(const CartCentral *c) {
  memset(&C, 0, sizeof C);
  snprintf(C.icone, sizeof C.icone, "%s", c->icone ? c->icone : "aj_info");
  snprintf(C.titulo, sizeof C.titulo, "%s", c->titulo ? c->titulo : "");
  snprintf(C.texto, sizeof C.texto, "%s", c->texto ? c->texto : "");
  C.nBotoes = c->nBotoes < 0 ? 0 : c->nBotoes > 2 ? 2 : c->nBotoes;
  { int i; for (i = 0; i < C.nBotoes; i++) snprintf(C.botao[i], sizeof C.botao[i], "%s", c->botao[i] ? c->botao[i] : ""); }
  C.acao = c->acao; C.u = c->u;
  C.aberto = 1; C.est = CC_PERGUNTA;
  C.abriu = C.estDesde = SDL_GetTicks();
  if (!C.abriu) C.abriu = C.estDesde = 1;
}

static void avisar(int i) { if (C.acao) C.acao(i, C.u); }

static void fechar(void) {
  if (!C.aberto || C.fechou) return;
  C.fechou = SDL_GetTicks();
  if (!C.fechou) C.fechou = 1;
  if (!C.avisouFim) { C.avisouFim = 1; avisar(CC_FECHOU); }
}

void cartcentral_estado(int est, const char *titulo, const char *texto, int podeTentar, unsigned ms) {
  if (!C.aberto || C.fechou) return;
  C.est = est;
  C.estDesde = SDL_GetTicks();
  C.podeTentar = podeTentar;
  C.okMs = ms ? ms : CC_OK_MS;
  C.foco = 0;
  if (titulo) snprintf(C.titulo, sizeof C.titulo, "%s", titulo);
  if (texto) snprintf(C.texto, sizeof C.texto, "%s", texto);
}

int cartcentral_aberto(void) {
  if (!C.aberto) return 0;
  if (C.fechou && (reduz() || SDL_GetTicks() - C.fechou >= (Uint32)CC_FECHA)) { C.aberto = 0; return 0; }
  return 1;
}
int cartcentral_estado_atual(void) { return C.est; }

// Os botoes do estado atual: na pergunta, os do dono; no erro, "Tentar de
// novo" (quando ha o que tentar) e "Fechar"; enviando e no sucesso, nenhum.
static int botoes(const char **rot) {
  if (C.est == CC_PERGUNTA) { int i; for (i = 0; i < C.nBotoes; i++) rot[i] = C.botao[i]; return C.nBotoes; }
  if (C.est == CC_ERRO) {
    int n = 0;
    if (C.podeTentar) rot[n++] = i18n("Tentar de novo");
    rot[n++] = i18n("Fechar");
    return n;
  }
  return 0;
}

static void acionar(int i) {
  const char *rot[2];
  int n = botoes(rot);
  if (i < 0 || i >= n) return;
  if (C.est == CC_PERGUNTA) { avisar(i); return; }
  if (C.est == CC_ERRO) {
    if (C.podeTentar && i == 0) avisar(CC_TENTAR);
    else fechar();
  }
}

int cartcentral_evento(const SDL_Event *e) {
  const char *rot[2];
  int n;
  if (!cartcentral_aberto()) return 0;
  // Fora da tela (o player na frente, a tela de entrada): nao segura o teclado.
  if (SDL_GetTicks() - C.desenhou > CC_VISTO_MS) return 0;
  if (e->type == SDL_KEYUP) return 1;
  if (e->type != SDL_KEYDOWN) return 0;
  if (C.fechou || e->key.repeat) return 1;
  if (ehVoltar(e)) { fechar(); return 1; }   // Cancelar: fecha sem aviso
  n = botoes(rot);
  if (e->key.keysym.sym == SDLK_LEFT && C.foco > 0) C.foco--;
  else if (e->key.keysym.sym == SDLK_RIGHT && C.foco < n - 1) C.foco++;
  else if (ehOk(e->key.keysym.sym)) acionar(C.foco);
  return 1;
}

static void pontFoco(int i, int b) { (void)b; if (C.aberto && !C.fechou) C.foco = i; }
static void pontAtivar(int i, int b) { (void)b; if (C.aberto && !C.fechou) { C.foco = i; acionar(i); } }

void cartcentral_desenhar(Uint32 agora) {
  float sf[3], sl[3], s3[3], kin, kout, k, esc, X, Y, H, y, textoH, tw;
  const char *rot[2];
  int n, i, alvos;
  if (!cartcentral_aberto()) return;
  // Aberto fora da vista (no player, por exemplo): entra de novo e o tempo do
  // sucesso so conta a partir de quando a pessoa pode ver.
  if (!C.fechou && (!C.desenhou || agora - C.desenhou > CC_VISTO_MS)) {
    C.abriu = agora;
    if (C.est == CC_OK) C.estDesde = agora;
  }
  C.desenhou = agora ? agora : 1;
  // O sucesso fica `okMs` e o cartao encolhe e fecha.
  if (C.est == CC_OK && !C.fechou && agora - C.estDesde >= C.okMs) fechar();
  kin = reduz() ? 1.0f : v7_bezier(0.2f, 0.0f, 0.0f, 1.0f, fr((float)(agora - C.abriu), CC_ABRE));
  kout = !C.fechou ? 0.0f : reduz() ? 1.0f : v7_bezier(0.4f, 0.0f, 1.0f, 1.0f, fr((float)(agora - C.fechou), CC_FECHA));
  k = kin * (1.0f - kout);
  // Entra subindo 24 px e cresce de 96%; sai encolhendo para 92%.
  esc = (0.96f + 0.04f * kin) * (1.0f - 0.08f * kout);
  ESCALA_INI();
  v7_sup(V7_SF, &sf[0], &sf[1], &sf[2]);
  v7_sup(V7_SFL, &sl[0], &sl[1], &sl[2]);
  v7_sup(V7_SF3, &s3[0], &s3[1], &s3[2]);
  n = botoes(rot);
  alvos = k > 0.99f && !C.fechou;
  if (alvos) ponteiro_camada();
  gfx_cor((GfxRect){ 0, 0, NV_VTELA_W, NV_VTELA_H }, 0, 0, 0, 0, 0.62f * k);
  if (alvos) ponteiro_alvo(0, 0, NV_VTELA_W, NV_VTELA_H, NULL, NULL, 0, 0);
  // A altura: o texto ao lado do icone e a linha de baixo (botoes, a frase
  // do envio ou do sucesso).
  tw = CC_W - CC_PAD * 2.0f - CC_ICO - 28.0f;
  textoH = 0.0f;
  textoH += txt_bloco(TXT_RM_34B, C.titulo, 0, 0, 0, 0, -4000.0f, tw, 42.0f, 0.0f, 2) + 12.0f;
  if (C.texto[0]) textoH += txt_bloco(TXT_RM_22M, C.texto, 0, 0, 0, 0, -4000.0f, tw, 32.0f, 0.0f, 4);
  { float corpo = textoH > CC_ICO ? textoH : CC_ICO;
    float baixo = n > 0 ? CC_BT_H : 40.0f;
    float alvoH = CC_PAD + corpo + 32.0f + baixo + CC_PAD;
    if (C.h <= 0.0f || reduz()) C.h = alvoH;
    else C.h += (alvoH - C.h) * 0.25f;
    H = C.h; }
  X = (NV_VTELA_W - CC_W * esc) * 0.5f;
  Y = (NV_VTELA_H - H * esc) * 0.5f + (1.0f - kin) * 24.0f;
  {
    GfxRect R = { X, Y, CC_W * esc, H * esc };
    float raio = CC_RAIO / R.h;
    gfx_sombra_sob((GfxRect){ R.x - 24.0f, R.y + 4.0f, R.w + 48.0f, R.h + 44.0f }, 1.0f, 0, 0.5f,
                   0, 0, 0, 0.5f * k, R, CC_RAIO, k);
    gfx_cor(R, raio, sf[0], sf[1], sf[2], k);
    gfx_anel(R, raio, 1.0f, sl[0], sl[1], sl[2], k);
    if (alvos) ponteiro_alvo(R.x, R.y, R.w, R.h, NULL, NULL, 0, 0);
  }
  // Dentro, sem escala (a escala so vale no fechar, onde o conteudo some junto).
  X = (NV_VTELA_W - CC_W) * 0.5f;
  Y = (NV_VTELA_H - H) * 0.5f + (1.0f - kin) * 24.0f;
  if (kout > 0.0f) k *= 1.0f - kout;
  // O icone, a esquerda: o do evento; no sucesso, o ✓ verde; no erro, o alerta.
  { GfxRect q = { X + CC_PAD, Y + CC_PAD, CC_ICO, CC_ICO };
    float cr = 1.0f, cg = 1.0f, cb = 1.0f, fr_ = s3[0], fg = s3[1], fb = s3[2];
    const char *ic = C.icone;
    if (C.est == CC_OK) { ic = "aj_check"; cr = 0.43f; cg = 0.86f; cb = 0.61f; fr_ = 0.43f * 0.22f + sf[0] * 0.78f; fg = 0.86f * 0.22f + sf[1] * 0.78f; fb = 0.61f * 0.22f + sf[2] * 0.78f; }
    else if (C.est == CC_ERRO) { ic = "aj_triangle-alert"; cr = 1.0f; cg = 0.54f; cb = 0.54f; fr_ = 0.22f + sf[0] * 0.78f; fg = 0.54f * 0.22f + sf[1] * 0.78f; fb = 0.54f * 0.22f + sf[2] * 0.78f; }
    gfx_cor(q, 18.0f / CC_ICO, fr_, fg, fb, k);
    gfx_icone((GfxRect){ q.x + 20.0f, q.y + 20.0f, 32.0f, 32.0f }, ic, cr, cg, cb, k); }
  // Titulo e explicacao.
  { float tx = X + CC_PAD + CC_ICO + 28.0f;
    float corpo = textoH > CC_ICO ? textoH : CC_ICO;
    y = Y + CC_PAD + (corpo - textoH) * 0.5f;
    y += txt_bloco(TXT_RM_34B, C.titulo, 255, 255, 255, tx, y, tw, 42.0f, k, 2) + 12.0f;
    if (C.texto[0]) txt_bloco(TXT_RM_22M, C.texto, 190, 192, 200, tx, y, tw, 32.0f, k, 4);
    y = Y + CC_PAD + corpo + 32.0f; }
  // A linha de baixo.
  if (C.est == CC_ENVIANDO) {
    // "Enviando…" e o fio indeterminado correndo na base do cartao.
    TxtLinha t = txt_linha(TXT_RM_22M, i18n("Enviando…"), 214, 214, 220, 255);
    float fy = Y + H - 3.0f, fw = CC_W - CC_RAIO * 2.0f, seg = fw * 0.32f;
    float p = (float)((agora - C.estDesde) % 1400u) / 1400.0f, ar, ag, ab, x0, x1;
    txt_desenhar_alpha(t, X + CC_PAD, y + 20.0f - (float)t.h * 0.5f, k);
    v7_ac(&ar, &ag, &ab);
    gfx_cor((GfxRect){ X + CC_RAIO, fy, fw, 3.0f }, 0.5f, s3[0], s3[1], s3[2], k);
    x0 = -seg + (fw + seg) * p; x1 = x0 + seg;
    if (x0 < 0.0f) x0 = 0.0f;
    if (x1 > fw) x1 = fw;
    if (x1 > x0) gfx_cor((GfxRect){ X + CC_RAIO + x0, fy, x1 - x0, 3.0f }, 0.5f, ar, ag, ab, k);
  } else if (C.est == CC_OK) {
    // A frase do sucesso ja esta no titulo; a base so mostra o tempo de ir embora.
    float p = fr((float)(agora - C.estDesde), (float)C.okMs);
    gfx_cor((GfxRect){ X + CC_PAD, y + 18.0f, CC_W - CC_PAD * 2.0f, 4.0f }, 0.5f, s3[0], s3[1], s3[2], k);
    gfx_cor((GfxRect){ X + CC_PAD, y + 18.0f, (CC_W - CC_PAD * 2.0f) * (1.0f - p), 4.0f }, 0.5f, 0.43f, 0.86f, 0.61f, k);
  } else if (n > 0) {
    // Botoes largos, lado a lado; o focado branco (como a gaveta e os ladrilhos).
    float bw = (CC_W - CC_PAD * 2.0f - (float)(n - 1) * 16.0f) / (float)n;
    for (i = 0; i < n; i++) {
      GfxRect b = { X + CC_PAD + (float)i * (bw + 16.0f), y, bw, CC_BT_H };
      int f = C.foco == i;
      TxtLinha t;
      gfx_cor(b, 0.5f, f ? 1.0f : s3[0], f ? 1.0f : s3[1], f ? 1.0f : s3[2], k);
      t = txt_linha_corta(TXT_RM_23S, rot[i], f ? 17 : 243, f ? 17 : 242, f ? 19 : 239, 255, bw - 32.0f);
      txt_desenhar_alpha(t, b.x + (b.w - (float)t.w) * 0.5f, b.y + (b.h - (float)t.h) * 0.5f, k);
      if (alvos) ponteiro_alvo(b.x, b.y, b.w, b.h, pontFoco, pontAtivar, i, 0);
    }
  }
  ESCALA_FIM();
}
