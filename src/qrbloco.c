// Ver qrbloco.h.
#include "qrbloco.h"
#include "ajustes.h"
#include "celular.h"
#include "idioma.h"
#include "qr.h"
#include "text.h"
#include <SDL2/SDL.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "textvar_i.h"   // T006 2c: familia por tela (so Android)
#ifdef NV_ANDROID
#include "v7.h"   // T008: V7Trans e v7_bezier (a transicao do anel)
#endif

// QR como TEXTURA, como celbotao/login: quatro guardadas (poucos QR por tela).
#define QRB_TEX 4
static struct { GLuint t; char de[512]; Uint32 uso; } tex[QRB_TEX];
static GLuint qrTextura(const char *u) {
  int i, v = 0;
  Qr q;
  int lado, x, y;
  unsigned char *px;
  if (!u || !u[0]) return 0;
  for (i = 0; i < QRB_TEX; i++)
    if (tex[i].t && !strncmp(tex[i].de, u, sizeof tex[i].de - 1)) { tex[i].uso = SDL_GetTicks(); return tex[i].t; }
  for (i = 1; i < QRB_TEX; i++) if (tex[i].uso < tex[v].uso) v = i;
  if (!qr_gerar(&q, u)) return 0;
  lado = q.lado;
  px = (unsigned char *)malloc((size_t)lado * lado * 3);
  if (!px) return 0;
  memset(px, 255, (size_t)lado * lado * 3);
  for (y = 0; y < q.lado; y++)
    for (x = 0; x < q.lado; x++)
      if (qr_modulo(&q, x, y)) { size_t k = ((size_t)y * lado + x) * 3; px[k] = px[k + 1] = px[k + 2] = 0; }
  if (!tex[v].t) glGenTextures(1, &tex[v].t);
  glBindTexture(GL_TEXTURE_2D, tex[v].t);
  glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, lado, lado, 0, GL_RGB, GL_UNSIGNED_BYTE, px);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  free(px);
  snprintf(tex[v].de, sizeof tex[v].de, "%s", u);
  tex[v].uso = SDL_GetTicks();
  return tex[v].t;
}

