// BUSCA A · PILULA QUE CRESCE A PARTIR DO CENTRO (versao 7, aprovada pelo
// dono em 28/11/2026). Incluido em spotlight.c depois do resto do desenho.
//
// O CH- abre uma pilula de 464 x 52 que desce de y -64 ate y 40 no centro e
// cresce para 1100 x 72 em x 410 (o campo: lupa, texto, cursor e os botoes
// × Limpar (so com texto), Falar e Digitar pelo celular). A Home fica onde
// esta, sem escala, so escurecida a 80 % (dono, 29/11: sem o zoom out). Embaixo, o corpo de 1100 x 840 em y 124,
// revelado de cima para baixo: o teclado 6 x 6 com Espaco e Apagar a
// esquerda e, a direita, "Pesquisas recentes" (sem texto) ou os resultados.
// MODO DE VOZ: as teclas saem para a esquerda em cascata (220 ms), o corpo
// encolhe de 840 para 460 px (320 ms), entram o microfone pulsando, "Fale
// agora" e as sugestoes, e a onda aparece no campo; com o resultado ou com
// Voltar, a saida inversa; o bloco da voz fica centrado na altura do corpo de
// 460 px (29/11). DIGITAR PELO CELULAR (29/11): o QR, o endereco e o estado
// entram no lado direito do corpo, no lugar dos resultados, com o teclado
// apagado atras (celb hospedado); o Voltar devolve os resultados. Medidas,
// tempos e curvas: os da proposta
// (/home/claude/proposta-ch, playB em index.html), em px reais de 1920.
// O telefone continua com o desenho de antes (spTelefone).

// (constantes, estado e relogio: busca_a_estado.inc, incluido no comeco de spotlight.c)

// O retangulo do campo neste instante (a pilula descendo e crescendo).
static GfxRect baCampo(Uint32 t, float *raio) {
  GfxRect p0 = { 728, -64, 464, 52 }, p1 = { 728, 40, 464, 52 }, p2 = { BA_X, BA_CAMPO_Y, BA_W, BA_CAMPO_H };
  GfxRect r;
  float rr;
  if (!baFechou) {
    float f1 = v7_sai(v7_fracao(t, baAbriu, 360.0f)), f2 = v7_sai(v7_fracao(t, baAbriu + 220u, 360.0f));
    float m = v7_sai(v7_fracao(baAbriu + 220u, baAbriu, 360.0f));
    GfxRect b = { p0.x, p0.y + (p1.y - p0.y) * m, p0.w, p0.h };
    if ((Sint32)(t - baAbriu) < 220) { r = (GfxRect){ p0.x, p0.y + (p1.y - p0.y) * f1, p0.w, p0.h }; rr = 26.0f; }
    else { r = (GfxRect){ b.x + (p2.x - b.x) * f2, b.y + (p2.y - b.y) * f2, b.w + (p2.w - b.w) * f2, b.h + (p2.h - b.h) * f2 };
           rr = 26.0f + 10.0f * f2; }
  } else {
    float f1 = v7_sai(v7_fracao(t, baFechou + 200u, 360.0f)), f2 = v7_sai(v7_fracao(t, baFechou + 420u, 360.0f));
    float m = v7_sai(v7_fracao(baFechou + 420u, baFechou + 200u, 360.0f));
    GfxRect b = { p2.x + (p1.x - p2.x) * m, p2.y + (p1.y - p2.y) * m, p2.w + (p1.w - p2.w) * m, p2.h + (p1.h - p2.h) * m };
    if ((Sint32)(t - baFechou) < 420) { r = (GfxRect){ p2.x + (p1.x - p2.x) * f1, p2.y + (p1.y - p2.y) * f1, p2.w + (p1.w - p2.w) * f1,
                                                       p2.h + (p1.h - p2.h) * f1 }; rr = 36.0f - 10.0f * f1; }
    else { r = (GfxRect){ b.x, b.y + (p0.y - b.y) * f2, b.w, b.h }; rr = 26.0f; }
  }
  if (raio) *raio = rr;
  return r;
}
// Quanto do conteudo do campo (texto e botoes) esta a vista: entra 460 ms
// depois de abrir (200 ms) e sai logo ao fechar (200 ms).
static float baCampoA(Uint32 t) {
  if (!baFechou) return v7_ease(v7_fracao(t, baAbriu + 460u, 200.0f));
  return 1.0f - v7_ease(v7_fracao(t, baFechou, 200.0f));
}
// O corpo se revela de cima para baixo (clip-path), 320 ms.
static float baCorpoRevela(Uint32 t) {
  if (!baFechou) return v7_sai(v7_fracao(t, baAbriu + 600u, 320.0f));
  return 1.0f - v7_sai(v7_fracao(t, baFechou, 320.0f));
}
// A Home de tras: 80 % de escuro (360 ms abrindo, 300 fechando). Sem escala
// desde 29/11 (a Home nao encolhe; esc fica 1).
void spot_fundo(float *esc, float *veu) {
  Uint32 t = baT();
  float k;
  if (!baAtivo() || !baAbriu) { if (esc) *esc = 1.0f; if (veu) *veu = 0.0f; return; }
  if (!baFechou) k = v7_sai(v7_fracao(t, baAbriu + 220u, 360.0f));
  else k = 1.0f - v7_sai(v7_fracao(t, baFechou + 200u, 300.0f));
  if (esc) *esc = 1.0f;
  if (veu) *veu = 0.8f * (baFechou ? k : v7_ease(v7_fracao(t, baAbriu + 220u, 360.0f)));
}

