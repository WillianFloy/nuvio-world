// Texto: SDL_ttf rasteriza para textura, com cache por (fonte,tamanho,string).
// Sem cache, cada quadro rasterizaria os mesmos titulos de fileira de novo —
// rasterizacao de texto e cara e o conteudo aqui muda pouco.
#ifndef NV_TEXT_H
#define NV_TEXT_H
#include <stddef.h>
#include "gl_compat.h"
// T006 passo 2c: familia por tela (variantes TXT_VI_* / TXT_VM_*) so no Android. O harness Linux
// (tools/world) liga o mesmo codigo com -DNV_TXT_TELAS_TESTE, porque NV_ANDROID nao compila no Linux.
#if defined(NV_ANDROID) || defined(NV_TXT_TELAS_TESTE)
#define NV_TXT_TELAS 1
#endif

// Escala do tvOS. Cada estilo carrega tamanho E peso: no aparelho a diferenca
// entre um titulo e um subtitulo vem tanto do peso quanto do corpo, e usar um
// peso so achata a hierarquia inteira — foi o que deixava a tela com cara de
// "tudo do mesmo tamanho, uns maiores".
typedef enum {
  TXT_TITULO1, TXT_TITULO2, TXT_TITULO3, TXT_HEADLINE,
  TXT_BODY, TXT_CALLOUT, TXT_CAPTION, TXT_CAPTION2, TXT_MINI,
  // Os dois do player vem do app web, nao da escala do tvOS. Ficam no FIM do
  // enum de proposito: a tabela ESTILOS em text.c e indexada por esta ordem, e
  // inserir no meio desloca todos os estilos seguintes em silencio.
  TXT_PLR_TITULO, TXT_PLR_CORPO, TXT_ROW_TITULO, TXT_HERO_SEC,
  // Tela de DETALHE, medidos no app web. Nao reaproveitam nenhum estilo do
  // tvOS porque nenhum bate: a sinopse la e 26/400 e o TXT_CAPTION daqui e
  // 22/400 — quatro pixels que mudam quantas linhas cabem no bloco.
  TXT_DET_BOTAO,   // .series-primary-btn      25 / 600
  TXT_DET_META,    // .series-detail-support   25 / 400
  TXT_DET_SIN,     // .series-detail-description 26 / 400
  TXT_DET_META2,   // .detail-meta-row.secondary 23 / 400
  // Linha de meta do HERO: 21 / 500, rgb(179,179,179). Nao e o TXT_CAPTION
  // (22/400) nem o TXT_CALLOUT (28/500) — um erra o peso, o outro o corpo, e a
  // linha ficava ou apagada demais ou grossa demais contra a arte.
  TXT_HERO_META,
  // Sinopse do hero: .home-hero-description, 22/400 branco cheio. O TXT_CAPTION
  // tem o mesmo corpo mas e cinza — a cor vem de quem desenha, o estilo nao.
  TXT_HERO_SIN,
  // Canto superior do PLAYER, do bloco #playerUiRoot do web:
  //   .player-clock          26 / 600
  //   .player-ends-at        20 / 400
  //   .player-parental-label 22 / 600
  //   .player-parental-severity e .player-parental-separator 22 / 400
  TXT_PG_RELOGIO, TXT_PG_FIM, TXT_PG_ROTULO, TXT_PG_GRAV,
  TXT_PAINEL_TITULO, TXT_PAINEL_ITEM,
  TXT_CW_TITULO, TXT_CW_META, TXT_CW_BADGE,
  TXT_RANK,
  // Legenda externa: 50%..300% (#439), em passos de 10. O firmware da C9 oferece
  // apenas cinco degraus; estas fontes pertencem ao overlay do proprio app.
  TXT_LEG_50, TXT_LEG_60, TXT_LEG_70, TXT_LEG_80,
  TXT_LEG_90, TXT_LEG_100, TXT_LEG_110, TXT_LEG_120,
  TXT_LEG_130, TXT_LEG_140, TXT_LEG_150, TXT_LEG_160,
  TXT_LEG_170, TXT_LEG_180, TXT_LEG_190, TXT_LEG_200,
  TXT_LEG_210, TXT_LEG_220, TXT_LEG_230, TXT_LEG_240, TXT_LEG_250,
  TXT_LEG_260, TXT_LEG_270, TXT_LEG_280, TXT_LEG_290, TXT_LEG_300,
  // Numeral do Top 10 da home Dinamica (NV_TOP10_NUM_CORPO). No FIM, depois das
  // legendas: TXT_LEG_* e contado por aritmetica a partir de TXT_LEG_50.
  TXT_RANK_GRANDE,
  // ESCALA DAS ILHAS (Glass UI, mockup "ilha" tela 3 — o painel Social): os
  // corpos do CSS aprovado, em px de 1080p, que nenhum estilo acima tinha. O
  // painel misturava CALLOUT 28, CAPTION 22 e MINI 15 e saia "parecido" com o
  // mockup, nunca igual: o dono comparou lado a lado e viu (02/10, "o mockup
  // ta bem mais polido que a build"). No FIM, pela mesma razao do RANK_GRANDE.
  TXT_ILHA_TITULO,   // .ttl            40 / 700  ("Social")
  TXT_ILHA_SECAO,    // .sec b          22 / 800  ("Hoje", "Esta semana")
  TXT_ILHA_NOME,     // nome na linha / cabecalho do menu do cartaz 24 / 600-700
  TXT_ILHA_CORPO,    // verbo na linha  24 / 400  ("te mandou")
  TXT_ILHA_SEG,      // .sg             19 / 600  (abas segmentadas)
  TXT_ILHA_SUB,      // titulo da linha 19 / 400
  TXT_ILHA_NUM,      // .sg .n          16 / 400  (contagem da aba)
  TXT_ILHA_HORA,     // quando          15 / 400  ("há 15 min")
  TXT_ILHA_INICIAL,  // .av             20 / 700  (inicial no disco de 52)
  // Spotlight e menu do cartaz (mockup telas 6 e 7): o nome numa linha de
  // resultado (22/600; em Bold nos estilos de familia da interface, que nao
  // tem 600 na InterDisplay: no Android ha Inter 600 real via fam forcada, ver
  // ESTILOS em text.c), a meta do
  // melhor resultado (19/400), o genero (17/400) e o apoio das linhas (16/400).
  TXT_ILHA_ITEM, TXT_ILHA_META, TXT_ILHA_GENERO, TXT_ILHA_APOIO,
  // A CONFIRMACAO da ilha (mockup tela 7): a pergunta em 36/700 e o texto
  // corrido em 20/400. PERGUNTA e nao TITULO: o 40/700 do Social ja tem o nome.
  TXT_ILHA_PERGUNTA, TXT_ILHA_TEXTO,
  // O TRECHO EM DESTAQUE da frase da ilha do relogio ("Ana recomendou
  // Fallout", ilha.c): o corpo do TXT_BODY (25) em Bold, porque o 600 do
  // mockup em texto claro sobre o miolo escuro e Bold pela regra optica de
  // text.c. No FIM, pela mesma razao do TXT_RANK_GRANDE.
  TXT_ILHA_FORTE,
  // AJUSTES NO GLASS UI (mockup ajustes-mockup.html, 03/10): os corpos que a
  // escala das ilhas nao tinha. Indice 21/500, rotulo da linha 23/500, valor
  // 20/500, chip Ligado 17/600, titulo do inspetor 32/700, tecla 14/700,
  // estado 18/400, caixa alta 13/700, e os corpos minusculos da home em
  // miniatura (9) e os numeros grandes dos paineis. ABAIXO DE ~24 px O CORPO E
  // O DO MOCKUP + ~8%: a InterDisplay embarcada e mais estreita que a Inter do
  // navegador (DESIGN.md §4: meca largura) — "Estilo, fileiras..." em 19 px
  // media 399 px contra 442 no mockup.
  TXT_AJ_ITEM, TXT_AJ_ROTULO, TXT_AJ_VALOR, TXT_AJ_CHIP, TXT_AJ_INSP,
  TXT_AJ_KBD, TXT_AJ_ESTADO, TXT_AJ_CAPS13, TXT_AJ_MINI9, TXT_AJ_MINI9B,
  TXT_AJ_VALOR18, TXT_AJ_NUM58, TXT_AJ_NUM64, TXT_AJ_NUM110, TXT_AJ_TIT28,
  TXT_AJ_MINI12, TXT_AJ_MINI13, TXT_AJ_MINI14, TXT_AJ_16B,
  TXT_AJ_SUB, TXT_AJ_SEG, TXT_AJ_18, TXT_AJ_SECAO, TXT_AJ_TEXTO, TXT_AJ_NOME,
  // ESCALA DO PLAYER NO GLASS UI (mockup aprovado em 03/10, player-mockup.html):
  // corpo e peso do CSS, com 600/800 em Bold pela regra optica de text.c.
  // TXT_G<corpo><R|M|B> = Regular, Medium, Bold. No FIM do enum, como manda o
  // comentario do TXT_RANK_GRANDE.
  TXT_G14B,   // kbd das dicas                    14 / 700
  TXT_G16B,   // rosto do idioma, rotulo da grade 16 / 600-800
  TXT_G18R,   // apoio a direita ("AIOStreams")   18 / 400
  TXT_G18M,   // o que falta no Seekr             18 / 500
  TXT_G19M,   // "termina as" da pilula           19 / 500
  TXT_G20B,   // tempo dos vizinhos no Seekr      20 / 600
  TXT_G20M,   // valor a direita na linha         20 / 500
  TXT_G21B,   // rotulo de botao (.pb, .btn)      21 / 600
  TXT_G22M,   // linha do guia parental           22 / 500
  TXT_G23B,   // linha do menu de visto           23 / 600
  TXT_G26B,   // tempo do Seekr, "Abrindo fonte"  26 / 600-700
  TXT_G28B,   // titulo do lembrete               28 / 700
  TXT_G30B,   // "T1 E3" do OSD                   30 / 600
  TXT_G30M,   // "· The Head" do OSD              30 / 500
  TXT_G52B,   // programa no OSD do canal         52 / 700
  // REGISTRO DO APP NO GLASS UI (logs-mockup.html, 03/10). TXT_MONO* sao a
  // JetBrains Mono embarcada (fonts/JetBrainsMonoNL-*.ttf, a variante SEM ligaduras: o "->" do log tem de sair como dois caracteres): SO as linhas do log
  // e o que a pessoa digita/le como codigo usam. Sem o arquivo, caem na fonte
  // da interface. Os corpos sao os do CSS: a mono e a mesma fonte do mockup,
  // entao nao leva o +8% da InterDisplay. TXT_LOG* sao os corpos Inter que a
  // escala acima nao tinha. No FIM do enum, como manda o TXT_RANK_GRANDE.
  TXT_MONO18,   // linha do log (.lgl)              18 / 400
  TXT_MONO18B,  // numero da linha "quadros"        18 / 600
  TXT_MONO16,   // area do log (.ar 15,5/500), host 16 / 400
  TXT_MONO15,   // tempo da etapa, linha [tv]       15 / 400
  TXT_MONO14,   // log no pacote (.pacote .lgl)     14 / 400
  TXT_MONO13,   // area no pacote, etiquetas [tex]  13 / 400
  TXT_MONO19,   // comando no painel vazio          19 / 400
  TXT_LOG_N44,  // fps no inspetor                  44 / 800
  TXT_LOG_T34,  // titulo do vazio e das dicas      34 / 700
  TXT_LOG_COD,  // codigo do registro (ladrilhos)   88 / 800
  TXT_LOG_19B,  // chip "Enviar agora", contagem    18 / 600
  TXT_LOG_18B,  // numero forte no medidor          17 / 600
  TXT_MONO14B,  // numero da linha "quadros" no pacote 14 / 600
  TXT_LOG_T31,  // "Registro do app" ao lado do relogio 30 / 700
  // NOVIDADES DA 1.8.0 E GUIA DE USO (mockups aprovados em 03/10). No FIM,
  // como manda o comentario do TXT_RANK_GRANDE.
  TXT_NOV_TITULO,   // .c-tit do cartao de novidades  50 / 700
  TXT_G28R,   // "Você está na" do cartao da atualizacao (mockup 26/400; a
              // InterDisplay e ~9% mais estreita que a Inter do navegador)
  // AJUSTES V2 (ajustes-v2.html, aprovado em 03/10): o menu grande, a lista
  // de 96 px e o inspetor de 40/26. Corpos medidos contra o mockup (a
  // InterDisplay e mais estreita que a Inter do navegador). No FIM do enum.
  TXT_V2_MENU,     // rotulo do menu de categorias (36/500)
  TXT_V2_MENU_B,   // rotulo da categoria aberta/em foco (36/600)
  TXT_V2_26,       // descricao, sub, meta, dicas grandes (24/400)
  TXT_V2_TIT,      // titulo da lista e do editor (52/700)
  TXT_V2_KICK,     // kicker da lista e do inspetor (18/700)
  TXT_V2_CHIP,     // chip Ligado/Avancados (22/600)
  TXT_V2_GRUPO,    // cabecalho de grupo (26/800)
  TXT_V2_24,       // contagem do grupo, dicas do inspetor (22/400)
  TXT_V2_ROT,      // rotulo da linha (32/500)
  TXT_V2_28,       // valor da linha, ajuda do inspetor (28 e 26/400)
  TXT_V2_SEG,      // segmentado e chips de grupo (24/600)
  TXT_V2_INSP,     // titulo do inspetor (40/700)
  TXT_V2_KBD20,    // tecla das dicas do resumo (20/700)
  TXT_V2_KBD18,    // tecla das dicas do inspetor (18/700)
  TXT_V2_NUM,      // contagem do resumo (52/800)
  TXT_V2_NUM150,   // numero do editor (150/800)
  TXT_V2_36B,      // unidade do editor (34/600)
  TXT_V2_18,       // posicao na ordem da Home (17/400)
  // Ajustes A3 (04/10): a lista compacta e o titulo da coluna da arte.
  TXT_V2_LN,       // rotulo da linha compacta (24/500)
  TXT_V2_LN_B,     // rotulo da linha em foco (24/600)
  TXT_V2_A3TIT,    // titulo da opcao sob a arte (46/700)
  // LISTA COM CAPA dos Salvos (painel lateral), ~17 % acima da escala da ilha.
  TXT_ILHA_NOME_L, TXT_ILHA_SUB_L, TXT_ILHA_HORA_L,
  // GUIA DA 2.0 (novidades20.c): "Nuvio 2.0" do hero (mockup 120/800) e o
  // negrito das frases dos capitulos (24/600, par do TXT_V2_24).
  TXT_W20_HERO, TXT_W20_24B,
  TXT_DESC_HORA,   // relogio da tela de descanso (230, Montserrat ExtraLight; so digitos e ':')
  // AJUSTES 2.0.3 (mockup v3, aprovado em 07/10): os corpos do mockup a 1920 com
  // os Ajustes no padrao de 80% (corpo = px do mockup / 0,8). No FIM do enum.
  TXT_V3_NOME,     // nome do cartao de categoria (33 / 700 no mockup)
  TXT_V3_VALOR,    // valor do cartao (26 / 400)
  TXT_V3_CHIP,     // pilulas do alto (23 / 600)
  TXT_V3_CHIP_R,   // a parte de estado da pilula (23 / 400)
  TXT_V3_DESC,     // titulo do cartao de descoberta (29 / 700)
  TXT_V3_SUB,      // frase do cartao de descoberta, grupo do indice (23 / 400)
  TXT_V3_LN,       // rotulo da linha (26 / 500)
  TXT_V3_LN_B,     // rotulo da linha em foco (26 / 700)
  TXT_V3_GRP,      // cabecalho de bloco da lista (26 / 700)
  TXT_V3_VAL,      // valor da linha (26 / 400)
  TXT_V3_BEN,      // frase de beneficio da linha em foco (20 / 400)
  TXT_V3_PILL,     // "Ligado"/"Desligado" escritos (21 / 600)
  TXT_V3_SELO,     // ESTA TV, ESTE PERFIL, AVANCADO, SO LG (14 / 700, caixa alta)
  TXT_V3_INSP,     // texto do inspetor (22 / 400)
  TXT_V3_INSP_B,   // "O que muda:" (22 / 700)
  // Linha de meta do detalhe no peso do Nuvio Desktop (dono, 12/10/2026): ano e
  // duracao em Bold branco, generos no peso do meio (SemiBold na JetBrains Sans,
  // Medium nas outras). Mesmo corpo da sinopse (NV_FT_DET_SIN).
  TXT_DET_META_FORTE,   // ano, duracao       26 / 700
  TXT_DET_META_GEN,     // generos            26 / 600
  // BARRA DA APPLE TV (menu.c; dono, 14/10: "a font da sidebar tem que ser
  // mais pesada e o titulo streaming pode ser mais marcante"). Rotulo de
  // item um peso acima do TXT_DET_META (Regular); cabecalho de secao maior
  // e em Bold, desenhado em caixa alta com tracking.
  TXT_TV_ROTULO,        // item da barra       25 / 500
  TXT_TV_SECAO,         // "STREAMING"         24 / 700
  TXT_HERO_SIN_GRANDE, // optional hero synopsis, 24/400
  // #477: corpos exclusivos das sinopses; 100% usa o original.
  TXT_SINOPSE_19, TXT_SINOPSE_21, TXT_SINOPSE_22, TXT_SINOPSE_23,
  TXT_SINOPSE_24, TXT_SINOPSE_25, TXT_SINOPSE_26, TXT_SINOPSE_27,
  TXT_SINOPSE_28, TXT_SINOPSE_29, TXT_SINOPSE_30, TXT_SINOPSE_31,
  TXT_SINOPSE_33, TXT_SINOPSE_34, TXT_SINOPSE_35, TXT_SINOPSE_39,
  TXT_SINOPSE_20, // 125% de 16px; append-only, preserva os estilos anteriores
  // AJUSTES WORLD (TV, 21/11; ajustes_ux_world.inc): o mockup de 1280 a 1,5x.
  TXT_W_ABA_B,    // aba ativa, valor em foco, botoes (28 / 700)
  TXT_W_LN,       // rotulo da linha (30 / 500)
  TXT_W_LN_B,     // rotulo da linha em foco (30 / 700)
  // PECAS R8 (r8estilo.h; pranchas das secoes 8 e 10): corpo e peso exatos das
  // pranchas. X = 800 (Montserrat ExtraBold), B = 700, S = 600 (Montserrat
  // SemiBold), M = 500. Fora da Montserrat, o 800 e o 600 usam o Bold da familia.
  TXT_R8_64X,      // 64 / 800
  TXT_R8_60X,      // 60 / 800
  TXT_R8_44X,      // 44 / 800
  TXT_R8_40X,      // 40 / 800
  TXT_R8_34X,      // 34 / 800
  TXT_R8_30X,      // 30 / 800
  TXT_R8_28X,      // 28 / 800
  TXT_R8_26X,      // 26 / 800
  TXT_R8_44B,      // 44 / 700
  TXT_R8_30B,      // 30 / 700
  TXT_R8_26B,      // 26 / 700
  TXT_R8_24B,      // 24 / 700
  TXT_R8_23B,      // 23 / 700
  TXT_R8_22B,      // 22 / 700
  TXT_R8_20B,      // 20 / 700
  TXT_R8_19B,      // 19 / 700
  TXT_R8_15B,      // 15 / 700
  TXT_R8_14B,      // 14 / 700
  TXT_R8_12B,      // 12 / 700
  TXT_R8_34S,      // 34 / 600
  TXT_R8_30S,      // 30 / 600
  TXT_R8_28S,      // 28 / 600
  TXT_R8_26S,      // 26 / 600
  TXT_R8_24S,      // 24 / 600
  TXT_R8_22S,      // 22 / 600
  TXT_R8_21S,      // 21 / 600
  TXT_R8_20S,      // 20 / 600
  TXT_R8_19S,      // 19 / 600
  TXT_R8_18S,      // 18 / 600
  TXT_R8_16S,      // 16 / 600
  TXT_R8_26M,      // 26 / 500
  TXT_R8_21M,      // 21 / 500
  TXT_R8_20M,      // 20 / 500
  TXT_R8_19M,      // 19 / 500
  TXT_R8_18M,      // 18 / 500
  TXT_R8_17M,      // 17 / 500
  TXT_R8_23S,      // 23 / 600 (linha de acao dos menus C e A)
  TXT_R8_20R,      // 20 / 400 (sinopse da Folha)
  TXT_R8_21R,      // 21 / 400
  // VERSAO 7 (CH+ e CH-, aprovada em 28/11): append-only.
  TXT_R8_44S,      // 44 / 600 (a hora do cabecalho da versao 7)
  TXT_R8_42B,      // 42 / 700 (nome no destaque da Central K)
  TXT_R8_34B,      // 34 / 700 (melhor resultado da Busca A)
  TXT_R8_32S,      // 32 / 600
  TXT_R8_30M,      // 30 / 500 (campo da Busca A)
  TXT_R8_24M,      // 24 / 500
  TXT_R8_22M,      // 22 / 500
  TXT_R8_24R,      // 24 / 400
  TXT_R8_22R,      // 22 / 400 (descricoes da versao 7)
  TXT_R8_76X,      // 76 / 800 ("Entrar na sua conta", Etapa 11)
  // T006, passo 2b (append-only). VARIANTES para o MESMO corpo/peso de um estilo
  // R8 quando a tela do protocolo e de OUTRA familia: no Android os estilos TXT_R8_*
  // sao Inter (texto) e estes TXT_RM_* sao Montserrat (G3-G5: gavdestr, cartcentral,
  // ilha, plrguia, abertura do player). Fora do Android sao identicos ao R8 de mesmo
  // nome (a familia segue a escolha de Ajustes).
  TXT_RM_19M,      // = TXT_R8_19M em Montserrat
  TXT_RM_22M,      // = TXT_R8_22M
  TXT_RM_23S,      // = TXT_R8_23S
  TXT_RM_26B,      // = TXT_R8_26B
  TXT_RM_34B,      // = TXT_R8_34B
  TXT_RM_40X,      // = TXT_R8_40X
  // Relogio da ilha/capsula (redesign-v3 `.ln .h`): Montserrat 700 26, tabular.
  // Fora do Android igual ao TXT_PG_RELOGIO (26/500, familia da interface).
  TXT_RELOGIO_G3,
  // QR (qrp): endereco `.end` JetBrains Mono 500 e codigo `#vc` JetBrains Mono 700.
  // Fora do Android iguais a TXT_MONO18 e TXT_MONO18B.
  TXT_QR_END, TXT_QR_COD,
  // T006 2e: endereco do QR do login (login/app.css `.end`): JetBrains Mono 500 19 no Android;
  // fora dele igual a TXT_MONO19 (400).
  TXT_LOGIN_END,
  // T006 passo 2c (so Android; text.c ESTILOS, textvar_i.h / textvar_m.h): variantes dos estilos
  // legados por tela. TXT_VI_* = Inter texto, TXT_VM_* = Montserrat; mesmo corpo (menos o "+8%"
  // da InterDisplay nos TXT_AJ_*/TXT_V2_*) e o peso do CSS do prototipo.
  TXT_RM_19S,      // = TXT_R8_19S em Montserrat (menus de acao); em todas as plataformas
#ifdef NV_TXT_TELAS
  TXT_VI_ILHA_SUB, TXT_VI_ILHA_HORA, TXT_VI_ILHA_ITEM, TXT_VI_G16B, TXT_VI_AJ_KBD,
  TXT_VI_ILHA_GENERO, TXT_VI_CAPTION2, TXT_VI_G21B, TXT_VI_G22M, TXT_VI_ILHA_APOIO,
  TXT_VI_MINI, TXT_VI_CALLOUT, TXT_VI_ILHA_META, TXT_VI_CAPTION, TXT_VI_TITULO3,
  TXT_VI_PAINEL_ITEM, TXT_VI_AJ_INSP, TXT_VI_AJ_ESTADO, TXT_VI_AJ_16B, TXT_VI_PG_ROTULO,
  TXT_VI_ROW_TITULO, TXT_VI_ILHA_SECAO, TXT_VI_ILHA_CORPO, TXT_VI_HEADLINE, TXT_VI_G26B,
  TXT_VI_AJ_SEG, TXT_VI_ILHA_TITULO, TXT_VI_ILHA_NOME, TXT_VI_TITULO2, TXT_VI_ILHA_SEG,
  TXT_VI_AJ_SUB, TXT_VI_AJ_TIT28, TXT_VI_G18R, TXT_VI_G18M, TXT_VI_G20B, TXT_VI_G23B,
  TXT_VI_G30B, TXT_VI_G30M, TXT_VM_ILHA_FORTE, TXT_VM_BODY, TXT_VM_TITULO3, TXT_VM_CALLOUT,
  TXT_VM_MINI, TXT_VM_AJ_CAPS13, TXT_VM_G28B, TXT_VM_AJ_TEXTO, TXT_VM_CAPTION2, TXT_VM_G26B,
  TXT_VM_ILHA_CORPO, TXT_VM_CAPTION, TXT_VM_G21B, TXT_VM_ILHA_NOME, TXT_VM_LOG_T34,
  TXT_VM_DET_META2, TXT_VM_HERO_SIN, TXT_VM_HERO_META, TXT_VM_ILHA_SUB, TXT_VM_ILHA_HORA,
  TXT_VM_HEADLINE, TXT_VM_G19M, TXT_VM_G23B, TXT_VM_G16B, TXT_VM_PLR_CORPO, TXT_VM_TITULO2,
  TXT_VM_G30B, TXT_VM_G20B, TXT_VM_ILHA_TITULO, TXT_VM_G18R, TXT_VM_ILHA_SECAO,
  TXT_VM_ILHA_APOIO, TXT_VM_ILHA_GENERO, TXT_VM_ILHA_PERGUNTA, TXT_VM_ILHA_TEXTO,
  TXT_VM_PG_ROTULO, TXT_VM_ILHA_SEG, TXT_VM_ILHA_NUM, TXT_VM_V2_KICK, TXT_VM_G14B, TXT_VM_G20M,
  TXT_VM_V2_LN_B, TXT_VM_AJ_NUM58, TXT_VM_V2_LN, TXT_VM_ILHA_HORA_L, TXT_VM_G18M, TXT_VM_G22M,
  TXT_VM_V2_KBD18, TXT_VM_DET_BOTAO, TXT_VM_ILHA_META, TXT_VM_PG_FIM, TXT_VM_PAINEL_ITEM,
  TXT_VM_CW_TITULO,
  TXT_VI_ILHA_INICIAL, TXT_VI_ILHA_NUM,   // salvospainel.c (Inter)
  TXT_VM_G23B_B, TXT_VM_G21B_B, TXT_VM_CAPTION2_M, TXT_VM_ILHA_FORTE_M,   // 2d: pesos do CSS por elemento (Montserrat)
  TXT_VM_CARTAO_T,   // T013: titulo do cartao da sessao (redesign-v3 :281), Montserrat 600 22
  // T015 (qrp `.tk b`, a tecla do aviso "CH+ desfaz"): Inter 700 16. Dentro de NV_TXT_TELAS (como o
  // harness Linux o liga) para o valor do enum ser o mesmo nos arquivos com e sem NV_ANDROID.
  TXT_R8_16B,
  // T015 R5 (qrp `.tk`, "desfaz" do aviso): Inter 500 21 (TXT_R8_21M e Montserrat; nao mexer nele).
  TXT_R8_21MI,
#endif
#ifdef NV_ANDROID
  // T022: valor `<b>` do painel Grande do medidor (redesign-v3 :261): Montserrat 700 19, com o mesmo plano
  // de referencia (19 px do Chromium) do TXT_RM_19M. Estilo proprio para nao tocar nos outros 700 19.
  TXT_RB_19,
  // T022: rotulo do painel Grande (redesign-v3 :261): Montserrat 500 19, plano de referencia com o
  // kerning (GPOS) do Chromium ("Te" de "Texturas"). O TXT_RM_19M nao muda.
  TXT_RL_19,
  // T016 (menu do episodio e painel de notas, v7 `pendentes/v7/index.html`): Montserrat nos pesos do
  // CSS. EP_NOTA92 = `.nbig` 800 92 (:1149); EP_16S = rotulo "NOTA DO TRAKT" e linhas das barras 600 16
  // (:1149, :1150); EP_17M = linha de apoio `.mnm` 500 17 (:1144); EP_14S = contagem `.cnt` 600 14 (:199);
  // EP_15S = chips `.sl` e teclas `.kch` 600 15 (:136, :202).
  TXT_EP_NOTA92, TXT_EP_16S, TXT_EP_17M, TXT_EP_14S, TXT_EP_15S,
  // T016 rodada 2 (cartao de comentario do painel de notas, v7 :1155-1157): EP_16M = "ha N dias" e rodape 500 16.
  TXT_EP_16M,
  // T008 R3 (qrp `COMP`, index.html:450): endereco do QR compacto de leitura, `.end` com font-size 20: JetBrains Mono 500 20.
  TXT_QR_END20,
  // T009 R1 (gaveta do player, redesign-v8 g9.js/g9.css): Montserrat nos pesos e corpos do CSS. GV_26B = hora e nome
  // do cabecalho (700 26); GV_21M = contagem do cabecalho (500 21); GV_16B = sigla do quadrado e titulo do filme
  // (700 16); GV_24S = nome da linha `.t` (600 24); GV_19M = linha de baixo `.s` (500 19); GV_22S = `.stp`
  // "<  1x  >" (600 22); GV_22B = o valor `<b>` do `.stp` (700 22); GV_18S = abas `.sg b` (600 18); GV_26S = o chevron de
  // "Todas as legendas" (600 26).
  // Faixa contigua GV_26B..GV_14B: text.c os poe fora do piso de 18 px do Tamanho da interface (como os TXT_EP_*).
  TXT_GV_26B, TXT_GV_21M, TXT_GV_16B, TXT_GV_24S, TXT_GV_19M, TXT_GV_22S, TXT_GV_18S, TXT_GV_26S, TXT_GV_22B,
  // T009 R2 (Episodios no player, redesign-v8 `index.html` :86-107 e :934-944): GV_24B = titulo do menu do episodio (700 24);
  // GV_18M = o apoio dele (500 18); GV_23S = a frase da confirmacao `.vmok` (600 23); GV_19S = a aba da temporada
  // `.tab` (600 19); GV_14B = `.kick2` (700 14). Dentro da mesma faixa contigua (sem o piso de 18 px).
  TXT_GV_24B, TXT_GV_18M, TXT_GV_23S, TXT_GV_19S, TXT_GV_14B,
#endif
  TXT_NFONTES
} TxtEstilo;
// Estilo SEM familia forcada para as amostras de familia do seletor de fonte da legenda (faixas.c),
// que desenham cada familia na propria fonte: nao e remapeado por textvar_*.h.
enum { TXT_G30B_AMOSTRA = TXT_G30B };

