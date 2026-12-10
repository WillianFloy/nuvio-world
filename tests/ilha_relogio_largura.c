// A RESERVA DO RELOGIO PRECISA COBRIR A ILHA REAL: TOPO_RELOGIO (menu do topo,
// src/menu.c) usa ilha_relogio_largura() para nao cobrir a ilha. Ligado o
// "Medidor de desempenho" em Ajustes, a ilha cresce a linha do medidor
// (desempenho_linha_w, ~200 px) e, em Grande, para a largura do painel — a
// reserva tem que crescer junto. Estado real de ilha.c + desempenho.c; o
// texto e dublado com 10 px por caractere (so largura interessa aqui).
//
// T013: tambem cobre o cartao da SESSAO (ILHA_VIVO) do Android: duas linhas
// (titulo sobre a meta), capa 64x36, sem o medidor (D7) e com a largura
// limitada pela borda direita da barra do topo.
//
// T007: a ilha da TV fica a 56 px da direita e 46 do topo, em px REAIS (nao
// escalam com o Tamanho da interface), e o resguardo da barra segue valendo nos
// tres niveis a partir da NOVA margem. Esses trechos so existem com NV_ANDROID:
//   rode tambem compilando com -DNV_ANDROID (o .sh so roda o modo sem ele)
//
//   bash tests/ilha_relogio_largura.sh
#define NV_TXT_TELAS_TESTE 1   // liga ILHA_CARTAO_V3 (o mesmo que NV_ANDROID)
#include "../src/ilha.c"
#include "../src/desempenho.c"
#include <assert.h>
#include <stdio.h>

Uint32 SDL_GetTicks(void) { return 1000; }
const char *i18n(const char *s) { return s; }
float gfx_tex_aspect_atual;
float gfx_card_forcar_cover_atual;
int txt_pendentes;
int anim_politica_reduzida;
// Control Center hold fill (central.c), sem segurar aqui.
float central_segurar_progresso(Uint32 a) { (void)a; return 0.0f; }
void  central_segurar_desenhar(GfxRect r, float ra, float a, Uint32 ag) {
  (void)r; (void)ra; (void)a; (void)ag;
}
static float escalaUi = 1.0f;
static float bordaBarra = 0.0f;   // borda direita da barra do topo (px reais); 0 = sem barra
float menu_topo_borda_direita(void) { return bordaBarra; }
float gfx_escala(void) { return 1.0f; }
float gfx_escala_txt(void) { return 1.0f; }
int video_ativo(void) { return 0; }
long memlog_livre_mb(void) { return 0; }
TxtLinha txt_linha_corta(TxtEstilo e, const char *s, int r, int g, int b, int a, float max);
float gfx_escala_ui(void) { return escalaUi; }
static int medidor = 0;
int ajustes_medidor_desempenho(void) { return medidor; }
int ajustes_relogio_12h(void) { return 0; }
static int relogioLigado = 1;
int ajustes_relogio_ligado(void) { return relogioLigado; }
int ajustes_idioma(void) { return 0; }
int cacheboost_suportado(void) { return 0; }
int txt_largura(TxtEstilo e, const char *s) { (void)e; return (int)strlen(s) * 10; }
#ifdef NV_ANDROID
static char fpsTxt[48], metaTxt[48], menorTxt[96];
static int menorEst = -1, menorCor[3];