#ifdef NV_ANDROID
// T008 (Android TV) · O ANEL DE VALIDADE do qrp (index.html:52-53 e :269-270; app.css:45-46).
// Linha continua de 3 px com ponta redonda, `inset:-9px` do ladrilho (rx 24 na linha
// central, ou seja 25,5 por fora), trilho rgba(255,255,255,.12), cor rgba(242,242,244,.85)
// e #E6C36A quando v < .15. A linha esvazia a partir do FIM: no SVG o traco sai do fim da
// curva do canto sup. esq. (x + rx, y) no sentido horario e mostra [0, per*v). Cor em .4s
// (ease) e avanco em .9s cubic-bezier(.2,0,0,1), como o CSS.
#define QRB_ANEL_FORA 9.0f
#define QRB_ANEL_ESP  3.0f
#define QRB_ANEL_RX   24.0f
// Um estado por QR na tela (chave: o texto do QR); poucos QR por tela, como as texturas.
static struct { unsigned chave; V7Trans v, c; Uint32 ult; } anel[QRB_TEX];
static float anelCurva(float t) { return v7_bezier(0.2f, 0.0f, 0.0f, 1.0f, t); }
static void anelValidade(const char *texto, float x, float y, float lado, float validade, float a) {
  const float PI = 3.14159265f;
  Uint32 agora = SDL_GetTicks();
  GfxRect o = { x - QRB_ANEL_FORA, y - QRB_ANEL_FORA, lado + 2.0f * QRB_ANEL_FORA, lado + 2.0f * QRB_ANEL_FORA };
  float cw = o.w - QRB_ANEL_ESP, rp = QRB_ANEL_RX, tot = 4.0f * cw - 8.0f * rp + 2.0f * PI * rp;
  float v = validade < 0.0f ? 0.0f : validade > 1.0f ? 1.0f : validade;
  float ambar = v < 0.15f ? 1.0f : 0.0f, vv, mix, cr, cg, cb, ca, s0, ini, fim, frac;
  { unsigned h = 2166136261u;
    int k, e = 0;
    for (k = 0; texto && texto[k]; k++) h = (h ^ (unsigned char)texto[k]) * 16777619u;
    for (k = 0; k < QRB_TEX; k++) if (anel[k].ult && anel[k].chave == h) break;
    if (k == QRB_TEX) {   // outro QR: toma o espaco mais antigo
      for (k = 1; k < QRB_TEX; k++) if (anel[k].ult < anel[e].ult) e = k;
      k = e; anel[k].chave = h; anel[k].ult = 0;
    }
    // Novo ou reapareceu depois de um tempo sem desenhar: nasce no valor, sem animar do zero.
    if (!anel[k].ult || agora - anel[k].ult > 400u) { v7_trans_ja(&anel[k].v, v); v7_trans_ja(&anel[k].c, ambar); }
    anel[k].ult = agora ? agora : 1u;
    v7_trans_ir(&anel[k].v, v, agora, 900.0f, anelCurva);
    v7_trans_ir(&anel[k].c, ambar, agora, 400.0f, v7_ease);
    vv = v7_trans(&anel[k].v, agora); mix = v7_trans(&anel[k].c, agora); }
  // O dasharray do qrp (per = 4*(T+18-6) = 4*lado+48) e MAIOR que o perimetro real da linha
  // (4*lado+18,8): o traco visivel e per*v, entao a fracao do perimetro fica um pouco ACIMA de v
  // (e some o vazio perto de v = 1). Literal do CSS, limitada a 1.
  vv *= (4.0f * lado + 48.0f) / tot;
  if (vv < 0.0f) vv = 0.0f;
  if (vv > 1.0f) vv = 1.0f;
  gfx_anel(o, (rp + QRB_ANEL_ESP * 0.5f) / o.h, QRB_ANEL_ESP, 1, 1, 1, 0.12f * a);
  if (vv < 0.002f) return;
  cr = (242.0f + (230.0f - 242.0f) * mix) / 255.0f;
  cg = (242.0f + (195.0f - 242.0f) * mix) / 255.0f;
  cb = (244.0f + (106.0f - 244.0f) * mix) / 255.0f;
  ca = 0.85f + 0.15f * mix;
  // O comeco: o fim do canto sup. esq. (a `cw/2 - rp` antes do meio do topo).
  s0 = tot - (cw * 0.5f - rp);
  if (vv >= 0.998f) {
    gfx_arco_contorno(o, (rp + QRB_ANEL_ESP * 0.5f) / o.h, QRB_ANEL_ESP, 0.0f, 1.0f, cr, cg, cb, ca * a);
    return;
  }
  // stroke-linecap:round: a ponta e meio disco de 1,5 px ALEM do fim. Um ponto por cima do arco
  // soma alfa (meia-lua mais clara); entao o arco avanca 1,5 px em cada ponta e nao ha ponto
  // (a ponta fica reta: ~1 px2 de canto a menos, sem sobreposicao).
  { float ca0 = s0 - 1.5f, ce = s0 + vv * tot + 1.5f;
    if (ce - ca0 >= tot) {
      gfx_arco_contorno(o, (rp + QRB_ANEL_ESP * 0.5f) / o.h, QRB_ANEL_ESP, 0.0f, 1.0f, cr, cg, cb, ca * a);
      return;
    }
    if (ce >= tot) ce -= tot;
    ini = gfx_contorno_angulo(cw, cw, rp, ca0 / tot);
    fim = gfx_contorno_angulo(cw, cw, rp, ce / tot); }
  frac = fim - ini;
  if (frac <= 0.0f) frac += 1.0f;
  gfx_arco_contorno(o, (rp + QRB_ANEL_ESP * 0.5f) / o.h, QRB_ANEL_ESP, ini, frac, cr, cg, cb, ca * a);
}

