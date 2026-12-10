// VERSAO 7 DO CH+ E DO CH- (proposta aprovada pelo dono em 28/11/2026):
// o que as tres pecas novas dividem — Salvos "C · Capa e lista", Central
// "K · Destaque e grade" e Busca "A".
//
// TOM: as superficies seguem Ajustes > Aparencia > Tom da interface. Os cinco
// degraus sao os da proposta (variaveis --sf, --sf2, --sf3, --sff, --sfl):
//   Grafite     #16161a #1f1f24 #28282e #2a2a30 #34343b
//   Preto puro  #000000 #0b0b0c #141416 #121214 #1f1f22
// Como as cores ja sao as do tom, as pecas desenham SEM a conversao
// automatica do gfx_tema_preto (v7_cor, v7_anel): o preto puro tem de sair
// exatamente #000.
//
// DESTAQUE: a cor de destaque do app (ajustes_acento, inclusive Branco e "Da
// arte") e a tinta que contrasta com ela (ajustes_acento_tinta), nas tres.
//
// IMAGENS DA CENTRAL K: cada opcao tem uma cena vetorial de 760 x 380,
// desenhada DENTRO do app (decisao do dono: nada de imagem pronta), com as
// primitivas do gfx (circulos, tracos com ponta redonda, retangulos
// arredondados, contornos e degrades) e o "4K" da Qualidade pelo contorno da
// letra (Inter ExtraBold). A cena e pintada num alvo proprio (GfxMini) na
// resolucao real da tela — nitida em qualquer TV — e refeita quando a cor de
// destaque, o tom ou a resolucao mudam; a de Movimento, animada, a cada
// quadro. Desenhar a camada pronta e o que deixa a fusao de 240 ms entre duas
// cenas igual a da proposta (opacidade da camada inteira, sem as sobreposicoes
// internas aparecendo).
#ifndef NV_V7_H
#define NV_V7_H

#include "gfx.h"
#include <SDL.h>

enum { V7_SF = 0, V7_SF2, V7_SF3, V7_SFF, V7_SFL };
void v7_sup(int nivel, float *r, float *g, float *b);
#ifdef NV_ANDROID
// T023: como v7_sup, para quem desenha com gfx_cor/GFX_COR (passa por gfx_tema_cor no Preto puro):
// devolve a PRE-IMAGEM de gfx_tema_cor (considerando gfx_osd_mult, o brilho do player), para o pixel
// final ser o da tabela x brilho, como o anel. Grafite: igual a v7_sup.
// Aneis (gfx_anel, v7_anel) nao passam por gfx_tema_cor: esses usam v7_sup.
void v7_sup_cor(int nivel, float *r, float *g, float *b);
// T023 (rodada 3): alinha uma linha de 1 unidade a grade de pixels do dispositivo (borda = pixel mais
// proximo, no minimo 1 px) para nao sumir a 1280 (0,667 px por unidade). Com >= 1 px por unidade, igual a `r`.
GfxRect v7_linha_px(GfxRect r);
#endif
// A cor de destaque e a tinta que le sobre ela (o --ac e o --acx).
void v7_ac(float *r, float *g, float *b);
void v7_acx(float *r, float *g, float *b);

// gfx_cor / gfx_anel com o raio em PIXELS e sem a conversao do tema preto.
void v7_cor(GfxRect r, float raioPx, float cr, float cg, float cb, float a);
void v7_anel(GfxRect r, float raioPx, float espPx, float cr, float cg, float cb, float a);
// Superficie do degrau `nivel` do tom.
void v7_sup_ret(GfxRect r, float raioPx, int nivel, float a);
// DEGRADE LINEAR de uma cor so: `cheio` e o lado com alfa `a` (0 baixo,
// 1 cima, 2 esquerda, 3 direita); o lado oposto chega a zero. Linear, como o
// linear-gradient da proposta.
void v7_degrade(GfxRect r, int cheio, float cr, float cg, float cb, float a);
// Traco de (x1,y1) a (x2,y2) com largura `w` e ponta redonda (stroke-linecap
// round) ou reta.
void v7_traco(float x1, float y1, float x2, float y2, float w, int redondo,
              float cr, float cg, float cb, float a);

// CURVAS DA PROPOSTA (cubic-bezier do CSS), t de 0 a 1 ja limitado:
//   v7_sai   (.2,.8,.2,1)   as entradas, a cortina abrindo, a capa trocando
//   v7_fecha (.55,0,.8,.4)  a cortina fechando
//   v7_ease  (.25,.1,.25,1) o "ease" padrao das transicoes sem curva escrita
float v7_bezier(float x1, float y1, float x2, float y2, float t);
float v7_sai(float t);
float v7_fecha(float t);
float v7_ease(float t);
// Fracao de `ms` desde `t0` (0 com t0 == 0), limitada a 0..1.
float v7_fracao(Uint32 agora, Uint32 t0, float ms);
// Uma transicao CSS de um valor: comeca em `de` no instante `t0` e vai a `para`
// em `ms` pela curva `curva` (v7_sai, v7_ease...). Trocar o alvo no meio
// recomeca DE ONDE ESTA, como o navegador faz.
typedef struct { float de, para; Uint32 t0; float ms; float (*curva)(float); } V7Trans;
float v7_trans(const V7Trans *v, Uint32 agora);
void  v7_trans_ir(V7Trans *v, float para, Uint32 agora, float ms, float (*curva)(float));
void  v7_trans_ja(V7Trans *v, float valor);
// "Sáb., 28 de novembro" no idioma do app.
void v7_data_hoje(char *dst, size_t n);
// box-shadow 0 dy blur spread preto `a` sob uma peca OPACA de raio `raioPx`.
void v7_sombra(GfxRect r, float raioPx, float dy, float blur, float spread, float a);

