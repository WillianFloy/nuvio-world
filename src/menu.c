// Rail lateral fixa do Nuvio 1.0.1 legacy, com overlay expansível para
// navegação por D-pad.
//
// Duas animacoes independentes, e a separacao e o que da o movimento certo:
//   - `desliza` tira a barra da borda esquerda (posicao);
//   - `expande` troca a largura de "so icone" para "icone + rotulo".
// No tvOS a barra recolhida mostra apenas os icones e so alarga quando ganha o
// foco. Aqui ela nasce fora da tela, entao os dois acontecem quase juntos — mas
// com molas de rigidez diferente, de forma que a largura ATRASA em relacao a
// entrada. E esse atraso que produz a leitura "entrou e entao se abriu"; com uma
// mola so, a barra aparece ja no tamanho final e o efeito some.
//
// Icones derivados dos SVGs originais do sidebar, com alpha e recortes reais.
#include "horafmt.h"
#include "menu.h"
#include "logoapp.h"
#include "ilha.h"
#include "iconeapp.h"
#include "perfis.h"
#include "tex_cache.h"
#include "gfx.h"
#include "text.h"
#include "idioma.h"
#include "anim.h"
#include "layout.h"
#include "segurar.h"
#include "ajustes.h"
#include "botoes.h"
#include "ponteiro.h"
#include "home.h"
#include "colecoes.h"
#define NV_ESCALA_TELA   // o arquivo inteiro mede pela tela virtual (escala.h)
#include "escala.h"
#include <math.h>
#include <string.h>

// Escala propria do menu, independente do "Tamanho da interface". A Moderna
// amplia em 20% a ilha inteira (incluindo texto e alvos), mantendo a margem.
// Apple TV e Padrao conservam a escala de 90% e suas medidas anteriores.
// A tela virtual mede 1920/fator x1080/fator; desenho e ponteiro usam o mesmo
// fator. Quem conversa com o resto do app (menu_barra_borda,
// menu_pilula_rect) devolve px da tela REAL, ja com o fator.
// As medidas dos layouts classicos sao as do mockup NA TELA: cada uma entra
// aqui dividida pelo fator (MK), e o que o usuario ve e o px do CSS.
#define NV_MENU_ESCALA_BASE 0.9f
// Apple TV sidebar: 20% larger at UI scale <= 90%; 100% and up unchanged.
static float tvAumento(void) {
  return ajustes_home_layout() == HOME_LAYOUT_DINAMICA && gfx_escala_ui_base() <= 0.9f + 0.001f ? 1.2f : 1.0f;
}
// World 22/11: "Tamanho do menu lateral" (ajustes_rail_fator) vale para a barra lateral
// classica e moderna; o menu no topo tem o proprio (topoEscalaTamanho) e a barra da
// Dinamica fica como esta.
static float railFator(void) {
  return ajustes_menu_topo() || ajustes_home_layout() == HOME_LAYOUT_DINAMICA ? 1.0f : ajustes_rail_fator();
}
static float menuEscala(void) {
  return NV_MENU_ESCALA_BASE * (ajustes_home_layout() == HOME_LAYOUT_MODERNA ? NV_MENU_MODERNA_AUMENTO : 1.0f) * tvAumento() * fminf(gfx_escala_ui_base(), 1.0f) * gfx_escala_txt() * railFator();
}
#define NV_MENU_ESCALA (menuEscala())
#define MK(v) ((v) / NV_MENU_ESCALA_BASE)
#undef NV_TELA_W
#undef NV_TELA_H
#define NV_TELA_W (NV_LAYOUT_REAL_W / NV_MENU_ESCALA)
#define NV_TELA_H (NV_LAYOUT_REAL_H / NV_MENU_ESCALA)

// O MENU DOS LAYOUTS CLASSICOS (dono, 03/10, sobre o mockup "Glass UI — ilha",
// design/glass-ilha/glass-ilha.html, telas 1 e 2):
//   "a Moderna pode ser essa [rail recolhido + menu aberto] e a Normal pode
//    ser essa outra [o painel aberto], so que nao flutuante: ela saindo da
//    lateral, tambem do meio, centralizada."
//
// MODERNA: uma ilha flutuante em x48, centrada na altura, 20% maior.
// Fechada e a pilula vertical de icones (base88 de largura, raio44);
// com o foco ela CRESCE ate o painel de 320 (raio 32) com icone e rotulo, na
// mola subamortecida da ilha do relogio (o "pulo" da Dynamic Island).
// PADRAO: o MESMO painel, colado na borda esquerda (lado esquerdo reto, cantos
// da direita arredondados) e centrado na altura (altura = conteudo). Fechado,
// com a rail fixa, e a mesma pilula estreita colada na borda; abrindo, ela
// sai da lateral ate a largura do painel. Com a rail recolhida o painel inteiro
// desliza de fora da tela.
// O layout Dinamica (barra da Apple TV, mais abaixo) NAO usa nada disto.
//
// MEDIDAS DO MOCKUP (CSS .ilha, .it e os estilos inline do <nav>):
//   - painel: padding 14, linhas de 60 com 4 de vao; rail 88 / aberto 320;
//   - linha aberta: pilula de 292 (raio 30), icone de TRACO 26 (mt_*.png,
//     tools/icones-menu.sh) com 20 de recuo, 18 ate o rotulo Inter 22/500 em
//     (243,242,239) a 72 %; em foco branco cheio;
//   - rail: circulo de 60 centrado, icone no meio; o ativo branco cheio;
//   - foco = superficie clara (vidro: branco a 14 %; solido: #2b2d34 opaco);
//   - pagina ativa = ponto de 5 px no acento: aberta a 6 px da ponta esquerda
//     da linha, no meio da altura; na rail 8 px acima da base do circulo;
//   - fio antes do perfil: aberta 1 px a 8 % com 10 de margem e 14 de recuo;
//     na rail um traco de 40 a 10 % com 8 de margem;
//   - perfil: aberta linha de 72, avatar de 40, nome em --fg cheio e a acao
//     em cinza a 45 %; na rail so o avatar de 44.
#define NV_MENU_X           (NV_MENU_MODERNA_X / NV_MENU_ESCALA)   // 28 px da tela (eram 48; dono, 20/11)
#define NV_MENU_PAD         MK(14.0f)
#define NV_MENU_W_RAIL      MK(88.0f)
#define NV_MENU_W_ABERTO   MK(320.0f)
#define NV_MENU_RAIO_RAIL   MK(44.0f)
#define NV_MENU_RAIO_ABERTO MK(32.0f)
#define NV_MENU_ITEM_H      MK(60.0f)
#define NV_MENU_ITEM_VAO     MK(4.0f)
#define NV_MENU_ICONE       MK(26.0f)
// Centro do icone a partir da borda do painel: na rail o meio do circulo de
// 60 (14 + 30); aberta, 14 de padding + 20 de recuo + meio icone. O icone anda
// 3 px quando o painel cresce, como no mockup.
#define NV_MENU_ICONE_RAIL  (NV_MENU_PAD + NV_MENU_ITEM_H * 0.5f)               // 44
#define NV_MENU_ICONE_ABRE  (NV_MENU_PAD + MK(20.0f) + NV_MENU_ICONE * 0.5f)        // 47
#define NV_MENU_ROTULO_X    (NV_MENU_PAD + MK(20.0f) + NV_MENU_ICONE + MK(18.0f))       // 78
#define NV_MENU_ROTULO_MAX  (NV_MENU_W_ABERTO - NV_MENU_ROTULO_X - NV_MENU_PAD - MK(20.0f))
#define NV_MENU_FIO_RAIL     MK(8.0f)
#define NV_MENU_FIO_ABRE    MK(10.0f)
// Cor do texto e dos icones em repouso: o --fg do mockup a 72 %.
#define NV_MENU_FG_R      (243.0f / 255.0f)
#define NV_MENU_FG_G      (242.0f / 255.0f)
#define NV_MENU_FG_B      (239.0f / 255.0f)
#define NV_MENU_INATIVO    0.72f
// O RESTO DA TELA ESCURECE POUCO: uma luz ESCURA (GFX_LUZ, com nv_dither)
// nascendo fora da tela a esquerda e morrendo antes do meio. Encosta no painel
// o bastante para ele se destacar do conteudo e some sem degrau. Nada de
// faixas de gfx_cor empilhadas: o painel de 8 bits da OLED mostra cada uma
// como um degrau.
#define NV_MENU_VEU        0.70f
#define NV_MENU_VEU_ALC  1700.0f
// TEMPO DO VEU, com relogio proprio (rampa reta, medida na folha de contexto
// da referencia: fechar ~150 ms, abrir ~230 ms). A FORMA do painel nao usa
// esta rampa: ela anda na mola da ilha do relogio (NV_MENU_MOLA_*).
#define NV_MOLA_MENU_DESFOCO 60.0f
#define NV_MENU_ABRIR_MS  230.0f
#define NV_MENU_FECHAR_MS 150.0f
// A MOLA DA ILHA (ilha.c, ILHA_MOLA_W / ILHA_MOLA_Z): subamortecida, passa um
// pouco do alvo e volta. Na Moderna o painel "pula" como a ilha do relogio; na
// Padrao ele e uma gaveta presa na borda e anda na mesma frequencia, criticamente
// amortecido (sem repique contra a borda).
#define NV_MENU_MOLA_W    10.0f
#define NV_MENU_MOLA_Z     0.72f

// "Inicio" sem acento era erro de portugues NA TELA. E "Busca", nao "Buscar":
// os outros tres sao substantivos (Biblioteca, Ajustes) e o verbo destoava.
// Rotulos e ordem conferidos na referencia.
static const char *ROTULOS[MENU_N] = { "Início", "Explorar", "Guia TV", "Busca", "Biblioteca", "Agenda", "Perfil e Stats", "Ajustes" };

// ITEM ESCONDIDO (#162): Explorar, Guia, Agenda e Perfil somem da barra quando
// desligados nos Ajustes. Inicio, Busca, Biblioteca e Ajustes ficam sempre —
// sem os Ajustes nao haveria como trazer os outros de volta. Esconder so tira
// a linha: desenho, alvos do ponteiro e setas pulam o item, e o painel encolhe.
static int mostra(int i) {
  switch (i) {
    case MENU_EXPLORAR: return ajustes_menu_explorar();
    case MENU_GUIA:     return ajustes_menu_guia();
    case MENU_AGENDA:   return ajustes_menu_agenda();
    case MENU_PERFIL:   return ajustes_menu_perfil();
    default:            return 1;
  }
}
static int visiveis(void) {
  int i, n = 0;
  for (i = 0; i < MENU_N; i++) n += mostra(i);
  return n;
}
// ORDEM DA BARRA LATERAL (World, 20/11): a MESMA ordem salva do menu superior
// (ajustes_menu_topo_ordem, por perfil nesta TV), para as duas posicoes do menu
// nunca divergirem. Padrao novo: Busca, Inicio, Explorar, Biblioteca, Guia TV,
// Agenda, Perfil e Stats, Ajustes. Devolve os destinos VISIVEIS nessa ordem.
static int ladoLista(int *ordem) {
  int salvos[AJ_MENU_TOPO_ORDEM_N], n = 0, i;
  ajustes_menu_topo_ordem(salvos);
  for (i = 0; i < AJ_MENU_TOPO_ORDEM_N; i++)
    if (salvos[i] >= 0 && salvos[i] < MENU_N && mostra(salvos[i])) ordem[n++] = salvos[i];
  return n;
}
// RODAPE: quem esta usando o app, e a porta para trocar. Ele e um item de
// FOCO a mais, no indice MENU_N — nao entrou no enum de proposito, porque
// trocar de perfil nao e uma aba do app e ninguem deve poder "navegar" para
// ela como destino.
#define NV_MENU_RODAPE_H    MK(72.0f)
#define NV_MENU_AVATAR      MK(40.0f)
#define NV_MENU_AVATAR_RAIL MK(44.0f)
#define NV_MENU_FOCOS      (MENU_N + 1)
#define MENU_RODAPE         MENU_N
// Layout Dinamica: as pastas de Streaming entram como focos depois do rodape
// (MENU_ST0 + k). So a barra da Apple TV usa; a rail classica nao as conhece.
#define NV_MENU_ST_MAX      24
#define MENU_ST0            NV_MENU_FOCOS
#define NV_MENU_FOCOS_TV   (NV_MENU_FOCOS + NV_MENU_ST_MAX)

static int   pediuTrocar = 0;
static int   aberto  = 0;
static int   destino = MENU_INICIO;
static int   linha   = MENU_INICIO;   // destaque; so vira destino ao escolher
static int   mudou   = 0;
// POR CIMA DE UMA CAMADA (a pagina do titulo, dono 03/10): a barra abre sobre
// ela sem fecha-la. Ai DIREITA so devolve o foco (nao escolhe o destaque), a
// rail fixa nao e desenhada (o painel nasce e some pela opacidade) e
// `escolheu` diz ao app que um destino foi escolhido — mesmo o atual — para
// ele fechar a camada. `sobre` dura ate a saida assentar (menu_sobre).
// `semRail`: a camada nao tem rail (a pagina do titulo); a barra nasce e some
// pela opacidade em vez de crescer da rail fixa.
static int   sobre   = 0, semRail = 0, escolheu = 0;
// `desliza`: rampa reta do veu (0 fechado .. 1 aberto). `expande`: a FORMA
// do painel (rail -> aberto), na mola da ilha; passa de 1 no repique.
static float desliza = 0.0f;
static float expande = 0.0f, expandeV = 0.0f;
static float topoFocoEscala = 1.0f, topoFocoEscalaV;
static float topoMixAlfa[AJ_MENU_TOPO_ORDEM_N], topoMixVel[AJ_MENU_TOPO_ORDEM_N];
static float animFoco[NV_MENU_FOCOS_TV];
static int   pediuColecao = -1;   // col_folder da pasta escolhida na barra
// SEGURAR OK EM "BUSCAR" abre o Spotlight (spotlight.h). E o caminho da LG,
// onde o microfone do Magic Remote e do sistema e nem todo controle tem a
// amarela. Por isso o OK em Buscar decide na SOLTURA: toque curto = a tela de
// Busca, como sempre; segurado NV_HOLD_MS = o Spotlight, com o dedo ainda no
// botao (menu_atualizar), como o menu do cartaz.
static int    buscaOk, buscaLongo, pediuSpot;
static Uint32 buscaDesde;
static void icone(int d, float cx, float cy, float s, float r, float g, float b, float a);
static void corAvatar(const char *hex, float *r, float *g, float *b);
static int  tvAtivo(void);
static int  tvOrdem(int *lista);
#ifdef NV_TOUCH_UI
static void tvToqueLimpar(void);
#endif
static void tvAtualizar(float dt);
static void tvDesenhar(void);
static void iconeTraco(int d, float cx, float cy, float s, float r, float g, float b, float a);
static void topoAtualizar(float dt);
static void topoDesenhar(void);
static void topoMover(int dir);

static int padrao(void) { return ajustes_home_layout() == HOME_LAYOUT_PADRAO; }
static int topo(void) { return ajustes_menu_topo(); }   // #461: barra no topo
static float limita01(float v) { return v < 0.0f ? 0.0f : v > 1.0f ? 1.0f : v; }

// A GEOMETRIA DO PAINEL numa largura `e` (0 = rail, 1 = aberto; o repique da
// mola passa um pouco de 1). Tudo medido a partir do canto (x, y) do painel.
typedef struct {
  float x, y, w, h, raio;
  float fioY, fioM;          // fio do rodape: y e margem
  float rodY, rodH;          // linha do rodape
} MenuGeo;
static float itensFim(void) {   // base da ultima linha, a partir do topo do painel
  return NV_MENU_PAD + visiveis() * (NV_MENU_ITEM_H + NV_MENU_ITEM_VAO) - NV_MENU_ITEM_VAO;
}
// A altura acompanha o repique da largura (`e` pode passar de 1): a ilha
// inteira "pula", nao so a largura.
static float alturaEm(float e) {
  float m = anim_mistura(NV_MENU_FIO_RAIL, NV_MENU_FIO_ABRE, e < 0.0f ? 0.0f : e);
  return itensFim() + NV_MENU_ITEM_VAO + 2.0f * m + MK(1.0f) + NV_MENU_ITEM_VAO
       + anim_mistura(NV_MENU_AVATAR_RAIL, NV_MENU_RODAPE_H, e < 0.0f ? 0.0f : e) + NV_MENU_PAD;
}
// `entrada` (0..1) so conta na Padrao com a rail recolhida: o painel desliza
// de fora da tela pela esquerda.
static MenuGeo geoEm(float e, float entrada) {
  MenuGeo g;
  float ec = limita01(e);
  g.w = anim_mistura(NV_MENU_W_RAIL, NV_MENU_W_ABERTO, e);
  g.h = alturaEm(e);
  g.raio = anim_mistura(NV_MENU_RAIO_RAIL, NV_MENU_RAIO_ABERTO, ec);
  if (padrao()) {
    // Centrado pela altura ABERTA: as linhas ficam no mesmo y nas duas
    // larguras (so o rodape cresce), entao nada anda na vertical ao abrir.
    g.x = -(1.0f - entrada) * g.w;
    g.y = floorf((NV_TELA_H - alturaEm(1.0f)) * 0.5f);
  } else {
    g.x = NV_MENU_X;
    g.y = (NV_TELA_H - g.h) * 0.5f;
  }
  g.fioM = anim_mistura(NV_MENU_FIO_RAIL, NV_MENU_FIO_ABRE, ec);
  g.fioY = g.y + itensFim() + NV_MENU_ITEM_VAO + g.fioM;
  g.rodY = g.fioY + MK(1.0f) + g.fioM + NV_MENU_ITEM_VAO;
  g.rodH = anim_mistura(NV_MENU_AVATAR_RAIL, NV_MENU_RODAPE_H, ec);
  return g;
}
static float linhaY(const MenuGeo *g, int k) {
  return g->y + NV_MENU_PAD + k * (NV_MENU_ITEM_H + NV_MENU_ITEM_VAO);
}
// A PILULA DA LINHA nas duas larguras: na rail o circulo de 60 (o mesmo x do
// padding), aberta a pilula de 292. O foco cresce do circulo para a pilula
// junto com o painel.
static GfxRect linhaRect(const MenuGeo *g, float y, float h, float e) {
  float lw = anim_mistura(h, g->w - 2.0f * NV_MENU_PAD, limita01(e));
  return (GfxRect){ g->x + NV_MENU_PAD, y, lw, h };
}

