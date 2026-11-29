// SALVOS C · CAPA E LISTA (versao 7, aprovada pelo dono em 28/11/2026).
// Incluido em salvospainel.c, antes de desenharPainel: usa o estado dele.
//
// O CH+ curto abre uma GAVETA de 760 px na borda direita, por cortina (o
// recorte anda da borda para dentro em 440 ms; fecha em 280 ms), com a Home
// recuando 30 px sob veu de 50 %. No alto, a CAPA de 440 px com a arte do
// titulo em foco (troca por fusao, a nova entrando de escala 1,05), o nome de
// 44 px e a meta embaixo. O cabecalho e o da revista: com o relogio, a pilula
// desce ate o alto da gaveta, perde fundo e borda, a hora cresce de 24 para
// 44 px e vira "21:04 · Salvos · 7 titulos", com a data a direita sobre um fio
// e um degrade; sem relogio, "Salvos · 7 titulos". O texto acompanha a aba.
// Abas em icones de 56 px em y 464 e "Ordenar" a direita; a lista em linhas de
// 96 px (miniatura 16:9 de 128 x 72, titulo de 26 px em ate duas linhas, meta
// de 22 px) com 48 px de folga no fim e sem linha cortada; estado vazio com
// icone, frase e botao. Medidas, tempos e curvas: os da proposta
// (/home/claude/proposta-ch, playS em index.html), em px de 1920 x 1080 REAIS
// (como o menu R8 e a Central K: fora do Tamanho da interface).

#define SC_ABRE_MS   440.0f
#define SC_FECHA_MS  280.0f
#define SC_CAPA_H    440.0f
#define SC_ABAS_Y    464.0f
#define SC_ABA       56.0f
#define SC_LISTA_TOP 544.0f
#define SC_LINHA_H    96.0f
#define SC_LINHA_P   104.0f
#define SC_FOLGA      48.0f

static Uint32 scAbriu, scFechou;
static GfxRect scPil0;               // a pilula (px reais) quando a gaveta abriu
// scPilula (o cabecalho nasce da pilula do relogio), scOrigem/scOrigemOk (a
// pilula que spainel_abrir_de deu) moram la em cima, junto de spainel_abrir_de.
typedef struct { char id[24], url[NV_ARTE_URL_MAX]; V7Trans a, s; } ScCapa;
static ScCapa scCapa[2];
static int scCapaL;
static char scCapaTit[160], scCapaMeta[256];
static V7Trans scLinhaF[SP_MAX];     // o foco de cada linha (box-shadow .15s)

// O RELOGIO DA GAVETA anda com o dt de spainel_atualizar (os testes avancam
// quadros de 1/60 s sem esperar o relogio de verdade; na TV dt e o tempo real).
static Uint32 scRelogio;
static Uint32 scT(void) { if (!scRelogio) scRelogio = SDL_GetTicks() | 1u; return scRelogio; }
static float scX(void) { return NV_LAYOUT_REAL_W - 760.0f; }
static int scPilulaVolta(Uint32 t) {
  (void)t; t = scT(); return scPilula && scFechou && (Sint32)(t - scFechou) < 620; }

static void scAoAbrir(void) {
  Uint32 t = scT();
  float x, y, w, h, e = gfx_escala_ui();
  int i;
  scAbriu = t; scFechou = 0;
  scPilula = 0;
  if (ajustes_relogio_ligado()) {
    // A ilha desenha na tela virtual (Tamanho da interface/texto): para px reais.
    if (scOrigemOk) { scPil0 = (GfxRect){ scOrigem.x * e, scOrigem.y * e, scOrigem.w * e, scOrigem.h * e }; scPilula = 1; }
    else if (ilha_rect(&x, &y, &w, &h)) { scPil0 = (GfxRect){ x * e, y * e, w * e, h * e }; scPilula = 1; }
  }
  scOrigemOk = 0;
  v7_trans_ja(&scClip, 0); v7_trans_ir(&scClip, 1, t, SC_ABRE_MS, v7_sai);
  v7_trans_ja(&scHome, 0); v7_trans_ir(&scHome, 1, t, SC_ABRE_MS, v7_sai);
  v7_trans_ja(&scVeu, 0);  v7_trans_ir(&scVeu, 1, t, SC_ABRE_MS, v7_ease);
  v7_trans_ja(&scTopo, 0); v7_trans_ir(&scTopo, 1, t, 160.0f, v7_ease);
  for (i = 0; i < 2; i++) { scCapa[i].id[0] = 0; scCapa[i].url[0] = 0; v7_trans_ja(&scCapa[i].a, 0); v7_trans_ja(&scCapa[i].s, 1); }
  for (i = 0; i < SP_MAX; i++) v7_trans_ja(&scLinhaF[i], 0);
  scCapaTit[0] = scCapaMeta[0] = 0;
}
static void scAoFechar(void) {
  Uint32 t = scT();
  if (!scAbriu || scFechou) return;
  scFechou = t;
  v7_trans_ir(&scClip, 0, t, SC_FECHA_MS, v7_fecha);
  v7_trans_ir(&scHome, 0, t, SC_FECHA_MS, v7_sai);
  v7_trans_ir(&scVeu, 0, t, SC_FECHA_MS, v7_ease);
  v7_trans_ir(&scTopo, 0, t, 160.0f, v7_ease);
}

