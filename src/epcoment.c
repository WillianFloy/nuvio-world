#include "epcoment.h"
#include "ctxmenu.h"
#include "catalogo.h"
#include "extras.h"
#include "sinopse.h"
#include "descoberta.h"
#include "text.h"
#include "idioma.h"
#include "ajustes.h"
#include "js.h"
#include "notasui.h"
#include "anim.h"
#include "layout.h"
#include "ponteiro.h"
#include "tex_cache.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#ifdef NV_ANDROID
#include "textvar_m.h"   // T016: o painel de notas na Montserrat do v7, como o resto da pagina (so Android)
#include "idiomacod.h"   // idioma_maiusc_em: "NOTA DO TRAKT" em caixa alta
#include "v7.h"          // superficies do tom (v7_sup) e linha de 1 px
#include <math.h>
#endif

static char show[64];
static int temp, episodio, foco, dentro, quantidade, notaImdb, notaTmdb;
static float scroll;
static int filtro, cardCap;
static int rawIndex(int pos) {
  int n=extras_n_comentarios_ep();
  for (int i=0;i<n;i++) if (!filtro || extras_comentario_ep_nota(i)==filtro) {
    if (pos--==0) return i;
  }
  return -1;
}
// Byte ranges survive texture eviction. Rewrap only on content/font/width changes.
static struct Card {
  char texto[16384], data[80];
  unsigned short inicio[4], tamanho[4];
  int n, revelado;
  float comprimentos[4];
  float largura, escala;
  TxtFamilia familia;
} *cards;
static int reservar(void) {
  int n=extras_n_comentarios_ep();
  if (n>cardCap) {
    struct Card *v=realloc(cards,n*sizeof *v);
    if (!v) return 0;
    memset(v+cardCap,0,(n-cardCap)*sizeof *v); cards=v; cardCap=n;
  }
  return 1;
}