// --- cenas da Central K ------------------------------------------------------
enum { V7C_BRI = 0, V7C_MOV, V7C_VID, V7C_TRL, V7C_QUA, V7C_SYN, V7C_HORA, V7C_COR,
       V7C_EDI, V7C_GEN, V7C_N };
#define V7_CENA_W 760.0f
#define V7_CENA_H 380.0f
// A cena de um atalho da Central pela chave de centrallista.c ("editar" =
// Editar atalhos). Atalho sem cena desenhada na proposta: V7C_GEN.
int v7_cena_da_chave(const char *chave);
typedef struct {
  GfxMini m;
  int cena, preto, pronta, faltou;
  float ac[3], esc;
  char icone[48];     // V7C_GEN: o icone do atalho, grande
} V7Cena;
// Pinta a cena no alvo se precisar (cena, destaque, tom ou resolucao mudaram;
// Movimento sempre). Chamar FORA de qualquer recorte/transformacao ativos.
// `escala` e a da camada em que ela vai aparecer (gfx_escala()).
void v7_cena_preparar(V7Cena *c, int cena, const char *icone, Uint32 agora, float escala);
// A camada pronta em `r` (760 x 380 de layout), com opacidade `a`.
void v7_cena_desenhar(const V7Cena *c, GfxRect r, float a);
void v7_cena_liberar(V7Cena *c);
// Para os testes: quantas vezes alguma cena foi pintada no alvo.
unsigned v7_cena_pinturas(void);

// --- GAVETA WORLD (03/12/2026) ----------------------------------------------
// A abertura das duas gavetas do CH+ (Salvos C e Central K), aprovada pelo
// dono:
//   A · A CAPSULA VIRA O PAINEL (relogio ligado, 03/12 11:12): um movimento
//     so, 480 ms abrindo e 340 fechando (o mesmo ao contrario, ate a capsula).
//     A superficie cresce da capsula do relogio para a esquerda e para baixo
//     ate a gaveta; os cantos se abrem no fim. O painel inteiro ja vem dentro
//     dela, escalado pela largura (s = largura / 760) e entrando por fusao.
//     O relogio NAO muda de tamanho, fonte nem cor: so desliza ate o canto do
//     cabecalho (v7g_relogio).
//   O3 · GAVETA INTEIRA (relogio desligado, 29/11 14:38): a gaveta entra pela
//     direita ja montada (520 ms, curva (.4,0,.2,1)), com a Home recuando 30
//     px, e sai do mesmo jeito (360 ms). Sem indicador nenhum.
// As curvas e a coreografia sao as dos prototipos aprovados
// (/home/claude/chplus e /home/claude/chmais-v9 da sessao de 03/12).
typedef struct {
  Uint32 abriu, fechou;   // instantes (0 = nao)
  int capsula;            // 1 = A (nasce da capsula do relogio); 0 = O3
  GfxRect P;              // a capsula de origem, em px reais
  GfxRect D;              // a capsula da volta (renovada por quadro), se dOk
  int dOk;
  float p0;               // de onde o movimento atual comecou (abrir no meio de fechar)
  float w, h;             // a gaveta: 760 x altura da tela
} V7Gaveta;
#define V7G_ABRE_A   480.0f
#define V7G_FECHA_A  340.0f
#define V7G_ABRE_O3  520.0f
#define V7G_FECHA_O3 360.0f
// Abre: `capsula` != NULL = A (o retangulo da capsula do relogio em px reais).
void  v7g_abrir(V7Gaveta *g, Uint32 t, const GfxRect *capsula, float w, float h);
void  v7g_fechar(V7Gaveta *g, Uint32 t);
// Progresso do movimento, 0 (fechada/capsula) a 1 (aberta).
float v7g_p(const V7Gaveta *g, Uint32 t);
// Ainda na tela (abrindo, aberta ou fechando)?
int   v7g_visivel(const V7Gaveta *g, Uint32 t);
// Abrindo e o movimento ja terminou (o conteudo esta no lugar, sem escala)?
int   v7g_assentada(const V7Gaveta *g, Uint32 t);
// O veu da Home (0..1 de 50 %) e o recuo dela (0..1 dos 30 px; so na O3).
float v7g_veu(const V7Gaveta *g, Uint32 t);
float v7g_recuo(const V7Gaveta *g, Uint32 t);
// A superficie na tela: retangulo (px reais), raio em px e quanto ela ainda
// e a capsula (1 = so capsula; 0 = so gaveta).
void  v7g_superficie(const V7Gaveta *g, Uint32 t, float X, GfxRect *r, float *raio, float *cap);
// Desenha a superficie e prepara o CONTEUDO: a base de transformacao (o
// conteudo e desenhado nas medidas da gaveta aberta, com X a esquerda) e o
// limite do recorte na superficie. Devolve a opacidade do conteudo (0 = nao
// desenhar). Sempre fechar com v7g_conteudo_fim.
float v7g_conteudo_ini(const V7Gaveta *g, Uint32 t, float X);
void  v7g_conteudo_fim(void);
// O RELOGIO da capsula, igual ao da ilha (TXT_PG_RELOGIO na escala da ilha),
// do lugar dele na capsula ate o canto do cabecalho: x esquerdo `hx` e centro
// vertical `hy` (px reais, gaveta aberta). Devolve a largura real da hora
// (para o rotulo do cabecalho comecar depois dela). Desenhar = 0 so mede.
float v7g_relogio(const V7Gaveta *g, Uint32 t, float X, float hx, float hy, int desenhar);

#endif