// O ladrilho (.qrt: #f4f4f2, canto 18) com o QR dentro a `pad = lado*.09` do QR do CSS
// (o ladrilho do qrp mede T = QR + 2*pad, pad = QR*.09, entao pad/T = .09/1,18).
// Com `imagemTex` (o QR oficial do Ko-fi/Discord, que ja traz a zona de silencio) vai
// a 100% sobre o ladrilho branco, que e o papel da propria imagem.
static int ladrilho(const QrBloco *b, GLuint t, float x, float y, float lado, float a) {
  GLuint im = b->imagemTex;
  if (!t && !im) return 0;
  if (a <= 0.004f) return 1;
  if (im) {
    float s = lado;   // R3: a imagem oficial a 100% do ladrilho (ja traz a zona de silencio)
    gfx_cor((GfxRect){ x, y, lado, lado }, 18.0f / lado, 1, 1, 1, a);
    gfx_tex_aspect_atual = 0.0f;
    // GFX_ARTE (nao GFX_SNAP): a imagem oficial traz cantos brancos opacos; o quad reto vazava
    // branco para fora da curva do ladrilho. Aqui ela leva o MESMO raio 18 (fracao da altura).
    // Sem foco/veu/especular/cover (so RGB*alfa*mascara do SDF); o `lado` quadrado, textura quadrada.
    gfx_rect((GfxRect){ floorf(x + (lado - s) * 0.5f), floorf(y + (lado - s) * 0.5f), s, s },
             im, GFX_ARTE, 0, 0, 0, 18.0f / s, 1, 1, 1, a);
    return 1;
  }
  { float pad = lado * 0.09f / 1.18f;
    gfx_cor((GfxRect){ x, y, lado, lado }, 18.0f / lado, 0.957f, 0.957f, 0.949f, a);
    gfx_tex_aspect_atual = 0;
    gfx_rect((GfxRect){ x + pad, y + pad, lado - 2 * pad, lado - 2 * pad }, t, GFX_SNAP, 0, 0, 0, 0, 0, 0, 0, a); }
  return 1;
}
int qrbloco_ladrilho(const QrBloco *b, float x, float y, float lado, float a) {
  return ladrilho(b, b->imagemTex ? 0 : qrTextura(b->texto), x, y, lado, a);
}

// .end do qrp (app.css:52): JetBrains Mono 500 24, #c9c9cf. No bloco completo e no compacto
// centrado (o apoio) vai INTEIRO: a URL nao tem espaco, entao se passar de `larg` quebra por
// caractere (nunca corta). `umaLinha` (o compacto sem `centro`: Home vazia, atualizacao,
// novidades, agenda) fica em 1 linha abreviada com reticencias, como o COMP do qrp.
// `centro` > 0 centra cada linha na largura `centro` a partir de x. Devolve a altura. a = 0 so mede.
static float enderecoInteiro(const char *end, float x, float y, float larg, float centro, int umaLinha, float a) {
  const float y0 = y;
  if (umaLinha) {   // o compacto sem centro (Home vazia, atualizacao...): 1 linha, abreviada como o qrp
    TxtLinha l = txt_linha_corta(TXT_QR_END20, end, 201, 201, 207, 255, larg);
    if (a > 0.0f) txt_desenhar_alpha(l, x, y, a);
    return (float)l.h;
  }
  char linha[128];
  int cw = txt_largura(TXT_QR_END, "0"), por = cw > 0 ? (int)(larg / (float)cw) : 40, n = 0;
  if (por < 8) por = 8;
  if (por > (int)sizeof linha - 1) por = (int)sizeof linha - 1;
  do {
    TxtLinha l;
    snprintf(linha, (size_t)por + 1, "%s", end);
    l = txt_linha(TXT_QR_END, linha, 201, 201, 207, 255);
    if (a > 0.0f) txt_desenhar_alpha(l, centro > 0.0f ? x + (centro - (float)l.w) * 0.5f : x, y, a);
    y += (float)l.h;
    end += strlen(linha); n++;
  } while (*end && n < 6);
  return y - y0;
}
#endif

const char *qrbloco_passo_rotulo(int i) {
  static const char *P[3] = { "Aponte a câmera", "Digite no celular", "Pronto na TV" };
  return i >= 0 && i < 3 ? P[i] : "";
}

void qrbloco_de_celular(int ce, int con, int *est, int *passo) {
  *est = ce == CEL_RECEBIDO ? QRB_OK : ce == CEL_EXPIROU ? QRB_ATENCAO : ce == CEL_FALHOU ? QRB_ERRO
       : con ? QRB_CONECTADO : QRB_ESPERANDO;
  *passo = ce == CEL_RECEBIDO ? 2 : con ? 1 : 0;
}

static void corEstado(int e, float *r, float *g, float *b) {
  switch (e) {
    case QRB_CONECTADO: *r = 0.55f; *g = 0.64f; *b = 0.74f; break;
    case QRB_OK:        *r = 0.43f; *g = 0.86f; *b = 0.61f; break;
    case QRB_ATENCAO:   *r = 0.96f; *g = 0.73f; *b = 0.26f; break;
    case QRB_ERRO:      *r = 1.0f;  *g = 0.42f; *b = 0.42f; break;
    default:            *r = 0.95f; *g = 0.95f; *b = 0.94f; break;
  }
}