void epcoment_abrir(const char *imdb, int t, int e) {
  snprintf(show, sizeof show, "%s", imdb);
  temp = t; episodio = e; foco = dentro = 0;
  quantidade = -2; scroll = 0;
  filtro=0;
  if (cards) memset(cards, 0, cardCap*sizeof *cards);
  notaImdb = notaTmdb = 0;
  int item = cat_indice_por_imdb(show);
  for (int i = 0; item >= 0 && i < cat_n_episodios(item); i++) {
    const CatEp *ep = cat_episodio(item, i);
    if (ep && ep->temporada == t && ep->episodio == e) { notaImdb = ep->notaImdb; notaTmdb=ep->nota; break; }
  }
  if (ajustes_nota_episodio(EX_IMDB) && !notaImdb) {
    printf("[nuvio] episode IMDb %s S%dE%d: metadata has no per-episode IMDb rating\n", show, t, e);
    fflush(stdout);
  }
  extras_pedir_comentarios_ep(show, temp, episodio);
}
int epcoment_quantidade(void) {
  if (!extras_comentarios_ep_do(show, temp, episodio)) return -1;
  int total=extras_n_comentarios_ep(), n=0;
  if (!total && extras_comentarios_ep_carregando()) return -1;
  for (int i=0;i<total;i++) n += !filtro || extras_comentario_ep_nota(i)==filtro;
  return n;
}
void epcoment_atualizar(float dt) {
  // A previous episode's worker may still be finishing when this menu opens.
  if (!extras_comentarios_ep_do(show, temp, episodio) && !extras_comentarios_ep_carregando())
    extras_pedir_comentarios_ep(show, temp, episodio);
  int n=epcoment_quantidade();
  if (dentro && n>=0 && foco>=n-2 && extras_comentarios_ep_tem_mais()) extras_comentarios_ep_mais();
  reservar();
#ifdef NV_ANDROID
  scroll = ajustes_animacoes_reduzidas() ? foco * 186.0f : anim_mola(scroll, foco * 186.0f, dt, NV_MOLA_TELA);   // passo do v7 (:1153)
#else
  scroll = ajustes_animacoes_reduzidas() ? foco * 280.0f : anim_mola(scroll, foco * 280.0f, dt, NV_MOLA_TELA);
#endif
}
int epcoment_foco(void) { return dentro ? foco : -1; }
void epcoment_menu(void) { dentro = 0; }
int epcoment_entrar(void) { if (!extras_n_comentarios_ep()) return 0; dentro = 1; return 1; }
void comentario_abrir_inteiro(int indice) {
  if (indice < 0 || indice >= epcoment_quantidade()) return;
  char data[64];
  foco = indice;
  int visible=indice+1;
  indice = rawIndex(indice);
  if (indice < 0) return;
  desc_data_extenso(extras_comentario_ep_data(indice), data, sizeof data);
  sinopse_comentario(extras_comentario_ep_usuario(indice), extras_comentario_ep_texto(indice), data,
                    extras_comentario_ep_nota(indice), extras_comentario_ep_curtidas(indice),
                    extras_comentario_ep_respostas(indice), 0, visible, epcoment_quantidade());
}
int epcoment_evento(const SDL_Event *e) {
  SDL_Keycode k;
  if (!dentro || e->type != SDL_KEYDOWN) return 0;
  k = e->key.keysym.sym;
  // The menu is left of reviews. Cycle only ratings represented in the list.
  if (k == SDLK_LEFT) { epcoment_menu(); return 1; }
  if (k == SDLK_RIGHT) {
    if (!e->key.repeat) {
      int available[11] = {1};
      for (int i=0; i<extras_n_comentarios_ep(); i++) {
        int rating=extras_comentario_ep_nota(i);
        if (rating>=1 && rating<=10) available[rating]=1;
      }
      do { filtro = filtro ? filtro-1 : 10; } while (!available[filtro]);
      foco=0; scroll=0;
    }
    return 1;
  }
  if (k == SDLK_UP || k == SDLK_DOWN) {
    foco += k == SDLK_DOWN ? 1 : -1;
    if (foco >= epcoment_quantidade()) foco = epcoment_quantidade() - 1;
    if (foco < 0) foco = 0;
    return 1;
  }
  if (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) {
    if (!e->key.repeat) {
      int i=rawIndex(foco);
      if (i>=0 && reservar()) {
        if (extras_comentario_ep_spoiler(i) && !cards[i].revelado) cards[i].revelado=1;
        else comentario_abrir_inteiro(foco);
      }
    }
    return 1;
  }
  return 0; // Back belongs to the entire context menu, including fallback.
}
static void texto(TxtEstilo estilo, const char *s, float x, float y, float a) {
  txt_desenhar_alpha(txt_linha(estilo, s, 243, 242, 239, 255), x, y, a);
}
#ifdef NV_ANDROID
#define EPC_CORPO TXT_VM_G19M   // v7 :1157 `.ctx` 500 19 (o texto do comentario)
#else
#define EPC_CORPO TXT_ILHA_TEXTO
#endif
static void preparar(int i, float w) {
  const char *s = extras_comentario_ep_texto(i), *p;
  if (cards[i].n && cards[i].largura == w && cards[i].escala == gfx_escala() &&
      cards[i].familia == txt_fonte_interface() && !strcmp(cards[i].texto, s)) return;
  snprintf(cards[i].texto, sizeof cards[i].texto, "%s", s);
  cards[i].largura = w; cards[i].escala = gfx_escala(); cards[i].familia = txt_fonte_interface();
  cards[i].n = 0; p = cards[i].texto;
  while (*p && cards[i].n < 4) {
    char buf[16384]; size_t n = 0, quebra = 0;
    const char *inicio;
    while (*p == ' ' || *p == '\r') p++;
    if (!*p) break;
    inicio = p;
    while (*p && *p != '\n') {
      size_t k = 1;
      while (p[k] && ((unsigned char)p[k] & 0xc0) == 0x80) k++;
      if (n + k >= sizeof buf) break;
      memcpy(buf + n, p, k); buf[n + k] = 0;
      if (n && txt_largura(EPC_CORPO, buf) > w) break;
      if (*p == ' ') quebra = n;
      n += k; p += k;
    }
    if (*p && *p != '\n' && quebra) { n = quebra; p = inicio + quebra; }
    int j = cards[i].n++;
    cards[i].inicio[j] = (unsigned short)(inicio - cards[i].texto);
    cards[i].tamanho[j] = (unsigned short)n;
    memcpy(buf, inicio, n); buf[n] = 0;
    cards[i].comprimentos[j] = txt_largura(EPC_CORPO, buf);
    if (*p == '\n') p++;
    if (p == inicio && *p) p++;
  }
  if (*p && cards[i].n==4) cards[i].n=5;
  long long ms = js_ms_iso(extras_comentario_ep_data(i));
  int dias = ms ? (int)(((long long)time(NULL) - ms / 1000) / 86400) : 0;
  if (dias > 0) snprintf(cards[i].data, sizeof cards[i].data, i18n("há %d dias"), dias);
  else snprintf(cards[i].data, sizeof cards[i].data, "%s", i18n("Agora"));
}
static void focar(int i, int b) { (void)b; if (i >= 0 && i < epcoment_quantidade()) { foco = i; dentro = 1; } }
static void ativar(int i, int b) {
  (void)b; focar(i, 0);
  int raw=rawIndex(i);
  if (raw<0 || !reservar()) return;
  if (extras_comentario_ep_spoiler(raw) && !cards[raw].revelado) cards[raw].revelado=1;
  else comentario_abrir_inteiro(i);
}
void epcoment_desenhar(GfxRect r, float a) {
  ExEpNotas notas = {0}; char buf[120];
  int n = epcoment_quantidade();
#ifdef NV_ANDROID
  float x = r.x + 28, top = r.y + 262, w = r.w - 56;   // `.cms` top 262 (v7 :1153)
#else
  float x = r.x + 28, top = r.y + 270, w = r.w - 56;
#endif
  if (!reservar()) return;
  if (n >= 0) extras_notas_ep(&notas);
  int tmdb=extras_comentarios_ep_tmdb();
  if (notas.nota) snprintf(buf, sizeof buf, idioma_ponto_decimal(ajustes_idioma()) ? "%d.%d" : "%d,%d", notas.nota / 10, notas.nota % 10);
  else snprintf(buf, sizeof buf, "%s", "—");
  float ar,ag,ab; ajustes_acento(&ar,&ag,&ab);
#ifdef NV_ANDROID
  if (!tmdb) {
    // T016 (v7 :1149-1150). Bloco da nota: esquerda 28, topo 22, 200 de largura, centrado. `.nbig` 800 92 com
    // line-height 1 (a caixa tem 92), rotulo 600 16 a 2 px de espaco, #8d8d96, 6 abaixo.
    TxtLinha score = txt_linha(TXT_EP_NOTA92, buf, 242, 242, 244, 255);
    char rot[96];
    idioma_maiusc_em(ajustes_idioma(), rot, sizeof rot, i18n("Nota do Trakt"));
    txt_desenhar_alpha(score, x + (200.0f - (float)score.w) * .5f, r.y + 22.0f + (92.0f - (float)score.h) * .5f, a);
    { float lw = txt_tracking(TXT_EP_16S, rot, 141, 141, 150, -1, 0, 0, 2.0f);
      txt_tracking(TXT_EP_16S, rot, 141, 141, 150, x + (200.0f - lw) * .5f, r.y + 22.0f + 92.0f + 6.0f, a, 2.0f); }
    int total=0;
    for (int k=1;k<=10;k++) total+=notas.distribuicao[k];
    // As seis barras: linhas de 26 a partir do topo 22, esquerda 250; numero 22 de largura a direita, vao 12,
    // trilho de 10 (raio 5), percentual de 40 a direita, 600 16 #a9a9b1.
    float lx = r.x + 250.0f + 22.0f, tx0 = r.x + 250.0f + 22.0f + 12.0f, tx1 = r.x + r.w - 28.0f - 40.0f - 12.0f;
    int high=filtro>0 && filtro<5 ? filtro+5 : 10;
    for (int k=high;k>=high-5;k--) {
      float y=r.y+22+(high-k)*26;
      int selected=k==filtro;
      TxtLinha nk, pc;
      snprintf(buf,sizeof buf,"%d",k);
      // v7 :1150/:1182: a barra inteira em #a9a9b1 cheio (so o alpha da pagina); a do filtro ativo, #fff.
      nk=txt_linha(TXT_EP_16S,buf,selected?255:169,selected?255:169,selected?255:177,255);
      txt_desenhar_alpha(nk,lx-(float)nk.w,y+(26.0f-(float)nk.h)*.5f,a);
      gfx_cor((GfxRect){tx0,y+8,tx1-tx0,10},.5f,1,1,1,.08f*a);
      float share=total ? (float)notas.distribuicao[k]/total : 0;
      if (share>0) gfx_cor((GfxRect){tx0,y+8,(tx1-tx0)*share,10},.5f,selected?ar:158.0f/255.0f,selected?ag:160.0f/255.0f,selected?ab:168.0f/255.0f,a);
      snprintf(buf,sizeof buf,"%d%%",(int)(share*100+.5f));
      pc=txt_linha(TXT_EP_16S,buf,selected?255:169,selected?255:169,selected?255:177,255);
      txt_desenhar_alpha(pc,r.x+r.w-28.0f-(float)pc.w,y+(26.0f-(float)pc.h)*.5f,a);
    }
#else
  if (!tmdb) {
    float scoreW=220;
    TxtLinha score=txt_linha(TXT_AJ_NUM110,buf,243,242,239,255);
    float sx=x+(scoreW-score.w*.85f)*.5f;
    gfx_transformar(sx,r.y+44,.85f,0,0);
    txt_desenhar_alpha(score,sx,r.y+44,a);
    gfx_sem_transformar();
    int total=0;
    for (int k=1;k<=10;k++) total+=notas.distribuicao[k];
    // Show 10..5 to preserve the existing panel; shares include all ten buckets.
    float bx=x+266,bw=w-332;
    int high=filtro>0 && filtro<5 ? filtro+5 : 10;
    for (int k=high;k>=high-5;k--) {
      float y=r.y+22+(high-k)*28;
      int selected=k==filtro;
      snprintf(buf,sizeof buf,"%d",k);
      texto(TXT_G18M,buf,bx-18-txt_largura(TXT_G18M,buf),y,.85f*a);
      gfx_cor((GfxRect){bx,y+7,bw,12},.5f,1,1,1,.08f*a);
      float share=total ? (float)notas.distribuicao[k]/total : 0;
      if (share>0) gfx_cor((GfxRect){bx,y+7,bw*share,12},.5f,selected?ar:.65f,selected?ag:.67f,selected?ab:.71f,a);
      snprintf(buf,sizeof buf,"%d%%",(int)(share*100+.5f));
      texto(TXT_G18M,buf,x+w-txt_largura(TXT_G18M,buf),y,selected?a:.62f*a);
    }
#endif
  } else {
    texto(TXT_G28B,"TMDB",x,r.y+30,a);
    texto(TXT_ILHA_TEXTO,i18n("TMDB · reviews da série"),x,r.y+85,.8f*a);
  }
  // Bottom row: the title page's rating line on the left, keycaps on the right.
  // "→" shows the current filter, so the old separate chip is gone.
  if (filtro) snprintf(buf,sizeof buf,i18n("Nota %d/10"),filtro);
  else snprintf(buf,sizeof buf,"%s",i18n("Todas"));
#ifdef NV_ANDROID
  // T016 (v7 :1151): linha de top 196, itens centrados na altura de 28 das teclas `.kch` (600 15, pilula de
  // 28 com 12 de folga, vao de 8, #c9c9cf sobre branco a 7 %; com filtro, o acento a 30 % e texto branco).
  const char *keys[2][2]={{"→",buf},{"←",i18n("Menu")}};
  float kx=x+w;
  for (int i=0;i<2;i++) {
    TxtLinha ka=txt_linha(TXT_EP_15S,keys[i][0],255,255,255,255), kl=txt_linha(TXT_EP_15S,keys[i][1],255,255,255,255);
    float kw=12.0f+(float)ka.w+8.0f+(float)kl.w+12.0f, cc=(i==0 && filtro)?1.0f:201.0f/255.0f, cb=(i==0 && filtro)?1.0f:207.0f/255.0f;
    kx-=kw;
    if (i==0 && filtro) gfx_cor((GfxRect){kx,r.y+196,kw,28},.5f,ar,ag,ab,.30f*a);
    else gfx_cor((GfxRect){kx,r.y+196,kw,28},.5f,1,1,1,.07f*a);
    txt_desenhar_tom(ka,kx+12.0f,r.y+196.0f+(28.0f-(float)ka.h)*.5f,cc,cc,cb,a);
    txt_desenhar_tom(kl,kx+12.0f+(float)ka.w+8.0f,r.y+196.0f+(28.0f-(float)kl.h)*.5f,cc,cc,cb,a);
    kx-=8;
  }
  { float sfl[3];
    v7_sup(V7_SFL,&sfl[0],&sfl[1],&sfl[2]);
    v7_cor(v7_linha_px((GfxRect){x,r.y+248,w,1}),0,sfl[0],sfl[1],sfl[2],a);   // divisor em top 248 (:1152)
  }
#else
  const char *keys[2][2]={{"→",buf},{"←",i18n("Menu")}};
  float kx=x+w;
  for (int i=0;i<2;i++) {
    float kw=txt_largura(TXT_G18M,keys[i][0])+txt_largura(TXT_G18R,keys[i][1])+34;
    kx-=kw;
    if (i==0 && filtro) gfx_cor((GfxRect){kx,r.y+208,kw,30},.5f,ar,ag,ab,.28f*a);
    else gfx_cor((GfxRect){kx,r.y+208,kw,30},.5f,1,1,1,.07f*a);
    texto(TXT_G18M,keys[i][0],kx+12,r.y+211,.8f*a);
    texto(TXT_G18R,keys[i][1],kx+22+txt_largura(TXT_G18M,keys[i][0]),r.y+211,(i==0?.95f:.72f)*a);
    kx-=10;
  }
#endif
  if (!tmdb) {
    int cru[EX_NFONTES]={0}; unsigned char querer[EX_NFONTES]={0};
    cru[EX_TRAKT]=notas.nota*10; querer[EX_TRAKT]=1;
    cru[EX_IMDB]=notaImdb; querer[EX_IMDB]=ajustes_nota_episodio(EX_IMDB);
    cru[EX_TMDB]=notaTmdb*10; querer[EX_TMDB]=ajustes_nota_episodio(EX_TMDB);
#ifdef NV_ANDROID
    // T016 (v7 `.sl`, :136-137): chip de raio 7, branco a 7 %, 600 15 #e2e2e6, ponto de 6 a 9 da borda na cor
    // da marca, vao de 12; o do Trakt em "trakt NN%" como o v7 (a nota vem em decimos). Mesma ordem e filtro
    // dos Ajustes de antes.
    { static const int ordem[3]={EX_TRAKT,EX_IMDB,EX_TMDB};
      static const char *nome[3]={"trakt","IMDb","TMDB"};
      static const float cor[3][3]={{0xED/255.0f,0x1C/255.0f,0x24/255.0f},{0xE6/255.0f,0xC3/255.0f,0x6A/255.0f},{0xE5/255.0f,0x91/255.0f,0x7F/255.0f}};
      float cx=x;
      for (int q=0;q<3;q++) {
        int f=ordem[q], v=cru[f];
        char t[32];
        if (!querer[f] || v<=0) continue;
        if (q==0) snprintf(t,sizeof t,"%s %d%%",nome[q],v/10);
        else snprintf(t,sizeof t,"%s %d,%d",nome[q],v/10,v%10);
        TxtLinha l=txt_linha(TXT_EP_15S,t,226,226,230,255);
        float ch=24.0f;   // rodada 4: `.sl` do v7 = linha de 15 (18) + 3 + 3 = 24 (era l.h + 6 = 29)
        GfxRect c={cx,r.y+196.0f+14.0f-ch*.5f,21.0f+(float)l.w+10.0f,ch};
        if (cx+c.w>kx-4) break;
        gfx_cor(c,7.0f/ch,1,1,1,.07f*a);
        gfx_cor((GfxRect){c.x+9,c.y+ch*.5f-3,6,6},.5f,cor[q][0],cor[q][1],cor[q][2],a);
        txt_desenhar_alpha(l,c.x+21,c.y+(ch-(float)l.h)*.5f,a);
        cx+=c.w+12;
      } }
#else
    // World 03/12 (menu do episodio, ajustes finos): as notas no chip neutro
    // com o ponto na cor da marca, na ordem e com o filtro dos Ajustes.
    { static const int ordem[3]={EX_TRAKT,EX_IMDB,EX_TMDB};
      static const char *nome[3]={"Trakt","IMDb","TMDB"};
      static const float cor[3][3]={{.93f,.11f,.14f},{.96f,.77f,.09f},{.0f,.71f,.89f}};
      float cx=x;
      for (int q=0;q<3;q++) {
        int f=ordem[q], v=cru[f];
        char t[32];
        if (!querer[f] || v<=0) continue;
        snprintf(t,sizeof t,"%s %d,%d",nome[q],v/10,v%10);
        TxtLinha l=txt_linha(TXT_G18R,t,236,236,239,255);
        GfxRect c={cx,r.y+223-17,l.w+44.0f,34};
        if (cx+c.w>kx-10) break;
        gfx_cor(c,.5f,1,1,1,.08f*a);
        gfx_cor((GfxRect){c.x+14,c.y+14,6,6},.5f,cor[q][0],cor[q][1],cor[q][2],a);
        txt_desenhar_alpha(l,c.x+28,c.y+(34-l.h)*.5f,a);
        cx+=c.w+10;
      } }
#endif
  }
#ifndef NV_ANDROID
  gfx_cor((GfxRect){x, top - 16, w, 1}, 0, 1, 1, 1, .12f * a);
#endif
  if (n <= 0) {
    texto(TXT_ILHA_TEXTO, n < 0 ? i18n("Carregando comentários…") : filtro ? i18n("Nenhum comentário com esta nota.") : i18n("Nenhum comentário ainda."), x + 20, top + 34, .75f * a);
    if (extras_comentarios_ep_carregando()) texto(TXT_G18R,i18n("Carregando mais comentários…"),x+20,top+90,.7f*a);
    return;
  }
  if (quantidade != n) { quantidade = n; if (foco >= n) foco = 0; }
#ifdef NV_ANDROID
  { // T016 rodada 2 (v7 :1153-1158): `.cms` left 16, right 30, top 262, bottom 16; cartoes de 176 a cada 186,
    // raio 16, padding 18 20; o foco = fundo --sf3 com contorno branco de 3 px (fora do cartao).
    const float px = r.x + 16.0f, pw = r.w - 46.0f, ph = r.h - 262.0f - 16.0f, ch = 176.0f, pitch = 186.0f, lh = 19.0f * 1.45f;
    float sf3[3];
    v7_sup(V7_SF3, &sf3[0], &sf3[1], &sf3[2]);
    gfx_recorte(px - 4, top - 4, pw + 8, ph + 4);
    int pos=-1, total=extras_n_comentarios_ep();
    if (total > cardCap) total = cardCap;
    for (int i=0; i<total; i++) {
      if (filtro && extras_comentario_ep_nota(i)!=filtro) continue;
      pos++;
      float y = top + pos * pitch - scroll;
      if (y + ch < top - 4 || y > r.y + r.h) continue;
      preparar(i, pw - 40.0f);
      int ativo = dentro && foco == pos;
      GfxRect card = {px, y, pw, ch};
      if (ativo) {
        v7_cor(card, 16.0f, sf3[0], sf3[1], sf3[2], a);
        v7_anel((GfxRect){px - 3, y - 3, pw + 6, ch + 6}, 19.0f, 3.0f, 1, 1, 1, a);
      }
      if (y >= top - 0.5f && y + ch <= top + ph)
        ponteiro_alvo(card.x, card.y, card.w, card.h, focar, ativar, pos, 0);
      const char *user = extras_comentario_ep_usuario(i);
      char inicial[8] = "?"; size_t k = 1;
      if (*user) { while (user[k] && ((unsigned char)user[k] & 0xc0) == 0x80 && k < 7) k++; memcpy(inicial, user, k); inicial[k] = 0; }
      int nota = extras_comentario_ep_nota(i);
      float ix = px + 20.0f, iy = y + 18.0f, right = px + pw - 20.0f, notaW = 0;
      TxtLinha tn = {0}, tdata = txt_linha(TXT_EP_16M, cards[i].data, 141, 141, 150, 255);
      if (nota) {
        // O Montserrat nao tem o glifo "♥" (o texto o descartava): o coracao e o icone aj_heart de 18 px
        // na mesma cor, 5 antes do "N/10" (v7 :1156 `♥ 8/10` 700 19 #ff4e6c).
        snprintf(buf, sizeof buf, "%d/10", nota);
        tn = txt_linha(TXT_RB_19, buf, 255, 78, 108, 255);
        notaW = 18.0f + 5.0f + (float)tn.w;
      }
      TxtLinha tu = txt_linha_corta(TXT_VM_G20B, user, 242, 242, 244, 255, right - notaW - 12.0f - (ix + 42.0f + 12.0f));
      float rowH = fmaxf(42.0f, (float)(tu.h + tdata.h));
      // avatar 42, gap 12, nome (600 20) sobre a data (500 16 #8d8d96); a nota (700 19 #ff4e6c) a direita
      // cores do avatar do v7 (:1153-1158): #5a7dff, #2fbf71, #e0a040, na ordem do comentario (i % 3)
      { static const float av[3][3] = { { 90.0f / 255.0f, 125.0f / 255.0f, 1.0f },
                                        { 47.0f / 255.0f, 191.0f / 255.0f, 113.0f / 255.0f },
                                        { 224.0f / 255.0f, 160.0f / 255.0f, 64.0f / 255.0f } };
        v7_cor((GfxRect){ix, iy + (rowH - 42.0f) * .5f, 42, 42}, 21.0f, av[i % 3][0], av[i % 3][1], av[i % 3][2], a); }
      { TxtLinha ti = txt_linha(TXT_RB_19, inicial, 255, 255, 255, 255);
        txt_desenhar_alpha(ti, ix + (42.0f - (float)ti.w) * .5f, iy + (rowH - (float)ti.h) * .5f, a); }
      { float by = iy + (rowH - (float)(tu.h + tdata.h)) * .5f;
        txt_desenhar_alpha(tu, ix + 54.0f, by, a);
        txt_desenhar_alpha(tdata, ix + 54.0f, by + (float)tu.h, a); }
      if (nota) {
        gfx_icone((GfxRect){right - notaW, iy + (rowH - 18.0f) * .5f, 18, 18}, "aj_heart", 1.0f, 78.0f / 255.0f, 108.0f / 255.0f, a);
        txt_desenhar_alpha(tn, right - (float)tn.w, iy + (rowH - (float)tn.h) * .5f, a);
      }
      // texto: margin-top 12, 500 19/1.45 #d6d6dc, no maximo duas linhas (max-height 56)
      float ty0 = iy + rowH + 12.0f;
      int hidden = extras_comentario_ep_spoiler(i) && !cards[i].revelado;
      int linhas = cards[i].n < 2 ? cards[i].n : 2;
      for (int j = 0; j < linhas; j++) {
        char l[16384]; int len = cards[i].tamanho[j];
        memcpy(l, cards[i].texto + cards[i].inicio[j], len); l[len] = 0;
        if (j == 1 && cards[i].n > 2) snprintf(l + len, sizeof l - len, "…");
        float ly = ty0 + j * lh;
        if (hidden) {
          float width = cards[i].comprimentos[j];
          for (int b = 0; b < 3; b++) gfx_cor((GfxRect){ix - b, ly + lh * .5f - 4.5f - b * 2, width + b * 2, 9 + b * 4}, .5f, .75f, .76f, .79f, .08f * a);
        } else {
          TxtLinha tl = txt_linha(EPC_CORPO, l, 214, 214, 220, 255);
          txt_desenhar_alpha(tl, ix, ly + (lh - (float)tl.h) * .5f, a);
        }
      }
      // rodape: margin-top 10, 500 16 #8d8d96, vao de 18; "ponto de spoiler" #f5b942
      { float fy = ty0 + linhas * lh + 10.0f, fx = ix;
        snprintf(buf, sizeof buf, "%d", extras_comentario_ep_curtidas(i));
        TxtLinha tc = txt_linha(TXT_EP_16M, buf, 141, 141, 150, 255);
        gfx_icone((GfxRect){fx, fy + ((float)tc.h - 16.0f) * .5f, 16, 16}, "aj_heart", 141.0f/255.0f, 141.0f/255.0f, 150.0f/255.0f, a);
        txt_desenhar_alpha(tc, fx + 16.0f + 5.0f, fy, a);
        fx += 16.0f + 5.0f + (float)tc.w + 18.0f;
        gfx_icone((GfxRect){fx, fy + ((float)tc.h - 18.0f) * .5f, 18, 18}, "aj_message-square", 141.0f/255.0f, 141.0f/255.0f, 150.0f/255.0f, a);
        snprintf(buf, sizeof buf, "%d", extras_comentario_ep_respostas(i));
        TxtLinha tr = txt_linha(TXT_EP_16M, buf, 141, 141, 150, 255);
        txt_desenhar_alpha(tr, fx + 18.0f + 6.0f, fy, a);
        fx += 18.0f + 6.0f + (float)tr.w + 18.0f;
        if (hidden) txt_desenhar_alpha(txt_linha_corta(TXT_EP_16M, i18n("Spoiler — OK para revelar"), 245, 185, 66, 255, right - fx), fx, fy, a);
      }
    }
  }
#else
  gfx_recorte(x - 4, top - 4, w + 8, r.h - 290);
  // The worker may append a page after reservar(): draw only reserved cards.
  int pos=-1, total=extras_n_comentarios_ep();
  if (total > cardCap) total = cardCap;
  for (int i=0; i<total; i++) {
    if (filtro && extras_comentario_ep_nota(i)!=filtro) continue;
    pos++;
    float y = top + pos * 280 - scroll;
    float h = 280;
    if (y + h < top || y > r.y + r.h) continue;
    preparar(i, w - 44);
    int ativo = dentro && foco == pos;
    float ca = a * (foco == pos ? 1 : .65f);
    GfxRect card = {x, y, w, h};
    if (ativo) {
      gfx_cor(card, 18 / h, .21f, .216f, .235f, a);

    }
    if (y >= top && y + h <= r.y + r.h - 20)
      ponteiro_alvo(card.x, card.y, card.w, card.h, focar, ativar, pos, 0);
    const char *user = extras_comentario_ep_usuario(i);
    char inicial[8] = "?"; size_t k = 1;
    if (*user) { while (user[k] && ((unsigned char)user[k] & 0xc0) == 0x80 && k < 7) k++; memcpy(inicial, user, k); inicial[k] = 0; }
    gfx_cor((GfxRect){x + 24, y + 28, 44, 44}, .5f, i % 2 ? .15f : .35f, i % 2 ? .65f : .47f, i % 2 ? .43f : .98f, ca);
    texto(TXT_G21B, inicial, x + 37, y + 36, ca);
    txt_desenhar_alpha(txt_linha_corta(TXT_G21B, user, 243, 242, 239, 255, w - 220), x + 82, y + 24, ca);
    texto(TXT_G18R, cards[i].data, x + 82, y + 53, .6f * ca);
    int nota = extras_comentario_ep_nota(i);
    if (nota) {
      snprintf(buf, sizeof buf, "♥ %d/10", nota);
      txt_desenhar_alpha(txt_linha(TXT_G21B, buf, 255, 78, 108, 255), x + w - 105, y + 40, ca);
    }
    int hidden = extras_comentario_ep_spoiler(i) && !cards[i].revelado;
    for (int j = 0; j < cards[i].n && j < 4; j++) {
      char l[16384]; int len = cards[i].tamanho[j];
      memcpy(l, cards[i].texto + cards[i].inicio[j], len); l[len] = 0;
      if (j == 3 && j + 1 < cards[i].n) snprintf(l + len, sizeof l - len, "…");
      float ty = y + 94 + j * 31;
      // Conceal every glyph with soft overlapping strokes; no spoiler texture is exposed.
      if (hidden) {
        float width = cards[i].comprimentos[j];
        for (int b = 0; b < 3; b++) gfx_cor((GfxRect){x + 24 - b, ty + 7 - b * 2, width + b * 2, 9 + b * 4}, .5f, .75f, .76f, .79f, .08f * ca);
      } else texto(TXT_ILHA_TEXTO, l, x + 24, ty, .87f * ca);
    }
    snprintf(buf, sizeof buf, "♥ %d", extras_comentario_ep_curtidas(i));
    texto(TXT_G18R, buf, x + 24, y + h - 44, .58f * ca);
    gfx_icone((GfxRect){x + 116, y + h - 42, 19, 19}, "aj_message-square", 1, 1, 1, .58f * ca);
    snprintf(buf, sizeof buf, "%d", extras_comentario_ep_respostas(i));
    texto(TXT_G18R, buf, x + 142, y + h - 44, .58f * ca);
  }
#endif
  gfx_sem_recorte();
  if (extras_comentarios_ep_carregando()) {
    gfx_cor((GfxRect){x,r.y+r.h-44,w,34},.5f,.08f,.085f,.10f,a);
    texto(TXT_G18R,i18n("Carregando mais comentários…"),x+16,r.y+r.h-39,.85f*a);
  }
#ifdef NV_ANDROID
  // v7 :1158: right 14, largura 4, top 262, trilho de 360 a .12 e a barra branca.
  float track = 360.0f, thumb = track / n, bx = r.x + r.w - 18.0f;
  gfx_cor((GfxRect){bx, top, 4, track}, 2 / track, 1, 1, 1, .12f * a);
  float fraction = n > 1 ? foco / (float)(n - 1) : 0;
  gfx_cor((GfxRect){bx, top + fraction * (track - thumb), 4, thumb}, 2 / thumb, 1, 1, 1, a);
#else
  float track = r.h - 298, thumb = track / n;
  gfx_cor((GfxRect){r.x + r.w - 16, top, 4, track}, 2 / track, 1, 1, 1, .14f * a);
  float fraction = n > 1 ? foco / (float)(n - 1) : 0;
  gfx_cor((GfxRect){r.x + r.w - 16, top + fraction * (track - thumb), 4, thumb}, 2 / thumb, 1, 1, 1, .9f * a);
#endif
}
