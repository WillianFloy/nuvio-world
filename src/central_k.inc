// CENTRAL K · DESTAQUE E GRADE (versao 7, aprovada pelo dono em 28/11/2026).
// Incluido no fim de central.c: usa o estado dela (botoes, foco, edicao).
//
// Fora do player a Central deixou de ser a ilha do relogio esticada: e uma
// GAVETA de 760 px na borda direita. Desde 03/12/2026 a abertura e a da gaveta
// World (v7.h): com o relogio, A · a capsula vira o painel; sem ele, O3 · a
// gaveta inteira entra pela direita ja montada, com a Home recuando 30 px,
// sem indicador nenhum (acabaram a barra e a capsula do segurar). Veu de 50 %. No alto, a imagem da opcao em foco (cena vetorial de 760 x
// 380, v7.h) com o quadro do icone, o nome, o estado e a frase; embaixo a
// grade 3 x 3 de blocos de 216 x 150. O cabecalho nasce do indicador do
// segurar: com o relogio, "21:04 · Central de controle" com a hora igual a da
// ilha; sem ele, "Central de controle". No player continua a Central de
// sempre (plrilha), que a proposta nao redesenhou.
//
// Medidas, tempos e curvas: os da proposta (/home/claude/proposta-ch,
// playC em parte4.js e o CSS de index.html), em px de layout de 1920.

#define K_W          760.0f
#define K_FUSAO_MS   240.0f
#define K_ESCALA_MS  500.0f
#define K_TILE_W     216.0f
#define K_TILE_H     150.0f
#define K_PASSO_X    232.0f
#define K_PASSO_Y    166.0f
#define K_GRADE_Y    420.0f
#define K_TILE_R      16.0f
#define K_LINHA_H     56.0f     // a linha da edicao (.crw)
#define K_LINHA_PASSO 64.0f
enum { K_PILULA = 0, K_BARRA, K_CAPSULA };

static Uint32 kAbriu, kFechou;
static int kModo;
static GfxRect kPil0;                    // a pilula da ilha quando a gaveta abriu
typedef struct { int item; V7Trans a, s; } KCam;
static KCam kCam[2];
static int kL, kCur = -1;
static V7Cena kCena[2];
static V7Trans kTopo, kRola, kEdRola;
static V7Gaveta kG;   // a gaveta World (v7.h)
static V7Trans kFocoT[CENTRAL_MAX + 2], kLigT[CENTRAL_MAX + 2];

static Uint32 kT(void) { return kAgora ? kAgora : SDL_GetTicks(); }
static float kX(void) { return NV_LAYOUT_REAL_W - K_W; }
static int kRelogioModo(void) {
  if (ajustes_relogio_ligado()) return K_PILULA;
  return menu_topo_reserva() > 0.0f ? K_BARRA : K_CAPSULA;
}

static void kAoAbrir(void) {
  Uint32 t = kT();
  float x, y, w, h;
  int i;
  if (player_aberto() || previa) { kAbriu = 0; return; }
  kAbriu = t; kFechou = 0;
  kModo = kRelogioModo();
  if (kModo == K_PILULA) {
    // a ilha desenha na tela virtual (Tamanho da interface/texto); a gaveta,
    // nas medidas da proposta (1920 x 1080 reais), como o menu R8
    float e = gfx_escala_ui();
    if (ilha_rect(&x, &y, &w, &h)) kPil0 = (GfxRect){ x * e, y * e, w * e, h * e };
    else kPil0 = (GfxRect){ kX() + 28.0f, 28.0f, 176.0f, 52.0f };
  }
  kCur = -1; kL = 0;
  for (i = 0; i < 2; i++) { kCam[i].item = -1; v7_trans_ja(&kCam[i].a, 0); v7_trans_ja(&kCam[i].s, 1); }
  for (i = 0; i < CENTRAL_MAX + 2; i++) { v7_trans_ja(&kFocoT[i], 0); kLigT[i].t0 = 0; kLigT[i].para = -1.0f; }
  v7g_abrir(&kG, t, kModo == K_PILULA ? &kPil0 : NULL, K_W, NV_LAYOUT_REAL_H);
  v7_trans_ja(&kTopo, 0); v7_trans_ir(&kTopo, 1, t, 160.0f, v7_ease);
  v7_trans_ja(&kRola, 0); v7_trans_ja(&kEdRola, 0);
}
static void kAoFechar(void) {
  Uint32 t = kT();
  if (!kAbriu || kFechou) return;
  kFechou = t;
  v7g_fechar(&kG, t);
  v7_trans_ir(&kTopo, 0, t, 160.0f, v7_ease);
}
// A pilula leva 160 + 440 ms para voltar ao lugar; a gaveta, 280.
static int kVisivel(Uint32 t) {
  if (!kAbriu) return 0;
  if (!kFechou) return 1;
  if (v7g_visivel(&kG, t)) return 1;
  kAbriu = kFechou = 0;
  return 0;
}

