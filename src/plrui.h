// PECAS DO PLAYER NO GLASS UI (mockup aprovado em 03/10, player-mockup.html).
//
// O player tinha tres folhas com tres desenhos, tres barras de progresso, duas
// formulas de acento e dois sistemas de veu (inventario do mockup, secao 10).
// Estas pecas sao as UNICAS que as telas do player usam para o material da
// ilha, o foco, as dicas de tecla, o kicker, o segmentado, a barra e os veus —
// uma conta so para cada coisa, nos dois materiais (ajustes_vidro()).
#ifndef NV_PLRUI_H
#define NV_PLRUI_H
#include "gfx.h"
#include "text.h"
#include <SDL2/SDL.h>
#include <stddef.h>

// MATERIAL DA ILHA. Vidro: rgba(14,15,18,.80) + luz larga no canto de cima;
// solido: #15161A opaco. Sombra curta (GFX_SOMBRA) nos dois, nunca contorno.
// `raioPx` em pixels; `modal` = 1 deixa o miolo um degrau mais denso (.86),
// como a ilha que vira modal.
void plrui_material(GfxRect r, float raioPx, int modal, float a);
// Same material; semSombra = 1 drops the drop shadow (Sources sheet).
void plrui_material_s(GfxRect r, float raioPx, int modal, float a, int semSombra);
// The title-page card material (shared glass, GFX_VIDRO_DENS): what the
// "..." more menu draws, so it matches cast / trailers / comments cards.
void plrui_cartao(GfxRect r, float raioPx, float a);
// Superficie de FOCO de uma linha/celula: vidro branco 12%, solido #2B2D34
// (com o filete claro de cima e a sombra do mockup).
void plrui_linha_foco(GfxRect r, float raioPx, float a);
// FOCO DE BOTAO: pilula cheia no acento com a luz colorida por baixo (o
// box-shadow 0 8 28 acento 35% do mockup), nos dois materiais.
void plrui_pilula_foco(GfxRect r, float a);
// Video variant: live frame keeps shining through the focused accent pill.
void plrui_pilula_foco_video(GfxRect r, float a);
// Island over live video (post-play / error cards): the shared material where
// glass exists; glass off keeps the opacity-adjustable tint, never #15161A.
void plrui_material_video(GfxRect r, float raioPx, float a);
// Botao em repouso dentro de uma ilha: branco 8% (solido #24262C).
void plrui_botao_repouso(GfxRect r, float a);
// Video variant: glass off keeps the live frame visible through the fill.
void plrui_botao_repouso_video(GfxRect r, float a);
// OSD disc: shared glass at 52%; glass off uses an opacity-dependent tint.
void plrui_disco_osd(GfxRect r, float a);

// Botao de ilha (.btn do mockup: 60 de altura, 21/600, icone 22): devolve a
// largura. `foco` 0..1 (mola). Desenha em (x, y).
float plrui_botao_largura(const char *rotulo, const char *icone);
float plrui_botao(float x, float y, const char *rotulo, const char *icone, float foco, float a);
float plrui_botao_video(float x, float y, const char *rotulo, const char *icone, float foco, float a);

// Kicker: 15/700 em caixa alta espacada, `cinza` 0..255 (115 = .45, 158 = .62).
// Devolve a largura. x < 0 so mede.
float plrui_kicker(const char *s, float x, float y, int r, int g, int b, float a);

// DICAS DE TECLA (kbd + rotulo), lado a lado com vao de 22. `teclas` e
// `rotulos` ja traduzidos pelo chamador? Nao: os dois passam por i18n aqui.
// `alinhaDir` = 1 faz x ser a borda DIREITA. Devolve a largura total.
float plrui_dicas(const char *const *teclas, const char *const *rotulos, int n,
                  float x, float yc, int alinhaDir, float a);
float plrui_dicas_video(const char *const *teclas, const char *const *rotulos, int n,
                        float x, float yc, int alinhaDir, float a);

// SEGMENTADO (.seg): shared frosted sheet track (solid #1D1E23), item
// selecionado 14% (solido #34363E); `ed` = selecionado E em foco (cheio no
// acento). `contagem[i]` < 0 = sem numero. Devolve a largura. x < 0 so mede.
// `sel` e `ed` aceitam FRACOES: quem chama anima com mola e a pilula de foco
// desliza entre os chips (sel) e esmaece ao entrar/sair do segmentado (ed).
float plrui_seg(const char *const *rotulos, const int *contagem, int n, float sel, float ed,
                float x, float y, float a);

