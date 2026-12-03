// O CARTAO CENTRAL (World 03/12/2026, Grupo 5 · 5, aprovado em 29/11).
//
// So para eventos do app inteiro: o app fechou sozinho, o relatorio do
// diagnostico, a atualizacao instalada. O icone fica a esquerda, o titulo e a
// explicacao ao lado, os botoes embaixo. O RESULTADO APARECE NO PROPRIO
// CARTAO, sem outro aviso por cima:
//   - Enviando: a frase e um fio de progresso correndo na base;
//   - Sucesso: ✓ e uma frase; o cartao encolhe e fecha sozinho (1,6 s);
//   - Erro: a causa, o que continua guardado e "Tentar de novo / Fechar";
//   - Cancelar (Voltar): fecha sem aviso.
//
// Um cartao por vez. Quem abre e o dono do evento; o desenho e o teclado
// passam por avisos.c (avisos_desenhar / avisos_evento), que estao de pe em
// todas as telas de dentro do app. Fora do player.
#ifndef NV_CARTCENTRAL_H
#define NV_CARTCENTRAL_H
#include <SDL2/SDL.h>

enum { CC_PERGUNTA = 0, CC_ENVIANDO, CC_OK, CC_ERRO };
// `acao` recebe o botao (0 ou 1) em CC_PERGUNTA, CC_TENTAR no "Tentar de
// novo" do erro e CC_FECHOU quando o cartao some (Fechar, Voltar ou o fim do
// sucesso) — uma vez so.
enum { CC_TENTAR = 10, CC_FECHOU = 11 };

typedef struct {
  const char *icone;        // "aj_..." (o do evento)
  const char *titulo;
  const char *texto;
  int nBotoes;              // 1 ou 2 (0 = so o estado)
  const char *botao[2];     // rotulos ja traduzidos; o primeiro e o principal
  void (*acao)(int i, void *u);
  void *u;
} CartCentral;

void cartcentral_abrir(const CartCentral *c);   // copia os textos
// Troca o estado no mesmo cartao. `titulo`/`texto` NULL mantem os atuais.
// Em CC_ERRO, `podeTentar` decide se ha "Tentar de novo". Em CC_OK, `ms` e
// quanto o ✓ fica antes de fechar (0 = 1,6 s).
void cartcentral_estado(int est, const char *titulo, const char *texto, int podeTentar, unsigned ms);
int  cartcentral_aberto(void);
int  cartcentral_estado_atual(void);
int  cartcentral_evento(const SDL_Event *e);   // 1 = consumiu
void cartcentral_desenhar(Uint32 agora);       // por ultimo, na tela inteira
#endif