// --- o que cada bloco mostra ------------------------------------------------
typedef struct {
  const char *chave, *icone, *nome, *curto, *valor;
  char desc[400], valorBuf[48], iconeBuf[48];
  int lig, n, idx, op;
} KInfo;

// A frase do destaque: a explicacao da tela de Ajustes, so a primeira frase
// (o destaque tem 400 px e tres linhas, como na proposta).
static void kPrimeiraFrase(const char *s, char *d, size_t n) {
  size_t i = 0;
  const char *p;
  if (!s) s = "";
  s = i18n(s);
  for (p = s; *p && i + 1 < n; p++) {
    d[i++] = *p;
    if ((*p == '.' || *p == '!' || *p == '?') && (p[1] == ' ' || p[1] == '\n' || !p[1])) break;
    if (*p == '\n') { i--; break; }
  }
  d[i] = 0;
}
static const char *kIconeV7(const char *chave, const char *icone, char *buf, size_t n) {
  static const struct { const char *chave, *v7; } D[] = {
    { "brilhoPlayerLocal", "v7_bri" }, { "animacoes", "v7_mov" }, { "vidroLocal", "v7_vid" },
    { "trailerAuto", "v7_trl" }, { "qualidade", "v7_qua" }, { "legendaSyncAudioLocal", "v7_syn" },
    { "relogioTelaLocal", "v7_hora" }, { "corDestaque", "v7_cor" }, { "editar", "v7_edi" },
  };
  size_t i;
  for (i = 0; i < sizeof D / sizeof *D; i++) if (chave && !strcmp(D[i].chave, chave)) return D[i].v7;
  if (icone && !strncmp(icone, "aj_", 3)) { snprintf(buf, n, "v7_%s", icone + 3); return buf; }
  return icone ? icone : "";
}
static int kInfo(int i, KInfo *o) {
  int op[CENTRAL_MAX + 1], item[CENTRAL_MAX + 1], n = botoes(op, item);
  memset(o, 0, sizeof *o);
  o->lig = -1; o->idx = -1;
  if (i == n) {
    int it[64];
    o->chave = "editar";
    o->icone = "v7_edi";
    o->nome = o->curto = "Editar atalhos";
    snprintf(o->valorBuf, sizeof o->valorBuf, i18n("%d de %d"), n - temEstat(), ofertas(it));
    o->valor = o->valorBuf;
    snprintf(o->desc, sizeof o->desc, "%s", i18n("Escolha quais atalhos aparecem aqui."));
    o->op = -1;
    return 1;
  }
  if (i < 0 || i > n) return 0;
  { const CentralItem *c = central_catalogo(item[i]);
    if (!c) return 0;
    o->chave = c->chave;
    o->icone = kIconeV7(c->chave, c->icone, o->iconeBuf, sizeof o->iconeBuf);
    o->curto = c->curto;
    o->op = op[i];
    o->nome = c->nome;
    o->lig = ajustes_rapido_ligado(op[i]);
    o->valor = ajustes_rapido_valor(op[i]);
    o->n = o->lig >= 0 ? 0 : ajustes_rapido_n(op[i]);
    o->idx = ajustes_rapido_indice(op[i]);
    kPrimeiraFrase(ajustes_rapido_ajuda(op[i]), o->desc, sizeof o->desc); }
  return 1;
}