// --- teclado ----------------------------------------------------------------
static GfxRect baTecla(int f, int c) {
  if (f < kbFil) return (GfxRect){ 32.0f + (float)c * (BA_TECLA_W + BA_TECLA_VAO), 32.0f + (float)f * (BA_TECLA_H + BA_TECLA_VAO),
                                   BA_TECLA_W, BA_TECLA_H };
  return (GfxRect){ 32.0f, 32.0f + (float)kbFil * (BA_TECLA_H + BA_TECLA_VAO) + 84.0f + (float)(f - kbFil) * (BA_KX_H + 8.0f),
                    BA_KX_W, BA_KX_H };
}
// Entrada (j * 10 ms depois do corpo; opacidade .2 s, sobe 10 px em .25 s) e,
// na voz, a saida para a esquerda em cascata por fileira (25 ms), e a volta
// em cascata de 8 ms por tecla.
static void baTeclaAnim(int j, int fila, Uint32 t, float *a, float *dx, float *dy) {
  Uint32 tIn = baAbriu + 600u + (Uint32)j * 10u;
  float ain = v7_ease(v7_fracao(t, tIn, 200.0f)), yin = 10.0f * (1.0f - v7_ease(v7_fracao(t, tIn, 250.0f)));
  float aout = 1.0f, xout = 0.0f;
  if (baVozIn && (!baVozOut || (Sint32)(baVozOut - baVozIn) < 0)) {
    Uint32 to = baVozIn + (Uint32)fila * 25u;
    aout = 1.0f - v7_ease(v7_fracao(t, to, 200.0f));
    xout = -40.0f * v7_ease(v7_fracao(t, to, 250.0f));
  } else if (baVozOut) {
    Uint32 tv = baVozOut + 360u + (Uint32)j * 8u;
    aout = v7_ease(v7_fracao(t, tv, 200.0f));
    xout = -40.0f * (1.0f - v7_ease(v7_fracao(t, tv, 250.0f)));
  }
  *a = ain * aout; *dx = xout; *dy = yin;
}
static void baTeclado(float cx, float cy, Uint32 t) {
  int f, c, j = 0, nf = kbFil + kbNCmd;
  float s3[3];
  v7_sup(V7_SF3, &s3[0], &s3[1], &s3[2]);
  for (f = 0; f < nf; f++)
    for (c = 0; c < (f < kbFil ? kbColunas(f) : 1); c++, j++) {
      GfxRect r = baTecla(f, c);
      float a, dx, dy;
      int foc = painel == P_TECLADO && kbF == f && (f >= kbFil || kbC == c);
      const char *s;
      TxtLinha l;
      baTeclaAnim(j, f, t, &a, &dx, &dy);
      if (a <= 0.0f) continue;
      r.x += cx + dx; r.y += cy + dy;
      if (foc) v7_cor(r, 12.0f, 1, 1, 1, a); else v7_cor(r, 12.0f, s3[0], s3[1], s3[2], a);
      if (f < kbFil) {
        s = kbTeclas[f * SP_KB_COLS + c];
        l = foc ? txt_linha(TXT_R8_26M, s, 0, 0, 0, 255) : txt_linha(TXT_R8_26M, s, 0xd8, 0xd8, 0xde, 255);
        txt_desenhar_alpha(l, r.x + (r.w - (float)l.w) * 0.5f, r.y + (r.h - (float)l.h) * 0.5f, a);
      } else {
        s = kbCmd[f - kbFil] == K_ESPACO ? "Espaço" : "Apagar";
        l = foc ? txt_linha(TXT_R8_22M, s, 0, 0, 0, 255) : txt_linha(TXT_R8_22M, s, 0xcf, 0xcf, 0xd5, 255);
        txt_desenhar_alpha(l, r.x + 20.0f, r.y + (r.h - (float)l.h) * 0.5f, a);
      }
      if (ponteiro_ativo() && a > 0.5f) ponteiro_alvo(r.x, r.y, r.w, r.h, focarTecla, NULL, f, c);
    }
}