// O texto da meta de um titulo: o que falta quando ha progresso; senao tipo,
// a meta do catalogo e a nota.
static void scMeta(const SPLinha *l, char *meta, size_t n) {
  char nota[24];
  meta[0] = 0;
  if (l->progresso > 0 && l->txtRestante[0]) { snprintf(meta, n, "%s", l->txtRestante); return; }
  juntar(meta, n, i18n(tipoRotulo(l)));
  juntar(meta, n, l->meta);
  notaTexto(nota, sizeof nota, l->nota);
  juntar(meta, n, nota);
}

// A CAPA segue o titulo em foco na aba Salvos; fora dela fica a ultima.
static void scCapaAtualizar(Uint32 t) {
  const SPLinha *l = NULL;
  int n;
  if (aba == SP_ABA_SALVOS && foco >= 0 && foco < nLinhas) l = &linhas[foco];
  else if (!scCapa[scCapaL].id[0] && nLinhas > 0) l = &linhas[0];
  if (!l || !strcmp(l->id, scCapa[scCapaL].id)) return;
  n = scCapaL ^ 1;
  snprintf(scCapa[n].id, sizeof scCapa[n].id, "%s", l->id);
  snprintf(scCapa[n].url, sizeof scCapa[n].url, "%s", l->fundo[0] ? l->fundo : l->poster);
  // .cov .l: transition opacity .32s, transform .5s (ease); a nova de 1,05.
  v7_trans_ja(&scCapa[n].a, 0); v7_trans_ir(&scCapa[n].a, 1, t, 320.0f, v7_ease);
  v7_trans_ja(&scCapa[n].s, 1.05f); v7_trans_ir(&scCapa[n].s, 1, t, 500.0f, v7_ease);
  v7_trans_ir(&scCapa[scCapaL].a, 0, t, 320.0f, v7_ease);
  scCapaL = n;
  snprintf(scCapaTit, sizeof scCapaTit, "%s", l->titulo);
  scMeta(l, scCapaMeta, sizeof scCapaMeta);
}