// A BARRA DE PROGRESSO, a mesma em todo lugar (OSD, pausa, ao vivo, trailer):
// trilho branco 20% com cantos redondos, o buffer a 30%, o andado no acento.
// `foco` engorda 6 -> 10 e poe a cabeca branca. `caps` sao os cortes da
// abertura/creditos (fracoes), `nCaps` quantos.
void plrui_barra(float x, float y, float w, float frac, float buf, int foco,
                 const float *caps, int nCaps, float a);

// TRILHO FINO (4 px, .trilho): carregando, Seekr carregando, lembrete.
// `cr/cg/cb` < 0 = acento.
void plrui_trilho(GfxRect r, float frac, float cr, float cg, float cb, float a);

// Anel de 12 pontos do carregamento, centrado em (cx, cy), diametro `d`.
// `cinza` = 1 pinta em branco 70% (o Seekr esperando), senao no acento.
void plrui_anel_solto(float cx, float cy, float d, Uint32 agora, float a);
void plrui_anel(float cx, float cy, float d, int cinza, Uint32 agora, float a);

// O ponto que respira (atividade): 10 px no acento com o halo de 6 a 22%.
void plrui_respira(float cx, float cy, float d, Uint32 agora, float a);

// Separador vertical da pilula (1 x 22, branco 18%).
void plrui_sep(float x, float yc, float a);

// Tempo "1:12:40" / "32:28" (sem hora quando menor que uma hora).
void plrui_tempo(char *b, size_t n, double seg);

// Troca o ponto decimal pela virgula nas linguas que escrevem com virgula
// (idioma_ponto_decimal): "18.2 GB" -> "18,2 GB", "+0.25 s" -> "+0,25 s".
void plrui_decimal(char *s);

// Tira separadores " · " soltos nas pontas (e espacos), e junta os
// repetidos: um campo vazio no meio de "a · b · c" nunca deixa "a ·" ou
// "· b". Edita no lugar.
void plrui_limpar_sep(char *s);

// Tinta do texto sobre a pilula de foco (0..255).
int plrui_tinta(void);

#ifdef NV_ANDROID
// ---- GAVETA DO PLAYER NO PADRAO DO PROTOTIPO (T009 R1, so Android TV) --------------------------------------
// redesign-v8 g9.css/g9.js (Audio e Legendas). Medidas em unidades de 1080p, lidas do prototipo renderizado a
// 1920x1080: linha 84 de altura, passo 88, margem lateral 16, raio 16, padding 0 20, vao 18; quadrado de 48 (raio
// 12) com a sigla; foco = pilula #fff, texto #000. `plrui_linha_foco` (vidro 12 %) NAO muda: Episodios e as demais
// telas seguem nela ate a Rodada 2.
#define GV_PAD       16.0f    // .rw left/right
#define GV_LN_H      84.0f    // .rw height
#define GV_LN_PASSO  88.0f    // 84 + 4
#define GV_RAIO      16.0f    // .rw border-radius
#define GV_FACE      48.0f    // .lg
// Pilula branca do foco (.rw.f: #fff).
void plrui_gv_foco(GfxRect r, float a);
// A mesma pilula com outro raio (menu do episodio `.mr` raio 12, cartao `.ep` raio 16, aba `.tab` raio 12). Sai #fff
// opaco: o brilho da interface do player (gfx_osd_mult, 0,80) nao a escurece (ver gvClaro em plrui.c).
void plrui_gv_foco_r(GfxRect r, float raioPx, float a);
// Brilho do player NORMALIZADO para as superficies claras e os checks da gaveta: `ini` poe gfx_osd_mult em
// min(1, osd / brilho padrao) e devolve o valor anterior; `fim` o restaura. No padrao (0,80) vira 1 (pixel exato).
float plrui_gv_osd_ini(void);
void plrui_gv_osd_fim(float guardado);
// O quadrado da sigla (.lg 48 x 48, raio 12, 700 16). `icone` != NULL desenha o icone no lugar do texto; `teal` =
// idioma do perfil (.lg-l: verde-agua). Foco: quadrado #000 e texto #fff (teal: #0f8a7a).
void plrui_gv_face(GfxRect r, const char *sigla, const char *icone, int teal, int foco, float a);
// Rotulo de secao (.sec: 600 15, espacamento 2,4, #7d7d86, caixa alta). (x, y) = canto da caixa de 19 de altura.
void plrui_gv_secao(float x, float y, const char *rotulo, float a);
// Nome (.t 600 24) e linha de baixo (.s 500 19, vao 3), centrados na altura da linha `r` e cortados em `xFim`.
// `sub` pode ser NULL/"". `subDesloc` empurra a linha de baixo para a direita (o logo do addon); `ySub`/`hSub`
// (podem ser NULL) recebem o topo e a altura dela, para o chamador alinhar o logo. Devolve o x do texto.
float plrui_gv_texto(GfxRect r, const char *nome, const char *sub, float xFim, int foco, float a,
                     float subDesloc, float *ySub, float *hSub);