// --- a troca do destaque: duas camadas em fusao -----------------------------
static void kMostrar(int i, Uint32 t) {
  int n = kL ^ 1;
  if (i == kCur) return;
  if (kCur < 0) {   // o primeiro, na abertura: ja montado, sem fusao
    kCam[kL].item = i; v7_trans_ja(&kCam[kL].a, 1); v7_trans_ja(&kCam[kL].s, 1);
    kCur = i;
    return;
  }
  kCam[n].item = i;
  v7_trans_ja(&kCam[n].a, 0); v7_trans_ir(&kCam[n].a, 1, t, K_FUSAO_MS, v7_ease);
  v7_trans_ja(&kCam[n].s, 1.04f); v7_trans_ir(&kCam[n].s, 1, t, K_ESCALA_MS, v7_sai);
  v7_trans_ir(&kCam[kL].a, 0, t, K_FUSAO_MS, v7_ease);
  kL = n; kCur = i;
}

// --- pecas ------------------------------------------------------------------
static void kTexto(TxtEstilo e, const char *s, float x, float y, float lh, const float c[3], float a) {
  TxtLinha t = txt_linha(e, s, (int)(c[0] * 255.0f + 0.5f), (int)(c[1] * 255.0f + 0.5f), (int)(c[2] * 255.0f + 0.5f), 255);
  txt_desenhar_alpha(t, x, y + (lh - (float)t.h) * 0.5f, a);
}
static float kLargura(TxtEstilo e, const char *s) { return (float)txt_linha(e, s, 255, 255, 255, 255).w; }

// O estado no destaque: chip grande Ligado/Desligado, "< valor >" com os
// pontos, ou so o valor (Editar atalhos).
static float kEstado(const KInfo *o, float x, float y, float a) {
  float ac[3], acx[3], ink[3] = { 0xf2 / 255.0f, 0xf2 / 255.0f, 0xf4 / 255.0f };
  v7_ac(&ac[0], &ac[1], &ac[2]); v7_acx(&acx[0], &acx[1], &acx[2]);
  if (o->lig >= 0) {
    const char *s = o->lig ? "Ligado" : "Desligado";
    float w = kLargura(TXT_R8_22S, s) + 44.0f;
    GfxRect r = { x, y, w, 44.0f };
    if (o->lig) v7_cor(r, 22.0f, ac[0], ac[1], ac[2], a);
    else v7_anel(r, 22.0f, 1.5f, 0x4a / 255.0f, 0x4a / 255.0f, 0x52 / 255.0f, a);
    { const float cc[3] = { 0xcf / 255.0f, 0xcf / 255.0f, 0xd5 / 255.0f };
      kTexto(TXT_R8_22S, s, x + 22.0f, y, 44.0f, o->lig ? acx : cc, a); }
    return 44.0f;
  }
  { const float sec[3] = { 0x8d / 255.0f, 0x8d / 255.0f, 0x96 / 255.0f };
    float lh = 34.0f, xx = x;
    if (o->n > 0) { kTexto(TXT_R8_28S, "‹", xx, y, lh, sec, a); xx += kLargura(TXT_R8_28S, "‹") + 16.0f; }
    kTexto(TXT_R8_28S, o->valor, xx, y, lh, ink, a); xx += kLargura(TXT_R8_28S, o->valor);
    if (o->n > 0) {
      int k;
      xx += 16.0f;
      kTexto(TXT_R8_28S, "›", xx, y, lh, sec, a); xx += kLargura(TXT_R8_28S, "›") + 18.0f;
      for (k = 0; k < o->n; k++) {
        float w = k == o->idx ? 24.0f : 10.0f;
        if (k == o->idx) v7_cor((GfxRect){ xx, y + (lh - 10.0f) * 0.5f, w, 10.0f }, 5.0f, 1, 1, 1, a);
        else v7_cor((GfxRect){ xx, y + (lh - 10.0f) * 0.5f, w, 10.0f }, 5.0f, 0x3a / 255.0f, 0x3a / 255.0f, 0x42 / 255.0f, a);
        xx += w + 8.0f;
      }
    }
    return lh; }
}