// --- a coluna da direita ----------------------------------------------------
// Monta onde cada linha mora: cabecalho (24/600), o melhor resultado num
// cartao de 568 x 290, os titulos em cartazes de 128 x 192 (quatro por
// fileira), pessoas e canais em circulos de 96 com o nome, as pesquisas
// recentes em pilulas, e o resto em linhas de 72.
enum { BV_CAB = 0, BV_AVISO, BV_CARTAO, BV_CARTAZ, BV_ROSTO, BV_PILULA, BV_LINHA };
static void baLayout(void) {
  int i, fluxo = -1, antes = 0;   // antes: ja ha algo acima nesta secao
  float y = 0.0f, x = 0.0f, filaH = 0.0f;
  for (i = 0; i < nLin; i++) {
    int t = lin[i].tipo, v;
    float w, h;
    v = t == L_CAB ? BV_CAB : t == L_AVISO ? BV_AVISO : t == L_TOPO ? BV_CARTAO
      : t == L_TITULO ? BV_CARTAZ : (t == L_PESSOA || t == L_CANAL) ? BV_ROSTO
      : (t == L_RECENTE || t == L_LIMPAR) ? BV_PILULA : BV_LINHA;
    baTipoVis[i] = v;
    if (v == BV_CARTAZ || v == BV_ROSTO || v == BV_PILULA) {
      float vao = v == BV_CARTAZ ? 14.0f : v == BV_ROSTO ? 22.0f : 10.0f;
      if (v == BV_CARTAZ) { w = 128.0f; h = 192.0f; }
      else if (v == BV_ROSTO) { w = 120.0f; h = 96.0f + 10.0f + 27.0f; }
      else { w = kLargura24(lin[i].t1) + 44.0f; h = 52.0f; if (w > BA_COL_W) w = BA_COL_W; }
      if (fluxo == v && x + w > BA_COL_W + 0.5f) { y += filaH + (v == BV_PILULA ? 10.0f : 14.0f); x = 0.0f; filaH = 0.0f; }
      else if (fluxo != v) {
        if (fluxo >= 0) y += filaH;
        if (antes) y += 14.0f;
        x = 0.0f; filaH = 0.0f;
      }
      baRet[i] = (GfxRect){ x, y, w, h };
      x += w + vao;
      if (h > filaH) filaH = h;
      fluxo = v; antes = 1;
      continue;
    }
    if (fluxo >= 0) { y += filaH; fluxo = -1; filaH = 0.0f; x = 0.0f; }
    if (v == BV_CAB) {
      // .lb2: 24/600, 14 embaixo; a partir do segundo, 22 em cima
      if (i > 0) y += 22.0f;
      baRet[i] = (GfxRect){ 0, y, BA_COL_W, 29.0f };
      y += 29.0f + 14.0f; antes = 0;
      continue;
    }
    if (antes) y += v == BV_LINHA ? 4.0f : 14.0f;
    if (v == BV_AVISO) baRet[i] = (GfxRect){ 0, y, BA_COL_W, lin[i].t2[0] ? 70.0f : 36.0f };
    else if (v == BV_CARTAO) baRet[i] = (GfxRect){ 0, y, BA_COL_W, 290.0f };
    else baRet[i] = (GfxRect){ 0, y, BA_COL_W, 72.0f };
    y += baRet[i].h; antes = 1;
  }
  if (fluxo >= 0) y += filaH;
  baColH = y;
}