static int fpsEst = -1, fpsCor[3], metaEst2 = -1, metaCor2[3];
#endif
#ifdef NV_ANDROID
// T020 rodada 2 (item 1): o fio do medidor na grade de pixels do dispositivo. pxUn = px do alvo por
// unidade de layout (2/3 na TCL, que renderiza em 1280); corRect guarda os gfx_cor da ultima linha.
static float pxUn = 2.0f / 3.0f;
float gfx_px_por_unidade(void) { return pxUn; }
static GfxRect corRect[4];
static float corOsd[4];   // gfx_osd_mult no instante de cada gfx_cor
static float corRgb[4][3];   // a cor pedida a cada gfx_cor
static int corN;
float gfx_osd_mult = 1.0f;   // brilho da interface do player (gfx.c)
int gfx_tema_preto;          // Preto puro (corviva.c)
void gfx_cor(GfxRect r, float raio, float cr, float cg, float cb, float ca) {
  (void)raio; (void)ca;
  if (corN < 4) { corRect[corN] = r; corOsd[corN] = gfx_osd_mult; corRgb[corN][0] = cr; corRgb[corN][1] = cg; corRgb[corN][2] = cb; }
  corN++;
}
#endif
static float menorX, menorY;   // ultimo txt_desenhar_alpha (o Menor)
static int metaEstilo = -1, metaCor[3];   // T007: o que o cartao pediu para a meta ("N min restantes")
TxtLinha txt_linha(TxtEstilo e, const char *s, int r, int g, int b, int a) {
  TxtLinha l;
  (void)a;
  if (e == TXT_VM_G18M) { metaEstilo = (int)e; metaCor[0] = r; metaCor[1] = g; metaCor[2] = b; }
  // Idle UI frames must not be mistaken for the hardware video's frame rate.
#ifdef NV_ANDROID
  // T020 (D13): "60 fps" em Montserrat 600 23 (#f2f2f4; ambar #f5b942 abaixo de 45) e meta
  // "21 ms · 152 MB" em Montserrat 500 21 #a9a9b1. Guarda o ultimo pedido para o main conferir.
  if (strstr(s, "fps")) { snprintf(fpsTxt, sizeof fpsTxt, "%s", s); fpsEst = (int)e; fpsCor[0] = r; fpsCor[1] = g; fpsCor[2] = b; }
  if (strstr(s, "janks")) { snprintf(menorTxt, sizeof menorTxt, "%s", s); menorEst = (int)e; menorCor[0] = r; menorCor[1] = g; menorCor[2] = b; }
  if (strstr(s, " ms · ") && !strstr(s, "janks")) { snprintf(metaTxt, sizeof metaTxt, "%s", s); metaEst2 = (int)e; metaCor2[0] = r; metaCor2[1] = g; metaCor2[2] = b; }
#else
  if (strstr(s, "fps")) assert(strcmp(s, "5 UI fps") == 0);
#endif
  memset(&l, 0, sizeof l);
  l.w = (int)strlen(s) * 10; l.h = 18;
  return l;
}

void txt_desenhar_alpha(TxtLinha l, float x, float y, float alpha) { (void)l; (void)alpha; menorX = x; menorY = y; }
TxtLinha txt_linha_corta(TxtEstilo e, const char *s, int r, int g, int b, int a, float max) {
  TxtLinha l = txt_linha(e, s, r, g, b, a);
  if ((float)l.w > max) l.w = (int)max;
  return l;
}