float qrbloco_passos(int passo, float x, float y, float w, float a) {
  int i, pilha;
  float xx = x, yy = y, tot = 0.0f, lw[3];
  for (i = 0; i < 3; i++) {
    lw[i] = (float)txt_largura(TXT_G18R, i18n(qrbloco_passo_rotulo(i)));
    tot += 38.0f + lw[i] + (i < 2 ? 24.0f : 0.0f);
  }
  pilha = tot > w;   // estreito: um passo por linha
  if (x < -9000.0f) return pilha ? 3.0f * 28.0f + 2.0f * 8.0f : 28.0f;
  for (i = 0; i < 3; i++) {
    int on = i == passo, feito = i < passo;
    char n[4];
    TxtLinha nl, tl;
    snprintf(n, sizeof n, "%d", i + 1);
    if (on) gfx_cor((GfxRect){ xx, yy, 28.0f, 28.0f }, 0.5f, 1, 1, 1, a);
    else if (feito) gfx_cor((GfxRect){ xx, yy, 28.0f, 28.0f }, 0.5f, 0.43f, 0.86f, 0.61f, a);
    else gfx_anel((GfxRect){ xx, yy, 28.0f, 28.0f }, 0.5f, 1.5f, 1, 1, 1, 0.3f * a);
    nl = txt_linha(TXT_G16B, n, on ? 17 : 243, on ? 17 : 242, on ? 19 : 239, 255);
    txt_desenhar_alpha(nl, xx + (28.0f - (float)nl.w) * 0.5f, yy + (28.0f - (float)nl.h) * 0.5f, a);
    tl = txt_linha(TXT_G18R, i18n(qrbloco_passo_rotulo(i)), 243, 242, 239, on ? 255 : 130);
    txt_desenhar_alpha(tl, xx + 38.0f, yy + (28.0f - (float)tl.h) * 0.5f, a);
    if (pilha) yy += 36.0f; else xx += 38.0f + lw[i] + 24.0f;
  }
  return pilha ? 3.0f * 28.0f + 2.0f * 8.0f : 28.0f;
}

float qrbloco_estado(int e, const char *frase, float x, float y, float w, float a) {
  float r, g, b, pulsa = 1.0f, h;
  corEstado(e, &r, &g, &b);
  if (e == QRB_ESPERANDO) pulsa = 0.45f + 0.55f * (0.5f + 0.5f * sinf((float)SDL_GetTicks() * 0.004f));
  gfx_cor((GfxRect){ x, y + 9.0f, 10.0f, 10.0f }, 0.5f, r, g, b, a * pulsa);
  h = txt_bloco(TXT_G18R, frase ? frase : "", 214, 214, 220, x + 22.0f, y, w - 22.0f, 26.0f, a, 3);
  return h > 28.0f ? h : 28.0f;
}