// O texto do destaque (.skt): quadro do icone de 96 px na cor de destaque,
// nome de 42 px, estado e frase (max. 400 px), a partir de y 196.
static void kDestaqueTexto(int i, float X, float a) {
  KInfo o;
  float ac[3], acx[3], ink[3] = { 0xf2 / 255.0f, 0xf2 / 255.0f, 0xf4 / 255.0f };
  float x = X + 40.0f, y = 196.0f, tx, ty;
  GfxRect bx = { x, y, 96.0f, 96.0f };
  if (a <= 0.0f || !kInfo(i, &o)) return;
  v7_ac(&ac[0], &ac[1], &ac[2]); v7_acx(&acx[0], &acx[1], &acx[2]);
  v7_sombra(bx, 22.0f, 10.0f, 30.0f, -8.0f, 0.6f * a);
  v7_cor(bx, 22.0f, ac[0], ac[1], ac[2], a);
  gfx_icone((GfxRect){ x + 22.0f, y + 22.0f, 52.0f, 52.0f }, o.icone, acx[0], acx[1], acx[2], a);
  tx = x + 96.0f + 26.0f;
  ty = y;
  { float g = gfx_opacidade_grupo, h;
    float w = X + K_W - 40.0f - tx;
    gfx_opacidade_grupo = 0.0f;
    h = txt_bloco_corta(TXT_R8_42B, o.nome, 242, 242, 244, 0, 0, w, 44.1f, 1.0f, 2);
    gfx_opacidade_grupo = g;
    txt_bloco_corta(TXT_R8_42B, o.nome, 242, 242, 244, tx, ty, w, 44.1f, a, 2);
    ty += h + 12.0f; }
  ty += kEstado(&o, tx, ty, a) + 12.0f;
  if (o.desc[0]) txt_bloco_corta(TXT_R8_22R, o.desc, 0xc4, 0xc4, 0xcc, tx, ty, 400.0f, 29.7f, a, 3);
  (void)ink;
}