// FOCO DE LINHA = SUPERFICIE UM DEGRAU MAIS CLARA (regra 2 do Glass UI):
// branco a 14 % sobre o vidro (o .it.foco do mockup), #2b2d34 opaco sobre o
// solido. Sem anel, sem bloco cheio no acento — o acento fica para o ESTADO (o
// ponto da pagina ativa). Some por OPACIDADE (a mola `f`), nunca por cor:
// misturar duas cores com alpha cheio deixava a pilula que perdeu o foco como
// placa arrastada (25/09, C9).
// No SOLIDO o mockup ainda da a linha uma sombra curta (0 10 30 a 40 %) e um
// fio claro de 1 px por dentro do topo (inset 0 1px 0 a 6 %): a pilula clara
// por baixo e a opaca 1 px abaixo deixam so o fio, seguindo o arredondado.
// MENU WORLD (18/11, dono: "o menu lateral do estilo Moderno ainda lembra o
// Legacy"). Na Moderna a barra deixa de ser uma ILHA (pilula de vidro flutuando
// no meio da tela) e vira uma COLUNA sobre a propria cena, como Prime Video e
// Paramount+: um veu escuro da borda esquerda (estreito com a rail, largo com o
// menu aberto) da o contraste sobre arte clara; o item em foco e uma pilula
// BRANCA cheia com icone e rotulo escuros; a pagina atual e uma barra vertical no
// acento. Mesma geometria, mesmas teclas, mesma mola de abrir/fechar.
// A COLUNA WORLD e a "Barra lateral moderna" LIGADA no layout Moderna. Na etapa 1
// ela valia para todo o layout Moderna e a opcao nao mudava nada (dono, 20/11:
// "ativada e desativada produzem praticamente o mesmo resultado"). Desligada:
// a ilha flutuante, recolhida ou fixa, so icones ou mista.
static int world(void) { return !padrao() && !topo() && ajustes_rail_moderna(); }
// Ilha com "Somente icones" (a apresentacao do menu, a mesma escolha do menu
// superior): ela nunca abre a largura dos rotulos.
static int soIcones(void) { return !world() && !topo() && ajustes_menu_topo_modo() == 0; }
// A LINGUAGEM DE FOCO DO WORLD (pilula branca, icone e rotulo escuros, barra
// no acento na pagina atual) vale nas duas barras laterais: a coluna da
// Moderna e a ilha da Padrao. A ilha continua sendo ilha (material, deslize).
static int focoWorld(void) { return !topo() && !padrao(); }
// BARRAS LATERAIS DA PADRAO (World, 20/11: "a Padrao precisa de barras
// proprias; a versao Moderna dela nao pode copiar a coluna World").
//  - Moderna desligada: a ilha colada na borda esquerda (deslize de sempre);
//  - Moderna ligada: a GAVETA, um painel de altura inteira colado na borda,
//    superficie de verdade (vidro ou #15161a), fio claro na borda direita e
//    sombra curta para a cena. Nada de veu de coluna nem marca no alto.
// As duas falam a linguagem de foco da Padrao: veu claro a 15 % com fio (nada
// de pilula branca com tinta escura) e a PAGINA ATUAL no acento (icone e
// rotulo), sem barra.
static int padraoLado(void) { return padrao() && !topo(); }
static int gaveta(void) { return padraoLado() && ajustes_rail_moderna(); }
static void acentoLegivel(float *r, float *g, float *b) {
  ajustes_acento(r, g, b);
  *r = anim_mistura(*r, 1.0f, 0.22f); *g = anim_mistura(*g, 1.0f, 0.22f); *b = anim_mistura(*b, 1.0f, 0.22f);
}
static void focoLinha(GfxRect r, float f, float alpha) {
  if (f <= 0.01f || alpha <= 0.01f) return;
  if (padraoLado()) {
    float k = 0.97f + 0.03f * f;
    GfxRect q = { r.x + r.w * (1.0f - k) * 0.5f, r.y + r.h * (1.0f - k) * 0.5f, r.w * k, r.h * k };
    gfx_cor(q, 0.5f, 1.0f, 1.0f, 1.0f, 0.15f * f * alpha);
    gfx_vidro_borda(q, 0.5f, 0.50f * f * alpha);
    return;
  }
  if (focoWorld()) {
    // A pilula nasce do proprio tamanho (sem deslocar a linha): 96 % de largura
    // e altura indo a 100 % com o foco, opacidade junto.
    float k = 0.96f + 0.04f * f;
    GfxRect q = { r.x + r.w * (1.0f - k) * 0.5f, r.y + r.h * (1.0f - k) * 0.5f, r.w * k, r.h * k };
    gfx_cor(q, 0.5f, 0.97f, 0.97f, 0.96f, f * alpha);
    return;
  }
  if (ajustes_vidro()) { if (!gfx_foco_placa(r, 0.5f, f, alpha)) gfx_cor(r, 0.5f, 1, 1, 1, .14f * f * alpha); return; }
  { GfxRect s = { r.x - MK(30.0f), r.y + MK(10.0f - 30.0f), r.w + MK(60.0f), r.h + MK(60.0f) };
    gfx_rect(s, 0, GFX_SOMBRA, 1.0f, MK(42.0f) * gfx_escala(), 0, (r.h * 0.5f + MK(30.0f)) / s.h,
             0, 0, 0, .40f * f * alpha); }
  gfx_cor(r, 0.5f, .169f + .06f * (1.0f - .169f), .176f + .06f * (1.0f - .176f),
          .204f + .06f * (1.0f - .204f), f * alpha);
  gfx_cor((GfxRect){ r.x, r.y + MK(1.0f), r.w, r.h - MK(1.0f) }, 0.5f, .169f, .176f, .204f, f * alpha);
}

// PONTEIRO (#99). Passar por cima da rail ABRE o painel ja com o destaque na
// linha sob o cursor — o mesmo que ESQUERDA e depois cima/baixo. O clique e o
// OK de sempre (escolher). Com o painel aberto, clicar fora dele fecha, como o
// Voltar.
static void ponteiroLinha(int i, int b) {
  (void)b;
  if (i < 0 || i >= NV_MENU_FOCOS_TV) return;
#ifdef NV_TOUCH_UI
  tvToqueLimpar();
#endif
  if (!aberto) menu_abrir();
  linha = i;
}
static void ponteiroFora(int a, int b) { (void)a; (void)b; menu_fechar(); }
static void alvosDasLinhas(const MenuGeo *g, float x, float w) {
  int k = 0;
  if (!ponteiro_ativo()) return;
  int ordem[MENU_N], n = ladoLista(ordem);
  for (int j = 0; j < n; j++)
    ponteiro_alvo(x, linhaY(g, k++), w, NV_MENU_ITEM_H, ponteiroLinha, NULL, ordem[j], 0);
  ponteiro_alvo(x, g->rodY, w, g->rodH, ponteiroLinha, NULL, MENU_RODAPE, 0);
}

// O MATERIAL DA ILHA (CSS .ilha do mockup), o mesmo nas duas formas:
//   vidro:  miolo rgba(14,15,18,.80) — a arte aparece por ele — e a luz larga
//           e fraca do ::before (radial branco a 10 % centrado a 22 % da
//           largura, 40 % ACIMA do topo, morrendo a 60 % do raio de 80 % da
//           altura); sombra 0 14 40 a 36 %;
//   solido: #15161a opaco, sem a luz; sombra 0 10 30 a 45 %.
// Com "Vidro" e o vidro do PlxNative (gfx_vidro): a barra do topo no perfil
// de barra, a rail no de painel; obedece a "Opacidade do vidro", ao "Vidro
// fosco" e ao "Contorno do vidro" como as outras ilhas. Na Padrao o retangulo comeca
// FORA da tela a esquerda (o raio a mais), e os cantos da esquerda nunca
// aparecem: o lado colado na borda e reto.
static void desenhaMaterial(const MenuGeo *g, float a) {
  GfxRect r = { g->x, g->y, g->w, g->h };
  float raio;
  if (a <= 0.01f) return;
  if (world()) {
    // Sem caixa: o veu da borda. Rail = 300 px a 62 %, aberto = 760 px a 92 %
    // (com um chapado de 35 % por baixo para os rotulos lerem sobre qualquer
    // arte). Uma passada (GFX_VEU_CSS), sem vidro nem sombra.
    float ab = limita01((g->w - NV_MENU_W_RAIL) / (NV_MENU_W_ABERTO - NV_MENU_W_RAIL));
    float w = anim_mistura(MK(300.0f), MK(760.0f), ab);
    // SOBREPOSICAO (TCL, 20/11: rotulos por cima do nome do destaque, do "51
    // listas" e do cartao em foco). O veu so esvanecia ate a borda: onde ficam
    // os rotulos a Home quase nao escurecia, e o chapado do comentario antigo
    // nunca foi desenhado. Aberto, a Home inteira recua para tras do menu: um
    // escurecimento de tela cheia (58 %, junto com a abertura) e o veu da borda
    // por cima. A Home nao anda (composicao intacta); fechando, tudo some junto.
    if (ab > 0.002f)
      gfx_cor((GfxRect){ 0, 0, NV_TELA_W + 4.0f, NV_TELA_H + 4.0f }, 0.0f, 0, 0, 0, 0.58f * ab * a);
    gfx_veu_css_base((GfxRect){ 0, 0, w, NV_TELA_H }, 2, 1.6f, 1.0f,
                     anim_mistura(0.62f, 0.92f, ab) * a, 0.0f);
    return;
  }
  if (gaveta()) {
    // A GAVETA: altura inteira, cantos retos, colada na borda.
    GfxRect d = { g->x - 2.0f, 0.0f, g->w + 2.0f, NV_TELA_H + 2.0f };
    float ab = limita01((g->w - NV_MENU_W_RAIL) / (NV_MENU_W_ABERTO - NV_MENU_W_RAIL));
    // Aberta, a cena recua um pouco (o rotulo nao briga com o titulo do hero).
    if (ab > 0.002f) gfx_cor((GfxRect){ 0, 0, NV_TELA_W + 4.0f, NV_TELA_H + 4.0f }, 0.0f, 0, 0, 0, 0.40f * ab * a);
    gfx_veu_css((GfxRect){ d.x + d.w, 0, MK(70.0f), NV_TELA_H }, 2, 1.8f, 1.0f, 0.30f * a);
    if (gfx_tema_preto) {   // Preto puro: #000 absoluto, sem vidro (TCL, 20/11)
      gfx_rect(d, 0, GFX_COR, 0, 0, 0, 0.0f, 0.0f, 0.0f, 0.0f, a);
    } else if (ajustes_vidro()) { gfx_vidro_camada = 1; gfx_vidro_material(d, 0.0f, anim_mistura(.84f, .90f, ab), a); gfx_vidro_camada = 0; }
    else gfx_cor(d, 0.0f, 21.0f / 255.0f, 22.0f / 255.0f, 26.0f / 255.0f, a);
    gfx_cor((GfxRect){ d.x + d.w - MK(1.0f), 0, MK(1.0f), NV_TELA_H }, 0.0f, 1, 1, 1, 0.08f * a);
    return;
  }
  if (padrao() && !topo()) { r.x -= g->raio; r.w += g->raio; }
  raio = g->raio / r.h;
  // O box-shadow do CSS: o retangulo deslocado `dy` e alargado `b` (o blur)
  // em cada lado, com a queda em PIXELS (GFX_SOMBRA com uPar.x): metade da
  // forca na borda do painel, como a gaussiana do navegador.
  { int vidro = ajustes_vidro();
    // The top chrome shares the island shadow: 0 10 30 at 34 %.
    float b = MK(vidro && !topo() ? 40.0f : 30.0f), dy = MK(vidro && !topo() ? 14.0f : 10.0f);
    GfxRect s = { r.x - b, r.y + dy - b, r.w + 2.0f * b, r.h + 2.0f * b };
    gfx_sombra_sob(s, 1.0f, b * 1.41f * gfx_escala(), (g->raio + b) / s.h,
                   0, 0, 0, (topo() ? 0.34f : vidro ? 0.36f : 0.45f) * a, r, g->raio, vidro ? 0.0f : a); }
  // Preto puro na ilha colada da Padrao E na ilha flutuante da Moderna com a
  // "Barra lateral Moderna" desligada (dono, 20/11: la saia vidro escuro,
  // RGB 7-15): #000 absoluto, sem captura de fundo, com o fio claro de sempre
  // (o contorno separa o preto da cena escura). A coluna World (Moderna
  // ligada) fica como esta, por pedido. tests/menu_empurra_preto.sh.
  if (gfx_tema_preto && (padraoLado() || (!padrao() && !topo() && !world()))) {
    gfx_rect(r, 0, GFX_COR, 0, 0, 0, raio, 0.0f, 0.0f, 0.0f, a);
    gfx_anel(r, raio, 1.0f, 1.0f, 1.0f, 1.0f, 0.14f * a);
    return;
  }
  if (topo()) { gfx_vidro_camada = 1; gfx_chrome(r, raio, a); gfx_vidro_camada = 0; }
  else if (ajustes_vidro()) {
    // Fechada, os .80 do mockup (a rail fica sobre a arte do destaque).
    // Aberto, o painel cobre o TEXTO da home (titulo, sinopse, "Continuar
    // assistindo" em x 152..400), e a 80 % ele atravessava legivel entre os
    // rotulos (captura de tests/homelayouts_shot.sh): sobe a 86 %.
    float al = anim_mistura(.80f, .86f, limita01((g->w - NV_MENU_W_RAIL) / (NV_MENU_W_ABERTO - NV_MENU_W_RAIL)));
    gfx_vidro_camada = 1;   // frost over page glass too (detail pills, tabs, cards)
    gfx_vidro_material(r, raio, al, a);
    gfx_vidro_camada = 0;
  } else {
    gfx_cor(r, raio, 21.0f / 255.0f, 22.0f / 255.0f, 26.0f / 255.0f, a);
  }
}

static void desenhaRodape(const MenuGeo *g, float e, float alpha, float foco, float aTexto);

// O PAINEL nas duas larguras. `e` vai de 0 (rail: so icones) a 1 (aberto, com
// rotulos; passa um pouco no repique); `a` e a opacidade do painel todo;
// `focos` diz se as molas de foco valem (a rail parada nao tem foco: a
// primeira tecla abre o painel); `entrada` e o deslize da Padrao recolhida.
static void desenhaBarra(float e, float a, int focos, float entrada) {
  float ar, ag, ab;
  float ec = limita01(e);
  MenuGeo g = geoEm(e, entrada);
  // O rotulo entra com a largura, nao antes dela: `e` ao quadrado segura a
  // palavra ate o painel ter espaco de verdade, senao ela nasce espremida
  // contra o icone.
  float aRot = ec * ec * a;
  float icx = g.x + anim_mistura(NV_MENU_ICONE_RAIL, NV_MENU_ICONE_ABRE, ec);
  int k = 0;
  ajustes_acento(&ar, &ag, &ab);
  desenhaMaterial(&g, a);
  // World: o simbolo da marca no topo da coluna, centrado no eixo dos icones.
  if (world()) logoapp_marca((GfxRect){ icx - MK(22.0f), g.y - MK(100.0f), MK(44.0f), MK(44.0f) }, 0.92f * a);

  // Tudo daqui para baixo fica preso ao painel. Sem o recorte, o rotulo — que
  // e desenhado no x fixo do texto — vaza para o conteudo enquanto o painel
  // ainda esta estreito.
  gfx_recorte(g.x, g.y, g.w, g.h);
  int ladoOrdem[MENU_N], ladoN = ladoLista(ladoOrdem);
  for (int j = 0; j < ladoN; j++) {
    int i = ladoOrdem[j];
    float y = linhaY(&g, k++);
    float f = focos ? animFoco[i] : 0.0f;
    float cy = y + NV_MENU_ITEM_H * 0.5f;
    GfxRect linhaR = linhaRect(&g, y, NV_MENU_ITEM_H, e);
    int atual = (i == destino);
    focoLinha(linhaR, f, a);
    // ONDE VOCE ESTA: um ponto de 5 px no acento (regra 4: acento so para
    // estado). Aberto, a 6 px da ponta esquerda da linha, no meio da altura
    // (.it.ativo::after); na rail, 8 px acima da base do circulo, centrado
    // (mockup 2). O ponto anda entre os dois lugares junto com a largura.
    if (atual && focoWorld()) {
      // Pagina atual: barra vertical no acento, colada a esquerda da linha
      // (na ilha da Padrao, dentro dela: a borda esquerda e a da tela).
      float bh = MK(26.0f), bx = world() ? linhaR.x - MK(12.0f) : fmaxf(linhaR.x - MK(12.0f), g.x + MK(4.0f));
      gfx_cor((GfxRect){ bx, cy - bh * 0.5f, MK(4.0f), bh }, 0.5f, ar, ag, ab, a * (1.0f - 0.6f * f));
    } else if (atual && padraoLado()) {
      // Padrao: o estado vai na cor (icone e rotulo no acento, abaixo).
    } else if (atual) {
      float px = anim_mistura(icx - MK(2.5f), linhaR.x + MK(6.0f), ec);
      float py = anim_mistura(y + NV_MENU_ITEM_H - MK(8.0f + 5.0f), cy - MK(2.5f), ec);
      gfx_cor((GfxRect){ px, py, MK(5.0f), MK(5.0f) }, 0.5f, ar, ag, ab, a);
    }
    // TONS DO MOCKUP RENDERIZADO (o que o dono aprovou, nao so o CSS lido):
    //   - rail: icones no --fg a 72 % (estilo inline), o ativo branco cheio;
    //   - aberto: icone e rotulo no --fg CHEIO — no mockup a regra `.quadro a
    //     {color:inherit}` vence a `.it` de 72 %, entao toda linha sai em
    //     (243,242,239) a 100 %; a pagina ativa nao tem tom proprio, quem diz
    //     "voce esta aqui" e o ponto;
    //   - em foco: branco cheio (.it.foco).
    { float base = atual ? 1.0f : anim_mistura(NV_MENU_INATIVO, 1.0f, ec);
      float op = anim_mistura(base, 1.0f, f);
      float br = atual ? 1.0f - ec : 0.0f;   // o ativo da rail e branco puro
      float bw = br > f ? br : f;
      float tr = anim_mistura(NV_MENU_FG_R, 1.0f, bw), tg = anim_mistura(NV_MENU_FG_G, 1.0f, bw),
            tb = anim_mistura(NV_MENU_FG_B, 1.0f, bw);
      // World: os inativos mais recolhidos (60 %) e, sob a pilula branca, icone escuro.
      if (focoWorld()) {
        if (!atual && world()) op = anim_mistura(0.60f, 1.0f, f);
        tr = anim_mistura(tr, 0.07f, f); tg = anim_mistura(tg, 0.07f, f); tb = anim_mistura(tb, 0.08f, f);
      }
      if (atual && padraoLado()) { acentoLegivel(&tr, &tg, &tb); op = 1.0f; }
      iconeTraco(i, icx, cy, NV_MENU_ICONE, tr, tg, tb, op * a);
      if (aRot > 0.01f && atual && padraoLado()) {
        TxtLinha l = txt_linha_corta(TXT_BODY, ROTULOS[i], (int)(tr * 255.0f), (int)(tg * 255.0f),
                                     (int)(tb * 255.0f), 255, NV_MENU_ROTULO_MAX);
        txt_desenhar_alpha(l, g.x + NV_MENU_ROTULO_X, cy - l.h * 0.5f, aRot);
      } else if (aRot > 0.01f) {
        // Texto ja rasterizado nao muda de cor: troca no meio da mola, e a
        // opacidade anda com ela.
        int emFoco = f > 0.5f;
        TxtLinha l = emFoco
          ? (focoWorld() ? txt_linha_corta(TXT_BODY, ROTULOS[i], 18, 18, 20, 255, NV_MENU_ROTULO_MAX)
                     : txt_linha_corta(TXT_BODY, ROTULOS[i], 255, 255, 255, 255, NV_MENU_ROTULO_MAX))
          : txt_linha_corta(TXT_BODY, ROTULOS[i], 243, 242, 239, 255, NV_MENU_ROTULO_MAX);
        txt_desenhar_alpha(l, g.x + NV_MENU_ROTULO_X, cy - l.h * 0.5f, aRot * op);
      } }
  }
  // O fio do rodape: na rail um traco de 40 centrado no icone (a 10 %);
  // aberto vai de 14 a 14 da pilula da linha (a 8 %).
  { float fw = anim_mistura(MK(40.0f), g.w - 2.0f * (NV_MENU_PAD + MK(14.0f)), ec);
    float fx = anim_mistura(icx - MK(20.0f), g.x + NV_MENU_PAD + MK(14.0f), ec);
    if (!world()) gfx_cor((GfxRect){ fx, g.fioY, fw, MK(1.0f) }, 0, 1, 1, 1, anim_mistura(.10f, .08f, ec) * a); }
  desenhaRodape(&g, e, a, focos ? animFoco[MENU_RODAPE] : 0.0f, aRot);
  gfx_sem_recorte();
}