// Faixa do tamanho de legenda em % (a mesma que TXT_LEG_50..TXT_LEG_300
// codifica de 10 em 10). Unica fonte dos limites: quem grava, quem cicla,
// quem desenha e a segunda legenda clampeiam por aqui.
#define TXT_LEG_PCT_MIN 50
#define TXT_LEG_PCT_MAX 300

// w/h em unidades de layout. pw/ph = tamanho da textura em pixels, preenchido
// so para linhas da camada ampliada (gfx_escala); 0 no caminho normal.
typedef struct { GLuint tex; int w, h; int pw, ph; } TxtLinha;

// A selecao de interface e legenda usa IDs compartilhados, mas preferencias
// independentes. Preserve os IDs legados: ficam gravados em dados existentes.
typedef enum {
  TXT_FAMILIA_INTER = 0,
  TXT_FAMILIA_LG,
  TXT_FAMILIA_DROID,
  TXT_FAMILIA_MONTSERRAT,
  TXT_FAMILIA_ROBOTO,
  TXT_FAMILIA_ATKINSON,
  TXT_FAMILIA_JETBRAINS,
  TXT_FAMILIA_N
} TxtFamilia;

extern const char *const TXT_FAMILIAS_PT[TXT_FAMILIA_N];

// A interface e a legenda mantem preferencias independentes. A familia da
// interface afeta somente txt_linha()/os blocos e invalida as texturas de
// texto quando muda; chamadas txt_linha_familia continuam usando a familia
// que o chamador escolheu para a legenda.
void txt_definir_fonte_interface(TxtFamilia familia);
TxtFamilia txt_fonte_interface(void);
// Aviso de memoria: esvazia a grade de linhas rasterizadas (texturas de texto),
// que voltam a existir sob demanda. So o fio de desenho chama.
void txt_aliviar(void);
// CORPO E PESO de um estilo, para teste e diagnostico (o desenho nao usa).
void txt_estilo_medidas(TxtEstilo estilo, int *corpo, int *peso);
// Que fonte desenharia a linha `s` no estilo dado, em texto ("principal",
// "inter", "reserva:CJK:/caminho"). Para teste e diagnostico; NULL = nenhuma.
// Linha de legenda ja quebrada -> ordem visual, arabe moldado so se a fonte tem
// as formas de apresentacao (bidi.c). Devolve como bidi_visual_utf8.
int txt_bidi_legenda(TxtFamilia familia, TxtEstilo estilo, const char *in, char *out, size_t tam);
const char *txt_fonte_da_linha(TxtFamilia familia, TxtEstilo estilo, const char *s);
// O texto VISUAL que a linha desenharia (arabe/hebraico moldado e em ordem da
// direita para a esquerda; latim igual a `s`), em quantas corridas de fonte
// (a reserva arabe nao tem latim: o resto sai da fonte da interface) e, no
// retorno, quantos caracteres ficam sem glifo (o quadradinho). -1 sem fonte.
// Para o teste e o diagnostico.
int txt_visual_da_linha(TxtFamilia familia, TxtEstilo estilo, const char *s,
                        char *out, size_t tam, int *nCorridas);