// O cartao da sessao (prototipo redesign-v3/v8, D7 e guarda da barra).
// Texto dublado com 10 px por caractere; titulo "Titulo · T1E2" e meta "N min restantes".
#ifdef NV_ANDROID
#define MARGEM_D_TESTE 56.0f   // T007: redesign-v3 ilhaRender M
#else
#define MARGEM_D_TESTE 64.0f
#endif
static float livreDe(float px) { return 1920.0f - MARGEM_D_TESTE - 16.0f - px; }   // borda da barra que deixa `px` para a pilula
static void cartaoSessao(void) {
  IlhaCartao c;
  LinhasCartao L;
  float w, fixo, titulo;
  memset(&c, 0, sizeof c);
  snprintf(c.titulo, sizeof c.titulo, "Fallout Brasil");   // 14 car. = 140 px
  c.serie = 1; c.t = 1; c.e = 2; c.restanteMin = 8; c.progresso = 0.4f;
  medidor = DS_MINIMO; dsCartao = 1;   // medidor ligado e com amostra: no cartao ele SAI (D7)
  assert(desempenho_forma() == DS_MINIMO);
  ilha_relogio_largura();   // atualiza a hora
  bordaBarra = 0.0f;
  w = larguraCartao(&c, ILHA_VIVO, &L);
  assert(L.ds == 0.0f && L.modo == 0);
  fixo = (float)L.hora.w + 14.0f * 2.0f + 1.0f + 64.0f + 14.0f;
  assert(CT_CAPA_W == 64.0f && CT_CAPA_H == 36.0f && CT_ALTURA == 72.0f);
  // Linha do titulo = "Fallout Brasil" + "· T1E2" (na mesma linha); meta so "8 min restantes".
  assert(L.suf.w == 70 && L.tit.w == 140 && L.meta.w == 150);
  // T007: meta do cartao = Montserrat 500 18 (TXT_VM_G18M) em #a9a9b1 = (169,169,177).
  assert(metaEstilo == TXT_VM_G18M && metaCor[0] == 169 && metaCor[1] == 169 && metaCor[2] == 177);
  titulo = (float)L.tit.w + L.esp + (float)L.suf.w;
  assert(titulo > (float)L.meta.w);
  assert(fabsf(w - (fixo + titulo)) < 0.01f);               // duas linhas: a largura e a da MAIOR, nao a soma
  // Filme: sem sufixo de episodio.
  c.serie = 0;
  w = larguraCartao(&c, ILHA_VIVO, &L);
  assert(L.suf.w == 0 && L.meta.w == 150 && fabsf(w - (fixo + 150.0f)) < 0.01f);
  c.serie = 1;
  // Titulo longo: a linha (titulo cortado + sufixo) para em 300.
  snprintf(c.titulo, sizeof c.titulo, "Um titulo absurdamente longo que nunca cabe na ilha do relogio de jeito nenhum");
  w = larguraCartao(&c, ILHA_VIVO, &L);
  assert(fabsf((float)L.tit.w + L.esp + (float)L.suf.w - 300.0f) < 0.01f && L.suf.w == 70);
  // GUARDA: com a barra do topo terminando perto, a pilula inteira (margens
  // incluidas) fica entre a borda da barra (+16) e a margem direita da ilha.
  bordaBarra = livreDe(400.0f);   // sobram 400 px para a pilula
  w = larguraCartao(&c, ILHA_VIVO, &L);
  assert(L.modo == 0 && PAD_E + PAD_D + w <= 400.0f + 0.01f && L.tit.w + L.suf.w < 300);
  // Sobra so para o minimo sem a capa: a capa some (modo 1) e a barra continua livre.
  bordaBarra = livreDe(PAD_E + PAD_D + (float)L.hora.w + 29.0f + 100.0f);
  w = larguraCartao(&c, ILHA_VIVO, &L);
  assert(L.modo == 1 && PAD_E + PAD_D + w <= (PAD_E + PAD_D + (float)L.hora.w + 29.0f + 100.0f) + 0.01f);
  // Nem isso: so a hora (modo 2), largura = a da hora.
  bordaBarra = livreDe(PAD_E + PAD_D + (float)L.hora.w + 40.0f);
  w = larguraCartao(&c, ILHA_VIVO, &L);
  assert(L.modo == 2 && fabsf(w - (float)L.hora.w) < 0.01f && L.tit.w == 0 && L.meta.w == 0);
  // Barra longe: nada muda.
  bordaBarra = 600.0f;
  w = larguraCartao(&c, ILHA_VIVO, &L);
  assert(L.modo == 0 && fabsf((float)L.tit.w + L.esp + (float)L.suf.w - 300.0f) < 0.01f);
  bordaBarra = 0.0f;
  printf("cartao da sessao ok: duas linhas, titulo + T1E2, meta so restantes, 64x36, 72, sem medidor, guarda da barra (3 niveis)\n");
}