// UM BLOCO (.tk): 216 x 150, raio 16, superficie 2 do tom; o quadro do icone
// (48, raio 12, superficie 3) em cima, o nome no meio e o estado embaixo.
// Ligado: o bloco na cor de destaque e o quadro preto com o icone na cor.
// Foco: 3 px da superficie e 3 px da cor de destaque em volta.
static void kBloco(int i, GfxRect r, float lig, float foco, float a) {
  KInfo o;
  float ac[3], acx[3], s2[3], s3[3], sf[3], ink[3] = { 0xf2 / 255.0f, 0xf2 / 255.0f, 0xf4 / 255.0f };
  float tc[3], ic[3], ib[3];
  int k;
  if (a <= 0.0f || !kInfo(i, &o)) return;
  v7_ac(&ac[0], &ac[1], &ac[2]); v7_acx(&acx[0], &acx[1], &acx[2]);
  v7_sup(V7_SF2, &s2[0], &s2[1], &s2[2]); v7_sup(V7_SF3, &s3[0], &s3[1], &s3[2]); v7_sup(V7_SF, &sf[0], &sf[1], &sf[2]);
  for (k = 0; k < 3; k++) {
    float e8 = 0xe8 / 255.0f;
    tc[k] = ink[k] + (acx[k] - ink[k]) * lig;
    ic[k] = (k == 2 ? 0xec / 255.0f : e8) + (ac[k] - (k == 2 ? 0xec / 255.0f : e8)) * lig;
    ib[k] = s3[k] * (1.0f - lig);
  }
  if (foco > 0.0f) {
    v7_anel((GfxRect){ r.x - 6.0f, r.y - 6.0f, r.w + 12.0f, r.h + 12.0f }, K_TILE_R + 6.0f, 3.0f, ac[0], ac[1], ac[2], foco * a);
    v7_anel((GfxRect){ r.x - 3.0f, r.y - 3.0f, r.w + 6.0f, r.h + 6.0f }, K_TILE_R + 3.0f, 3.0f, sf[0], sf[1], sf[2], foco * a);
  }
  v7_cor(r, K_TILE_R, s2[0], s2[1], s2[2], a);
  if (lig > 0.0f) v7_cor(r, K_TILE_R, ac[0], ac[1], ac[2], lig * a);
  v7_cor((GfxRect){ r.x + 16.0f, r.y + 16.0f, 48.0f, 48.0f }, 12.0f, ib[0], ib[1], ib[2], a);
  gfx_icone((GfxRect){ r.x + 16.0f + 9.0f, r.y + 16.0f + 9.0f, 30.0f, 30.0f }, o.icone, ic[0], ic[1], ic[2], a);
  // O nome em ate duas linhas de 184 px; com duas nao sobra folga (o flex
  // da proposta encosta os tres).
  { const char *nome = o.nome, *sv = o.lig >= 0 ? (o.lig ? "Ligado" : "Desligado") : o.valor;
    float w = r.w - 32.0f, g = gfx_opacidade_grupo, h, svH = 24.2f, livre, yb;
    int ti[3] = { (int)(tc[0] * 255.0f + 0.5f), (int)(tc[1] * 255.0f + 0.5f), (int)(tc[2] * 255.0f + 0.5f) };
    gfx_opacidade_grupo = 0.0f;
    h = txt_bloco(TXT_R8_22S, nome, 255, 255, 255, 0, 0, w, 25.3f, 1.0f, 0);
    if (h > 25.3f * 2.0f + 1.0f && o.curto) { nome = o.curto; h = txt_bloco(TXT_R8_22S, nome, 255, 255, 255, 0, 0, w, 25.3f, 1.0f, 0); }
    if (h > 25.3f * 2.0f + 1.0f) h = 25.3f * 2.0f;
    gfx_opacidade_grupo = g;
    livre = (K_TILE_H - 32.0f) - 48.0f - h - svH;
    yb = r.y + 16.0f + 48.0f + (livre > 0.0f ? livre * 0.5f : 0.0f);
    txt_bloco_corta(TXT_R8_22S, nome, ti[0], ti[1], ti[2], r.x + 16.0f, yb, w, 25.3f, a, 2);
    if (sv && sv[0]) {
      TxtLinha t = txt_linha_corta(TXT_R8_20M, sv, ti[0], ti[1], ti[2], 255, w);
      float sy = livre >= 0.0f ? r.y + K_TILE_H - 16.0f - svH : yb + h;
      txt_desenhar_alpha(t, r.x + 16.0f, sy + (svH - (float)t.h) * 0.5f, 0.7f * a);
    } }
}