// Instrumentacao: quantas linhas foram RASTERIZADAS (nao vieram do cache) no
// quadro e quanto tempo isso custou. Rasterizar texto e a operacao mais cara
// que acontece dentro de um quadro, e sem contador nao da para saber se um
// jank veio dai ou do upload de textura.
extern int    txt_rasterizadas;
// Despejos do cache de linhas. Diferente de zero com a tela parada = a tabela
// nao cabe no que a tela desenha, e o texto pisca.
extern int    txt_despejos;
extern double txt_ms;
// Linhas recusadas por falta de orcamento de rasterizacao (voltaram vazias).
// Leia a diferenca antes/depois de desenhar um bloco: zero = o bloco esta
// inteiro na tela; diferente de zero = ainda faltam linhas (proximo quadro).
extern int    txt_pendentes;
// Largura em unidades de layout que txt_linha() daria, SEM rasterizar nem
// gastar orcamento. Para medir/quebrar texto; nao desenha nada.
int  txt_largura(TxtEstilo estilo, const char *s);

// `dirRecursos` e a pasta que contem fonts/. No aparelho e a pasta do app; no
// Mac, a pasta do pacote — sem esse parametro a fonte so era procurada ao lado
// do executavel, e rodar local caia direto no fallback.
// `escala` e a razao entre o buffer e o canvas de layout (2 numa TV 4K, 1 em
// 1080p). As fontes sao abertas nesse tamanho e a linha devolvida continua
// medindo em unidades de layout — ver text.c.
int  txt_iniciar(const char *dirRecursos, float escala);
void txt_encerrar(void);