// O foco em conteudo (cartao, cartaz, rosto): 3 px da superficie e 3 px da
// cor de destaque em volta (o .best.f da proposta).
static void baAnelFoco(GfxRect r, float raio, float f) {
  float ac[3], sf[3];
  if (f <= 0.0f) return;
  v7_ac(&ac[0], &ac[1], &ac[2]); v7_sup(V7_SF, &sf[0], &sf[1], &sf[2]);
  v7_anel((GfxRect){ r.x - 6.0f, r.y - 6.0f, r.w + 12.0f, r.h + 12.0f }, raio + 6.0f, 3.0f, ac[0], ac[1], ac[2], f);
  v7_anel((GfxRect){ r.x - 3.0f, r.y - 3.0f, r.w + 6.0f, r.h + 6.0f }, raio + 3.0f, 3.0f, sf[0], sf[1], sf[2], f);
}
static void baItem(int i, GfxRect r, float a) {
  Linha *l = &lin[i];
  float f = animLin[i] * a, ac[3], acx[3], s3[3], sff[3];
  v7_ac(&ac[0], &ac[1], &ac[2]); v7_acx(&acx[0], &acx[1], &acx[2]);
  v7_sup(V7_SF3, &s3[0], &s3[1], &s3[2]); v7_sup(V7_SFF, &sff[0], &sff[1], &sff[2]);
  if (ponteiro_ativo() && focavel(l->tipo)) ponteiro_alvo(r.x, r.y, r.w, r.h, focarLinha, NULL, i, 0);
  switch (baTipoVis[i]) {
  case BV_CAB: {
    TxtLinha t = txt_linha_corta(TXT_R8_24S, l->t1, 0xd9, 0xd9, 0xde, 255, BA_COL_W);
    txt_desenhar_alpha(t, r.x, r.y + (29.0f - (float)t.h) * 0.5f, a);
    break; }
  case BV_AVISO: {
    TxtLinha t = txt_linha_corta(TXT_R8_24M, l->t1, 0xf2, 0xf2, 0xf4, 255, BA_COL_W);
    txt_desenhar_alpha(t, r.x, r.y, a);
    if (l->t2[0]) txt_bloco_corta(TXT_R8_22R, l->t2, 0xa9, 0xa9, 0xb1, r.x, r.y + (float)t.h + 6.0f, BA_COL_W, 30.8f, a, 2);
    break; }
  case BV_CARTAO: {
    // .best: arte, degrade de baixo (.85 a 0 em 60 %), nome 34/700 e meta 22/500
    float s = 1.0f + 0.02f * animLin[i];
    gfx_transformar(r.x + r.w * 0.5f, r.y + r.h * 0.5f, s, 0, 0);
    baAnelFoco(r, 16.0f, f);
    arte(r, l->arte, 16.0f / r.h, 0, a);
    v7_degrade((GfxRect){ r.x, r.y + r.h * 0.4f, r.w, r.h * 0.6f }, 0, 0, 0, 0, 0.85f * a);
    { TxtLinha n = txt_linha_corta(TXT_R8_34B, l->t1, 0xf2, 0xf2, 0xf4, 255, r.w - 48.0f);
      TxtLinha m = txt_linha_corta(TXT_R8_22M, l->t2, 0xc9, 0xc9, 0xcf, 255, r.w - 48.0f);
      float yb = r.y + r.h - 20.0f - (l->t2[0] ? (float)m.h + 4.0f : 0.0f);
      txt_desenhar_alpha(n, r.x + 24.0f, yb - (float)n.h, a);
      if (l->t2[0]) txt_desenhar_alpha(m, r.x + 24.0f, yb + 4.0f, a); }
    gfx_sem_transformar();
    break; }
  case BV_CARTAZ:
    baAnelFoco(r, 10.0f, f);
    arte(r, l->arte, 10.0f / r.h, 0, a);
    break;
  case BV_ROSTO: {
    GfxRect c = { r.x + 12.0f, r.y, 96.0f, 96.0f };
    baAnelFoco(c, 48.0f, f);
    if (l->tipo == L_CANAL) { v7_cor(c, 48.0f, s3[0], s3[1], s3[2], a); if (l->arte[0]) arte((GfxRect){ c.x + 14, c.y + 14, 68, 68 }, l->arte, 0.2f, 0, a); }
    else arte(c, l->arte, 0.5f, 1, a);
    { TxtLinha t = txt_linha_corta(TXT_R8_22M, l->t1, 0xcf, 0xcf, 0xd5, 255, 120.0f);
      txt_desenhar_alpha(t, r.x + (120.0f - (float)t.w) * 0.5f, c.y + 96.0f + 10.0f, a); }
    break; }
  case BV_PILULA: {
    int foc = animLin[i] > 0.5f;
    TxtLinha t = foc ? txt_linha_corta(TXT_R8_24M, l->t1, (int)(acx[0] * 255), (int)(acx[1] * 255), (int)(acx[2] * 255), 255, r.w - 44.0f)
                     : txt_linha_corta(TXT_R8_24M, l->t1, 0xcf, 0xcf, 0xd5, 255, r.w - 44.0f);
    v7_cor(r, 26.0f, s3[0], s3[1], s3[2], a);
    if (f > 0.0f) v7_cor(r, 26.0f, ac[0], ac[1], ac[2], f);
    txt_desenhar_alpha(t, r.x + 22.0f, r.y + (r.h - (float)t.h) * 0.5f, a);
    break; }
  default: {
    if (f > 0.0f) { v7_cor(r, 10.0f, sff[0], sff[1], sff[2], f); v7_anel(r, 10.0f, 2.0f, 1, 1, 1, 0.9f * f); }
    if (l->arte[0]) arte((GfxRect){ r.x + 12.0f, r.y + 8.0f, l->paisagem ? 100.0f : 38.0f, 56.0f }, l->arte, 0.14f, 0, a);
    else if (l->icone[0]) gfx_icone((GfxRect){ r.x + 16.0f, r.y + 20.0f, 32.0f, 32.0f }, l->icone, 0.85f, 0.85f, 0.88f, a);
    { float tx = r.x + (l->arte[0] ? (l->paisagem ? 128.0f : 66.0f) : 64.0f);
      TxtLinha t = txt_linha_corta(TXT_R8_24M, l->t1, 0xf2, 0xf2, 0xf4, 255, r.x + r.w - 16.0f - tx);
      txt_desenhar_alpha(t, tx, r.y + (l->t2[0] ? 10.0f : (r.h - (float)t.h) * 0.5f), a);
      if (l->t2[0]) {
        TxtLinha s = txt_linha_corta(TXT_R8_20M, l->t2, 0x9a, 0x9a, 0xa3, 255, r.x + r.w - 16.0f - tx);
        txt_desenhar_alpha(s, tx, r.y + 10.0f + (float)t.h + 2.0f, a);
      } }
    break; }
  }
}
// A rolagem da coluna: o foco inteiro a vista.
static float baColRola;
static void baColuna(float cx, float cy, float vis, float a) {
  int i;
  float topo = cy + 32.0f, h = vis - 64.0f;
  if (h <= 0.0f || a <= 0.0f) return;
  baLayout();
  if (painel == P_LISTA && focoL >= 0 && focoL < nLin) {
    GfxRect r = baRet[focoL];
    float alvo = baColRola;
    if (focoL > 0 && baTipoVis[focoL - 1] == BV_CAB && baRet[focoL - 1].y < r.y) r.h += r.y - baRet[focoL - 1].y, r.y = baRet[focoL - 1].y;
    if (r.y - alvo < 0.0f) alvo = r.y;
    if (r.y + r.h + 12.0f - alvo > h) alvo = r.y + r.h + 12.0f - h;
    baColRola = alvo;
  } else if (painel != P_LISTA) baColRola = 0.0f;
  if (baColRola > baColH - h + 12.0f) baColRola = fmaxf(0.0f, baColH - h + 12.0f);
  gfx_recorte(cx + BA_COL_X - 12.0f, topo - 12.0f, BA_COL_W + 24.0f, h + 12.0f);
  for (i = 0; i < nLin; i++) {
    GfxRect r = baRet[i];
    r.x += cx + BA_COL_X; r.y += topo - baColRola;
    if (r.y > topo + h || r.y + r.h < topo - 12.0f) continue;
    baItem(i, r, a * entraLin[i]);
  }
  gfx_sem_recorte();
}