// A EDICAO dentro da gaveta: a lista do catalogo no lugar da grade, linhas de
// 56 px (o .crw da proposta): quadro do icone de 34, o nome e, a direita, o
// visto na cor de destaque quando o atalho esta na Central.
static void kEdicao(float X, float y0, float a, Uint32 t) {
  int it[64], m = ofertas(it), j;
  float x = X + 40.0f, w = K_W - 80.0f, h = NV_LAYOUT_REAL_H - y0 - 24.0f, rola;
  float ac[3], acx[3], s3[3], sff[3];
  v7_ac(&ac[0], &ac[1], &ac[2]); v7_acx(&acx[0], &acx[1], &acx[2]);
  v7_sup(V7_SF3, &s3[0], &s3[1], &s3[2]); v7_sup(V7_SFF, &sff[0], &sff[1], &sff[2]);
  { float alvo = (float)focoEd * K_LINHA_PASSO - (h - K_LINHA_H) * 0.5f, maxR = (float)m * K_LINHA_PASSO - 8.0f - h;
    if (alvo > maxR) alvo = maxR;
    if (alvo < 0) alvo = 0;
    v7_trans_ir(&kEdRola, alvo, t, 300.0f, v7_sai);
    rola = v7_trans(&kEdRola, t); }
  gfx_recorte(x - 8.0f, y0, w + 16.0f, h);
  for (j = 0; j < m; j++) {
    const CentralItem *c = central_catalogo(it[j]);
    int op = ajustes_rapido_op(c->chave), tem = centrallista_tem(&lista, it[j]), f = j == focoEd;
    GfxRect r = { x, y0 + (float)j * K_LINHA_PASSO - rola, w, K_LINHA_H };
    char ib[48];
    const char *ic = kIconeV7(c->chave, c->icone, ib, sizeof ib);
    if (r.y + r.h < y0 || r.y > y0 + h) continue;
    if (f) { v7_cor(r, 10.0f, sff[0], sff[1], sff[2], a); v7_anel(r, 10.0f, 2.0f, 1, 1, 1, 0.9f * a); }
    { GfxRect q = { r.x + 14.0f, r.y + 11.0f, 34.0f, 34.0f };
      if (f) v7_cor(q, 10.0f, ac[0], ac[1], ac[2], a); else v7_cor(q, 10.0f, s3[0], s3[1], s3[2], a);
      gfx_icone((GfxRect){ q.x + 6.0f, q.y + 6.0f, 22.0f, 22.0f }, ic,
                f ? acx[0] : 0xd8 / 255.0f, f ? acx[1] : 0xd8 / 255.0f, f ? acx[2] : 0xde / 255.0f, a); }
    { TxtLinha l = txt_linha_corta(TXT_R8_24M, ajustes_rapido_rotulo(op), 0xf2, 0xf2, 0xf4, 255, w - 14.0f - 34.0f - 14.0f - 60.0f);
      txt_desenhar_alpha(l, r.x + 14.0f + 34.0f + 14.0f, r.y + (r.h - (float)l.h) * 0.5f, a); }
    { GfxRect v = { r.x + r.w - 14.0f - 26.0f, r.y + 15.0f, 26.0f, 26.0f };
      if (tem) gfx_icone(v, "aj_circle-check", ac[0], ac[1], ac[2], a);
      else gfx_icone(v, "aj_plus", 0xa9 / 255.0f, 0xa9 / 255.0f, 0xb1 / 255.0f, 0.7f * a); }
    if (aberta && a > 0.5f && ponteiro_ativo())
      ponteiro_alvo_faixa(r.x, r.y, r.w, r.h, y0, y0 + h, ptFoco, ptOk, j, 1);
  }
  gfx_sem_recorte();
}

// O CABECALHO DA GAVETA (.mh): degrade preto de 120 px, o titulo a esquerda
// (sem relogio), o texto da direita e o fio de 1 px que corre da esquerda.
static void kCabecalho(float X, Uint32 t, float a) {
  // Gaveta World: o cabecalho ja vem montado com o resto (sem entrada propria).
  const float rc[3] = { 0xcf / 255.0f, 0xcf / 255.0f, 0xd5 / 255.0f };
  v7_degrade((GfxRect){ X, 0, K_W, 120.0f }, 1, 0, 0, 0, 0.72f * a);
  if (kModo != K_PILULA) {
    const float ink[3] = { 0xf2 / 255.0f, 0xf2 / 255.0f, 0xf4 / 255.0f };
    kTexto(TXT_R8_30S, "Central de controle", X + 40.0f, 30.0f, 36.3f, ink, a);
  } else {
    // "21:04 · Central de controle": a hora e de v7g_relogio (igual a da
    // ilha, fora da escala do conteudo); aqui o rotulo, 14 px depois dela.
    float wr = v7g_relogio(&kG, t, X, 0, 0, 0);
    TxtLinha tl = txt_linha(TXT_R8_24M, "\xc2\xb7 Central de controle", 0x9a, 0x9a, 0xa3, 255);
    txt_desenhar_alpha(tl, X + 40.0f + wr + 14.0f, 56.0f - (float)tl.h * 0.5f, a);
  }
  { char d[64];
    const char *s = kModo == K_PILULA ? d : "Ajustes rápidos";
    if (kModo == K_PILULA) v7_data_hoje(d, sizeof d);
    kTexto(TXT_R8_22M, s, X + K_W - 40.0f - kLargura(TXT_R8_22M, s), 44.0f, 26.6f, rc, a); }
  v7_cor((GfxRect){ X + 40.0f, 104.0f, K_W - 80.0f, 1.0f }, 0, 1, 1, 1, 0.18f * a);
}