int menu_iniciar(void) {
#ifdef NV_TOUCH_UI
  tvToqueLimpar();
#endif
  aberto = 0; destino = MENU_INICIO; linha = MENU_INICIO; mudou = 0;
  desliza = 0.0f; expande = 0.0f; expandeV = 0.0f;
  topoFocoEscala = 1.0f; topoFocoEscalaV = 0.0f;
  for (int i = 0; i < AJ_MENU_TOPO_ORDEM_N; i++) topoMixAlfa[i] = topoMixVel[i] = 0.0f;
  for (int i = 0; i < MENU_N; i++) animFoco[i] = 0.0f;
  return 1;
}

void menu_abrir(void) {
  if (aberto) return;
#ifdef NV_TOUCH_UI
  tvToqueLimpar();
#endif
  // O destaque comeca sempre no destino em vigor, nunca onde ficou da ultima
  // vez: a barra e um mapa de onde voce esta, e abrir com o destaque em outro
  // item faria o usuario ler que ja mudou de tela.
  linha = mostra(destino) ? destino : MENU_INICIO;
  aberto = 1;
  buscaOk = buscaLongo = 0;
  sobre = semRail = 0;   // abertura comum; menu_abrir_sobre liga depois
}
void menu_fechar(void) { aberto = 0; linha = destino; }
void menu_abrir_sobre(int semRailFixa) {
  if (aberto) return;
  menu_abrir();
  sobre = 1;
  semRail = semRailFixa;
}
static int assentado(void);
int menu_sobre(void) {
  if (sobre && !aberto && assentado()) sobre = semRail = 0;
  return sobre;
}
int menu_escolheu(void) { int v = escolheu; escolheu = 0; return v; }

int menu_aberto(void)  { return aberto; }
int menu_visivel(void) { return 1; }
int menu_destino(void) { return destino; }
void menu_definir_destino(int d) {
  if (d < 0 || d >= MENU_N) return;
  destino = d;
  if (!aberto) linha = d;
}
int menu_mudou_destino(void) { int m = mudou; mudou = 0; return m; }
const char *menu_rotulo(int d) {
  return (d >= 0 && d < MENU_N) ? ROTULOS[d] : "";
}

// Confirma o destaque e recolhe. DIREITA tambem passa por aqui: no aparelho a
// barra nao "cancela" ao sair pela direita — o item destacado e o que o usuario
// esta olhando, e desfazer a escolha no caminho de volta seria surpresa.
static int tvPastaDoFoco(int foco);
static int tvPastasTotal(const int **v);
// CONFIRMAR A TROCA DE PERFIL (World, 20/11, dono: "evitar mudancas
// acidentais"). OK no rodape (barra lateral) ou no avatar (menu do topo) abre
// a confirmacao; so "Trocar" segue para a escolha de perfil, que continua sendo
// quem pede o PIN e troca de verdade (nada aqui pula o PIN). Com UM outro
// perfil, a confirmacao ja diz para qual. Abre com o foco em Cancelar: um
// segundo OK sem querer nao troca. ESQUERDA/DIREITA, OK e Voltar.
static int confTrocar, confFoco = 1;   // confFoco: 0 = Trocar, 1 = Cancelar
static Uint32 confSaindo;               // Trocar confirmado: a cena de saida (450 ms)
static GfxRect confOrigem;              // o avatar do menu (a cena da troca nasce e volta dele)
static float confA, confFocoA[2];
static const ContaPerfil *confDestino(void) {
  int n = perfis_n(), outro = -1, k;
  const ContaPerfil *at = perfis_item_ativo();
  for (k = 0; k < n; k++) {
    const ContaPerfil *q = perfis_item(k);
    if (!q || q == at || (at && q->indice == at->indice)) continue;
    if (outro >= 0) return NULL;   // mais de um: a escolha e na tela de perfis
    outro = k;
  }
  return outro >= 0 ? perfis_item(outro) : NULL;
}
int menu_confirmando_perfil(void) { return confTrocar; }
static void avatarDe(const ContaPerfil *p, GfxRect av, float alfa);

static void escolher(void) {
  escolheu = 1;
  if (linha >= MENU_ST0) {
    // Pasta de Streaming (layout Dinamica): abre a colecao, sem trocar de aba.
    pediuColecao = tvPastaDoFoco(linha);
    aberto = 0;
    linha = destino;
    return;
  }
  if (linha == MENU_RODAPE) {
    // O rodape nao troca de destino: ele pede a tela de escolha de perfil,
    // DEPOIS da confirmacao (confTrocar).
    escolheu = 0;
    confTrocar = 1; confFoco = 1;
    return;
  }
  if (linha != destino) { destino = linha; mudou = 1; }
  aberto = 0;
}

int menu_pediu_trocar(void) { int p = pediuTrocar; pediuTrocar = 0; return p; }
int menu_pediu_colecao(void) { int c = pediuColecao; pediuColecao = -1; return c; }
int menu_pediu_spotlight(void) { int p = pediuSpot; pediuSpot = 0; return p; }

void menu_evento(const SDL_Event *e) {
  if (!aberto) return;
  if (confTrocar) {
    SDL_Keycode k;
    if (e->type != SDL_KEYDOWN || confSaindo) return;   // saindo (Trocar): a cena termina sozinha
    k = e->key.keysym.sym;
    if (k == SDLK_LEFT) confFoco = 0;
    else if (k == SDLK_RIGHT) confFoco = 1;
    else if (k == SDLK_AC_BACK || k == SDLK_ESCAPE || k == SDLK_BACKSPACE || k == SDLK_DELETE) confTrocar = 0;
    else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
      // World 03/12 (Grupo 5 · 3): Trocar segura a cena um instante (o anel em
      // volta do avatar, o fundo na cor do perfil, o avatar subindo); so
      // entao a tela de escolha de perfil abre, como sempre.
      if (confFoco == 0) { confSaindo = SDL_GetTicks(); if (!confSaindo) confSaindo = 1; }
      else confTrocar = 0;
    }
    return;
  }
  if (e->type == SDL_KEYUP && buscaOk &&
      (e->key.keysym.sym == SDLK_RETURN || e->key.keysym.sym == SDLK_KP_ENTER)) {
    int longo = buscaLongo;
    buscaOk = buscaLongo = 0;
    if (ponteiro_ok_longo() && linha == MENU_BUSCAR) {
      pediuSpot = 1; aberto = 0; linha = destino;
    } else if (!longo && linha == MENU_BUSCAR) escolher();
    return;
  }
  if (e->type != SDL_KEYDOWN) return;
#ifdef NV_TOUCH_UI
  tvToqueLimpar();
#endif
  SDL_Keycode k = e->key.keysym.sym;
  // OK em Buscar so arma; a repeticao do firmware (OK segurado manda KEYDOWNs
  // separados) nao rearma.
  if ((k == SDLK_RETURN || k == SDLK_KP_ENTER) && linha == MENU_BUSCAR) {
    if (!buscaOk) { buscaOk = 1; buscaLongo = 0; buscaDesde = SDL_GetTicks(); }
    return;
  }
  buscaOk = 0;

  // Mesmo conjunto de teclas de "voltar" que o detalhe aceita: no controle e o
  // Back, no teclado cada pessoa alcanca uma diferente.
  if (k == SDLK_AC_BACK || k == SDLK_ESCAPE || k == SDLK_BACKSPACE ||
      k == SDLK_DELETE) { menu_fechar(); return; }

  // BARRA NO TOPO (#461): ESQUERDA/DIREITA andam pelos itens (sao o CIMA/BAIXO
  // da rail), BAIXO devolve o foco ao conteudo, CIMA ja e a borda da tela.
  if (topo()) {
    if (k == SDLK_DOWN) { menu_fechar(); return; }
    if (k == SDLK_RETURN || k == SDLK_KP_ENTER) { escolher(); return; }
    if (k == SDLK_RIGHT || k == SDLK_LEFT) topoMover(k == SDLK_RIGHT ? 1 : -1);
    return;
  }

  // Por cima da pagina do titulo, DIREITA e o caminho de volta para ela (dono,
  // 03/10): escolher ali fecharia a pagina so por sair da barra.
  if (k == SDLK_RIGHT && sobre) { menu_fechar(); return; }
  if (k == SDLK_RIGHT || k == SDLK_RETURN || k == SDLK_KP_ENTER) { escolher(); return; }
  if (tvAtivo()) {
    // Ordem da barra da Apple TV: cabecalho (perfil), Buscar, Inicio, ...
    int lista[NV_MENU_FOCOS_TV], n = tvOrdem(lista), p = 0, i;
    for (i = 0; i < n; i++) if (lista[i] == linha) p = i;
    if (k == SDLK_DOWN && p + 1 < n) linha = lista[p + 1];
    else if (k == SDLK_DOWN && linha < MENU_ST0 && tvPastasTotal(NULL)) linha = MENU_ST0;   // opens Streaming
    else if (k == SDLK_UP && p > 0) linha = lista[p - 1];
    return;
  }
  // Sem rotacao nas pontas: a barra e curta e o usuario ve as quatro linhas de
  // uma vez, entao dar a volta no fim da lista le como falha, nao como atalho.
  // Na ORDEM SALVA (ladoLista); depois do ultimo vem o rodape.
  { int ordem[MENU_N], n = ladoLista(ordem), p = n;
    for (int j = 0; j < n; j++) if (ordem[j] == linha) p = j;
    if (k == SDLK_DOWN) { if (p + 1 < n) linha = ordem[p + 1]; else if (p < n) linha = MENU_RODAPE; }
    else if (k == SDLK_UP) { if (linha == MENU_RODAPE) { if (n > 0) linha = ordem[n - 1]; } else if (p > 0) linha = ordem[p - 1]; } }
  // ESQUERDA morre aqui de proposito: a barra ja e a borda da tela.
}

void menu_atualizar(float dt, Uint32 agora) {
  if (confSaindo && SDL_GetTicks() - confSaindo >= 450u) {
    confSaindo = 0; confTrocar = 0; confA = 0.0f;
    escolheu = 1; pediuTrocar = 1; aberto = 0; linha = destino;
  }
  if (!aberto) confTrocar = 0;
  confA = anim_mola(confA, confTrocar ? 1.0f : 0.0f, dt, NV_MOLA_FOCO);
  for (int k = 0; k < 2; k++) confFocoA[k] = anim_mola(confFocoA[k], confTrocar && confFoco == k ? 1.0f : 0.0f, dt, NV_MOLA_FOCO);
  if (buscaOk && !buscaLongo && aberto && segurar_venceu(agora, buscaDesde ? buscaDesde : 1, "menu busca")) {
    buscaLongo = 1;
    pediuSpot = 1;   // o Spotlight abre por cima de tudo: nao fecha a camada
    aberto = 0;
    linha = destino;
  }
  if (!aberto) buscaOk = buscaLongo = 0;
  if (tvAtivo()) { tvAtualizar(dt); return; }
  if (topo()) topoAtualizar(dt);
  // Recolhido e assentado nao custa nada: nem mola, nem laco pelos destinos.
  // A forma (`expande`, mola subamortecida) e o veu (`desliza`, rampa reta)
  // assentam em tempos diferentes; zerar so "se desliza == 0" deixava resto de
  // `expande` e o nome do perfil apagado ao lado do avatar da rail (#210).
  // Zera os dois, sempre, e a velocidade junto.
  if (!aberto && desliza < 0.002f && fabsf(expande) < 0.004f && fabsf(expandeV) < 0.05f) {
    desliza = 0.0f; expande = 0.0f; expandeV = 0.0f;
    return;
  }
  float alvo = aberto ? 1.0f : 0.0f;
  float ms   = aberto ? NV_MENU_ABRIR_MS : NV_MENU_FECHAR_MS;
  desliza = anim_rampa(desliza, alvo, dt, ms);
  // SOMENTE ICONES: a ilha entra (desliza) mas a forma fica na largura da rail.
  if (soIcones()) alvo = 0.0f;
  // A MOLA DA ILHA (ilha.c, molaIlhaWZ): quatro subpassos, dt no maximo 50 ms.
  // Com Animacoes reduzidas vai direto ao alvo.
  if (anim_politica_reduzida || ajustes_animacoes_reduzidas()) { expande = alvo; expandeV = 0.0f; }
  else {
    float z = padrao() ? 1.0f : NV_MENU_MOLA_Z, w = NV_MENU_MOLA_W, h;
    int k;
    if (dt > 0.05f) dt = 0.05f;
    h = dt * 0.25f;
    for (k = 0; k < 4; k++) {
      float ac = w * w * (alvo - expande) - 2.0f * z * w * expandeV;
      expandeV += ac * h;
      expande += expandeV * h;
    }
    // Fechando, a forma nao passa da rail para menos (encolher abaixo de 88
    // seria um defeito, nao um repique).
    if ((!aberto || soIcones()) && expande < 0.0f) { expande = 0.0f; if (expandeV < 0.0f) expandeV = 0.0f; }
  }
  for (int i = 0; i < NV_MENU_FOCOS; i++) {
    float a = (aberto && i == linha) ? 1.0f : 0.0f;
    // O ITEM QUE SAI APAGA EM ~50 ms, e nao nos 120 ms do NV_MOLA_DESFOCO.
    // A pilula aqui e SOLIDA na cor de realce, com luz em volta: descendo o
    // menu com o controle, os 120 ms deixavam duas ou tres pilulas acesas
    // atras do foco — o "rastro" que o dono viu (25/09, C9), com o FPS em 60.
    // Mesmo valor do painel de Salvos (SP_MOLA_DESFOCO).
    animFoco[i] = anim_mola(animFoco[i], a, dt,
                            a > animFoco[i] ? NV_MOLA_FOCO : NV_MOLA_MENU_DESFOCO);
  }
}

// ICONES DO MENU, UMA FAMILIA SO (World, 19/11): os de TRACO (Lucide, 2 px,
// cantos redondos; tools/icones-menu.sh) em todos os estilos. A Dinamica, a
// pilula dela e a barra no topo usavam os menu_*.png cheios do sidebar
// oficial; na barra do topo a Busca ja era de traco e o resto cheio, duas
// familias lado a lado. `icone` fica como nome para os chamadores de sempre.
static void iconeTraco(int d, float cx, float cy, float s, float r, float g, float b, float a) {
  static const char *nomes[MENU_N] = {"mt_inicio", "mt_explorar", "mt_guia", "mt_busca", "mt_biblioteca", "mt_agenda", "mt_perfil", "mt_ajustes"};
  if (d < 0 || d >= MENU_N) return;
  gfx_icone((GfxRect){cx-s*.5f, cy-s*.5f, s, s}, nomes[d], r, g, b, a);
}
static void icone(int d, float cx, float cy, float s, float r, float g, float b, float a) {
  iconeTraco(d, cx, cy, s, r, g, b, a);
}

// Cor do avatar a partir do "#RRGGBB" que a conta guarda. Sem cor legivel, o
// azul do padrao do web.
static void corAvatar(const char *hex, float *r, float *g, float *b) {
  unsigned v = 0;
  *r = 0.12f; *g = 0.53f; *b = 0.90f;
  if (!hex || hex[0] != '#' || strlen(hex) < 7) return;
  if (sscanf(hex + 1, "%6x", &v) != 1) return;
  *r = ((v >> 16) & 255) / 255.0f;
  *g = ((v >> 8) & 255) / 255.0f;
  *b = (v & 255) / 255.0f;
}

// A INICIAL do nome, respeitando UTF-8: um nome comecado por acento tem dois
// bytes, e cortar no primeiro desenha lixo.
static void inicialDe(const char *nome, char *dst, size_t tam) {
  if (tam < 3) { if (tam) dst[0] = 0; return; }
  dst[0] = (nome && nome[0]) ? nome[0] : '?';
  dst[1] = 0;
  if (nome && (unsigned char)nome[0] >= 0xC0 && nome[1]) { dst[1] = nome[1]; dst[2] = 0; }
}