// T007: onde a ilha ancora. Android: 56 da direita e 46 do topo em px REAIS da
// tela de 1920, qualquer que seja o Tamanho da interface (a TCL no automatico
// usa 1,15; antes a margem multiplicava e saia 74/37). Fora do Android: o de sempre.
static void posicao(void) {
  static const float UI[] = { 1.0f, 1.15f, 0.85f, 1.5f };
  unsigned i;
  for (i = 0; i < sizeof UI / sizeof *UI; i++) {
    escalaUi = UI[i];
    ilha_posicionar(1);
    assert(ancDef && ancDir == 1);
#ifdef NV_ANDROID
    // D11 (2.28): a ilha desenha em escala 1,0 contra 1920, entao a ancora e 1864/46 sem
    // dividir por nada, qualquer que seja o Tamanho da interface.
    assert(fabsf(ancX - (1920.0f - 56.0f)) < 0.01f);
    assert(fabsf(ancY - 46.0f) < 0.01f);
    assert(NV_TELA_W == 1920.0f * 1.0f && NV_TELA_H == 1080.0f * 1.0f);
    // plrilha.c, aovivoui.c e player.c usam a MESMA ancora (layout.h) na tela virtual deles.
    assert(fabsf(NV_ILHA_DIR_V * UI[i] - 56.0f) < 0.01f && fabsf(NV_ILHA_TOPO_V * UI[i] - 46.0f) < 0.01f);
#else
    assert(fabsf(ancX - (1920.0f / UI[i] - 64.0f)) < 0.01f && fabsf(ancY - 32.0f) < 0.01f);
#endif
    ancDef = 0;
  }
  escalaUi = 1.0f;
#ifdef NV_ANDROID
  assert(NV_ILHA_H_ABERTA == 56.0f);   // aviso e atividade: a linha de 56 do prototipo (era 64)
  assert(ILHA_LINHA_H == 56.0f);   // a linha do relogio mede 56 (o rascunho dizia 55 / 60 no codigo antigo)
#endif
}

// T007: os tres niveis do resguardo com a margem nova. Para a mesma borda de
// barra a pilula ganha (64 - 56) = 8 px no Android (17,6 na TCL, com UI 1,15): o
// nivel so pode SUBIR (2 -> 1 -> 0), nunca cair, e o vao de 16 px ate a barra
// continua exato em todos.
// D11 com os valores da TCL: Tamanho da interface Automatico 115 % e texto 85 %
// (produto 0,9775). Hora 26, linha 56 e cartao 72 NAO escalam; a pilula do
// relogio fecha em 125 x 56 com a hora tabular de 81 (4 x 18,2 + 6,8 + 5 x 0,3).
static void d11(void) {
#ifdef NV_ANDROID
  float base, antes;
  escalaUi = 1.0f;
  base = ilha_relogio_largura();
  antes = ancX;
  escalaUi = 1.15f * 0.85f;
  assert(fabsf(ilha_relogio_largura() - base) < 0.01f);   // a reserva da barra (TOPO_RELOGIO) nao muda
  ilha_posicionar(1);
  assert(fabsf(ancX - antes) < 0.01f && fabsf(ancY - 46.0f) < 0.01f && ancDir == 1);
  ancDef = 0;
  assert(ILHA_LINHA_H == 56.0f && NV_ILHA_H_ABERTA == 56.0f && CT_ALTURA == 72.0f && CT_CAPA_W == 64.0f && CT_CAPA_H == 36.0f);
  assert(fabsf(PAD_E + PAD_D + 81.0f - 125.0f) < 0.01f);   // hora tabular 81 + 44 de recuo = 125
  // Os macros da escala da interface (player, ao vivo, folhas) continuam dando 46/56 reais.
  assert(fabsf(NV_ILHA_TOPO_V * escalaUi - 46.0f) < 0.01f && fabsf(NV_ILHA_DIR_V * escalaUi - 56.0f) < 0.01f);
  assert(fabsf(NV_ILHA_LINHA_V * escalaUi - 56.0f) < 0.01f);
  escalaUi = 1.0f;
  printf("D11 ok: ancora 1864/46 e reserva da barra iguais com UI 1,15 x texto 0,85; linha 56, aviso 56, cartao 72, pilula 125x56\n");
#endif
}