// Devolve linha cacheada. Cor em 0..255. Nunca devolve NULL; em falha, w/h = 0.
// Zera o orcamento de rasterizacao do quadro. Chamar uma vez por quadro, antes
// de desenhar; sem isso o orcamento se esgota e o texto some.
void txt_novo_quadro(void);

TxtLinha txt_linha(TxtEstilo estilo, const char *s, int r, int g, int b, int a);

// Igual a txt_linha, mas escolhe uma familia explicita. Usado pela legenda
// para manter sua preferencia independente da interface. Familia indisponivel
// cai no fallback ativo e registra o problema uma vez no log.
TxtLinha txt_linha_familia(TxtEstilo estilo, const char *s, int r, int g,
                           int b, int a, TxtFamilia familia);

// Linha que NUNCA passa de `maxW`: corta por palavra (ou por caractere, se uma
// palavra so ja estourar) e fecha com "…". Conteudo que vem de fora (nome de
// addon, genero do TMDB) nao tem comprimento garantido, e sem corte ele invade
// a coluna vizinha — foi o que apareceu no Top 10 e na folha de faixas.
TxtLinha txt_linha_corta(TxtEstilo estilo, const char *s, int r, int g, int b,
                         int a, float maxW);
TxtLinha txt_linha_corta_familia(TxtEstilo estilo, const char *s, int r, int g,
                                 int b, int a, float maxW, TxtFamilia familia);