static void scCapaDesenhar(float X, float cx, Uint32 t) {
  float sf[3];
  int i;
  v7_sup(V7_SF, &sf[0], &sf[1], &sf[2]);
  for (i = 0; i < 2; i++) {
    int l = i == 0 ? scCapaL ^ 1 : scCapaL;
    float a = v7_trans(&scCapa[l].a, t), s = v7_trans(&scCapa[l].s, t);
    if (a <= 0.0f || !scCapa[l].url[0]) continue;
    gfx_recorte(cx, 0, X + 760.0f - cx, SC_CAPA_H);
    gfx_transformar(X + 380.0f, SC_CAPA_H * 0.5f, s, 0, 0);
    capaArte((GfxRect){ X, 0, 760.0f, SC_CAPA_H }, scCapa[l].url, 0.0f, a);
    gfx_sem_transformar();
  }
  gfx_recorte(cx, 0, X + 760.0f - cx, SC_CAPA_H);
  // ::after: linear-gradient(0deg, var(--sf) 2%, transparent 60%)
  v7_degrade((GfxRect){ X, SC_CAPA_H * 0.40f, 760.0f, SC_CAPA_H * 0.58f }, 0, sf[0], sf[1], sf[2], 1.0f);
  v7_cor((GfxRect){ X, SC_CAPA_H * 0.98f, 760.0f, SC_CAPA_H * 0.02f + 0.5f }, 0, sf[0], sf[1], sf[2], 1.0f);
  // .tt: o nome (44/700, linha 1,05) e a meta (22/500 #cfcfd5), a 24 da base.
  if (scCapaTit[0]) {
    float g = gfx_opacidade_grupo, h, mh = 26.6f, y;
    gfx_opacidade_grupo = 0.0f;
    h = txt_bloco_corta(TXT_R8_44B, scCapaTit, 242, 242, 244, 0, 0, 680.0f, 46.2f, 1.0f, 2);
    gfx_opacidade_grupo = g;
    y = SC_CAPA_H - 24.0f - (scCapaMeta[0] ? mh + 8.0f : 0.0f) - h;
    txt_bloco_corta(TXT_R8_44B, scCapaTit, 242, 242, 244, X + 40.0f, y, 680.0f, 46.2f, 1.0f, 2);
    if (scCapaMeta[0]) {
      TxtLinha m = txt_linha_corta(TXT_R8_22M, scCapaMeta, 0xcf, 0xcf, 0xd5, 255, 680.0f);
      txt_desenhar_alpha(m, X + 40.0f, y + h + 8.0f + (mh - (float)m.h) * 0.5f, 1.0f);
    }
  }
}

// O cabecalho da aba: "Salvos · 7 titulos", "Atividade", "Avisos"...
static void scCabecalhoTexto(char *nome, size_t nn, char *conta, size_t nc) {
  snprintf(nome, nn, "%s", i18n(editando ? "Editar abas" : rotuloAba(aba)));
  conta[0] = 0;
  if (!editando && aba == SP_ABA_SALVOS)
    snprintf(conta, nc, "%d %s", nLinhas, i18n(nLinhas == 1 ? "título" : "títulos"));
}

static void scTexto(TxtEstilo e, const char *s, float x, float y, float lh, int r, int g, int b, float a) {
  TxtLinha t = txt_linha(e, s, r, g, b, 255);
  txt_desenhar_alpha(t, x, y + (lh - (float)t.h) * 0.5f, a);
}

// .mh: degrade preto de 120 px, o titulo (sem relogio), a data e o fio.
static void scCabecalho(float X, Uint32 t) {
  float mh, rt, ln;
  if (!scFechou) {
    Uint32 t0 = scAbriu + (scPilula ? 440u : 200u);
    mh = v7_ease(v7_fracao(t, t0, 300.0f));
    rt = v7_ease(v7_fracao(t, t0 + 150u, 300.0f));
    ln = v7_sai(v7_fracao(t, t0 + 100u, 450.0f));
  } else {
    mh = 1.0f - v7_ease(v7_fracao(t, scFechou, 300.0f));
    rt = mh; ln = 1.0f - v7_sai(v7_fracao(t, scFechou, 450.0f));
  }
  if (mh <= 0.0f) return;
  v7_degrade((GfxRect){ X, 0, 760.0f, 120.0f }, 1, 0, 0, 0, 0.72f * mh);
  if (!scPilula) {
    char nome[96], conta[48];
    scCabecalhoTexto(nome, sizeof nome, conta, sizeof conta);
    { TxtLinha tn = txt_linha(TXT_R8_30S, nome, 0xf2, 0xf2, 0xf4, 255);
      txt_desenhar_alpha(tn, X + 40.0f, 30.0f + (36.3f - (float)tn.h) * 0.5f, mh);
      if (conta[0]) {
        // .mht small: 22/500 #9a9aa3, 12 de margem, na linha de base do titulo
        TxtLinha tc = txt_linha(TXT_R8_22M, conta, 0x9a, 0x9a, 0xa3, 255);
        txt_desenhar_alpha(tc, X + 40.0f + (float)tn.w + 12.0f, 30.0f + 36.3f * 0.5f + (float)tn.h * 0.5f - (float)tc.h - 2.0f, mh);
      } }
  }
  { char d[64];
    TxtLinha td;
    v7_data_hoje(d, sizeof d);
    td = txt_linha(TXT_R8_22M, d, 0xcf, 0xcf, 0xd5, 255);
    txt_desenhar_alpha(td, X + 760.0f - 40.0f - (float)td.w, 44.0f + (26.6f - (float)td.h) * 0.5f, rt * mh); }
  if (ln > 0.0f) v7_cor((GfxRect){ X + 40.0f, 104.0f, 680.0f * ln, 1.0f }, 0, 1, 1, 1, 0.18f * mh);
}