// NAVEGACAO NA COLUNA PELA GEOMETRIA: o vizinho mais proximo na direcao, com
// sobreposicao no outro eixo preferida (fileiras de cartazes e de rostos).
static int baVizinho(int de, int dx, int dy) {
  int i, melhor = -1;
  float mx = 1e9f;
  GfxRect a = baRet[de];
  float acx = a.x + a.w * 0.5f, acy = a.y + a.h * 0.5f;
  for (i = 0; i < nLin; i++) {
    GfxRect b = baRet[i];
    float bcx = b.x + b.w * 0.5f, bcy = b.y + b.h * 0.5f, d, lado;
    if (i == de || !focavel(lin[i].tipo)) continue;
    if (dx > 0 && b.x < a.x + a.w - 1.0f) continue;
    if (dx < 0 && b.x + b.w > a.x + 1.0f) continue;
    if (dy > 0 && b.y < a.y + a.h - 1.0f) continue;
    if (dy < 0 && b.y + b.h > a.y + 1.0f) continue;
    if (dx) { d = fabsf(bcx - acx); lado = fabsf(bcy - acy); if (b.y < a.y + a.h && b.y + b.h > a.y) lado = 0.0f; }
    else { d = fabsf(bcy - acy); lado = fabsf(bcx - acx) * 0.25f; }
    d += lado * 3.0f;
    if (d < mx) { mx = d; melhor = i; }
  }
  return melhor;
}