// ENFASE, so para a legenda ASS. Negrito e italico aqui sao SINTETICOS (o
// pacote nao embarca face italica); ver a nota longa em linhaFamilia, em
// text.c. Para o resto do app o peso continua vindo do estilo, que e um
// arquivo de fonte de verdade — nao use isto para dar negrito a um titulo.
#define TXT_ENF_NEGRITO 1
#define TXT_ENF_ITALICO 2
TxtLinha txt_linha_corta_enfase(TxtEstilo estilo, const char *s, int r, int g,
                                int b, int a, float maxW, TxtFamilia familia,
                                int enfase);

// Desenha no canto superior esquerdo (x,y).
void txt_desenhar(TxtLinha l, float x, float y);
void txt_desenhar_alpha(TxtLinha l, float x, float y, float alpha);
void txt_desenhar_peso(TxtLinha l, float x, float y, float alpha, float peso);
// Borda da legenda (b = textura na cor da borda): 1 = contorno opaco nas 8
// direcoes, 2 = sombra deslocada. Desenhar ANTES do texto.
void txt_desenhar_borda(TxtLinha b, float x, float y, int borda, float alpha);
// Multiplica so o RGB da textura (0..1); preserva o alpha e o encaixe no pixel.
void txt_desenhar_tom(TxtLinha l, float x, float y, float cr, float cg, float cb, float alpha);

