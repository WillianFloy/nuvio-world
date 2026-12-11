// O BLOCO DO QR (World 03/12/2026, Grupo 7 · linguagem comum, aprovada 11:56).
//
// Uma peca so, usada em todos os lugares com QR Code e repetida no site, para
// a pessoa reconhecer na TV o que ve no celular e vice-versa:
//   - o QR num LADRILHO CLARO, com a zona de silencio dentro e cantos de 18;
//   - em volta, um contorno fino que ESVAZIA com o tempo (o endereco vale
//     5 minutos); no ultimo minuto fica ambar;
//   - o ENDERECO curto embaixo, em fonte de largura fixa;
//   - TRES PASSOS iguais na TV e no site (Aponte a camera · Digite no celular
//     · Pronto na TV), o atual aceso;
//   - uma LINHA DE ESTADO com um ponto: branco pulsando (esperando), azul-
//     acinzentado (celular conectado), verde (deu certo), ambar (atencao),
//     vermelho so para erro.
// A versao COMPACTA (QR so de leitura: atualizacao, notícia, Home vazia,
// novidades) tem o QR, o endereco e uma frase, sem anel e sem passos.
#ifndef NV_QRBLOCO_H
#define NV_QRBLOCO_H
#include "gfx.h"

enum { QRB_ESPERANDO = 0, QRB_CONECTADO, QRB_OK, QRB_ATENCAO, QRB_ERRO };

typedef struct {
  const char *texto;      // o que o QR leva (a URL inteira)
  const char *endereco;   // o endereco curto em texto; NULL = o texto sem "http(s)://"
  int compacto;           // 1 = so leitura (sem anel e sem passos)
  int passo;              // 0..2: o passo aceso (fora do compacto)
  int estado;             // QRB_*
  const char *frase;      // a linha de estado (ou, no compacto, a frase)
  float validade;         // 0..1 do tempo que resta; < 0 = sem anel
  int semPassos;          // 1 = sem os tres passos (quando o dono ja explica)
  float largura;          // a largura do texto embaixo do QR (0 = a do QR com folga); passos estreitos empilham
#ifdef NV_ANDROID
  unsigned int imagemTex; // T008: o QR OFICIAL em imagem (Ko-fi, Discord), no lugar do gerado; 0 = gerar de `texto`
  int centro;             // T008: o endereco e a frase centrados no ladrilho (o compacto do apoio)
#endif
} QrBloco;

// Desenha com o canto de cima em (x, y); `lado` e o lado do ladrilho. Com x <
// -9000 so mede. Devolve a altura.
float qrbloco_desenhar(const QrBloco *b, float x, float y, float lado, float a);
// Os passos e a linha de estado sozinhos (quando o QR fica numa coluna e o
// texto em outra). Devolve a altura.
float qrbloco_passos(int passo, float x, float y, float w, float a);
float qrbloco_estado(int estado, const char *frase, float x, float y, float w, float a);
#ifdef NV_ANDROID
// So o ladrilho (fundo, QR ou a imagem oficial), sem anel nem texto; 0 se nao ha o que desenhar.
int qrbloco_ladrilho(const QrBloco *b, float x, float y, float lado, float a);
#endif
// Os mesmos passos, na lingua da TV (o site tambem usa).
const char *qrbloco_passo_rotulo(int i);
// Um estado de celular.h (CEL_*) no estado do bloco, com o passo aceso.
void qrbloco_de_celular(int celEstado, int conectado, int *estado, int *passo);
#endif