// Rodape: quem esta usando, e a porta para trocar. Desenha nas DUAS larguras —
// na rail so o avatar (44, no centro do icone, mockup 2), aberto o avatar de
// 40 na linha de 72 com o nome e a acao (mockup 1). aTexto e a mesma rampa dos
// rotulos. Foco = a mesma superficie clara das linhas.
static void desenhaRodape(const MenuGeo *g, float e, float alpha, float foco, float aTexto) {
  const ContaPerfil *p = perfis_item_ativo();
  float ec = limita01(e);
  float cy = g->rodY + g->rodH * 0.5f;
  float cr, cg, cb;
  float tam = anim_mistura(NV_MENU_AVATAR_RAIL, NV_MENU_AVATAR, ec);
  // Aberto, o avatar comeca no mesmo recuo de 20 do icone (.it padding).
  float cx = g->x + anim_mistura(NV_MENU_ICONE_RAIL, NV_MENU_PAD + MK(20.0f) + NV_MENU_AVATAR * 0.5f, ec);
  float tx = g->x + NV_MENU_PAD + MK(20.0f) + NV_MENU_AVATAR + MK(18.0f);
  float txMax = NV_MENU_W_ABERTO - (NV_MENU_PAD + MK(20.0f) + NV_MENU_AVATAR + MK(18.0f)) - NV_MENU_PAD - MK(20.0f);
  char ini[4];
  GfxRect av;

  if (alpha <= 0.01f) return;
  focoLinha(linhaRect(g, g->rodY, g->rodH, e), foco, alpha);

  av.x = cx - tam * 0.5f;
  av.y = cy - tam * 0.5f;
  av.w = av.h = tam;

  // FOTO quando a conta tem uma; senao o circulo com a inicial, que e o mesmo
  // que o app web mostra quando `avatar_url` e nulo. A inicial e 19 Bold
  // (TXT_V2_KBD18) a 90 % = 17 na tela: o mockup usa 16/700 no avatar de 40
  // e 17/700 no de 44.
  // A foto e pedida pela largura com que desenha (tex_obter_larg): o teto
  // unico de 640 decodificava ate 1,6 MB de avatar para um circulo de 44.
  // Ver tests/artemenor.c.
  { GLuint tex = (p && p->avatarUrl[0]) ? tex_obter_larg(p->avatarUrl, av.w) : 0;
    if (tex) {
      // Aspecto real da foto (#388): com 1.0 uma foto retangular era esticada
      // no quadrado; GFX_AVATAR recorta em cover sem cair em contain.
      gfx_tex_aspect_atual = tex_aspecto(p->avatarUrl);
      gfx_rect(av, tex, GFX_AVATAR, 0, 0, 0, 0.5f, 0, 0, 0, alpha);
      gfx_tex_aspect_atual = 0.0f;
    } else {
      corAvatar(p ? p->corHex : NULL, &cr, &cg, &cb);
      gfx_cor(av, 0.5f, cr, cg, cb, alpha);
      inicialDe(p ? p->nome : NULL, ini, sizeof ini);
      { TxtLinha l = txt_linha(TXT_V2_KBD18, ini, 255, 255, 255, 255);
        txt_desenhar_alpha(l, av.x + (av.w - l.w) * 0.5f,
                           av.y + (av.h - l.h) * 0.5f, alpha); } } }

  if (aTexto > 0.01f) {
    // Nome no corpo dos rotulos (TXT_BODY 25/500 a 90 % = 22,5 na tela, o
    // 22/500 do mockup) em --fg cheio; a acao em cinza a 45 %. O mockup pede
    // 16 px para a acao; TXT_CAPTION2 (21) a 90 % da 19 na tela, o mais perto
    // dele que o piso de leitura do app a 3 m ainda aceita para uma frase.
    int emFoco = foco > 0.5f;
    // Sob a pilula BRANCA do foco World o texto vai a tinta escura: em branco
    // ele sumia (nome e acao invisiveis com o foco no rodape).
    int escuro = emFoco && focoWorld();
    int c = escuro ? 18 : emFoco ? 255 : 243;
    TxtLinha nome = txt_linha_corta(TXT_BODY, p ? p->nome : "Sua conta", c, c - (emFoco ? 0 : 1),
                                    c - (emFoco ? 0 : 4), 255, txMax);
    TxtLinha acao = escuro ? txt_linha_corta(TXT_CAPTION2, "Trocar de perfil", 18, 18, 20, 255, txMax)
                           : txt_linha_corta(TXT_CAPTION2, "Trocar de perfil", 243, 242, 239, 255, txMax);
    float alto = nome.h + MK(2.0f) + acao.h, y0 = cy - alto * 0.5f;
    txt_desenhar_alpha(nome, tx, y0, aTexto);
    txt_desenhar_alpha(acao, tx, y0 + nome.h + MK(2.0f), aTexto * (emFoco ? .62f : .45f));
  }
}

// O PAINEL ESTA NA TELA? E com que forma. Fechado e assentado, com a rail
// fixa, e a rail (e = 0); recolhida e fechada, nada.
static int railFixa(void) { return !topo() && !ajustes_rail_recolhida() && !(sobre && semRail); }

// Borda direita do menu classico, em px da tela REAL (o menu e camada
// ampliada, escala.h), para a ilha do relogio. Abrindo, devolve logo a largura
// aberta; fechando, a largura que ainda esta na tela. 0 sem menu na tela ou no
// layout Dinamica.
float menu_barra_borda(void) {
  MenuGeo g;
  float e;
  if (tvAtivo() || topo()) return 0.0f;
  if (aberto) e = 1.0f;
  else if (desliza >= 0.002f || expande > 0.004f) e = limita01(expande);
  else if (railFixa()) e = 0.0f;
  else return 0.0f;
  g = geoEm(e, railFixa() ? 1.0f : (aberto ? 1.0f : anim_suave(desliza)));
  return (g.x + g.w) * NV_MENU_ESCALA;
}

// Borda direita da RAIL (largura recolhida), em px da tela REAL; 0 sem rail na
// tela. As fileiras com foco fixo esvanecem ate ela (home.c, vertudo.c): o
// cartaz anterior ao foco nao passa mais POR BAIXO dos icones (TCL, 20/11).
// Nao segue a largura aberta: abrir o menu nao mexe no corte das fileiras.
// QUANTO A TELA ANDA PARA A DIREITA com o menu lateral aberto (World, 20/11:
// "o menu lateral abre por cima de posteres e textos, tambem nas Collections").
// O conteudo e diagramado para o menu FECHADO (comeca em ajustes_conteudo_x);
// aberto, a barra passa dessa borda. A tela inteira desliza o que a barra
// passou (+24 px de respiro), na mesma mola da abertura (`expande`), entao
// nada fica escondido atras dela e a animacao e uma so. Px da tela REAL.
// So na GAVETA da Padrao (Padrao + "Barra lateral Moderna" ligada), a barra de
// altura inteira colada na borda (dono, 20/11). Na Moderna (coluna World ou
// ilha) o menu flutua sobre a cena; na ilha da Padrao (barra Moderna
// desligada) a barra nao ocupa a altura toda e o conteudo deslizar por ela
// "nao tem motivo" (TCL, 20/11). Nos dois casos o conteudo NAO anda.
// tests/menu_empurra_preto.sh.
float menu_empurra(void) {
  MenuGeo g;
  float e, dir, borda;
  if (tvAtivo() || topo() || !gaveta()) return 0.0f;
  e = limita01(expande);
  if (e <= 0.002f) return 0.0f;
  g = geoEm(e, railFixa() ? 1.0f : (padrao() ? anim_suave(desliza) : 1.0f));
  dir = (g.x + g.w) * NV_MENU_ESCALA;
  borda = ajustes_conteudo_x() - 24.0f;
  return dir > borda ? dir - borda : 0.0f;
}
float menu_rail_borda(void) {
  MenuGeo g;
  if (tvAtivo() || topo()) return 0.0f;
  if (!railFixa() && !aberto && desliza < 0.002f) return 0.0f;
  g = geoEm(0.0f, railFixa() ? 1.0f : anim_suave(desliza));
  return (g.x + g.w) * NV_MENU_ESCALA;
}

// A confirmacao, por cima de tudo no menu: escurece a tela, cartao central com
// o avatar (do destino, quando ha so um outro perfil; senao o atual), o titulo
// e os dois botoes em pilula (o em foco branco com texto escuro).
static void desenharConfTrocar(void) {
  // WORLD 03/12 (Grupo 5 · 3, aprovado): a troca vira CENA, sem cartao. O
  // avatar sai do menu ate o centro (180 px); o perfil atual fica pequeno
  // acima da pergunta; botoes largos e centrados. Trocar: um anel gira em
  // volta do avatar, o fundo toma a cor do perfil e o avatar sobe; so entao a
  // tela de escolha de perfil abre (ela nao muda). Cancelar: o avatar volta ao
  // menu (a mesma mola, ao contrario).
  float a = limita01(confA), k, sai = 0.0f;
  const ContaPerfil *dst, *at;
  char linha1[160];
  if (a <= 0.004f) return;
  dst = confDestino(); at = perfis_item_ativo();
  if (confSaindo) { sai = (float)(SDL_GetTicks() - confSaindo) / 450.0f; sai = sai > 1.0f ? 1.0f : sai; }
  k = a * a * (3.0f - 2.0f * a);
  gfx_cor((GfxRect){ 0, 0, NV_TELA_W + 4.0f, NV_TELA_H + 4.0f }, 0.0f, 0, 0, 0, 0.78f * a);
  { const ContaPerfil *q = dst ? dst : at;
    float cr, cg, cb;
    corAvatar(q ? q->corHex : NULL, &cr, &cg, &cb);
    if (sai > 0.0f) gfx_cor((GfxRect){ 0, 0, NV_TELA_W + 4.0f, NV_TELA_H + 4.0f }, 0.0f, cr * 0.35f, cg * 0.35f, cb * 0.35f, 0.85f * sai); }
  { float av = MK(180.0f), cx = NV_TELA_W * 0.5f, cy = NV_TELA_H * 0.40f;
    GfxRect fim = { cx - av * 0.5f, cy - av * 0.5f, av, av }, o = confOrigem, r;
    if (o.w <= 0.0f) o = (GfxRect){ cx - 24.0f, NV_TELA_H, 48.0f, 48.0f };
    r.x = o.x + (fim.x - o.x) * k; r.y = o.y + (fim.y - o.y) * k;
    r.w = o.w + (fim.w - o.w) * k; r.h = o.h + (fim.h - o.h) * k;
    if (sai > 0.0f) { float e = sai * sai; r.y -= (r.y + r.h) * e * 0.9f; r.x += (r.w * 0.5f) * e; r.w *= 1.0f - 0.5f * e; r.h *= 1.0f - 0.5f * e; }
    gfx_rect((GfxRect){ r.x - 20, r.y - 4, r.w + 40, r.h + 40 }, 0, GFX_SOMBRA, 1.0f, 0, 0, 0.5f, 0, 0, 0, 0.5f * a);
    avatarDe(dst ? dst : at, r, 1.0f);
    if (sai > 0.0f) {   // o anel de carregamento em volta do avatar
      float ar, ag, ab;
      ajustes_acento(&ar, &ag, &ab);
      gfx_arco((GfxRect){ r.x - 10, r.y - 10, r.w + 20, r.h + 20 }, 4.0f, fmodf(sai * 1.6f, 1.0f), 0.3f, ar, ag, ab, 1.0f - sai * 0.3f);
    }
    { float ta = a * (1.0f - sai);
      float y = fim.y + av + MK(30.0f);
      // o perfil atual, pequeno, acima da pergunta (so quando o destino e outro)
      if (dst && at) {
        float pa = MK(44.0f);
        avatarDe(at, (GfxRect){ cx - pa * 0.5f, fim.y - pa - MK(36.0f), pa, pa }, ta * 0.85f);
      }
      if (dst) snprintf(linha1, sizeof linha1, i18n("Trocar para %s?"), dst->nome);
      else snprintf(linha1, sizeof linha1, "%s", i18n("Trocar de perfil?"));
      { TxtLinha t = txt_linha_corta(TXT_TITULO2, linha1, 245, 245, 243, 255, MK(1100.0f));
        txt_desenhar_alpha(t, cx - t.w * 0.5f, y, ta); y += t.h + MK(14.0f); }
      if (at && at->nome[0]) {
        char l2[160];
        snprintf(l2, sizeof l2, i18n("Você está no perfil %s."), at->nome);
        { TxtLinha t = txt_linha_corta(TXT_CALLOUT, l2, 200, 204, 212, 255, MK(1100.0f));
          txt_desenhar_alpha(t, cx - t.w * 0.5f, y, ta * 0.9f); y += t.h; } }
      { const char *rot[2] = { "Trocar", "Cancelar" };
        float bw = MK(300.0f), bh = MK(64.0f), vao = MK(20.0f), by = y + MK(40.0f);
        for (int j = 0; j < 2; j++) {
          GfxRect b = { cx - bw - vao * 0.5f + j * (bw + vao), by, bw, bh };
          float f = limita01(confFocoA[j]), cor = anim_mistura(0.96f, 0.07f, f);
          gfx_cor(b, 0.5f, 1, 1, 1, anim_mistura(0.12f, 0.0f, f) * ta);
          if (f > 0.004f) gfx_cor(b, 0.5f, 0.96f, 0.96f, 0.95f, f * ta);
          { TxtLinha t = txt_linha_corta(TXT_BODY, rot[j], 255, 255, 255, 255, bw - MK(24.0f));
            txt_desenhar_tom(t, b.x + (b.w - t.w) * 0.5f, b.y + (b.h - t.h) * 0.5f, cor, cor, cor, ta); }
        } } } }
}

static void menu_desenharCorpo_(Uint32 agora);
// Camada ampliada no fator fixo do menu (NV_MENU_ESCALA): o corpo desenha na
// tela virtual dele.
void menu_desenhar(Uint32 agora) {
  float ant = gfx_escala();
  gfx_escala_sair(NV_MENU_ESCALA);   // fator FIXO, nao o do Tamanho da interface
  menu_desenharCorpo_(agora);
  desenharConfTrocar();               // a confirmacao da troca de perfil, por cima de tudo
  gfx_escala_sair(ant);
}
static void menu_desenharCorpo_(Uint32 agora) {
#ifdef NV_TOUCH_UI
  if (layout_modo_mobile() && !aberto && !ponteiro_borda_registrada()) return;
#endif
  (void)agora;
  if (tvAtivo()) { tvDesenhar(); return; }
  if (topo()) { topoDesenhar(); return; }
  // Rail fixa sempre presente, como no shell legacy: a pilula estreita, so
  // icones. `collapseSidebar`: com a barra RECOLHIDA o web nao desenha rail
  // nenhuma; o painel so aparece quando ganha foco.
  int fixa = railFixa();
  if (!aberto && desliza < 0.002f && expande <= 0.004f) {
    if (fixa) {
      MenuGeo g = geoEm(0.0f, 1.0f);
      desenhaBarra(0.0f, 1.0f, 0, 1.0f);
      alvosDasLinhas(&g, g.x, g.w);
    } else {
      // Recolhida, a rail nao existe na tela; uma faixa na borda faz o papel
      // dela para o ponteiro, como o ESQUERDA na primeira coluna.
      MenuGeo g = geoEm(0.0f, 1.0f);
      alvosDasLinhas(&g, 0.0f, MK(28.0f));
    }
    return;
  }

  // O VEU usa a rampa CRUA: a medida da referencia e uma reta (ver
  // NV_MENU_ABRIR_MS). A FORMA anda na mola da ilha (`expande`).
  float entrada = anim_suave(desliza);
  float e = expande;
  // Luz ESCURA nascendo 600 px fora da tela, na altura do meio: e quase uma
  // rampa horizontal (o centro esta longe), zerada por volta de x = 1100. Um
  // quad do tamanho da area que ela alcanca, nao da tela inteira.
  gfx_luz_canto((GfxRect){ 0, 0, NV_MENU_VEU_ALC - 600.0f, NV_TELA_H }, 0.0f,
                -600.0f, NV_TELA_H * 0.5f, NV_MENU_VEU_ALC, 0, 0, 0, NV_MENU_VEU * desliza);
  // Com a rail fixa o painel ja esta na tela e so cresce; recolhida, na
  // Moderna ele nasce (e some) pela opacidade no mesmo lugar, na Padrao
  // desliza de fora da tela pela esquerda.
  { float a = fixa ? 1.0f : (padrao() ? 1.0f : entrada);
    float ent = (fixa || !padrao()) ? 1.0f : entrada;
    MenuGeo g = geoEm(e, ent);
    if (aberto) {
      ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, ponteiroFora, 0, 0);
      ponteiro_alvo(g.x, g.y, g.w, g.h, NULL, NULL, 0, 0);
      alvosDasLinhas(&g, g.x, g.w);
    }
    desenhaBarra(e, a, 1, ent); }
}

// ===========================================================================
// BARRA DA APPLE TV (so no layout Dinamica da home; os outros layouts usam a
// rail de cima, sem mudanca nenhuma).
//
// Referencia: fotos do app Apple TV (tvOS 26) na TV do dono, 01/10/2026.
//   FECHADA: nao ha barra lateral. No topo esquerdo, por cima do conteudo, so
//   uma pilula de vidro "‹ (icone) Inicio" com a secao atual.
//   ABERTA: a pilula CRESCE ate virar um painel flutuante arredondado, com
//   margem da borda e altura so ate o ultimo item. Cabecalho com o avatar, o
//   nome e o relogio; itens com o icone num circulo; o item ATUAL tem pilula
//   cinza translucida e o item EM FOCO pilula clara com texto escuro (aqui: a
//   cor de realce, com a tinta por contraste dela — branca no padrao).
//   O conteudo atras escurece so do lado esquerdo, sem desfoque.
//
// Custo: fechada, 3 quads SDF e 2 glifos; aberta, 1 quad de sombra radial
// (meia tela, nenhum veu de tela cheia), 1 painel e ~2 quads por item.
// ===========================================================================
#include <time.h>
#include <ctype.h>

// MEDIDAS DO ORIGINAL (print do app oficial no layout Apple TV, medido pelo
// coordenador em 2000 px e convertido x0,96 para 1920; dono, 01/10: "muito
// pesada", "a letra ta grande demais"; reaberto 14/10 contra a foto
// fotos1014/appletv-sidebar.jpg — margem, largura, chip e foco voltam ao medido):
//   painel x 38, topo 38, ~355 de largura, raio ~40, vidro escuro translucido
//   com aro fino; avatar 44, nome 26 Medium, relogio ~24 Regular; icone de
//   linha num CIRCULO translucido (46), rotulo 25 Regular, passo 79, foco =
//   pilula BRANCA cheia de 74, um pouco MAIOR (cresce 3 px por lado); item
//   atual sem foco = pilula clara translucida; "Streaming" 22 cinza medio;
//   logo da pasta em circulo de 48.
#define TV_PAINEL_X     38.0f
#define TV_PAINEL_Y     38.0f
#define TV_PAINEL_W    355.0f
#define TV_RAIO         40.0f
#define TV_CAB_H       120.0f    // cabecalho: avatar, nome, relogio
#define TV_LINHA_H      79.0f
#define TV_PILULA_H     74.0f
#define TV_PAD_X        18.0f    // pilula da linha por dentro do painel
#define TV_PAD_BASE     14.0f
#define TV_ICONE        28.0f
#define TV_COL_CX       32.0f    // centro da coluna de icones, a partir da pilula
#define TV_ROT_X        66.0f    // x do rotulo, a partir da pilula
#define TV_LOGO         48.0f    // circulo da pasta de Streaming
#define TV_AVATAR       44.0f
#define TV_ROTULO_H     78.0f    // rotulo da secao "Streaming" (vaio maior
                                // acima: separacao clara do item de cima)