// Desenha com ESPACAMENTO entre letras (tracking) e devolve a largura total.
// SDL_ttf nao tem tracking, e o titulo da pagina do tvOS depende dele: sem o
// espacamento largo o mesmo texto em maiusculas fica com cara de grito, nao de
// cabecalho. Passe x = -1 para so medir, sem desenhar.
float txt_tracking(TxtEstilo estilo, const char *s, int r, int g, int b,
                   float x, float y, float alpha, float tracking);

// TEXTO VIVO: desenha `s` glifo a glifo, cada caractere uma linha de UMA letra
// rasterizada em BRANCO e tintada na hora (o GFX_TEXTO pega a cor no uniforme,
// nao no RGB da textura). Para o texto que muda com o relogio da cena — tempo
// do seek, percentuais, o IP sendo digitado: um valor novo reusa glifos que ja
// estao no cache em vez de rasterizar + subir uma textura nova (~2,4 ms na C9,
// medido) no meio da rolagem. Perde o kerning ENTRE caracteres, o que nao
// aparece em digitos e selos curtos; frase com palavra vai em txt_linha.
void txt_glifos(TxtEstilo estilo, const char *s, int r, int g, int b,
                float x, float y, float alpha);
// A largura do que txt_glifos desenharia, SEM desenhar: quem centra o texto
// vivo tem de medir do mesmo jeito que desenha.
float txt_glifos_largura(TxtEstilo estilo, const char *s);