// A PILULA QUE VIRA CABECALHO, com o relogio: desce ate (X+28, 28, 176 x 56);
// aos 300 ms perde fundo e borda, alinha a esquerda, estica a 520 x 56 de
// raio 12 e a hora cresce de 24 para 44 px; entra "· Salvos · 7 titulos".
// Fechando, o inverso, e aos 160 ms ela volta ao lugar da ilha.
static void scPilulaDesenhar(float X, Uint32 t) {
  float px, py, pw, ph, pr, fundo, hora, lbl, lblW, m;
  GfxRect a0 = scPil0, a1 = { X + 28.0f, 28.0f, 176.0f, 56.0f }, a2 = { X + 28.0f, 28.0f, 520.0f, 56.0f };
  float r0 = scPil0.h * 0.5f;
  if (!scFechou) {
    float f1 = v7_sai(v7_fracao(t, scAbriu, 440.0f)), f2 = v7_sai(v7_fracao(t, scAbriu + 300u, 440.0f));
    float m1 = v7_sai(v7_fracao(scAbriu + 300u, scAbriu, 440.0f));
    GfxRect b = { a0.x + (a1.x - a0.x) * m1, a0.y + (a1.y - a0.y) * m1, a0.w + (a1.w - a0.w) * m1, a0.h + (a1.h - a0.h) * m1 };
    float br = r0 + (28.0f - r0) * m1;
    if ((Sint32)(t - scAbriu) < 300) { px = a0.x + (a1.x - a0.x) * f1; py = a0.y + (a1.y - a0.y) * f1; pw = a0.w + (a1.w - a0.w) * f1;
                                       ph = a0.h + (a1.h - a0.h) * f1; pr = r0 + (28.0f - r0) * f1; }
    else { px = b.x + (a2.x - b.x) * f2; py = b.y + (a2.y - b.y) * f2; pw = b.w + (a2.w - b.w) * f2; ph = b.h + (a2.h - b.h) * f2;
           pr = br + (12.0f - br) * f2; }
    fundo = 1.0f - v7_ease(v7_fracao(t, scAbriu + 300u, 300.0f));
    hora = f2;
    lbl = v7_ease(v7_fracao(t, scAbriu + 300u, 300.0f));
    lblW = v7_ease(v7_fracao(t, scAbriu + 300u, 400.0f));
    m = f2;
  } else {
    GfxRect d = a0;
    float f1 = v7_sai(v7_fracao(t, scFechou, 440.0f)), f2 = v7_sai(v7_fracao(t, scFechou + 160u, 440.0f));
    float m1 = v7_sai(v7_fracao(scFechou + 160u, scFechou, 440.0f));
    GfxRect b = { a2.x + (a1.x - a2.x) * m1, a2.y + (a1.y - a2.y) * m1, a2.w + (a1.w - a2.w) * m1, a2.h + (a1.h - a2.h) * m1 };
    float br = 12.0f + (28.0f - 12.0f) * m1;
    if (destinoOk) { float e = gfx_escala_ui(); d = (GfxRect){ destino.x * e, destino.y * e, destino.w * e, destino.h * e }; r0 = d.h * 0.5f; }
    if ((Sint32)(t - scFechou) < 160) { px = a2.x + (a1.x - a2.x) * f1; py = a2.y + (a1.y - a2.y) * f1; pw = a2.w + (a1.w - a2.w) * f1;
                                        ph = a2.h + (a1.h - a2.h) * f1; pr = 12.0f + (28.0f - 12.0f) * f1; }
    else { px = b.x + (d.x - b.x) * f2; py = b.y + (d.y - b.y) * f2; pw = b.w + (d.w - b.w) * f2; ph = b.h + (d.h - b.h) * f2;
           pr = br + (r0 - br) * f2; }
    fundo = v7_ease(v7_fracao(t, scFechou, 300.0f));
    hora = 1.0f - f1;
    lbl = 1.0f - v7_ease(v7_fracao(t, scFechou, 300.0f));
    lblW = 1.0f - v7_ease(v7_fracao(t, scFechou, 400.0f));
    m = 1.0f - f2;
  }
  { GfxRect R = { px, py, pw, ph };
    float sf[3], k = (24.0f + 20.0f * hora) / 44.0f, esq;
    char hh[16], suf[4], nome[96], conta[48], rot[200];
    struct tm tm; time_t now = time(NULL);
    TxtLinha th, tl;
    localtime_r(&now, &tm);
    hora_tela_partes(hh, sizeof hh, suf, sizeof suf, &tm);
    if (suf[0]) { size_t u = strlen(hh); snprintf(hh + u, sizeof hh - u, " %s", suf); }
    scCabecalhoTexto(nome, sizeof nome, conta, sizeof conta);
    snprintf(rot, sizeof rot, conta[0] ? "\xc2\xb7 %s \xc2\xb7 %s" : "\xc2\xb7 %s", nome, conta);
    v7_sup(V7_SF, &sf[0], &sf[1], &sf[2]);
    if (fundo > 0.0f) {
      v7_cor(R, pr, sf[0], sf[1], sf[2], fundo);
      v7_anel(R, pr, 1.0f, 0x2c / 255.0f, 0x2c / 255.0f, 0x32 / 255.0f, fundo);
    }
    th = txt_linha(TXT_R8_44S, hh, 0xf2, 0xf2, 0xf4, 255);
    tl = txt_linha(TXT_R8_24M, rot, 0x9a, 0x9a, 0xa3, 255);
    { float wh = (float)th.w * k, wl = (float)tl.w * lblW;
      float centro = R.x + (R.w - wh) * 0.5f, esqA = R.x + 12.0f;
      esq = centro + (esqA - centro) * m;
      gfx_recorte(R.x, R.y, R.w, R.h);
      gfx_transformar(esq, R.y + R.h * 0.5f, k, 0, 0);
      txt_desenhar_alpha(th, esq, R.y + R.h * 0.5f - (float)th.h * 0.5f, 1.0f);
      gfx_sem_transformar();
      if (lbl > 0.0f && wl > 0.5f) {
        float lx = esq + wh + 14.0f * lblW;
        float lw = R.x + R.w - lx;
        gfx_recorte(lx, R.y, wl < lw ? wl : lw, R.h);
        txt_desenhar_alpha(tl, lx, R.y + (R.h - (float)tl.h) * 0.5f, lbl);
      }
      gfx_sem_recorte(); } }
}