// O check do item em uso (.chk: cor de destaque), na ponta direita da linha `r`. Sobre a pilula branca, um
// destaque claro demais (Branco) vira cinza escuro para nao sumir.
void plrui_gv_check(GfxRect r, int foco, float a);
// Segmentado `.sg` (fundo #28282e, raio 12, padding 4, vao 4; item 600 18, padding 6 14, raio 9; ativo #fff/#000,
// inativo #a9a9b1). `foco` = a linha com o foco (fundo #e4e4e4). xDir < 0 so mede. Devolve a largura.
float plrui_gv_seg(const char *r0, const char *r1, int ativa, int foco, float xDir, float yc, float a);
// A caixa do item i (0/1) do segmentado acima (para o ponteiro).
GfxRect plrui_gv_seg_item(const char *r0, const char *r1, float xDir, float yc, int i);
// "<  1x  >" (.stp 600 22, #8d8d96; foco #000), alinhado a direita em xDir. `alerta` = o valor em vermelho (volume
// acima de 100 %). `anchoVal` > 0 reserva essa largura para o valor (centrado), para o que esta a esquerda nao andar
// enquanto o valor muda; 0 = a largura do proprio valor. `esq`/`dir` (podem ser NULL) recebem as caixas clicaveis dos dois chevrons. Devolve a largura.
float plrui_gv_passo(float xDir, float yc, const char *val, float anchoVal, int foco, int alerta, float a,
                     GfxRect *esq, GfxRect *dir);
// O chevron "›" de "Todas as legendas" (.stp 600 26, #8d8d96), alinhado a direita em xDir. Devolve a largura.
float plrui_gv_seta(float xDir, float yc, float a);
// Dica de tecla sobre a pilula branca (fundo #e4e4e4, tecla #222, rotulo #555), como `plrui_dicas`.
float plrui_gv_dicas(const char *const *teclas, const char *const *rotulos, int n, float x, float yc,
                     int alinhaDir, float a);

// CABECALHO DA GAVETA (plrilha.c). Quem pede a gaveta (faixas.c) chama, antes de plrilha_pedir, uma destas:
//   plrui_gv_abas(0|1) = abas "Faixas | Estilo" no lugar do titulo do filme (a ativa em pilula branca);
//   nada = o titulo do filme, em caixa alta espacada.
// plrilha_pedir leva o pedido para o seu estado (plrui_gv_abas_tomar devolve -1 | 0 | 1 e zera).
void plrui_gv_abas(int ativa);
int plrui_gv_abas_tomar(void);
// O titulo do filme no canto direito do cabecalho (.kick: 700 16, espacamento 2,4, #8d8d96, caixa alta). `xEsq` = o
// fim do que ja esta no cabecalho; devolve nada, corta com "..." se faltar largura.
void plrui_gv_kicker(const char *titulo, float xDir, float xEsq, float yc, float a);
// A hora do cabecalho (700 26) com NUMERAIS TABULARES (`font-variant-numeric: tabular-nums` do prototipo): cada digito
// ocupa a largura do mais largo, centrado, como o recurso `tnum` da fonte. xEsq < 0 so mede. Devolve a largura.
float plrui_gv_hora(const char *h, float xEsq, float yc, float a);
// A contagem que a legendasui escreve no cabecalho ("Todas as legendas", o nome do idioma); "" = nenhuma.
void plrui_gv_cont_definir(const char *s);
const char *plrui_gv_cont(void);
#endif

#endif