#define TV_SECAO_TRK     1.5f    // tracking do cabecalho (caixa alta)
// O MIOLO DO PAINEL tem um piso: o "Opacidade do vidro" (78 %) deixava os
// titulos das fileiras da Home lerem ATRAVES do vidro na TCL (captura
// fotos1014/tcl-sidebar-now.png: "Continuar assistindo" por baixo dos
// rotulos). Sem frost o piso e o que garante legibilidade.
#define TV_MIOLO_MIN    0.88f
// O CHIP: na foto da referencia (appletv-sidebar.jpg) cada icone de linha mora
// num circulo translucido, quase apagado quando a pilula branca do foco assume
// e a tinta do icone/rotulo escurece.
#define TV_CHIP         46.0f
#define TV_CHIP_REPOUSO  0.16f    // circulo claro translucido em repouso
#define TV_CHIP_FOCO     0.07f    // quase apagado na pilula do foco
#define TV_FOCO_CRESC    3.0f     // a pilula em foco cresce 3 px por lado
// Pilula fechada: mais baixa e com a letra do item (25), nao a de titulo.
#define TV_PIL_CIRC     46.0f
#define TV_ALTURA_MAX  (NV_TELA_H - 2.0f * TV_PAINEL_Y)
#define TV_MOLA_ROLAR   14.0f
// Molas (anim_mola2, rad/s): abrir um pouco mais lento que fechar, como a
// barra do aparelho; com Animacoes reduzidas vai direto ao alvo.
#define TV_MOLA_ABRE    13.0f
#define TV_MOLA_FECHA   17.0f
#define TV_MOLA_PILULA  10.0f
// STREAMING HINT AND OPENING (dono, 19/10): collapsed, a quiet hint row ends
// the list under Settings; opening, the panel grows on an exponential ease-out
// and the label and services rise in one by one. Only alpha, a y offset and
// the drawn panel height move: tvLayout is final from the first frame.
#define TV_DICA_H       76.0f    // hint row: up to two lines of TXT_DET_META2
#define TV_ST_DUR       0.42f    // each row, s
#define TV_ST_PASSO     0.05f    // stagger between rows, s
#define TV_ST_DY        22.0f    // rows rise from 22 px below
#define TV_ST_ALTURA    10.0f    // panel height: e^(-10 t) approach
static float tvStT = 1e3f, tvAltura;   // s since Streaming opened/closed; drawn panel height
static int tvStAberta;
static float tvDicaY = -1.0f;          // hint row top (tvLayout), -1 = none
static float tvExpo(float t) { t = limita01(t); return t >= 1.0f ? 1.0f : 1.0f - powf(2.0f, -10.0f * t); }

static float tvAbre = 0.0f, tvAbreV = 0.0f;
// Nada da barra na tela e nenhuma mola andando (as duas versoes da barra).
static int assentado(void) {
  if (aberto) return 0;
  if (tvAtivo()) return tvAbre < 0.002f && tvAbreV == 0.0f;
  return desliza < 0.002f && expande <= 0.004f && fabsf(expandeV) < 0.05f;
}
static float tvRolar = 0.0f, tvRolarV = 0.0f;
#ifdef NV_TOUCH_UI
static float tvLayout(float *ys, float *yRotulo);
static int tvToqueLivre;
static void tvToqueLimpar(void) { tvToqueLivre = 0; }
static GfxRect tvToqueRegiao;
static float tvToqueEscala = 1.0f, tvToqueMaximo;
static int tvToqueRolar(const PonteiroRolagem *e) {
  if (!layout_modo_mobile()) { tvToqueLimpar(); return 0; }
  if (e->fase == PONT_ROL_INICIO) {
    if (!e->eixoY || !aberto || e->x < tvToqueRegiao.x || e->x >= tvToqueRegiao.x + tvToqueRegiao.w || e->y < tvToqueRegiao.y || e->y >= tvToqueRegiao.y + tvToqueRegiao.h) return 0;
    tvToqueLivre = 1; tvRolarV = 0.0f; buscaOk = buscaLongo = 0; return 1;
  }
  if (e->fase == PONT_ROL_MOVER || e->fase == PONT_ROL_INERCIA) {
    float antes = tvRolar, proxima = tvRolar - e->delta / tvToqueEscala;
    int expandir = proxima > tvToqueMaximo && linha < MENU_ST0 && tvPastasTotal(NULL);
    if (expandir) {
      float ys[NV_MENU_FOCOS_TV];
      linha = MENU_ST0;  // Swiping past Settings opens Streaming, like Down.
      tvToqueMaximo = fmaxf(0.0f, tvLayout(ys, NULL) - TV_ALTURA_MAX);
    }
    tvRolar = anim_clamp(proxima, 0.0f, tvToqueMaximo);
    return expandir || fabsf(tvRolar - antes) > 0.001f;
  }
  return 1;
}
#endif
static float tvPilAlfa = 1.0f, tvPilAlvo = 1.0f;

static int tvAtivo(void) { return ajustes_home_layout() == HOME_LAYOUT_DINAMICA; }

// Ordem do original: Inicio, Busca, Explorar... (o resto segue a ordem do app).
static const int TV_ORDEM[MENU_N] = {
  MENU_INICIO, MENU_BUSCAR, MENU_EXPLORAR, MENU_GUIA, MENU_AGENDA,
  MENU_BIBLIOTECA, MENU_PERFIL, MENU_AJUSTES
};
static const char *tvRotulo(int d) { return menu_rotulo(d); }
// Focos na ordem de navegacao: cabecalho (trocar de usuario) e os visiveis.
// PASTAS DE STREAMING (home_streaming_barra): a fileira "Streaming" que o
// layout Dinamica tira da home. Indices de col_folder, na ordem da fileira.
static int tvPastasTotal(const int **v) {
  const int *t;
  int n = home_streaming_barra(&t);
  if (v) *v = t;
  return n > NV_MENU_ST_MAX ? NV_MENU_ST_MAX : (n < 0 ? 0 : n);
}
// Streaming stays collapsed until focus or a mobile swipe passes Settings.
static int tvPastas(const int **v) {
  int n = tvPastasTotal(v);
  return linha >= MENU_ST0 ? n : 0;
}
static int tvPastaDoFoco(int foco) {
  const int *v;
  int n = tvPastasTotal(&v), k = foco - MENU_ST0;
  return (k >= 0 && k < n) ? v[k] : -1;
}
static int tvOrdem(int *lista) {
  const int *v;
  int n = 0, i, np = tvPastas(&v);
  lista[n++] = MENU_RODAPE;
  for (i = 0; i < MENU_N; i++) if (mostra(TV_ORDEM[i])) lista[n++] = TV_ORDEM[i];
  for (i = 0; i < np; i++) lista[n++] = MENU_ST0 + i;
  return n;
}
// O conteudo do painel em coordenadas PROPRIAS (0 = topo do painel, antes da
// rolagem): `ys[foco]` e o topo de cada linha (-1 = nao esta na barra).
// Devolve a altura total; `yRotulo` recebe o topo do rotulo "Streaming".
static float tvLayout(float *ys, float *yRotulo) {
  const int *v;
  int i, np = tvPastas(&v);
  float y = TV_CAB_H;
  for (i = 0; i < NV_MENU_FOCOS_TV; i++) ys[i] = -1.0f;
  ys[MENU_RODAPE] = 0.0f;
  for (i = 0; i < MENU_N; i++)
    if (mostra(TV_ORDEM[i])) { ys[TV_ORDEM[i]] = y; y += TV_LINHA_H; }
  if (yRotulo) *yRotulo = -1.0f;
  if (np) {
    if (yRotulo) *yRotulo = y;
    y += TV_ROTULO_H;
    for (i = 0; i < np; i++) { ys[MENU_ST0 + i] = y; y += TV_LINHA_H; }
  }
  tvDicaY = -1.0f;
  if (!np && tvPastasTotal(NULL)) { tvDicaY = y; y += TV_DICA_H; }
  return y + TV_PAD_BASE;
}
// Altura na tela: ate o ultimo item, no maximo a tela menos as margens (dai
// para baixo a barra ROLA, com o foco sempre visivel).
static GfxRect tvPainel(void) {
  float ys[NV_MENU_FOCOS_TV], h = tvLayout(ys, NULL);
  GfxRect r = { TV_PAINEL_X, TV_PAINEL_Y, TV_PAINEL_W, h < TV_ALTURA_MAX ? h : TV_ALTURA_MAX };
  return r;
}

// Closed pill anchors stay fixed while its label follows text scale (#205).
#define TV_PIL_X (NV_MENU_PILULA_X / gfx_escala_txt())
#define TV_PIL_SETA (NV_MENU_PILULA_SETA / gfx_escala_txt())
// A PILULA FECHADA: "‹" + circulo + rotulo da secao atual.
static float tvPilulaLargura(void) {
  return 7.0f + TV_PIL_CIRC + 14.0f + (float)txt_largura(TXT_BODY, tvRotulo(destino)) + 24.0f;
}
static GfxRect tvPilula(void) {
  GfxRect r = { TV_PIL_X + TV_PIL_SETA, NV_MENU_PILULA_Y / gfx_escala_txt(),
                tvPilulaLargura(), NV_MENU_PILULA_H / gfx_escala_txt() };
  return r;
}

int menu_pilula_rect(float *x, float *y, float *w, float *h) {
  GfxRect r;
  if (!tvAtivo()) { if (x) *x = 0; if (y) *y = 0; if (w) *w = 0; if (h) *h = 0; return 0; }
  r = tvPilula();
  // O retangulo devolvido INCLUI a seta, que fica a esquerda da pilula. Em
  // pixels da tela REAL: a pilula e camada ampliada (escala.h), e quem pergunta
  // (Busca, Biblioteca, a ilha) converte para a tela dele.
  { float e = NV_MENU_ESCALA;
    if (x) *x = TV_PIL_X * e;
    if (y) *y = r.y * e;
    if (w) *w = (r.x + r.w - TV_PIL_X) * e;
    if (h) *h = r.h * e; }
  return 1;
}
int menu_pilula_titulo(void) { return tvAtivo(); }
float menu_pilula_alfa(void) {
  if (!tvAtivo()) return 0.0f;
  { float a = tvPilAlfa * (1.0f - tvAbre); return a < 0.0f ? 0.0f : a; }
}
// O cabecalho da barra da Apple TV tem relogio proprio: aberta, a ilha do
// canto duplicava a hora (11:29 + 11:29 na captura da TCL).
int menu_relogio_cabe(void) { return !(aberto && tvAtivo()); }
void menu_pilula_mostrar(float alvo) {
  // Negativo = some JA, sem mola: ao trocar para uma tela com titulo no canto
  // a pilula nao pode ficar 300 ms por cima dele.
  if (alvo < 0.0f) { tvPilAlvo = tvPilAlfa = 0.0f; return; }
  tvPilAlvo = alvo > 1.0f ? 1.0f : alvo;
}

static void tvAtualizar(float dt) {
#ifdef NV_TOUCH_UI
  if (!layout_modo_mobile()) tvToqueLimpar();
#endif
  int i;
  float alvo = aberto ? 1.0f : 0.0f;
  desliza = 0.0f; expande = 0.0f; expandeV = 0.0f;
  tvPilAlfa = anim_mola(tvPilAlfa, tvPilAlvo, dt, TV_MOLA_PILULA);
  if (!aberto && tvAbre < 0.002f && tvAbreV == 0.0f) {
    tvAbre = 0.0f; tvRolar = 0.0f; tvRolarV = 0.0f;
    tvStT = 1e3f; tvAltura = 0.0f; tvStAberta = tvPastas(NULL) > 0; return;
  }
  { int st = tvPastas(NULL) > 0;
    int pousa = anim_politica_reduzida || ajustes_animacoes_reduzidas() || gfx_efeitos_minimos();
    float h = tvPainel().h;
    if (st != tvStAberta) { tvStAberta = st; tvStT = 0.0f; }
    tvStT = pousa ? 1e3f : fminf(tvStT + dt, 1e3f);
    tvAltura = pousa || tvAltura <= 0.0f ? h : h + (tvAltura - h) * expf(-TV_ST_ALTURA * dt);
    if (fabsf(tvAltura - h) < 0.5f) tvAltura = h; }
  tvAbre = anim_mola2(&tvAbreV, tvAbre, alvo, dt, aberto ? TV_MOLA_ABRE : TV_MOLA_FECHA);
  if (!aberto && tvAbre < 0.002f) { tvAbre = 0.0f; tvAbreV = 0.0f; }
  // ROLAGEM: a linha em foco fica inteira dentro do painel, com folga de meia
  // linha (a seguinte aparece cortada, que e o aviso de que ha mais).
  { float ys[NV_MENU_FOCOS_TV], total = tvLayout(ys, NULL), alvoR = tvRolar;
    float vis = total < TV_ALTURA_MAX ? total : TV_ALTURA_MAX;
    float y0 = (linha >= 0 && linha < NV_MENU_FOCOS_TV) ? ys[linha] : 0.0f;
    float h0 = linha == MENU_RODAPE ? TV_CAB_H : TV_LINHA_H, folga = TV_LINHA_H * 0.5f;
    if (y0 >= 0.0f) {
      if (y0 - folga < alvoR) alvoR = y0 - folga;
      if (y0 + h0 + folga > alvoR + vis) alvoR = y0 + h0 + folga - vis;
    }
    if (alvoR > total - vis) alvoR = total - vis;
    if (alvoR < 0.0f) alvoR = 0.0f;
    if (!aberto && tvAbre <= 0.002f) { tvRolar = 0.0f; tvRolarV = 0.0f; }
    else {
#ifdef NV_TOUCH_UI
      if (tvToqueLivre) tvRolar = anim_clamp(tvRolar, 0.0f, total - vis);
      else
#endif
      tvRolar = anim_mola2(&tvRolarV, tvRolar, alvoR, dt, TV_MOLA_ROLAR);
    } }
  for (i = 0; i < NV_MENU_FOCOS_TV; i++) {
    float a = (aberto && i == linha) ? 1.0f : 0.0f;
    animFoco[i] = anim_mola(animFoco[i], a, dt,
                            a > animFoco[i] ? NV_MOLA_FOCO : NV_MOLA_MENU_DESFOCO);
  }
}

// Iniciais como na referencia ("HR"): a primeira letra das duas primeiras
// palavras do nome, respeitando UTF-8. Nome de uma palavra so: uma letra.
static void tvIniciais(const char *nome, char *dst, size_t tam) {
  size_t n = 0;
  int palavras = 0;
  const char *p = nome && nome[0] ? nome : "?";
  while (*p && palavras < 2 && n + 5 < tam) {
    while (*p == ' ') p++;
    if (!*p) break;
    { size_t len = 1;
      unsigned char c = (unsigned char)*p;
      if (c >= 0xF0) len = 4; else if (c >= 0xE0) len = 3; else if (c >= 0xC0) len = 2;
      if (len == 1) dst[n++] = (char)toupper(c);
      else { size_t k; for (k = 0; k < len && p[k]; k++) dst[n++] = p[k]; } }
    palavras++;
    while (*p && *p != ' ') p++;
  }
  dst[n] = 0;
}

static void tvRelogio(char *buf, size_t tam) {
  time_t t = time(NULL);
  struct tm tmv;
#ifdef _WIN32
  localtime_s(&tmv, &t);
#else
  localtime_r(&t, &tmv);
#endif
  hora_tela(buf, tam, &tmv);
}

// A PILULA DO FOCO E UM POUCO MAIOR (referencia: o item em foco cresce sobre
// os vizinhos). O repique da mola passa de 1; a geometria aceita um pouco.
static GfxRect tvPillFoco(GfxRect p, float f) {
  if (f < 0.0f) f = 0.0f;
  if (f > 1.15f) f = 1.15f;
  return (GfxRect){ p.x - TV_FOCO_CRESC * f, p.y - TV_FOCO_CRESC * f,
                    p.w + 2.0f * TV_FOCO_CRESC * f, p.h + 2.0f * TV_FOCO_CRESC * f };
}

// O CHIP do icone da linha: circulo translucido em repouso, quase apagado (e
// escuro) quando a pilula branca do foco assume.
static void tvChip(float cx, float cy, float foco, float alfa) {
  float c = 1.0f - limita01(foco);   // branco no repouso, escuro no foco
  float a = anim_mistura(TV_CHIP_REPOUSO, TV_CHIP_FOCO, limita01(foco));
  gfx_cor((GfxRect){ cx - TV_CHIP * 0.5f, cy - TV_CHIP * 0.5f, TV_CHIP, TV_CHIP },
          0.5f, c, c, c, a * alfa);
}

// Icone de linha, sem bolha atras: branco a 85% em repouso, a tinta escura
// sobre a pilula branca do foco.
static void tvIcone(int d, float cx, float cy, float foco, float alfa) {
  float lum = foco > 0.5f ? 0.08f : 1.0f;
  icone(d, cx, cy, TV_ICONE, lum, lum, lum, alfa * (foco > 0.5f ? 1.0f : 0.85f));
}

// Circulo da PASTA de Streaming: a capa dela recortada em circulo (cover).
// Sem capa ainda (rede), a cor da pasta com a inicial do nome.
static void tvCirculoPasta(const ColFolder *pf, float cx, float cy, float alfa) {
  GfxRect c = { cx - TV_LOGO * 0.5f, cy - TV_LOGO * 0.5f, TV_LOGO, TV_LOGO };
  const char *capa = pf ? col_capa(pf) : NULL;
  // Pedida pela largura do circulo (TV_LOGO=48, cap 128 pelo piso), nao pelo
  // 640 unico — ver tests/artemenor.c.
  GLuint tex = (capa && capa[0]) ? tex_obter_larg(capa, TV_LOGO) : 0;
  if (tex) {
    float asp = tex_aspecto(capa);
    gfx_tex_aspect_atual = asp > 0.0f ? asp : 1.0f;
    gfx_card_forcar_cover_atual = 1.0f;
    gfx_rect(c, tex, GFX_CARD, 0, 0, 0, 0.5f, 0, 0, 0, alfa);
    gfx_card_forcar_cover_atual = 0.0f;
  } else {
    float r = 0.3f, g = 0.3f, b = 0.34f;
    char ini[8];
    if (pf) col_cor(pf, &r, &g, &b);
    gfx_cor(c, 0.5f, r, g, b, alfa);
    inicialDe(pf ? pf->title : NULL, ini, sizeof ini);
    { TxtLinha l = txt_linha(TXT_CAPTION, ini, 255, 255, 255, 255);
      txt_desenhar_alpha(l, c.x + (c.w - l.w) * 0.5f, c.y + (c.h - l.h) * 0.5f, alfa); }
  }
}

static void tvAvatar(GfxRect av, float alfa) { confOrigem = av; avatarDe(perfis_item_ativo(), av, alfa); }
static void avatarDe(const ContaPerfil *p, GfxRect av, float alfa) {
  // Como o avatar do menu: pela largura com que desenha (tex_obter_larg).
  GLuint tex = (p && p->avatarUrl[0]) ? tex_obter_larg(p->avatarUrl, av.w) : 0;
  if (tex) {
    gfx_tex_aspect_atual = tex_aspecto(p->avatarUrl);
    gfx_rect(av, tex, GFX_AVATAR, 0, 0, 0, 0.5f, 0, 0, 0, alfa);
    gfx_tex_aspect_atual = 0.0f;
  } else {
    float cr, cg, cb;
    char ini[16];
    corAvatar(p ? p->corHex : NULL, &cr, &cg, &cb);
    gfx_cor(av, 0.5f, cr, cg, cb, alfa);
    tvIniciais(p ? p->nome : NULL, ini, sizeof ini);
    { TxtLinha l = txt_linha(TXT_CAPTION2, ini, 255, 255, 255, 255);
      txt_desenhar_alpha(l, av.x + (av.w - l.w) * 0.5f, av.y + (av.h - l.h) * 0.5f, alfa); }
  }
}