// As ABAS em icones (.ic5): 56 px redondos, 10 de vao, a aberta com o aro de
// 2 px e o icone na cor de destaque; com o D-pad nela, cheia na cor. O lapis
// (Editar abas) fecha a fileira. A contagem de novidades (recomendacao,
// pedido, aviso) vira um ponto na cor de destaque no canto do icone.
static const char *scIconeAba(int i, char *buf, size_t n) {
  const char *a = iconeAba(i);
  snprintf(buf, n, "v7_%s", a + 3);
  return buf;
}
static void scAbas(float X, float a) {
  float ac[3], acx[3], s3[3], x = X + 40.0f;
  int pos;
  v7_ac(&ac[0], &ac[1], &ac[2]); v7_acx(&acx[0], &acx[1], &acx[2]);
  v7_sup(V7_SF3, &s3[0], &s3[1], &s3[2]);
  for (pos = 0; pos <= SP_ABA_N; pos++) {
    int lapis = pos == SP_ABA_N, i = lapis ? -1 : abaOrdem[pos], ativa, focada, novo = 0;
    GfxRect r;
    char ib[48];
    const char *ic;
    if (!lapis && !abaNaFaixa(i)) continue;
    ativa = !lapis && i == aba;
    focada = foco == SP_FOCO_ABAS && (lapis ? editLapis : (ativa && !editLapis));
    r = (GfxRect){ x, SC_ABAS_Y, SC_ABA, SC_ABA };
    ic = lapis ? "aj_pencil" : scIconeAba(i, ib, sizeof ib);
    if (focada) v7_cor(r, 28.0f, ac[0], ac[1], ac[2], a);
    else {
      v7_cor(r, 28.0f, s3[0], s3[1], s3[2], a);
      if (ativa) v7_anel(r, 28.0f, 2.0f, ac[0], ac[1], ac[2], a);
    }
    { float c0 = focada ? acx[0] : ativa ? ac[0] : 0xbd / 255.0f,
            c1 = focada ? acx[1] : ativa ? ac[1] : 0xbd / 255.0f,
            c2 = focada ? acx[2] : ativa ? ac[2] : 0xc4 / 255.0f;
      gfx_icone((GfxRect){ r.x + 15.0f, r.y + 15.0f, 26.0f, 26.0f }, ic, c0, c1, c2, a); }
    if (!lapis) { contaDaAba(i, &novo); if (novo) v7_cor((GfxRect){ r.x + r.w - 14.0f, r.y + 2.0f, 12.0f, 12.0f }, 6.0f, ac[0], ac[1], ac[2], a); }
    if (spPont) ponteiro_alvo(r.x, r.y, r.w, r.h, ponteiroAbasFoco, lapis ? NULL : ponteiroAbaAbrir, i, lapis);
    x += SC_ABA + 10.0f;
  }
}
// "ORDENAR" (.ord) a direita da fileira das abas: a porta da organizacao da
// lista (na aba Amigos, "Organizar"). OK abre a escolha.
static void scOrdenar(float X, float a) {
  float ac[3], acx[3];
  const char *s = aba == SP_ABA_SOCIAL ? "Organizar" : "Ordenar";
  TxtLinha t;
  GfxRect r;
  int f = foco == SP_FOCO_BARRA;
  if (!temBarra()) return;
  v7_ac(&ac[0], &ac[1], &ac[2]); v7_acx(&acx[0], &acx[1], &acx[2]);
  t = f ? txt_linha(TXT_R8_22M, s, (int)(acx[0] * 255), (int)(acx[1] * 255), (int)(acx[2] * 255), 255)
        : txt_linha(TXT_R8_22M, s, 0xcf, 0xcf, 0xd5, 255);
  r = (GfxRect){ X + 760.0f - 40.0f - ((float)t.w + 40.0f), 468.0f, (float)t.w + 40.0f, 48.0f };
  if (f) v7_cor(r, 24.0f, ac[0], ac[1], ac[2], a);
  else v7_anel(r, 24.0f, 1.0f, 0x2c / 255.0f, 0x2c / 255.0f, 0x32 / 255.0f, a);
  txt_desenhar_alpha(t, r.x + 20.0f, r.y + (r.h - (float)t.h) * 0.5f, a);
  if (spPont) ponteiro_alvo(r.x, r.y, r.w, r.h, ponteiroChip, NULL, 0, 0);
}