static void niveisDaBarra(void) {
  IlhaCartao c;
  LinhasCartao L;
  float w, pil, minimo;
  memset(&c, 0, sizeof c);
  snprintf(c.titulo, sizeof c.titulo, "Fallout Brasil");
  c.serie = 1; c.t = 1; c.e = 2; c.restanteMin = 8; c.progresso = 0.4f;
  medidor = DS_DESLIGADO; dsCartao = 0;
  ilha_relogio_largura();
  // Nivel 0 (inteiro): sobram exatamente 420 px para a pilula.
  bordaBarra = livreDe(420.0f);
  w = larguraCartao(&c, ILHA_VIVO, &L);
  assert(L.modo == 0);
  pil = PAD_E + PAD_D + w;
  assert(pil <= 420.0f + 0.01f);
  assert(1920.0f - MARGEM_D_TESTE - pil >= bordaBarra + 16.0f - 0.01f);   // o vao de 16 ate a barra
  // Nivel 1 (sem a capa): so cabe hora + coluna minima de 90.
  minimo = PAD_E + PAD_D + (float)L.hora.w + 29.0f + 100.0f;   // 29 = CT_VAO*2 + fio; 100 > 90
  bordaBarra = livreDe(minimo);
  w = larguraCartao(&c, ILHA_VIVO, &L);
  assert(L.modo == 1);
  pil = PAD_E + PAD_D + w;
  assert(1920.0f - MARGEM_D_TESTE - pil >= bordaBarra + 16.0f - 0.01f);
  // Nivel 2 (so a hora): nem a coluna minima cabe.
  bordaBarra = livreDe(PAD_E + PAD_D + (float)L.hora.w + 40.0f);
  w = larguraCartao(&c, ILHA_VIVO, &L);
  assert(L.modo == 2 && fabsf(w - (float)L.hora.w) < 0.01f);
  pil = PAD_E + PAD_D + w;
  assert(1920.0f - MARGEM_D_TESTE - pil >= bordaBarra + 16.0f - 0.01f);
  // A MESMA borda de barra, com a margem antiga (64) e a nova (56): o nivel nao cai.
  { float borda = 1920.0f - 64.0f - 16.0f - (PAD_E + PAD_D + (float)L.hora.w + 29.0f + 100.0f) + 4.0f;   // 4 px a menos que o necessario com 64
    int velho, novo;
    { float livre64 = 1920.0f - 64.0f - borda - 16.0f, livre56 = 1920.0f - 56.0f - borda - 16.0f;
      velho = livre64 - PAD_E - PAD_D - ((float)L.hora.w + 29.0f) >= 90.0f ? 1 : 2;
      novo  = livre56 - PAD_E - PAD_D - ((float)L.hora.w + 29.0f) >= 90.0f ? 1 : 2;
      assert(novo <= velho); } }
  bordaBarra = 0.0f;
  printf("resguardo ok com a margem %.0f: nivel 0/1/2, vao de 16 ate a barra\n", MARGEM_D_TESTE);
}

