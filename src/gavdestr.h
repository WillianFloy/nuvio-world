// A GAVETA DESTRUTIVA (World 03/12/2026, Grupo 5 · 2, aprovado em 29/11 19:25).
//
// Toda acao que apaga ou desconecta deixa de ser "OK de novo" ou um popover:
// uma gaveta entra inteira pela direita (regra O3), com a hora e o assunto no
// cabecalho, a pergunta, o que FICA (✓) e o que SOME (✕). O foco comeca em
// Cancelar; a acao destrutiva exige SEGURAR OK por 1,2 s (o botao enche;
// soltar antes desiste). Ao concluir, ✓ no botao e a gaveta sai pela direita.
//
// Quem abre e a tela dona (Ajustes, Salvos, Guia...): ela chama
// gavdestr_evento antes do proprio tratamento e gavdestr_desenhar por ultimo.
#ifndef NV_GAVDESTR_H
#define NV_GAVDESTR_H
#include <SDL2/SDL.h>

typedef struct {
  const char *cab;        // o assunto no cabecalho ("Conta Nuvio", "Excluir categoria")
  const char *titulo;     // a pergunta ("Sair da conta nesta TV?")
  const char *fica;       // o que continua (✓); NULL = nada
  const char *some;       // o que deixa de existir (✕)
  const char *acao;       // o botao ("Segure OK para sair")
  const char *feito;      // depois de confirmar ("Saindo…", "Categoria excluída")
  void (*confirmar)(void *u);
  void *u;
} GavDestr;

void gavdestr_abrir(const GavDestr *g);   // copia os textos
int  gavdestr_aberta(void);               // 1 = na tela (abrindo, aberta ou saindo)
int  gavdestr_evento(const SDL_Event *e); // 1 = consumiu
void gavdestr_desenhar(Uint32 agora);      // na tela virtual (escala.h)

#endif