// UMA LINHA DOS SALVOS (.cr): 96 px, raio 12; miniatura 16:9 de 128 x 72 em
// (12, 12), raio 8; o titulo (26/600, ate duas linhas) e a meta (22/500
// #9a9aa3) a partir de x 158, y 14. Foco: superficie --sff e contorno de 2 px
// branco a 85 %. Entrada: da direita (30 px) com o fade, em cascata.
static void scLinha(int i, float X, float y, float a, Uint32 t) {
  const SPLinha *l = &linhas[i];
  GfxRect r = { X + 40.0f, y, 680.0f, SC_LINHA_H };
  Uint32 te = scAbriu + 100u + (Uint32)(i < 12 ? i : 12) * 50u;
  float aIn = v7_ease(v7_fracao(t, te, 300.0f)), dx = 30.0f * (1.0f - v7_sai(v7_fracao(t, te, 350.0f)));
  float f, sff[3];
  char meta[256];
  if (i < SP_MAX) {
    v7_trans_ir(&scLinhaF[i], (aberto && i == foco) ? 1.0f : 0.0f, t, 150.0f, v7_ease);
    f = v7_trans(&scLinhaF[i], t);
  } else f = (aberto && i == foco) ? 1.0f : 0.0f;
  a *= aIn;
  if (a <= 0.0f) return;
  r.x += dx;
  v7_sup(V7_SFF, &sff[0], &sff[1], &sff[2]);
  if (f > 0.0f) {
    v7_cor(r, 12.0f, sff[0], sff[1], sff[2], f * a);
    v7_anel(r, 12.0f, 2.0f, 1, 1, 1, 0.85f * f * a);
  }
  capaArte((GfxRect){ r.x + 12.0f, r.y + 12.0f, 128.0f, 72.0f }, l->fundo[0] ? l->fundo : l->poster, 8.0f, a);
  { float g = gfx_opacidade_grupo, h;
    gfx_opacidade_grupo = 0.0f;
    h = txt_bloco_corta(TXT_R8_26S, l->titulo, 242, 242, 244, 0, 0, 510.0f, 29.9f, 1.0f, 2);
    gfx_opacidade_grupo = g;
    txt_bloco_corta(TXT_R8_26S, l->titulo, 242, 242, 244, r.x + 158.0f, r.y + 14.0f, 510.0f, 29.9f, a, 2);
    scMeta(l, meta, sizeof meta);
    if (meta[0]) {
      TxtLinha m = txt_linha_corta(TXT_R8_22M, meta, 0x9a, 0x9a, 0xa3, 255, 510.0f);
      txt_desenhar_alpha(m, r.x + 158.0f, r.y + 14.0f + h + (26.6f - (float)m.h) * 0.5f, a);
    } }
}