// Escurece SO o lado esquerdo: faixas verticais de cor chapada com o alfa
// caindo em degraus pequenos ate sumir em x ~ 900. Cada pixel e pintado UMA
// vez e pelo shader mais barato (GFX_COR). MEDIDO na C9 (01/10): com uma
// sombra radial (GFX_LUZ, 1000x1080) + aro no painel a barra aberta ficava em
// 47-49 fps contra 60 fechada.
static void tvSombra(float a) {
  int i;
  float x = 0.0f;
  if (a <= 0.01f) return;
  // Veu SUAVE atras do painel (o original nao escurece a tela): 0,22 ate o
  // fim do painel e caindo a zero em ~300 px.
  // Degraus de 20 px e ~0,014 de alfa: com 50 px os degraus apareciam como
  // faixas verticais sobre ceu claro (captura no Mac).
  float edge = TV_PAINEL_X + TV_PAINEL_W + 12.0f;
  gfx_cor((GfxRect){ 0, 0, edge, NV_TELA_H }, 0.0f, 0, 0, 0, 0.22f * a);
  x = edge;
  for (i = 1; i <= 15; i++, x += 20.0f)
    gfx_cor((GfxRect){ x, 0, 20, NV_TELA_H }, 0.0f, 0, 0, 0, 0.22f * a * (1.0f - i / 16.0f));
}

static void tvPonteiroPilula(int a, int b) {
  (void)a; (void)b;
#ifdef NV_TOUCH_UI
  if (layout_modo_mobile()) ponteiro_borda_ativar();
  else menu_abrir();
#else
  menu_abrir();
#endif
}

// The hint row: chevron in the icon column, up to two lines of secondary text.
static void tvDica(GfxRect Q, float y, float a) {
  float x = Q.x + TV_PAD_X + TV_ROT_X, larg = Q.w - TV_PAD_X * 2.0f - TV_ROT_X - 16.0f;
  float cy = y + TV_DICA_H * 0.5f, ic = TV_ICONE * 0.8f;
  float h = txt_bloco_corta(TXT_DET_META2, "Role para baixo para os streamings", 200, 202, 208, 0, 0, larg, 28.0f, 0.0f, 2);
  if (a <= 0.01f) return;
  gfx_icone((GfxRect){ Q.x + TV_PAD_X + TV_COL_CX - ic * 0.5f, cy - ic * 0.5f, ic, ic }, "aj_chevrons-down",
            .78f, .79f, .82f, a * 0.85f);
  txt_bloco_corta(TXT_DET_META2, "Role para baixo para os streamings", 200, 202, 208, x, cy - h * 0.5f, larg, 28.0f, a, 2);
}

static void tvDesenhar(void) {
  float s = tvAbre < 0.0f ? 0.0f : (tvAbre > 1.0f ? 1.0f : tvAbre);
  GfxRect P = tvPilula(), Q = tvPainel(), R;
  float qh = tvAltura > 0.0f ? tvAltura : Q.h;
  float pa = tvPilAlfa;
  float A, raioPx;
  float ar, ag, ab;
  ajustes_acento(&ar, &ag, &ab);

  // Fechada e com a pilula escondida (pagina rolada): nada na tela. O clique
  // na area da pilula continua abrindo, como o ESQUERDA na primeira coluna.
  if (s <= 0.001f) {
    // Pilula visivel: clicar nela abre. Escondida, o alvo dela cobriria o que
    // a tela tem no canto (o campo da Busca); fica so a faixa da borda, que
    // abre ao passar, como a rail recolhida.
    if (ponteiro_ativo()) {
      if (pa > 0.5f)
        ponteiro_alvo(TV_PIL_X, P.y, P.x + P.w - TV_PIL_X, P.h,
                      NULL, tvPonteiroPilula, 0, 0);
      else
#ifdef NV_TOUCH_UI
        ponteiro_alvo(0, 0, 28.0f, NV_TELA_H,
                      layout_modo_mobile() ? NULL : tvPonteiroPilula,
                      layout_modo_mobile() ? tvPonteiroPilula : NULL, 0, 0);
#else
        ponteiro_alvo(0, 0, 28.0f, NV_TELA_H, tvPonteiroPilula, NULL, 0, 0);
#endif
    }
    if (pa <= 0.01f) return;
  }

  tvSombra(s);

  // O painel NASCE da pilula: o retangulo e o raio vao de um ao outro na mola.
  R.x = anim_mistura(P.x, Q.x, s);
  R.y = anim_mistura(P.y, Q.y, s);
  R.w = anim_mistura(P.w, Q.w, s);
  R.h = anim_mistura(P.h, qh, s);
  raioPx = anim_mistura(P.h * 0.5f, TV_RAIO, s);
  A = pa + (1.0f - pa) * (s * 3.0f > 1.0f ? 1.0f : s * 3.0f);

  if (aberto) {
    ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, ponteiroFora, 0, 0);
    ponteiro_alvo(Q.x, Q.y, Q.w, Q.h, NULL, NULL, 0, 0);
#ifdef NV_TOUCH_UI
    { float ys[NV_MENU_FOCOS_TV];
      tvToqueEscala = gfx_escala();
      tvToqueRegiao = (GfxRect){Q.x * tvToqueEscala, Q.y * tvToqueEscala, Q.w * tvToqueEscala, Q.h * tvToqueEscala};
      tvToqueMaximo = fmaxf(0.0f, tvLayout(ys, NULL) - Q.h);
      ponteiro_rolagem(tvToqueRolar);
    }
#endif
  }

  // Keep the polished Apple TV shape and focus. THE MATERIAL IS ALWAYS
  // GLASS (fotos1014/appletv-sidebar.jpg): this layout mimics the tvOS
  // sidebar, and the reference panel is translucent tinted glass regardless
  // of the global "Interface de vidro" switch; gfx_vidro_folha still honors
  // the Opacity/Frost/effect settings internally.
  // The shared material at TV_MIOLO_MIN (88 % at the default "Opacity"): at
  // 78 % the Home row titles read through the panel (TCL print). It follows
  // the slider like every other glass surface.
  gfx_vidro_camada = 1;   // frost over page glass too (detail pills, tabs, cards)
  gfx_vidro_material(R, raioPx / R.h, TV_MIOLO_MIN, A);
  gfx_vidro_camada = 0;
  gfx_vidro_matiz(R, raioPx / R.h, A);

  // Conteudo da pilula fechada: some no comeco da abertura.
  { float ap = A * (1.0f - s * 3.0f);
    if (ap > 0.01f) {
      // A seta "‹" fica solta sobre a arte: uma sombra escura de 1 px a
      // mantem legivel quando o fundo e claro (ceu, neve).
      TxtLinha seta = txt_linha(TXT_HEADLINE, "\xE2\x80\xB9", 245, 245, 248, 255);
      TxtLinha sombra = txt_linha(TXT_HEADLINE, "\xE2\x80\xB9", 0, 0, 0, 255);
      float cy = P.y + P.h * 0.5f;
      float sx = TV_PIL_X + (TV_PIL_SETA - seta.w) * 0.5f - 3.0f;
      float sy = cy - seta.h * 0.5f - 2.0f;
      txt_desenhar_alpha(sombra, sx + 1.0f, sy + 2.0f, ap * 0.35f);
      txt_desenhar_alpha(seta, sx, sy, ap * 0.90f);
      { GfxRect c = { P.x + 7.0f, cy - TV_PIL_CIRC * 0.5f, TV_PIL_CIRC, TV_PIL_CIRC };
        gfx_cor(c, 0.5f, 1.0f, 1.0f, 1.0f, 0.22f * ap);
        icone(destino, c.x + TV_PIL_CIRC * 0.5f, cy, 24.0f, 0.97f, 0.97f, 0.98f, ap); }
      { TxtLinha l = txt_linha(TXT_BODY, tvRotulo(destino), 245, 245, 248, 255);
        txt_desenhar_alpha(l, P.x + 7.0f + TV_PIL_CIRC + 14.0f, cy - l.h * 0.5f, ap); }
    } }

  // Conteudo do painel aberto, preso ao retangulo que cresce e deslocado pela
  // rolagem (tvRolar). Linha fora do painel nao desenha nem vira alvo.
  { float ac = (s - 0.22f) / 0.70f;
    float ys[NV_MENU_FOCOS_TV], yRot, f, topo;
    const int *pastas;
    int i, np = tvPastas(&pastas);
    // Foco: pilula BRANCA cheia e um pouco maior, texto e icone escuros
    // (como o original; a foto mostra branco-azulado, nao cinza).
    const float FR = 0.97f, FG = 0.97f, FB = 1.00f;
    const int TINTA_FOCO = 22;
    if (ac <= 0.01f) return;
    if (ac > 1.0f) ac = 1.0f;
    tvLayout(ys, &yRot);
    topo = Q.y - tvRolar;
    gfx_recorte(R.x, R.y, R.w, R.h);

    // Cabecalho: avatar 44, nome 26 Medium, relogio 23 Regular cinza claro.
    // Focavel: e o "trocar de usuario".
    { float cyCab = topo + 50.0f;
      int emFoco, c, cRel;
      const ContaPerfil *p = perfis_item_ativo();
      char hora[12];
      GfxRect av = { Q.x + TV_PAD_X + TV_COL_CX - TV_AVATAR * 0.5f, cyCab - TV_AVATAR * 0.5f,
                     TV_AVATAR, TV_AVATAR };
      TxtLinha rel, nome;
      f = animFoco[MENU_RODAPE];
      if (f > 0.01f) {
        GfxRect pill = { Q.x + TV_PAD_X, cyCab - TV_PILULA_H * 0.5f, Q.w - TV_PAD_X * 2.0f, TV_PILULA_H };
        gfx_cor(tvPillFoco(pill, f), 0.5f, FR, FG, FB, f * ac);
      }
      emFoco = f > 0.5f;
      c = emFoco ? TINTA_FOCO : 240;
      cRel = emFoco ? 70 : 200;
      tvAvatar(av, ac);
      tvRelogio(hora, sizeof hora);
      rel = txt_linha(TXT_DET_META2, hora, cRel, cRel, cRel, 255);
      nome = txt_linha_corta(TXT_PG_RELOGIO, p ? p->nome : "Sua conta", c, c, c, 255,
                             Q.x + Q.w - 24.0f - rel.w - 16.0f - (Q.x + TV_PAD_X + TV_ROT_X));
      txt_desenhar_alpha(nome, Q.x + TV_PAD_X + TV_ROT_X, cyCab - nome.h * 0.5f, ac);
      txt_desenhar_alpha(rel, Q.x + Q.w - 24.0f - rel.w, cyCab - rel.h * 0.5f, ac);
      if (aberto && ponteiro_ativo() && cyCab - TV_PILULA_H * 0.5f >= Q.y - 1.0f)
        ponteiro_alvo(Q.x, cyCab - TV_PILULA_H * 0.5f, Q.w, TV_PILULA_H, ponteiroLinha, NULL, MENU_RODAPE, 0); }

    // Rotulo da secao de Streaming, mais marcante (dono, 14/10): um corpo
    // acima do rotulo, Bold, em CAIXA ALTA com tracking — o padrao das secoes
    // do tvOS — e mais espaco acima (TV_ROTULO_H) para separar de Ajustes.
    if (np && yRot >= 0.0f) {
      float e = tvStAberta ? tvExpo((tvStT - TV_ST_PASSO) / TV_ST_DUR) : 1.0f;
      TxtLinha l = txt_linha(TXT_TV_SECAO, "STREAMING", 235, 237, 243, 255);
      // The hint hands over to the label: it fades where the label rises.
      if (tvStT < TV_ST_DUR) tvDica(Q, topo + yRot, ac * (1.0f - tvExpo(tvStT / 0.10f)));
      txt_tracking(TXT_TV_SECAO, "STREAMING", 235, 237, 243,
                   Q.x + TV_PAD_X + TV_COL_CX - TV_ICONE * 0.5f,
                   topo + yRot + TV_ROTULO_H - l.h - 6.0f + TV_ST_DY * (1.0f - e), ac * e, TV_SECAO_TRK);
    }
    if (tvDicaY >= 0.0f) {
      float e = tvExpo(tvStT / TV_ST_DUR);
      tvDica(Q, topo + tvDicaY + TV_ST_DY * 0.5f * (1.0f - e), ac * e);
    }

    for (i = 0; i < MENU_N + np; i++) {
      int d = i < MENU_N ? TV_ORDEM[i] : MENU_ST0 + (i - MENU_N);
      int atual = (d == destino);
      float y, cy, ac0 = ac;
      GfxRect pill;
      if (ys[d] < 0.0f) continue;
      y = topo + ys[d];
      if (y + TV_LINHA_H < Q.y || y > Q.y + Q.h) continue;
      cy = y + TV_LINHA_H * 0.5f;
      if (d >= MENU_ST0 && tvStAberta) {   // staggered rise, label first
        float e = tvExpo((tvStT - (d - MENU_ST0 + 2) * TV_ST_PASSO) / TV_ST_DUR);
        cy += TV_ST_DY * (1.0f - e); ac = ac0 * e;
      }
      pill = (GfxRect){ Q.x + TV_PAD_X, cy - TV_PILULA_H * 0.5f, Q.w - TV_PAD_X * 2.0f, TV_PILULA_H };
      f = animFoco[d];
      // ATUAL sem foco: pilula clara translucida, sutil (a "barra" cinza da
      // foto), nada de pilula pesada.
      if (atual && f < 0.99f) gfx_cor(pill, 0.5f, 1.0f, 1.0f, 1.0f, 0.12f * (1.0f - f) * ac);
      if (f > 0.01f) gfx_cor(tvPillFoco(pill, f), 0.5f, FR, FG, FB, f * ac);
      { int emFoco = f > 0.5f;
        int c = emFoco ? TINTA_FOCO : 235;
        const char *rot;
        float ccx = pill.x + TV_COL_CX;
        if (d < MENU_ST0) {
          tvChip(ccx, cy, f, ac);
          tvIcone(d, ccx, cy, f, ac);
          rot = tvRotulo(d);
        } else {
          const ColFolder *pf = col_folder(pastas[d - MENU_ST0]);
          tvCirculoPasta(pf, ccx, cy, ac);
          rot = pf ? pf->title : "";
        }
        { TxtLinha l = txt_linha_corta(TXT_TV_ROTULO, rot, c, c, c, 255,
                                       pill.w - TV_ROT_X - 16.0f);
          txt_desenhar_alpha(l, pill.x + TV_ROT_X, cy - l.h * 0.5f, ac); } }
      ac = ac0;
      if (aberto && ponteiro_ativo() && y >= Q.y - 1.0f && y + TV_LINHA_H <= Q.y + Q.h + 1.0f)
        ponteiro_alvo(Q.x, y, Q.w, TV_LINHA_H, ponteiroLinha, NULL, d, 0);
    }
    gfx_sem_recorte();
  }
}


// ===========================================================================
// BARRA NO TOPO (#461, ajustes_menu_topo; layouts Moderna e Padrao): a tira
// de abas do PlxNative (rust-modules/ui/src/widgets.rs, draw_tab_row,
// TabStrip, Capsule; GPL-3.0-or-later, (c) 2026 Gleb Linnik e contribuidores,
// commit 9d2777fe; ver docs/CREDITS.md). O PERFIL e um circulo avulso no canto
// esquerdo, a TRILHA de vidro fica no centro abracando as pilulas (rotulo em
// texto puro; a Busca e uma pilula quadrada so com o icone, na ponta direita)
// e a ilha do relogio, no canto direito, divide com os dois a mesma linha de
// centro. Fechada ela so aparece na HOME com o foco no destaque
// (home_topo_fracao, via menu_pilula_mostrar): nas outras telas o canto e do
// titulo delas e a barra abre por cima. Sem rail fixa o conteudo usa a largura toda.
// ===========================================================================
// Medidas do menu superior. O tamanho escala cápsulas, ícones, texto, respiros
// e avatar juntos; o centro vertical e a ilha do relógio permanecem fixos.
static float topoEscalaTamanho(void) {
  float base;
  switch (ajustes_menu_topo_tamanho()) {
    case 0: base = 0.90f; break;
    case 2: base = 1.30f; break;
    default: base = 1.15f; break;
  }
  return base * topoFocoEscala;
}
static float topoEscalaTexto(void) {
  return topoEscalaTamanho() * (ajustes_menu_topo_tamanho() == 0 ? 0.80f : 1.0f);
}
// TK leva px da tela REAL para a tela da barra.
#define TK(v)          ((v) / NV_MENU_ESCALA)
#define TP(v)          TK((v) * 0.9f)
#define TS(v)          (TK(v) * topoEscalaTamanho())
// A trilha e o avatar acompanham a cápsula para manter o mesmo recuo.
#define TOPO_X         (TK(NV_CHROME_EDGE) * topoFocoEscala)
#ifdef NV_ANDROID
// D12 (T024): a barra segue o CSS dos prototipos (topo 46, pilula 52, raio 26,
// padding 22, gap 6, avatar 52 em 46). TB: medida do prototipo em px REAIS no
// tamanho Medio (escala 1,15); Pequeno/Grande continuam proporcionais a ele.
#define TB(v)          (TS(v) / 1.15f)
#define TOPO_CY        TK(NV_BARRA_TOP + NV_BARRA_H * 0.5f)
#define TOPO_PILULA_H  TB(NV_BARRA_H - 2.0f * NV_BARRA_INSET)
#define TOPO_PAD       TB(22.0f)
#define TOPO_VAO       TB(6.0f)
#define TOPO_TRILHA    TB(NV_BARRA_INSET)
#else
#define TOPO_CY        TK(NV_CHROME_TOP + NV_CHROME_H * 0.5f)
#define TOPO_PILULA_H  TS(NV_CHROME_H - 2.0f * NV_CHROME_INSET)
#define TOPO_PAD       TS(22.0f)
#define TOPO_VAO       TS(2.0f)
#define TOPO_TRILHA    TS(NV_CHROME_INSET)
#endif
#define TOPO_ICONE     TS(26.0f)
#define TOPO_ICON_VAO  TS(8.0f)
#define TOPO_H         (TOPO_PILULA_H + 2.0f * TOPO_TRILHA)
#define TOPO_Y         (TOPO_CY - TOPO_H * 0.5f)
#define TOPO_VAO_MIN   TS(1.0f)
#define TOPO_PAD_MIN   TS(10.0f)
// O ESTILO DO ROTULO DAS ABAS. Era o enum TXT_BODY vezes a escala: TxtEstilo
// e um ENUM (TXT_BODY = 4), entao a conta escolhia OUTRO estilo — Pequeno
// (4 x 0,72 = 2) virava TXT_TITULO3 (48 px), Grande (4 x 1,3 = 5) virava o
// CALLOUT e o aperto (x 0,6...) caia em TITULO/HEADLINE. Era o "Icones e textos
// desconfigurado em todos os tamanhos" (TCL, 20/11). Agora: um estilo real por
// tamanho (Pequeno 23, Medio 25, Grande 28 px) e, apertando, o degrau abaixo.
static TxtEstilo topoEstiloTxt(float aperto) {
  static const TxtEstilo EST[4] = { TXT_CALLOUT, TXT_BODY, TXT_CAPTION, TXT_CAPTION2 };
  static const float PX[4] = { NV_FT_CALLOUT, NV_FT_BODY, NV_FT_CAPTION, NV_FT_CAPTION2 };
  int tam = ajustes_menu_topo_tamanho(), k;
  float alvo = (tam == 0 ? NV_FT_CAPTION2 : tam == 2 ? NV_FT_CALLOUT : NV_FT_BODY) * (aperto > 0.0f ? aperto : 1.0f);
  for (k = 0; k < 3; k++) if (PX[k] <= alvo + 0.01f) return EST[k];
  return EST[3];
}
#define TOPO_TXT       topoEstiloTxt(1.0f)
#ifdef NV_ANDROID
// T007: a ilha da TV fica a 56 px REAIS da borda direita (redesign-v3, ilhaRender
// M = 56), sem a escala da interface; a reserva da barra acompanha (ilha.c, ilhaMargemD).
#define TOPO_RELOGIO   ((56.0f + ilha_relogio_largura() + 16.0f) / NV_MENU_ESCALA)
#else
#define TOPO_RELOGIO   ((NV_ILHA_MARGEM_D * gfx_escala_ui_base() + ilha_relogio_largura() + 16.0f) / NV_MENU_ESCALA)
#endif