// --- o campo ----------------------------------------------------------------
typedef struct { const char *icone, *texto; int painel; } BaBotao;
static int baBotoes(BaBotao *b) {
  int n = 0;
  if (nConsulta > 0) b[n++] = (BaBotao){ NULL, "×", P_LIMPAR };
  if (ditadoDisponivel()) b[n++] = (BaBotao){ "v7_mic", "Falar", P_MIC };
  if (celDisponivel()) b[n++] = (BaBotao){ "v7_cel", "Digitar pelo celular", P_CEL };
  return n;
}
static float baBotaoW(const BaBotao *b) {
  float w = (float)txt_linha(TXT_R8_22M, b->texto, 255, 255, 255, 255).w + 36.0f;
  if (b->icone) w += 24.0f + 10.0f;
  return w < 52.0f ? 52.0f : w;
}
static void baOnda(float x, float yc, float a, Uint32 t) {
  int i;
  for (i = 0; i < 5; i++) {
    // keyframes wv: 10 -> 38 -> 10 px em 0,9 s, ease-in-out, 0,12 s de atraso
    float ph = fmodf((float)t / 900.0f - (float)i * (0.12f / 0.9f) + 10.0f, 1.0f);
    float k = ph < 0.5f ? ph * 2.0f : (1.0f - ph) * 2.0f, h;
    k = k * k * (3.0f - 2.0f * k);
    h = 10.0f + 28.0f * k;
    v7_cor((GfxRect){ x + (float)i * 12.0f, yc - h * 0.5f, 6.0f, h }, 3.0f, 1, 1, 1, a);
  }
}
static void baCampoDesenhar(Uint32 t) {
  float raio, sf[3], ac[3], acx[3], ca = baCampoA(t), x, xd, yc;
  GfxRect R = baCampo(t, &raio);
  BaBotao bt[3];
  int nb, i, ouve = ouvindo() || (baVozIn && !baVozOut);
  v7_sup(V7_SF, &sf[0], &sf[1], &sf[2]);
  v7_ac(&ac[0], &ac[1], &ac[2]); v7_acx(&acx[0], &acx[1], &acx[2]);
  v7_cor(R, raio, sf[0], sf[1], sf[2], 1.0f);
  v7_anel(R, raio, 1.0f, 0x2e / 255.0f, 0x2e / 255.0f, 0x34 / 255.0f, 1.0f);
  if (ponteiro_ativo()) ponteiro_alvo(R.x, R.y, R.w, R.h, focarCampo, NULL, 0, 0);
  if (ca <= 0.0f) return;
  gfx_recorte(R.x, R.y, R.w, R.h);
  yc = R.y + R.h * 0.5f;
  gfx_icone((GfxRect){ R.x + 26.0f, yc - 15.0f, 30.0f, 30.0f }, "v7_lupa", 1, 1, 1, ca);
  x = R.x + 26.0f + 30.0f + 18.0f;
  // os botoes, da direita para a esquerda
  nb = baBotoes(bt);
  xd = R.x + R.w - 26.0f;
  for (i = nb - 1; i >= 0; i--) {
    float w = baBotaoW(&bt[i]);
    GfxRect b = { xd - w, yc - 26.0f, w, 52.0f };
    int foc = painel == bt[i].painel;
    TxtLinha l = foc ? txt_linha(TXT_R8_22M, bt[i].texto, (int)(acx[0] * 255), (int)(acx[1] * 255), (int)(acx[2] * 255), 255)
                     : txt_linha(TXT_R8_22M, bt[i].texto, 0xcf, 0xcf, 0xd5, 255);
    float c0 = foc ? acx[0] : 0xcf / 255.0f, c1 = foc ? acx[1] : 0xcf / 255.0f, c2 = foc ? acx[2] : 0xd5 / 255.0f;
    if (foc) v7_cor(b, 26.0f, ac[0], ac[1], ac[2], ca);
    else v7_anel(b, 26.0f, 1.0f, 0x2c / 255.0f, 0x2c / 255.0f, 0x32 / 255.0f, ca);
    if (bt[i].icone) {
      gfx_icone((GfxRect){ b.x + 18.0f, yc - 12.0f, 24.0f, 24.0f }, bt[i].icone, c0, c1, c2, ca);
      txt_desenhar_alpha(l, b.x + 18.0f + 24.0f + 10.0f, yc - (float)l.h * 0.5f, ca);
    } else txt_desenhar_alpha(l, b.x + (b.w - (float)l.w) * 0.5f, yc - (float)l.h * 0.5f, ca);
    if (ponteiro_ativo()) ponteiro_alvo(b.x, b.y, b.w, b.h, focarCampo, NULL,
                                        bt[i].painel == P_MIC ? 1 : bt[i].painel == P_CEL ? 2 : 3, 0);
    xd = b.x - 10.0f;
  }
  // o texto (30/500), o placeholder (#77777f) e o cursor; ouvindo, a onda
  if (ouve && !nConsulta) baOnda(x, yc, ca, t);
  else {
    const char *av = st_dono() == ST_SPOT || !st_dono() ? st_aviso() : "";
    const char *ph = av[0] ? i18n(av) : modoAjustes ? i18n(modoGuia ? "Buscar no guia" : "Buscar nos ajustes")
                   : i18n("Buscar filmes, séries, pessoas e canais");
    TxtLinha l = nConsulta ? txt_linha_corta(TXT_R8_30M, consulta, 0xf2, 0xf2, 0xf4, 255, xd - 12.0f - x)
                           : txt_linha_corta(TXT_R8_30M, ph, 0x77, 0x77, 0x7f, 255, xd - 12.0f - x);
    txt_desenhar_alpha(l, x, yc - (float)l.h * 0.5f, ca);
    if (!ouve && (t / 500u) % 2u == 0u && (painel == P_CAMPO || painel == P_TECLADO || digitandoSis()))
      v7_cor((GfxRect){ x + (nConsulta ? (float)l.w + 2.0f : 0.0f), yc - 16.0f, 3.0f, 32.0f }, 0, 1, 1, 1, ca);
    if (ouve) baOnda(x + (float)l.w + 16.0f, yc, ca, t);
  }
  gfx_sem_recorte();
}