float qrbloco_desenhar(const QrBloco *b, float x, float y, float lado, float a) {
#ifdef NV_ANDROID
  float y0 = y, ac;
  const char *end = b->endereco;
#else
  float pad = lado * 0.06f, y0 = y, ac;
  const char *end = b->endereco;
  TxtLinha le;
#endif
  if (!end) {
    end = b->texto ? b->texto : "";
    if (!strncmp(end, "https://", 8)) end += 8; else if (!strncmp(end, "http://", 7)) end += 7;
  }
  if (x > -9000.0f) {
    GLuint t = qrTextura(b->texto);
#ifdef NV_ANDROID
    // T008: o anel continuo e o ladrilho do qrp (ver anelValidade e ladrilho acima).
    if (!b->compacto && b->validade >= 0.0f && a > 0.004f) anelValidade(b->texto, x, y, lado, b->validade, a);
    ladrilho(b, t, x, y, lado, a);
  }
#else
    // O anel de validade: esvazia com o tempo; ambar no ultimo minuto (20% de 5 min).
    if (!b->compacto && b->validade >= 0.0f) {
      float v = b->validade > 1.0f ? 1.0f : b->validade, cr = 1, cg = 1, cb = 1;
      GfxRect o = { x - 8.0f, y - 8.0f, lado + 16.0f, lado + 16.0f };
      int k, n = 480;
      if (v < 0.2f) { cr = 0.96f; cg = 0.73f; cb = 0.26f; }
      gfx_anel(o, 26.0f / o.h, 2.0f, 1, 1, 1, 0.14f * a);
      // O perimetro em pontos, de cima no sentido horario, ate a fracao que resta.
      for (k = 0; k < n; k++) {
        float f = (float)k / (float)n, per = 2.0f * (o.w + o.h), d = f * per, px, py;
        if (f > v) break;
        if (d < o.w) { px = o.x + d; py = o.y; }
        else if (d < o.w + o.h) { px = o.x + o.w; py = o.y + (d - o.w); }
        else if (d < 2.0f * o.w + o.h) { px = o.x + o.w - (d - o.w - o.h); py = o.y + o.h; }
        else { px = o.x; py = o.y + o.h - (d - 2.0f * o.w - o.h); }
        if (px < o.x + 14.0f && py < o.y + 14.0f) continue;   // os cantos arredondados ficam limpos
        if (px > o.x + o.w - 14.0f && py < o.y + 14.0f) continue;
        if (px > o.x + o.w - 14.0f && py > o.y + o.h - 14.0f) continue;
        if (px < o.x + 14.0f && py > o.y + o.h - 14.0f) continue;
        gfx_cor((GfxRect){ px - 1.5f, py - 1.5f, 3.0f, 3.0f }, 0.5f, cr, cg, cb, 0.9f * a);
      }
    }
    gfx_cor((GfxRect){ x, y, lado, lado }, 18.0f / lado, 0.96f, 0.96f, 0.95f, a);
    if (t) { gfx_tex_aspect_atual = 0; gfx_rect((GfxRect){ x + pad, y + pad, lado - 2 * pad, lado - 2 * pad }, t, GFX_SNAP, 0, 0, 0, 0, 0, 0, 0, a); }
  }
#endif
#ifdef NV_ANDROID
  y += lado + (b->centro ? 24.0f : b->compacto || b->validade < 0.0f ? 14.0f : 22.0f);   // apoio: 24 (qrp .end margin-top)
#else
  y += lado + (b->compacto || b->validade < 0.0f ? 14.0f : 22.0f);
#endif
#ifdef NV_ANDROID
  // T008: o endereco INTEIRO (.end do qrp), nao cortado com reticencias.
  y += enderecoInteiro(end, x, y, b->largura > 0.0f ? b->largura : lado + 200.0f, b->centro ? lado : 0.0f,
                       b->compacto && !b->centro, x > -9000.0f ? a : 0.0f) + 14.0f;
#else
  le = txt_linha_corta(TXT_QR_END, end, 232, 236, 244, 255, b->largura > 0.0f ? b->largura : lado + 200.0f);
  if (x > -9000.0f) txt_desenhar_alpha(le, x, y, a);
  y += (float)le.h + 14.0f;
#endif
  ac = a;
  if (b->compacto) {
#ifdef NV_ANDROID
    if (b->centro && b->frase && b->frase[0]) {   // T008: o apoio, centrado no ladrilho
      TxtLinha fl = txt_linha_corta(TXT_G18R, b->frase, 190, 192, 200, 255, b->largura > 0.0f ? b->largura : lado + 120.0f);
      if (x > -9000.0f) txt_desenhar_alpha(fl, x + (lado - (float)fl.w) * 0.5f, y, ac);
      return y + (float)fl.h - y0;
    }
#endif
    if (b->frase && b->frase[0]) {
      float h = txt_bloco(TXT_G18R, b->frase, 190, 192, 200, x > -9000.0f ? x : 0, y, b->largura > 0.0f ? b->largura : lado + 120.0f, 26.0f, x > -9000.0f ? ac : 0.0f, 3);
      y += h;
    }
    return y - y0;
  }
  if (!b->semPassos) {
    float ph = qrbloco_passos(b->passo, x > -9000.0f ? x : -9999.0f, y, b->largura > 0.0f ? b->largura : lado, ac);
    y += ph + 14.0f;
  }
  if (b->frase && b->frase[0]) {
    float ww = b->largura > 0.0f ? b->largura : lado + 160.0f;
    float h = x > -9000.0f ? qrbloco_estado(b->estado, b->frase, x, y, ww, ac) : txt_bloco(TXT_G18R, b->frase, 0, 0, 0, 0, 0, ww - 22.0f, 26.0f, 0.0f, 3);
    if (h < 28.0f) h = 28.0f;
    y += h;
  }
  return y - y0;
}