// Desenha texto QUEBRADO em linhas que cabem em `larg`, devolvendo a altura
// usada. Sem isso, qualquer texto de tamanho variavel (sinopse de episodio,
// nome de titulo) vaza para a coluna vizinha — nao existe "escrever curto o
// suficiente" quando o conteudo vem de fora.
// Tamanho em bytes do proximo TOKEN de uma quebra de linha que comeca em `s` (0 se
// `s` acaba, ou comeca em espaco ou \n): a palavra ate o espaco, ou UM caractere
// CJK com a pontuacao que nao pode abrir linha. Quem quebra texto por conta
// propria (agendaui.c) usa isto em vez de procurar o espaco, senao japones e
// chines viram uma "palavra" so e estouram a coluna. Ao juntar tokens, so poe
// espaco entre dois que vinham separados por espaco no texto.
size_t txt_token_tam(const char *s);

// Com alpha = 0, os blocos so medem: mesma quebra, sem rasterizacao nem GL.
float txt_bloco(TxtEstilo estilo, const char *s, int r, int g, int b,
                float x, float y, float larg, float leading, float alpha, int maxLinhas);

// Igual a txt_bloco, mas indica com reticencias quando `maxLinhas` omite texto.
// Uma palavra maior que a linha tambem e cortada com reticencias sem estourar
// a largura. maxLinhas <= 0 mantem o comportamento sem limite de linhas.
float txt_bloco_corta(TxtEstilo estilo, const char *s, int r, int g, int b,
                      float x, float y, float larg, float leading,
                      float alpha, int maxLinhas);

// Mesmo bloco, mas ALINHADO A DIREITA: cada linha termina em `xDir`. Os
// creditos do canto inferior direito precisam disso — alinhados a esquerda,
// eles ficam com a borda picotada contra a margem do cartao.
float txt_bloco_dir(TxtEstilo estilo, const char *s, int r, int g, int b,
                    float xDir, float y, float larg, float leading,
                    float alpha, int maxLinhas);

#endif
