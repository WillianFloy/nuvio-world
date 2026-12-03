// O LOGO DO ADDON (World 03/12/2026, Grupo 7 · logo dos addons, aprovado).
//
// O manifesto Stremio pode trazer o campo opcional "logo" (addons_logo). Onde o
// nome do addon aparece, ele vai num quadrado neutro de tamanho fixo (logos
// escuros ou transparentes nao somem no fundo escuro). Sem logo, ou se a
// imagem falha, fica a INICIAL do nome no mesmo quadrado. Nada espera a
// imagem: a inicial aparece na hora e o logo entra por fusao (350 ms) quando
// chega; depois fica no cache de imagens.
//
// Ajustes › Fontes › "Exibir logos dos addons" (ajustes_addon_logos): desligado,
// nem o logo nem o espaco dele aparecem — addonlogo_desenhar devolve 0.
#ifndef NV_ADDONLOGO_H
#define NV_ADDONLOGO_H
#include "gfx.h"

// Desenha o quadrado de lado `d` em (x, y) para o addon `nome` (o logo vem de
// addons_logo_por_nome). Devolve a largura ocupada (d) ou 0 com o ajuste
// desligado; com `x` < -9000 so mede.
float addonlogo_desenhar(float x, float y, float d, const char *nome, float a);
#endif