// AS CAPSULAS VIAJAM entre as pilulas (Capsule::step deles): mola criticamente
// amortecida na borda esquerda E na largura (uma pilula larga vira estreita
// sem saltar) e outra no alfa, que e como ela entra e sai da fileira. A de
// SELECAO marca a pagina (destino), a de FOCO segue o controle. Rigidez 240
// (K_TAB_CAP = K_TAB_SCROLL) e 300 (K_APPEAR); a mola deles e w = sqrt(k).
// Abaixo de CAP_LAND_A ela nao esta na tela, entao POUSA na pilula nova em vez
// de atravessar a fileira. Animacoes reduzidas: sempre pousa.
#define TOPO_K_CAP     15.4919f     // sqrt(240)
#define TOPO_K_CAP_A   17.3205f     // sqrt(300)
#define TOPO_K_MISTOS  21.0f
#define TOPO_POUSA_A   0.02f
typedef struct { float x, vx, w, vw, a, va; int em; } TopoCapsula;
static TopoCapsula topoSel = { .em = -1 }, topoFoc = { .em = -1 };

// Itens da pilula, da esquerda para a direita, na ordem salva pelo perfil.
// O avatar do perfil nao entra: e o circulo avulso antes das abas.
static int topoLista(int *ordem) {
  int salvos[AJ_MENU_TOPO_ORDEM_N], n = 0, i;
  ajustes_menu_topo_ordem(salvos);
  for (i = 0; i < AJ_MENU_TOPO_ORDEM_N; i++)
    if (mostra(salvos[i])) ordem[n++] = salvos[i];
  return n;
}

static int topoIndice(const int *ordem, int n, int id) {
  int k;
  for (k = 0; k < n; k++) if (ordem[k] == id) return k;
  return -1;
}

// ESQUERDA/DIREITA: o circulo do perfil e o primeiro da fila, a pilula vem depois.
static void topoMover(int dir) {
  int ordem[NV_MENU_FOCOS + 1], n = 0, k, p = 0;
  ordem[n++] = MENU_RODAPE;
  n += topoLista(ordem + 1);
  for (k = 0; k < n; k++) if (ordem[k] == linha) p = k;
  p += dir;
  if (p >= 0 && p < n) linha = ordem[p];
}

static const char *topoRotulo(int i) {
  // "Perfil e Stats" nao cabe na pilula do topo em pt-BR; na barra vale so "Perfil".
  return i == MENU_PERFIL ? i18n("Perfil") : ROTULOS[i];
}

// A tira medida: larguras das pilulas (rotulo + 2 x respiro; a Busca quadrada),
// o vao entre elas e a largura da area das pilulas (sem a trilha), tudo em px
// da tela da barra. tab_metrics_from + tab_content_w deles, com o aperto no
// lugar da rolagem: a nossa tira nunca rola.
typedef struct { int n, ordem[NV_MENU_FOCOS], cortado, modo, semIcone; float ws[NV_MENU_FOCOS], vao, pad, rotMax, larg, txtEscala; } TopoTira;
_Static_assert(MENU_N == AJ_MENU_TOPO_ORDEM_N, "top menu order must cover every navigation destination");

// MENU DO TOPO DA PADRAO (World, 20/11): abas de TEXTO, sem ilha. Com
// "Icones e textos" todas as abas mostram icone + rotulo o tempo todo (largura
// fixa: nada cresce nem empurra ao andar), como as faixas de Netflix e
// Paramount+; "Somente icones" continua so icones. A Moderna segue com as
// pilulas e o rotulo so na focada.
static int topoPadrao(void) { return padrao(); }
static float topoMix(int id) { return topoMixAlfa[id]; }
// Onde a tira comeca: centrada na Moderna; na Padrao alinhada a esquerda,
// logo depois do avatar (o perfil abre a linha, como nas faixas de streaming).
static float topoX0(const TopoTira *t) {
#ifdef NV_ANDROID
  if (topoPadrao()) return floorf(TOPO_X + TOPO_H + TB(34.0f));   // D12: avatar 64+52, abas em 150
#else
  if (topoPadrao()) return floorf(TOPO_X + TOPO_H + TS(30.0f));
#endif
  return floorf((NV_TELA_W - t->larg) * 0.5f);
}
// A TIRA DA PADRAO COM "ICONES E TEXTOS" (TCL, 20/11: "desconfigurado em
// todos os tamanhos"). Antes ela reusava a conta da Moderna, feita para UMA
// aba aberta por vez: com as oito abertas o respiro zerava, a fonte encolhia e
// a tira (alinhada a esquerda) passava por baixo do relogio. Conta propria,
// larguras fixas, no espaco entre o avatar e a ilha do relogio:
//   1. icone + rotulo com respiro de 16;  2. respiro de 10;
//   3. so o rotulo (o icone sai, a Busca fica);  4. a fonte desce ate 70 %.
static float topoPadraoW(const TopoTira *t, int id, float txtEsc) {
  float tw = (float)txt_largura(topoEstiloTxt(txtEsc), topoRotulo(id));
  if (id == MENU_BUSCAR) return TOPO_PILULA_H;
  return 2.0f * t->pad + (t->semIcone ? 0.0f : TOPO_ICONE + TOPO_ICON_VAO) + tw;
}
static void topoMedirPadrao(TopoTira *t) {
  float disp = NV_TELA_W - TOPO_RELOGIO - TS(24.0f) - topoX0(t), soma = 0.0f, fixo = 0.0f, txt = 0.0f;
  int k, passo;
#ifdef NV_ANDROID
  t->vao = TB(6.0f);
  // D12: o respiro do prototipo (22) primeiro; se nao couber, o de antes (16, 10).
  for (passo = 0; passo < 4; passo++) {
    t->pad = passo == 0 ? TB(22.0f) : passo == 1 ? TS(16.0f) : TS(10.0f);
    t->semIcone = passo == 3;
#else
  t->vao = TS(6.0f);
  for (passo = 0; passo < 3; passo++) {
    t->pad = passo == 0 ? TS(16.0f) : TS(10.0f);
    t->semIcone = passo == 2;
#endif
    soma = t->n > 1 ? (t->n - 1) * t->vao : 0.0f;
    for (k = 0; k < t->n; k++) soma += topoPadraoW(t, t->ordem[k], 1.0f);
    if (soma <= disp) break;
  }
  if (soma > disp) {
    fixo = t->n > 1 ? (t->n - 1) * t->vao : 0.0f;
    for (k = 0; k < t->n; k++) {
      int id = t->ordem[k];
      if (id == MENU_BUSCAR) { fixo += TOPO_PILULA_H; continue; }
      fixo += 2.0f * t->pad;
      txt += (float)txt_largura(TOPO_TXT, topoRotulo(id));
    }
    t->txtEscala = fmaxf(0.70f, fminf(1.0f, (disp - fixo) / fmaxf(1.0f, txt)));
    t->cortado = (disp - fixo) / fmaxf(1.0f, txt) < 0.70f;
  }
  t->larg = t->n > 1 ? (t->n - 1) * t->vao : 0.0f;
  for (k = 0; k < t->n; k++) { t->ws[k] = topoPadraoW(t, t->ordem[k], t->txtEscala); t->larg += t->ws[k]; }
}
static void topoMedir(TopoTira *t) {
  int k;
  float disp, base, extraDisponivel, extraFixo = 0.0f, extraTexto = 0.0f, pesoTexto = 0.0f;
  t->n = topoLista(t->ordem);
  t->modo = ajustes_menu_topo_modo();
  t->txtEscala = 1.0f;
  t->rotMax = 1e6f;
  t->cortado = 0;
  t->vao = TOPO_VAO;
  t->semIcone = 0;
  t->pad = TOPO_PAD;
  if (topoPadrao() && t->modo == 1) { t->rotMax = 1e6f; topoMedirPadrao(t); return; }
  disp = NV_TELA_W - 2.0f * TOPO_RELOGIO - 2.0f * TOPO_TRILHA;
  base = t->n * TOPO_PILULA_H + (t->n > 1 ? (t->n - 1) * t->vao : 0.0f);

  if (t->modo == 1) {
    // Ícones Mistos: todas as abas repousam quadradas. Só a focada ganha
    // largura para ícone + texto; a largura das duas abas em transição entra
    // na conta para preservar os limites da trilha e da ilha do relógio.
    extraDisponivel = fmaxf(0.0f, disp - base);
    for (k = 0; k < t->n; k++) {
      int id = t->ordem[k];
      float m = topoMix(id);
      if (id == MENU_BUSCAR || m <= 0.001f) continue;
      extraFixo += m * fmaxf(0.0f, 2.0f * t->pad + TOPO_ICONE + TOPO_ICON_VAO - TOPO_PILULA_H);
      extraTexto += m * (float)txt_largura(TOPO_TXT, topoRotulo(id));
      pesoTexto += m;
    }
    if (extraFixo + extraTexto > extraDisponivel && pesoTexto > 0.0f) {
      // Em telas estreitas, reduz primeiro o respiro; depois a fonte e o rótulo,
      // nunca a área da cápsula ou o espaço reservado ao relógio.
      t->pad = TOPO_PAD_MIN;
      extraFixo = 0.0f; extraTexto = 0.0f; pesoTexto = 0.0f;
      for (k = 0; k < t->n; k++) {
        int id = t->ordem[k]; float m = topoMix(id);
        if (id == MENU_BUSCAR || m <= 0.001f) continue;
        extraFixo += m * fmaxf(0.0f, 2.0f * t->pad + TOPO_ICONE + TOPO_ICON_VAO - TOPO_PILULA_H);
        extraTexto += m * (float)txt_largura(TOPO_TXT, topoRotulo(id));
        pesoTexto += m;
      }
      if (extraFixo > extraDisponivel) {
        t->pad = 0.0f;
        extraFixo = 0.0f;
        for (k = 0; k < t->n; k++) {
          int id = t->ordem[k]; float m = topoMix(id);
          if (id != MENU_BUSCAR && m > 0.001f)
            extraFixo += m * fmaxf(0.0f, TOPO_ICONE + TOPO_ICON_VAO - TOPO_PILULA_H);
        }
      }
      if (extraFixo + extraTexto > extraDisponivel) {
        float livre = fmaxf(0.0f, extraDisponivel - extraFixo);
        // Preserva o rotulo inteiro: reduz a fonte quando necessario, mas
        // nunca aplica largura maxima que gere reticencias. A pilula acompanha
        // a largura real medida abaixo, mesmo se precisar ultrapassar a faixa
        // reservada inicialmente para o menu.
        t->txtEscala = fmaxf(0.55f, fminf(1.0f, livre / fmaxf(0.001f, extraTexto)));
      }
    }
  } else {
    t->pad = 0.0f;
  }

  t->larg = t->n > 1 ? (t->n - 1) * t->vao : 0.0f;
  for (k = 0; k < t->n; k++) {
    int id = t->ordem[k];
    if (id == MENU_BUSCAR || t->modo == 0) {
      t->ws[k] = TOPO_PILULA_H;
    } else {
      float m = t->modo == 1 ? limita01(topoMix(id)) : 0.0f;
      TxtLinha l = txt_linha_corta(topoEstiloTxt(t->txtEscala), topoRotulo(id),
                                   255, 255, 255, 255, t->rotMax);
      float cheia = fmaxf(TOPO_PILULA_H, 2.0f * t->pad + TOPO_ICONE + TOPO_ICON_VAO + l.w);
      t->ws[k] = TOPO_PILULA_H + m * (cheia - TOPO_PILULA_H);
    }
    t->larg += t->ws[k];
  }
}

// x da pilula k na tira (0 = inicio dela): tab_pill_x deles.
static float topoPilulaX(const TopoTira *t, int k) {
  float x = 0.0f;
  int i;
  for (i = 0; i < k && i < t->n; i++) x += t->ws[i] + t->vao;
  return x;
}

static void topoCapsulaPasso(TopoCapsula *c, const TopoTira *t, int k, int pousa, float dt) {
  if (k >= 0) {
    float x = topoPilulaX(t, k), w = t->ws[k];
    if (pousa || c->em < 0 || c->a < TOPO_POUSA_A) { c->x = x; c->w = w; c->vx = c->vw = 0.0f; }
    c->em = k;
    c->x = anim_mola2(&c->vx, c->x, x, dt, TOPO_K_CAP);
    c->w = anim_mola2(&c->vw, c->w, w, dt, TOPO_K_CAP);
    c->a = anim_mola2(&c->va, c->a, 1.0f, dt, TOPO_K_CAP_A);
  } else {
    // Nada a marcar: SEGURA a posicao e apaga, para sair e voltar a mesma
    // pilula ser um esmaecer e nao uma ida e volta.
    c->em = -1;
    c->a = anim_mola2(&c->va, c->a, 0.0f, dt, TOPO_K_CAP_A);
  }
}

// Quanto da pilula (x, w) a capsula cobre, 0..1 (cap_cover deles): a UNICA
// regra de onde sai a tinta do rotulo, entao ela nunca discorda do fundo que
// desliza por baixo.
static float topoCobre(float px, float pw, const TopoCapsula *c) {
  float lo, hi;
  if (pw <= 0.0f) return 0.0f;
  lo = fmaxf(px, c->x);
  hi = fminf(px + pw, c->x + c->w);
  return limita01((hi - lo) / pw);
}

static void topoAtualizar(float dt) {
  TopoTira t;
  int pousa = anim_politica_reduzida || ajustes_animacoes_reduzidas();
  int k;
  float alvoZoom = aberto && ajustes_menu_topo_foco_expandido() ? 1.045f : 1.0f;
  tvPilAlfa = anim_mola(tvPilAlfa, tvPilAlvo, dt, TV_MOLA_PILULA);
  if (pousa) { topoFocoEscala = alvoZoom; topoFocoEscalaV = 0.0f; }
  else topoFocoEscala = anim_mola2(&topoFocoEscalaV, topoFocoEscala, alvoZoom, dt, TOPO_K_CAP_A);
  for (k = 0; k < AJ_MENU_TOPO_ORDEM_N; k++) {
    float alvo = ajustes_menu_topo_modo() == 1 && aberto && linha == k && k != MENU_BUSCAR ? 1.0f : 0.0f;
    if (pousa) { topoMixAlfa[k] = alvo; topoMixVel[k] = 0.0f; }
    else topoMixAlfa[k] = anim_mola2(&topoMixVel[k], topoMixAlfa[k], alvo, dt, TOPO_K_MISTOS);
  }
  // FOCO DESCENTRADO NO "ICONES E TEXTOS" (TCL, 20/11): esta conta corria na
  // escala do app (Tamanho da interface), mas o desenho corre na escala FIXA
  // do menu (NV_MENU_ESCALA, menu_desenhar) -- e a fonte rasteriza diferente
  // em cada uma: os rotulos mediam 1-3 px a mais aqui do que no desenho. A
  // capsula (fundo do foco) mirava a pilula medida AQUI e o rotulo era
  // desenhado na pilula medida LA: a sobra acumulava item a item (ate 10 px
  // em Grande, crescendo para a direita). Mede na mesma escala do desenho.
  { float ant = gfx_escala();
    gfx_escala_sair(NV_MENU_ESCALA);
    topoMedir(&t);
    gfx_escala_sair(ant); }
  topoCapsulaPasso(&topoSel, &t, topoIndice(t.ordem, t.n, destino), pousa, dt);
  if (t.modo == 1 && !topoPadrao()) {
    int idx = aberto ? topoIndice(t.ordem, t.n, linha) : -1;
    if (idx >= 0) {
      // Fundo e conteúdo usam a mesma geometria animada na apresentação mista.
      topoFoc.em = idx;
      topoFoc.x = topoPilulaX(&t, idx);
      topoFoc.w = t.ws[idx];
      topoFoc.vx = topoFoc.vw = 0.0f;
      if (pousa) { topoFoc.a = 1.0f; topoFoc.va = 0.0f; }
      else topoFoc.a = anim_mola2(&topoFoc.va, topoFoc.a, 1.0f, dt, TOPO_K_MISTOS);
    } else {
      topoFoc.em = -1;
      if (pousa) { topoFoc.a = 0.0f; topoFoc.va = 0.0f; }
      else topoFoc.a = anim_mola2(&topoFoc.va, topoFoc.a, 0.0f, dt, TOPO_K_MISTOS);
    }
  } else {
    topoCapsulaPasso(&topoFoc, &t, aberto ? topoIndice(t.ordem, t.n, linha) : -1, pousa, dt);
  }
}

float menu_topo_padrao_base(void) {
  float esc, b;
  if (!topo() || !padrao()) return 0.0f;
  // TOPO_CY + meia pilula no maior zoom do foco (1,045) + o traco da pagina ativa.
  esc = topoEscalaTamanho() / (topoFocoEscala > 0.0f ? topoFocoEscala : 1.0f);
#ifdef NV_ANDROID
  b = TK(NV_BARRA_TOP + NV_BARRA_H * 0.5f) + TK(NV_BARRA_H - 2.0f * NV_BARRA_INSET) * (esc / 1.15f) * 1.045f * 0.5f
    + TK(9.0f) * esc;   // D12: a pilula e a do prototipo (TB), o traco continua em TS
#else
  b = TK(NV_CHROME_TOP + NV_CHROME_H * 0.5f) + TK(NV_CHROME_H - 2.0f * NV_CHROME_INSET) * esc * 1.045f * 0.5f
    + TK(9.0f) * esc;
#endif
  return b * NV_MENU_ESCALA;
}
// World 23/11: onde as camadas que nascem da ilha do relogio (Central, Salvos,
// modal do cartao) devem COMECAR para nao cobrir a barra do topo: a base dela
// mais um respiro, em px REAIS (0 sem barra no topo). Quem desenha divide por
// gfx_escala_txt()/gfx_escala() para a tela virtual dele.
float menu_topo_reserva(void) {
  float b = menu_topo_padrao_base();
  return b > 0.0f ? b + 12.0f * NV_MENU_ESCALA : 0.0f;
}
// World 22/11: quanto o menu do topo ja esta aberto POR CIMA da tela (0 recolhido, 1 aberto).
// A Vitrine usa para apagar o cabecalho da colecao enquanto a barra ocupa o lugar dele.
float menu_topo_abertura(void) { return topo() ? limita01(anim_suave(desliza)) : 0.0f; }
void menu_topo_geo(MenuTopoGeo *o) {
  TopoTira t;
  float e = NV_MENU_ESCALA, x0;
  int k;
  { float ant = gfx_escala();   // na escala do desenho (ver topoAtualizar)
    gfx_escala_sair(NV_MENU_ESCALA);
    topoMedir(&t);
    gfx_escala_sair(ant); }
  memset(o, 0, sizeof *o);
  x0 = topoX0(&t);
  o->n = t.n; o->cortado = t.cortado;
  o->y = (TOPO_CY - TOPO_PILULA_H * 0.5f) * e; o->h = TOPO_PILULA_H * e;
  for (k = 0; k < t.n && k < MENU_TOPO_MAX; k++) {
    o->x[k] = (x0 + topoPilulaX(&t, k)) * e; o->w[k] = t.ws[k] * e;
    o->busca[k] = t.ordem[k] == MENU_BUSCAR;
    o->foco[k] = topoFoc.a * topoCobre(topoPilulaX(&t, k), t.ws[k], &topoFoc);
  }
  o->trilha[0] = (x0 - TOPO_TRILHA) * e; o->trilha[1] = TOPO_Y * e;
  o->trilha[2] = (t.larg + 2.0f * TOPO_TRILHA) * e; o->trilha[3] = TOPO_H * e;
  o->avatar[0] = TOPO_X * e; o->avatar[1] = TOPO_Y * e; o->avatar[2] = o->avatar[3] = TOPO_H * e;
  o->sel[0] = (x0 + topoSel.x) * e; o->sel[1] = topoSel.w * e; o->sel[2] = limita01(topoSel.a);
  o->foc[0] = (x0 + topoFoc.x) * e; o->foc[1] = topoFoc.w * e; o->foc[2] = limita01(topoFoc.a);
}

float menu_topo_borda_direita(void) {
  MenuTopoGeo g;
  if (!topo() || !padrao()) return 0.0f;
  menu_topo_geo(&g);
  return g.n > 0 ? g.trilha[0] + g.trilha[2] : 0.0f;
}

// Uma capsula (A27): a de selecao e so um preenchimento #F3F2EF a 18 %, sem
// aro, blur nem sombra; a de foco, #F3F2EF opaco, a excecao ao material.
static void topoCapsula(const TopoCapsula *c, float x0, float y, int foco, float a) {
  GfxRect r = { x0 + c->x, y, c->w, TOPO_PILULA_H };
  float ca = limita01(c->a) * a;
  if (ca <= 0.004f || c->w <= 0.5f) return;
  gfx_cor(r, 0.5f, 0xf3 / 255.0f, 0xf2 / 255.0f, 0xef / 255.0f, (foco ? 1.0f : .18f) * ca);
}

// O TOPO DA PADRAO, desenhado (World, 20/11). Sem ilha, sem pilula de vidro:
// a faixa e a propria cena escurecida do alto (veu em degrade que morre antes
// do titulo do hero), e as abas sao rotulos soltos sobre ela.
//  - repouso: tinta #F3F2EF a 62 %; a pagina ATIVA fica branca cheia e ganha
//    um traco curto no acento por baixo do rotulo (o traco desliza na mola da
//    selecao, entao trocar de pagina e um gesto so);
//  - foco: um veu claro a 16 % com fio de 1 px (sem bloco opaco), o rotulo
//    branco cheio; o veu desliza entre as abas na mesma mola;
//  - contraste: o veu do alto e mais denso com o menu aberto (arte clara nao
//    engole o rotulo) e o texto nunca fica abaixo de 62 %.
// O avatar abre a linha sem circulo de vidro: so a foto, com aro e zoom no foco.
// NUVIO_TOPO_GEO=1 (testes): a geometria DESENHADA do item em foco -- o fundo
// do foco (capsula) e o grupo icone+rotulo -- para medir a centragem.
static float topoGeoRx, topoGeoRw;
static void topoGeoLog(int id, float capX, float capW, float cobre, float cx, float cw) {
  static int liga = -1;
  if (liga < 0) liga = getenv("NUVIO_TOPO_GEO") != NULL;
  if (!liga || cobre < 0.98f) return;
  printf("[topogeo] id=%d pilula=%.1f+%.1f cap=%.1f+%.1f conteudo=%.1f+%.1f esq=%.1f dir=%.1f\n", id, topoGeoRx, topoGeoRw, capX, capW, cx, cw,
         cx - capX, capX + capW - (cx + cw));
}
static void topoDesenharPadrao(void) {
  TopoTira t;
  int k, deslocou = 0, focos = aberto || desliza >= 0.002f || expande > 0.004f;
  float a, x0, y, fAv, ar, ag, ab;
  topoMedir(&t);
  x0 = topoX0(&t);
  y = TOPO_CY - TOPO_PILULA_H * 0.5f;
  a = fmaxf(tvPilAlfa, anim_suave(desliza));
  if (a <= 0.01f) {
    if (ponteiro_ativo()) ponteiro_alvo(0, 0, NV_TELA_W, MK(20.0f), ponteiroLinha, NULL, destino, 0);
    return;
  }
  ajustes_acento(&ar, &ag, &ab);
  // A faixa: preto do alto ate ~2,6x a altura da barra, curva suave.
  // A FAIXA PRETA SOB O MENU (TCL, 20/11 tarde): era a "sombra difusa" atras
  // das abas (GFX_SOMBRA num retangulo): a borda de baixo dela virava uma
  // linha escura logo abaixo dos rotulos. Saiu. O contraste vem de um degrade
  // so (alto da tela, sem borda: termina em zero) e da sombra do proprio texto.
  gfx_veu_css((GfxRect){ 0, 0, NV_TELA_W, TOPO_Y + TOPO_H * 3.2f }, 1, 1.5f, 1.0f,
              a * (0.58f + 0.24f * anim_suave(desliza)));
  // World 22/11 (TCL: na Padrao o menu "aparece de repente"): so o alfa mudava, sem nenhum movimento. Agora a
  // tira DESCE do alto enquanto acende (e sobe ao apagar), como o menu da Moderna chega junto do destaque. O veu
  // acima fica parado; com Animacoes reduzidas, ou dentro de outra transformacao, so o alfa (como antes).
  if (!(anim_politica_reduzida || ajustes_animacoes_reduzidas()) && !gfx_transformado()) {
    float dy = -TS(34.0f) * (1.0f - limita01(a));
    if (dy < -0.5f) { gfx_transformar(0.0f, 0.0f, 1.0f, 0.0f, dy); deslocou = 1; }
  }
  if (aberto) ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, ponteiroFora, 0, 0);
  // Perfil.
  fAv = focos ? animFoco[MENU_RODAPE] : 0.0f;
  { float sAv = 1.0f + 0.14f * limita01(fAv), d = TOPO_PILULA_H * sAv;
    float cx = TOPO_X + TOPO_H * 0.5f, cy = TOPO_CY;
    GfxRect ra = { cx - d * 0.5f, cy - d * 0.5f, d, d };
    tvAvatar(ra, a);
    if (fAv > 0.01f) gfx_vidro_borda((GfxRect){ ra.x - 3, ra.y - 3, ra.w + 6, ra.h + 6 }, 0.5f, .9f * fAv * a); }
  if (ponteiro_ativo() && a > 0.5f) ponteiro_alvo(TOPO_X, TOPO_Y, TOPO_H, TOPO_H, ponteiroLinha, NULL, MENU_RODAPE, 0);
  // Foco: veu claro com fio.
  if (focos && topoFoc.a > 0.004f && topoFoc.w > 0.5f) {
    GfxRect rf = { x0 + topoFoc.x, y, topoFoc.w, TOPO_PILULA_H };
    float fa = limita01(topoFoc.a) * a;
    // Preto puro: o foco e preto absoluto com o fio claro (nada de cinza).
    if (gfx_tema_preto) { gfx_rect(rf, 0, GFX_COR, 0, 0, 0, 0.5f, 0.0f, 0.0f, 0.0f, 0.85f * fa); gfx_anel(rf, 0.5f, 1.5f, 1, 1, 1, 0.70f * fa); }
    else { gfx_cor(rf, 0.5f, 1.0f, 1.0f, 1.0f, 0.16f * fa); gfx_vidro_borda(rf, 0.5f, 0.55f * fa); }
  }
  // Pagina ativa: traco no acento sob o rotulo.
  if (topoSel.a > 0.004f && topoSel.w > 0.5f) {
    float tw = fminf(TS(34.0f), topoSel.w * 0.5f);
    GfxRect rs = { x0 + topoSel.x + (topoSel.w - tw) * 0.5f, y + TOPO_PILULA_H + TS(5.0f), tw, TS(4.0f) };
    gfx_cor(rs, 0.5f, ar, ag, ab, limita01(topoSel.a) * a);
  }
  for (k = 0; k < t.n; k++) {
    GfxRect r = { x0 + topoPilulaX(&t, k), y, t.ws[k], TOPO_PILULA_H };
    int i = t.ordem[k];
    float px = topoPilulaX(&t, k), fm, sm, ta, cy = y + TOPO_PILULA_H * 0.5f;
    fm = focos ? limita01(topoFoc.a) * topoCobre(px, t.ws[k], &topoFoc) : 0.0f;
    sm = limita01(topoSel.a) * topoCobre(px, t.ws[k], &topoSel);
    ta = a * anim_mistura(0.74f, 1.0f, fmaxf(sm, fm));
    if (ponteiro_ativo() && a > 0.5f) ponteiro_alvo(r.x, r.y, r.w, r.h, ponteiroLinha, NULL, i, 0);
    if (i == MENU_BUSCAR || t.modo == 0) {
      iconeTraco(i, r.x + r.w * 0.5f, cy, TOPO_ICONE, 0.953f, 0.949f, 0.937f, ta);
    } else {
      TxtLinha l = txt_linha_corta(topoEstiloTxt(t.txtEscala), topoRotulo(i), 255, 255, 255, 255, r.w - 2.0f * t.pad + 1.0f);
      // FOCO DESCENTRADO NO "ICONES E TEXTOS" (TCL, 20/11 tarde): o conteudo
      // saia de r.x + pad, mas a largura da pilula vem de txt_largura (avanco
      // da fonte) e o rotulo desenhado tem a largura do TxtLinha -- a sobra
      // ficava toda a direita (na captura: 25 px a esquerda, 18 a direita, e
      // variando por item). Agora o grupo icone+rotulo e CENTRADO na pilula
      // com a largura real do que se desenha, entao o foco (que e a pilula)
      // fica centrado em qualquer item e tamanho.
      float cw = (t.semIcone ? 0.0f : TOPO_ICONE + TOPO_ICON_VAO) + l.w;
      float tx = r.x + floorf((r.w - cw) * 0.5f);
      topoGeoRx = r.x; topoGeoRw = r.w;
      topoGeoLog(i, x0 + topoFoc.x, topoFoc.w, fm, tx, cw);
      if (!t.semIcone) {
        iconeTraco(i, tx + TOPO_ICONE * 0.5f, cy, TOPO_ICONE, 0.953f, 0.949f, 0.937f, ta);
        tx += TOPO_ICONE + TOPO_ICON_VAO;
      }
      { TxtLinha sb = txt_linha_corta(topoEstiloTxt(t.txtEscala), topoRotulo(i), 0, 0, 0, 255, r.w - 2.0f * t.pad + 1.0f);
        txt_desenhar_borda(sb, tx, y + (TOPO_PILULA_H - l.h) * 0.5f, 2, 0.55f * ta); }   // sombra do rotulo, sobre arte clara
      txt_desenhar_tom(l, tx, y + (TOPO_PILULA_H - l.h) * 0.5f, 0.953f, 0.949f, 0.937f, ta);
    }
  }
  if (deslocou) gfx_sem_transformar();
}