int main(void) {
  float base, dw, comMedidor;
  // Sem amostra (arranque) a reserva e so hora + pontos, em qualquer ajuste.
  base = ilha_relogio_largura();
  assert(base > 0.0f);
  medidor = DS_MINIMO;
  assert(desempenho_forma() == DS_DESLIGADO);   // sem amostra: nada muda
  assert(fabsf(ilha_relogio_largura() - base) < 0.01f);
  desempenho_amostra(5.0f, 3.2f, 0, 120, 64.0f, 4, 0, 0, 220.0f);
  // Minimo: a linha inteira (fps + pior quadro + RAM) entra na reserva.
  assert(desempenho_forma() == DS_MINIMO);
  dw = desempenho_linha_w(DS_MINIMO);
  assert(dw > 100.0f);
#ifdef NV_ANDROID
  // T020: gap 14 | fio 1 | gap 14 | ponto 10 | gap 14 | "5 fps" | gap 14 | "3 ms · 220 MB" (10 px por BYTE no stub: o "·" tem 2)
  assert(fabsf(dw - (14.0f + 1.0f + 14.0f + 10.0f + 14.0f + 50.0f + 14.0f + 140.0f)) < 0.01f);
  assert(strcmp(fpsTxt, "5 fps") == 0 && fpsEst == TXT_RM_23S);   // 5 fps < 45: ambar #f5b942
  assert(fpsCor[0] == 245 && fpsCor[1] == 185 && fpsCor[2] == 66);
  assert(strcmp(metaTxt, "3 ms · 220 MB") == 0 && metaEst2 == TXT_R8_21M);
  assert(metaCor2[0] == 169 && metaCor2[1] == 169 && metaCor2[2] == 177);
  desempenho_amostra(60.0f, 21.0f, 0, 120, 64.0f, 4, 0, 0, 152.0f);   // o do prototipo
  assert(desempenho_linha_w(DS_MINIMO) > 0.0f);
  assert(strcmp(fpsTxt, "60 fps") == 0 && fpsCor[0] == 242 && fpsCor[1] == 242 && fpsCor[2] == 244);
  assert(strcmp(metaTxt, "21 ms · 152 MB") == 0);
  desempenho_amostra(5.0f, 3.2f, 0, 120, 64.0f, 4, 0, 0, 220.0f);
#endif
  comMedidor = ilha_relogio_largura();
  assert(fabsf(comMedidor - (base + dw)) < 0.01f);
  // A escala de interface amplia a reserva junto.
  escalaUi = 1.5f;
#ifdef NV_ANDROID
  // D11: a ilha NAO escala com a interface; a reserva da barra tambem nao.
  assert(fabsf(ilha_relogio_largura() - (base + dw)) < 0.01f);
#else
  assert(fabsf(ilha_relogio_largura() - (base + dw) * 1.5f) < 0.01f);
#endif
  escalaUi = 1.0f;
#ifdef NV_ANDROID
  // T020: Menor = 2a linha do v3 (Montserrat 500 19 #a9a9b1, sem texturas nem "livre"); corpo 100 - 56 = 44.
  medidor = DS_MENOR;
  { float bw, bh; GfxRect r = { 100.0f, 200.0f, 470.0f, 44.0f };
    desempenho_corpo_tam(DS_MENOR, &bw, &bh);
    assert(bh == 44.0f);
    assert(bw == 470.0f);   // largura FIXA do v3 (nao depende do texto)
    relogioLigado = 0; desempenho_corpo_tam(DS_MENOR, &bw, &bh);
    assert(bw == 380.0f && bh == 44.0f);   // relogio desligado: 380
    relogioLigado = 1;
    desempenho_corpo(DS_MENOR, r, 1.0f);
    assert(strcmp(menorTxt, "pior 3 ms · 0 janks · 220 MB") == 0 && menorEst == TXT_RM_19M);
    assert(menorCor[0] == 169 && menorCor[1] == 169 && menorCor[2] == 177);
    // o centro da linha fica em MN_YC = 11,5 do topo do corpo (23 px do line-height `normal` do Chromium); o stub tem h = 18
    assert(fabsf(menorY - (200.0f + 11.5f - 18.0f * 0.5f)) < 0.01f);
    // centrada, sem recuo: 28 caracteres + 2 bytes extras dos dois "·", x 10 px = 300
    assert(fabsf(menorX - (100.0f + (470.0f - 300.0f) * 0.5f)) < 0.01f); }
  medidor = DS_MINIMO;
  // T020 rodada 2 (item 1): o fio (1 x 24) cai inteiro na grade do dispositivo, com 1 px no minimo,
  // para qualquer x fracionario, no Minimo e no Menor, a 1280 (2/3), 1080p (1) e 4K (2).
  { static const float pus[3] = { 2.0f / 3.0f, 1.0f, 2.0f };
    static const int formas[2] = { DS_MINIMO, DS_MENOR };
    int ip, f, k;
    for (ip = 0; ip < 3; ip++) for (f = 0; f < 2; f++) for (k = 0; k < 40; k++) {
      float x = 1480.0f + 0.37f * (float)k, yc = 28.0f + 0.11f * (float)k, pu, vx, vy, vw, vh;
      pxUn = pus[ip]; pu = pxUn; corN = 0;
      desempenho_linha(formas[f], x, yc, 1.0f);
      assert(corN >= 2);
      vx = corRect[0].x * pu; vy = corRect[0].y * pu; vw = corRect[0].w * pu; vh = corRect[0].h * pu;
      assert(fabsf(vx - floorf(vx + 0.5f)) < 0.001f && fabsf(vy - floorf(vy + 0.5f)) < 0.001f);   // na grade
      assert(fabsf(vw - floorf(pu + 0.5f > 1.0f ? pu + 0.5f : 1.0f)) < 0.001f);                   // >= 1 px do dispositivo
      assert(fabsf(vh - floorf(24.0f * pu + 0.5f)) < 0.001f);
      assert(fabsf(corRect[0].x - (x + 14.0f)) <= 0.5f / pu + 0.001f);                              // sem andar mais de meio px
    }
    pxUn = 2.0f / 3.0f; }
  // Rodada 3 (item 2): no player gfx_osd_mult = 0,80 (brilho padrao) escurecia o fio, e o tema Preto
  // puro o rebaixava de novo ((52,52,59) -> (38,38,46)). O fio sai SEM o brilho. T022 rodada 2 (item 1):
  // o ponto tambem sai sem o brilho ((83,164,116) em vez de (111,220,155)); o valor volta como estava.
  // T022 rodada 2 (item 2): o fio no Preto puro e #26262a; gfx_tema_cor (gfx.c, temaV) rebaixa o cinza
  // escuro, entao o medidor entrega a pre-imagem: v' = 0,051 + v x 0,149 / 0,20.
  { int f, t;
    for (t = 0; t < 2; t++) {
      gfx_tema_preto = t;
      for (f = 0; f < 2; f++) {
        corN = 0; gfx_osd_mult = 0.8f;
        desempenho_linha(f ? DS_MENOR : DS_MINIMO, 1500.0f, 28.0f, 1.0f);
        assert(corN >= 2);
        assert(corOsd[0] == 1.0f);   // o fio: sem brilho
        assert(corOsd[1] == 1.0f);   // o ponto: sem brilho
        assert(gfx_osd_mult == 0.8f);   // restaurado
        if (t) {   // Preto puro: v = 0,051 + c/255 x 0,745 devolve #26262a (38,38,42)
          assert(fabsf((corRgb[0][0] - 0.051f) * (0.20f / 0.149f) * 255.0f - 38.0f) < 0.5f);
          assert(fabsf((corRgb[0][2] - 0.051f) * (0.20f / 0.149f) * 255.0f - 42.0f) < 0.5f);
          assert(corRgb[0][2] - corRgb[0][0] <= 0.025f && corRgb[0][2] <= 0.20f);   // o tema ainda o toma por superficie
        } else {   // Grafite: #34343b (52,52,59), claro demais para o tema
          assert(fabsf(corRgb[0][0] * 255.0f - 52.0f) < 0.5f && fabsf(corRgb[0][2] * 255.0f - 59.0f) < 0.5f);
        }
        gfx_osd_mult = 1.0f;
      } }
    gfx_tema_preto = 0; }
#endif
  // Grande: a ilha vale a largura do painel (GR_W), a reserva nao pode ser menor.
  medidor = DS_GRANDE;
  assert(desempenho_forma() == DS_GRANDE);
  assert(ilha_relogio_largura() >= 520.0f);
  cartaoSessao();
  posicao();
  d11();
  niveisDaBarra();
  printf("ilha_relogio_largura ok: base %.0f px, +medidor %.0f px, grande >= 520 px\n", base, dw);
  return 0;
}
