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
int ajustes_idioma(void) { return 0; }
int cacheboost_suportado(void) { return 0; }
int txt_largura(TxtEstilo e, const char *s) { (void)e; return (int)strlen(s) * 10; }
TxtLinha txt_linha(TxtEstilo e, const char *s, int r, int g, int b, int a) {
  TxtLinha l;
  (void)e; (void)r; (void)g; (void)b; (void)a;
  // Idle UI frames must not be mistaken for the hardware video's frame rate.
  if (strstr(s, "fps")) assert(strcmp(s, "5 UI fps") == 0);
  memset(&l, 0, sizeof l);
  l.w = (int)strlen(s) * 10; l.h = 18;
  return l;
}

TxtLinha txt_linha_corta(TxtEstilo e, const char *s, int r, int g, int b, int a, float max) {
  TxtLinha l = txt_linha(e, s, r, g, b, a);
  if ((float)l.w > max) l.w = (int)max;
  return l;
}

// O cartao da sessao (prototipo redesign-v3/v8, D7 e guarda da barra).
// Texto dublado com 10 px por caractere; titulo "Titulo · T1E2" e meta "N min restantes".
static float livreDe(float px) { return 1920.0f - 64.0f - 16.0f - px; }   // borda da barra que deixa `px` para a pilula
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
  comMedidor = ilha_relogio_largura();
  assert(fabsf(comMedidor - (base + dw)) < 0.01f);
  // A escala de interface amplia a reserva junto.
  escalaUi = 1.5f;
  assert(fabsf(ilha_relogio_largura() - (base + dw) * 1.5f) < 0.01f);
  escalaUi = 1.0f;
  // Grande: a ilha vale a largura do painel (GR_W), a reserva nao pode ser menor.
  medidor = DS_GRANDE;
  assert(desempenho_forma() == DS_GRANDE);
  assert(ilha_relogio_largura() >= 520.0f);
  cartaoSessao();
  printf("ilha_relogio_largura ok: base %.0f px, +medidor %.0f px, grande >= 520 px\n", base, dw);
  return 0;
}