static void topoDesenhar(void) {
  TopoTira t;
  int k;
  float a, x0, y, fAv;
  int focos = aberto || desliza >= 0.002f || expande > 0.004f;
  MenuGeo g = { 0 }, gAv = { 0 };
  if (topoPadrao()) { topoDesenharPadrao(); return; }
  topoMedir(&t);
  x0 = topoX0(&t);   // Moderna: compacta e centrada; Padrao: a esquerda
  y = TOPO_CY - TOPO_PILULA_H * 0.5f;
  g.x = x0 - TOPO_TRILHA; g.y = TOPO_Y; g.w = t.larg + 2.0f * TOPO_TRILHA; g.h = TOPO_H; g.raio = TOPO_H * 0.5f;
  gAv.x = TOPO_X; gAv.y = TOPO_Y; gAv.w = gAv.h = TOPO_H; gAv.raio = TOPO_H * 0.5f;
  // Fechada vale a opacidade que a tela pediu (0 fora da home); abrindo ela
  // nasce pela rampa do veu, e fechando volta para la.
  a = fmaxf(tvPilAlfa, anim_suave(desliza));
  if (a <= 0.01f) {
    // Escondida: uma faixa na borda de cima abre ao passar, como a rail recolhida.
    if (ponteiro_ativo()) ponteiro_alvo(0, 0, NV_TELA_W, MK(20.0f), ponteiroLinha, NULL, destino, 0);
    return;
  }
  // O veu desce do alto: luz ESCURA centrada acima da barra, morrendo no meio da tela.
  if (desliza > 0.002f)
    gfx_luz_canto((GfxRect){ 0, 0, NV_TELA_W, 760.0f }, 0.0f, g.x + g.w * 0.5f, -700.0f, 1400.0f,
                  0, 0, 0, NV_MENU_VEU * desliza);
  if (aberto) {
    ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, ponteiroFora, 0, 0);
    ponteiro_alvo(g.x, g.y, g.w, g.h, NULL, NULL, 0, 0);
  }
  desenhaMaterial(&g, a);
  // O perfil: o avatar e do tamanho de uma pilula, dentro do seu circulo de
  // trilha (CHIP_D = TAB_PILL_H); em foco ganha o aro claro e CRESCE 14 % em
  // torno do centro, na mola do foco (World, 20/11: "aumentar suavemente").
  fAv = focos ? animFoco[MENU_RODAPE] : 0.0f;
  { float sAv = 1.0f + 0.14f * limita01(fAv), cxA = gAv.x + gAv.w * 0.5f, cyA = gAv.y + gAv.h * 0.5f;
    MenuGeo gAs = gAv;
    gAs.w = gAv.w * sAv; gAs.h = gAv.h * sAv; gAs.x = cxA - gAs.w * 0.5f; gAs.y = cyA - gAs.h * 0.5f;
    gAs.raio = gAv.raio * sAv;
    desenhaMaterial(&gAs, a);
    tvAvatar((GfxRect){ gAs.x + TOPO_TRILHA * sAv, gAs.y + TOPO_TRILHA * sAv, TOPO_PILULA_H * sAv, TOPO_PILULA_H * sAv }, a);
    if (fAv > 0.01f) gfx_vidro_borda((GfxRect){ gAs.x, gAs.y, gAs.w, gAs.h }, 0.5f, .75f * fAv * a); }
  if (ponteiro_ativo() && a > 0.5f) ponteiro_alvo(gAv.x, gAv.y, gAv.w, gAv.h, ponteiroLinha, NULL, MENU_RODAPE, 0);
  gfx_recorte(g.x, g.y, g.w, g.h);
  // As capsulas por BAIXO dos rotulos: selecao, e o foco por cima dela.
  topoCapsula(&topoSel, x0, y, 0, a);
  if (focos) topoCapsula(&topoFoc, x0, y, 1, a);
  for (k = 0; k < t.n; k++) {
    GfxRect r = { x0 + topoPilulaX(&t, k), y, t.ws[k], TOPO_PILULA_H };
    int i = t.ordem[k];
    float px = topoPilulaX(&t, k), fm, sm, tr, tg, tb, ta;
    // A27 ink: #F3F2EF at .74 idle (.80 on the opaque fallback) -> 1.0 as the
    // selection arrives, then #121316 as the focus capsule covers the pill.
    fm = focos ? limita01(topoFoc.a) * topoCobre(px, t.ws[k], &topoFoc) : 0.0f;
    sm = limita01(topoSel.a) * topoCobre(px, t.ws[k], &topoSel);
    tr = anim_mistura(0xf3, 0x12, fm) / 255.0f;
    tg = anim_mistura(0xf2, 0x13, fm) / 255.0f;
    tb = anim_mistura(0xef, 0x16, fm) / 255.0f;
    ta = a * anim_mistura(ajustes_vidro() && !gfx_efeitos_minimos() ? .74f : .80f, 1.0f, fmaxf(sm, fm));
    if (ponteiro_ativo() && a > 0.5f) ponteiro_alvo(r.x, r.y, r.w, r.h, ponteiroLinha, NULL, i, 0);
    if (i == MENU_BUSCAR) {
      iconeTraco(i, r.x + r.w * 0.5f, y + TOPO_PILULA_H * 0.5f, TOPO_ICONE, tr, tg, tb, ta);
    } else if (t.modo == 0) {
      icone(i, r.x + r.w * 0.5f, y + TOPO_PILULA_H * 0.5f, TOPO_ICONE, tr, tg, tb, ta);
    } else {
      float m = limita01(topoMixAlfa[i]);
      TxtLinha l = txt_linha_corta(topoEstiloTxt(t.txtEscala), topoRotulo(i), 255, 255, 255, 255, t.rotMax);
      // Grupo icone+rotulo CENTRADO na pilula com a largura real do rotulo
      // (que cresce com m): em m = 0 e o icone no centro, em m = 1 o par
      // inteiro centrado -- o foco nunca fica com sobra de um lado so.
      float cw = TOPO_ICONE + (TOPO_ICON_VAO + l.w) * m;
      float x0g = r.x + floorf((r.w - cw) * 0.5f);
      topoGeoRx = r.x; topoGeoRw = r.w;
      topoGeoLog(i, x0 + topoFoc.x, topoFoc.w, fm, x0g, cw);
      float ix = x0g + TOPO_ICONE * 0.5f;
      icone(i, ix, y + TOPO_PILULA_H * 0.5f, TOPO_ICONE, tr, tg, tb, ta);
      if (m > 0.001f) {
        float tx = x0g + TOPO_ICONE + TOPO_ICON_VAO;
        txt_desenhar_tom(l, tx, y + (TOPO_PILULA_H - l.h) * 0.5f, tr, tg, tb, ta * m);
      }
    }
  }
  gfx_sem_recorte();
}