// O ESTADO VAZIO (.cemp): o icone num circulo com aro de 2 px, o titulo
// (30/600), a frase (22/400, linha 1,4) e, quando ha para onde ir, o botao.
static void scVazio(float X, const char *ic, const char *tit, const char *frase, const char *botao, int focado, float a) {
  float x = X + 40.0f, y = 552.0f, ac[3], acx[3];
  GfxRect c = { x, y, 64.0f, 64.0f };
  v7_ac(&ac[0], &ac[1], &ac[2]); v7_acx(&acx[0], &acx[1], &acx[2]);
  v7_anel(c, 32.0f, 2.0f, 0x3a / 255.0f, 0x3a / 255.0f, 0x40 / 255.0f, a);
  if (ic[0] == '!') scTexto(TXT_R8_28S, "!", x + (64.0f - (float)txt_linha(TXT_R8_28S, "!", 255, 255, 255, 255).w) * 0.5f, y, 64.0f, 0xcf, 0xcf, 0xd5, a);
  else gfx_icone((GfxRect){ x + 17.0f, y + 17.0f, 30.0f, 30.0f }, ic, 0xcf / 255.0f, 0xcf / 255.0f, 0xd5 / 255.0f, a);
  y += 64.0f + 20.0f;
  scTexto(TXT_R8_30S, tit, x, y, 36.3f, 0xf2, 0xf2, 0xf4, a);
  y += 36.3f + 8.0f;
  y += txt_bloco_corta(TXT_R8_22R, frase, 0xa9, 0xa9, 0xb1, x, y, 660.0f, 30.8f, a, 4);
  if (botao && botao[0]) {
    TxtLinha t = focado ? txt_linha(TXT_R8_22S, botao, (int)(acx[0] * 255), (int)(acx[1] * 255), (int)(acx[2] * 255), 255)
                        : txt_linha(TXT_R8_22S, botao, 0, 0, 0, 255);
    GfxRect b = { x, y + 22.0f, (float)t.w + 52.0f, 56.0f };
    if (focado) v7_cor(b, 28.0f, ac[0], ac[1], ac[2], a); else v7_cor(b, 28.0f, 1, 1, 1, a);
    txt_desenhar_alpha(t, b.x + 26.0f, b.y + (b.h - (float)t.h) * 0.5f, a);
  }
}
static int scAvisosVazio(void) { return aba == SP_ABA_AVISOS && avisos_lista_n() == 0; }

// --- API para o app.c -------------------------------------------------------
void spainel_gaveta_home(float *recuo, float *veu, float *topo) {
  Uint32 t = scT();
  int v = spainel_visivel();
  if (recuo) *recuo = v ? v7_trans(&scHome, t) : 0.0f;
  if (veu) *veu = v ? v7_trans(&scVeu, t) : 0.0f;
  if (topo) *topo = v ? v7_trans(&scTopo, t) : 0.0f;
}
// Chamado no comeco de spainel_atualizar: o relogio da gaveta anda dt.
static Uint32 scRelogioAvancar(float dt) {
  Uint32 ms = dt > 0.0f ? (Uint32)(dt * 1000.0f + 0.5f) : 0u;
  if (ms > 100u) ms = 100u;   // um quadro travado nao pula a animacao inteira
  scT();
  scRelogio += ms;
  if (!scRelogio) scRelogio = 1u;
  return scRelogio;
}
