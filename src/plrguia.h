// A GUIA PARENTAL (World 03/12/2026, Grupo 4 aprovado): cinematografica, no
// canto superior esquerdo, fora da ilha -- veu discreto na cor da
// classificacao, fio vertical, selo com a faixa etaria, "CLASSIFICACAO
// INDICATIVA", a frase e os temas em linha. Entra, fica e sai sozinha dentro
// da janela de 6 s que o player abre. Nao disputa espaco com os avisos.
#ifndef NV_PLRGUIA_H
#define NV_PLRGUIA_H

// Chamada a cada quadro enquanto a janela da guia esta aberta. `tg` = segundos
// desde que abriu (a coreografia de entrada e saida); `osd` = alfa do OSD
// (nao usado desde 03/12); `classificacao` = a faixa etaria do titulo ("12")
// ou "". Le as linhas de parental.h.
void plrguia_pedir(float tg, float osd, const char *classificacao);

#endif