// --- a voz ------------------------------------------------------------------
static void baVozDesenhar(float cx, float cy, Uint32 t) {
  float a, s, ac[3], acx[3], s3[3];
  Uint32 t0;
  static const char *const ex[3] = { "Filmes de ação", "Séries de comédia", "Canais de esportes" };
  if (!baVozIn) return;
  if (!baVozOut || (Sint32)(baVozOut - baVozIn) < 0) { t0 = baVozIn + 440u; a = v7_ease(v7_fracao(t, t0, 250.0f)); s = 0.9f + 0.1f * v7_sai(v7_fracao(t, t0, 300.0f)); }
  else { a = 1.0f - v7_ease(v7_fracao(t, baVozOut, 250.0f)); s = 1.0f - 0.1f * v7_sai(v7_fracao(t, baVozOut, 300.0f)); }
  if (a <= 0.0f) return;
  v7_ac(&ac[0], &ac[1], &ac[2]); v7_acx(&acx[0], &acx[1], &acx[2]); v7_sup(V7_SF3, &s3[0], &s3[1], &s3[2]);
  // O bloco inteiro (microfone, titulo, frase e sugestoes) centrado na altura
  // do corpo de voz (460 px): o topo sai da altura medida, nao de y + 40.
  { TxtLinha h4m = txt_linha(TXT_R8_34S, st_estado() == ST_PERMISSAO ? "Permita o microfone para falar…" : "Fale agora", 255, 255, 255, 255);
    float alto = 140.0f + 40.0f + (float)h4m.h + 8.0f + 33.6f + 22.0f + 48.0f;
    cy += (BA_VOZ_H - alto) * 0.5f - 40.0f; }
  gfx_transformar(cx + BA_W * 0.5f, cy + 40.0f + 190.0f, s, 0, 0);
  { float mx = cx + BA_W * 0.5f - 70.0f, my = cy + 40.0f;
    int k;
    // as duas ondas: aro de 2 px branco a .35, de 0,85 a 1,5 em 1,6 s (ease-out)
    for (k = 0; k < 2; k++) {
      float ph = fmodf(((float)t - (float)k * 800.0f) / 1600.0f + 10.0f, 1.0f), e = 1.0f - (1.0f - ph) * (1.0f - ph);
      float sc = 0.85f + 0.65f * e, rr = 88.0f * sc;
      v7_anel((GfxRect){ mx + 70.0f - rr, my + 70.0f - rr, 2.0f * rr, 2.0f * rr }, rr, 2.0f, 1, 1, 1, 0.35f * (1.0f - e) * a);
    }
    v7_cor((GfxRect){ mx, my, 140.0f, 140.0f }, 70.0f, ac[0], ac[1], ac[2], a);
    gfx_icone((GfxRect){ mx + 42.0f, my + 42.0f, 56.0f, 56.0f }, "v7_mic", acx[0], acx[1], acx[2], a); }
  { float y = cy + 40.0f + 140.0f + 40.0f;
    TxtLinha h4 = txt_linha(TXT_R8_34S, st_estado() == ST_PERMISSAO ? "Permita o microfone para falar…" : "Fale agora", 0xf2, 0xf2, 0xf4, 255);
    TxtLinha p = txt_linha(TXT_R8_24R, "Diga o nome de um filme, série, pessoa ou canal.", 0xa9, 0xa9, 0xb1, 255);
    float xs = 0.0f, x;
    int i;
    txt_desenhar_alpha(h4, cx + (BA_W - (float)h4.w) * 0.5f, y, a);
    y += (float)h4.h + 8.0f;
    txt_desenhar_alpha(p, cx + (BA_W - (float)p.w) * 0.5f, y, a);
    y += 33.6f + 22.0f;
    for (i = 0; i < 3; i++) xs += (float)txt_linha(TXT_R8_22M, ex[i], 255, 255, 255, 255).w + 40.0f + (i ? 10.0f : 0.0f);
    x = cx + (BA_W - xs) * 0.5f;
    for (i = 0; i < 3; i++) {
      TxtLinha c = txt_linha(TXT_R8_22M, ex[i], 0xcf, 0xcf, 0xd5, 255);
      GfxRect b = { x, y, (float)c.w + 40.0f, 48.0f };
      v7_cor(b, 24.0f, s3[0], s3[1], s3[2], a);
      txt_desenhar_alpha(c, b.x + 20.0f, b.y + (b.h - (float)c.h) * 0.5f, a);
      x += b.w + 10.0f;
    } }
  gfx_sem_transformar();
}