// --- API usada pelo app.c ---------------------------------------------------
int central_gaveta_visivel(void) { return kVisivel(kT()); }
// Quanto a Home recua (0..1 dos 30 px), o veu (0..1 dos 50 %) e o menu do
// topo saindo (0..1).
void central_gaveta_home(float *recuo, float *veu, float *topo) {
  Uint32 t = kT();
  int v = kVisivel(t);
  if (recuo) *recuo = v ? v7g_recuo(&kG, t) : 0.0f;
  if (veu) *veu = v ? v7g_veu(&kG, t) : 0.0f;
  if (topo) *topo = v ? v7_trans(&kTopo, t) : 0.0f;
}
// A ilha do relogio fica escondida enquanto a pilula da gaveta e o cabecalho.
int central_gaveta_cobre_ilha(void) { return kVisivel(kT()) && kModo == K_PILULA; }

static void kDesenharCorpo(Uint32 t) {
  int op[CENTRAL_MAX + 1], n = botoes(op, NULL), i, vis = kVisivel(t);
  float X = kX(), oc;
  if (!vis) return;
  if (aberta && foco > n) foco = n;
  if (aberta) kMostrar(editando ? n : foco, t);
  // As cenas sao pintadas fora de qualquer recorte (v7_cena_preparar).
  for (i = 0; i < 2; i++) {
    KInfo o;
    if (kCam[i].item < 0 || v7_trans(&kCam[i].a, t) <= 0.0f || !kInfo(kCam[i].item, &o)) continue;
    v7_cena_preparar(&kCena[i], v7_cena_da_chave(o.chave), o.icone, t, 1.0f);
  }
  // A gaveta World (v7.h): a superficie e o conteudo inteiro dentro dela.
  // As cenas ja foram pintadas acima, fora da transformacao.
  if (kModo == K_PILULA && ilha_rect(&kG.D.x, &kG.D.y, &kG.D.w, &kG.D.h)) {
    float e = gfx_escala_ui();
    kG.D.x *= e; kG.D.y *= e; kG.D.w *= e; kG.D.h *= e; kG.dOk = 1;
  } else kG.dOk = 0;
  oc = v7g_conteudo_ini(&kG, t, X);
  if (oc > 0.0f) {
    float cx = X, gOp = gfx_opacidade_grupo;
    gfx_opacidade_grupo = gOp * oc;
    if (aberta && v7g_assentada(&kG, t) && ponteiro_ativo()) {
      ponteiro_camada();
      ponteiro_alvo(0, 0, NV_LAYOUT_REAL_W, NV_LAYOUT_REAL_H, NULL, ptFora, 0, 0);
      ponteiro_alvo(X, 0, K_W, NV_LAYOUT_REAL_H, NULL, NULL, 0, 0);
    }
    gfx_recorte(cx, 0, X + K_W - cx, NV_LAYOUT_REAL_H);
    // a imagem do destaque: a camada que sai por baixo, a que entra por cima
    for (i = 0; i < 2; i++) {
      int l = i == 0 ? kL ^ 1 : kL;
      float a = v7_trans(&kCam[l].a, t), s = v7_trans(&kCam[l].s, t);
      if (a <= 0.0f || kCam[l].item < 0) continue;
      gfx_recorte(cx, 0, X + K_W - cx, V7_CENA_H);
      gfx_transformar(X + K_W * 0.5f, V7_CENA_H * 0.5f, s, 0, 0);
      v7_cena_desenhar(&kCena[l], (GfxRect){ X, 0, V7_CENA_W, V7_CENA_H }, a);
      gfx_sem_transformar();
    }
    gfx_recorte(cx, 0, X + K_W - cx, NV_LAYOUT_REAL_H);
    for (i = 0; i < 2; i++) {
      int l = i == 0 ? kL ^ 1 : kL;
      float a = v7_trans(&kCam[l].a, t);
      if (a > 0.0f && kCam[l].item >= 0) kDestaqueTexto(kCam[l].item, X, a);
    }
    if (editando) kEdicao(X, K_GRADE_Y, 1.0f, t);
    else {
      int linhas = (n + 1 + 2) / 3, fl = foco / 3;
      float vy = NV_LAYOUT_REAL_H - 24.0f, top = K_GRADE_Y + (float)fl * K_PASSO_Y, rola, alvo = kRola.para;
      float maxR = fmaxf(0.0f, K_GRADE_Y + (float)(linhas - 1) * K_PASSO_Y + K_TILE_H - vy);
      // a fileira em foco inteira entre o alto da grade e o fim da tela
      if (top - alvo < K_GRADE_Y) alvo = (float)fl * K_PASSO_Y;
      if (top + K_TILE_H - alvo > vy) alvo = top + K_TILE_H - vy;
      v7_trans_ir(&kRola, anim_clamp(alvo, 0.0f, maxR), t, 300.0f, v7_sai);
      rola = v7_trans(&kRola, t);
      gfx_recorte(cx, K_GRADE_Y - 12.0f, X + K_W - cx, NV_LAYOUT_REAL_H - K_GRADE_Y + 12.0f);
      for (i = 0; i <= n; i++) {
        GfxRect r = { X + 40.0f + (float)(i % 3) * K_PASSO_X, K_GRADE_Y + (float)(i / 3) * K_PASSO_Y - rola, K_TILE_W, K_TILE_H };
        float aIn = 1.0f, sIn = 1.0f;   // gaveta World: a grade ja vem montada
        int lig = i < n ? ajustes_rapido_ligado(op[i]) : -1, idx = i < CENTRAL_MAX + 1 ? i : CENTRAL_MAX + 1;
        float fA, lA;
        if (r.y > NV_LAYOUT_REAL_H || r.y + r.h < K_GRADE_Y - 12.0f) continue;
        v7_trans_ir(&kFocoT[idx], (aberta && i == foco) ? 1.0f : 0.0f, t, 150.0f, v7_ease);
        if (kLigT[idx].para < 0.0f) v7_trans_ja(&kLigT[idx], lig == 1 ? 1.0f : 0.0f);
        else v7_trans_ir(&kLigT[idx], lig == 1 ? 1.0f : 0.0f, t, 150.0f, v7_ease);
        fA = v7_trans(&kFocoT[idx], t); lA = v7_trans(&kLigT[idx], t);
        if (aIn <= 0.0f) continue;
        gfx_transformar(r.x + r.w * 0.5f, r.y + r.h * 0.5f, sIn, 0, 0);
        kBloco(i, r, lA, fA, aIn);
        gfx_sem_transformar();
        if (aberta && ponteiro_ativo())
          ponteiro_alvo_faixa(r.x, r.y, r.w, r.h, K_GRADE_Y, NV_LAYOUT_REAL_H, ptFoco, ptOk, i, 0);
      }
    }
    gfx_recorte(cx, 0, X + K_W - cx, NV_LAYOUT_REAL_H);
    kCabecalho(X, t, 1.0f);
    // Falha ao gravar: some sozinha, no rodape da gaveta.
    if (aviso[0] && (Sint32)(avisoAte - t) > 0) {
      TxtLinha l = txt_linha_corta(TXT_R8_22M, aviso, 240, 184, 107, 255, K_W - 80.0f);
      txt_desenhar_alpha(l, X + 40.0f, NV_LAYOUT_REAL_H - 40.0f - (float)l.h, 1.0f);
    }
    gfx_sem_recorte();
    gfx_opacidade_grupo = gOp;
  }
  v7g_conteudo_fim();
  if (kModo == K_PILULA) v7g_relogio(&kG, t, X, X + 40.0f, 56.0f, 1);
}

void central_gaveta_desenhar(Uint32 agora) {
  float veu;
  kAgora = agora;
  if (player_aberto()) return;
  central_gaveta_home(NULL, &veu, NULL);
  { ESCALA_REAL_INI();
    if (veu > 0.0f) v7_cor((GfxRect){ 0, 0, NV_LAYOUT_REAL_W, NV_LAYOUT_REAL_H }, 0, 0, 0, 0, 0.5f * veu);
    ESCALA_REAL_FIM(); }
  { ESCALA_REAL_INI();
    kDesenharCorpo(agora);
    ESCALA_REAL_FIM(); }
}