static void baDesenhar(Uint32 t) {
  float sf[3], sfl[3], rev = baCorpoRevela(t), h = v7_trans(&baCorpoH, t);
  float cx = BA_X, cy = BA_CORPO_Y, colA, qrA;
  ponteiro_camada();
  if (ponteiro_ativo()) ponteiro_alvo(0, 0, NV_LAYOUT_REAL_W, NV_LAYOUT_REAL_H, NULL, NULL, 0, 0);
  baCampoDesenhar(t);
  if (rev <= 0.0f) return;
  v7_sup(V7_SF, &sf[0], &sf[1], &sf[2]); v7_sup(V7_SFL, &sfl[0], &sfl[1], &sfl[2]);
  gfx_recorte(cx - 2.0f, cy - 2.0f, BA_W + 4.0f, (h + 4.0f) * rev);
  v7_cor((GfxRect){ cx, cy, BA_W, h }, 24.0f, sf[0], sf[1], sf[2], 1.0f);
  v7_anel((GfxRect){ cx, cy, BA_W, h }, 24.0f, 1.0f, sfl[0], sfl[1], sfl[2], 1.0f);
  gfx_recorte(cx, cy, BA_W, h * rev);
  // Digitar pelo celular: o teclado apaga a 25 % atras do QR (.kbw .25).
  { int qr = celb_embutido(CELB_SPOT);
    v7_trans_ir(&baQrT, qr ? 1.0f : 0.0f, t, 250.0f, v7_ease);
    qrA = v7_trans(&baQrT, t); }
  { float g = gfx_opacidade_grupo;
    gfx_opacidade_grupo = g * (1.0f - 0.75f * qrA);
    baTeclado(cx, cy, t);
    gfx_opacidade_grupo = g; }
  // A coluna some na voz (.fade .3 s) e volta com o resultado.
  if (baVozIn && (!baVozOut || (Sint32)(baVozOut - baVozIn) < 0)) colA = 1.0f - v7_ease(v7_fracao(t, baVozIn, 300.0f));
  else if (baVozOut) colA = v7_ease(v7_fracao(t, baVozOut + 360u, 300.0f));
  else colA = v7_ease(v7_fracao(t, baAbriu + 600u, 300.0f));
  gfx_sem_recorte();
  { float g = gfx_opacidade_grupo;
    gfx_recorte(cx, cy, BA_W, h * rev);
    baColuna(cx, cy, h * rev, colA * (1.0f - qrA));
    gfx_recorte(cx, cy, BA_W, h * rev);
    if (qrA > 0.0f)   // no lugar dos resultados: QR, endereco e estado
      celb_desenhar_em(CELB_SPOT, (GfxRect){ cx + BA_COL_X, cy + 60.0f, BA_COL_W, h * rev - 60.0f - 32.0f }, qrA);
    baVozDesenhar(cx, cy, t);
    gfx_sem_recorte();
    gfx_opacidade_grupo = g; }
}

// Liga o estado da voz ao relogio da Busca: a entrada (teclas saem, o corpo
// encolhe aos 240 ms) e a saida (o corpo volta aos 160 ms, as teclas em 360).
static void baVozPasso(void) {
  int v = ouvindo();
  Uint32 t = baT();
  if (v == baVoz) return;
  baVoz = v;
  if (v) { baVozIn = t; baVozOut = 0; v7_trans_ir(&baCorpoH, BA_VOZ_H, t + 240u, 320.0f, v7_sai); }
  else { baVozOut = t; v7_trans_ir(&baCorpoH, BA_CORPO_H, t + 160u, 320.0f, v7_sai); }
}
