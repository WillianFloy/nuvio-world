// BUSCA A (versao 7): constantes, estado e relogio, incluidos cedo em
// spotlight.c (o desenho mora em busca_a.inc, no fim do arquivo).
#define BA_X        410.0f
#define BA_W       1100.0f
#define BA_CAMPO_Y   40.0f
#define BA_CAMPO_H   72.0f
#define BA_CORPO_Y  124.0f
#define BA_CORPO_H  840.0f
#define BA_VOZ_H    460.0f
#define BA_TECLA_W   64.0f
#define BA_TECLA_H   60.0f
#define BA_TECLA_VAO  8.0f
#define BA_KX_W     424.0f
#define BA_KX_H      56.0f
#define BA_COL_X    500.0f   // a coluna da direita, relativa ao corpo
#define BA_COL_W    568.0f

static Uint32 baRel, baAbriu, baFechou, baVozIn, baVozOut;
static int baVoz;
static V7Trans baCorpoH, baQrT;   // baQrT: o QR do celular dentro do corpo
static GfxRect baRet[SP_MAX_LIN];   // onde cada linha mora na coluna (relativo a ela)
static int baTipoVis[SP_MAX_LIN];
static float baColH;               // altura do conteudo da coluna

static int baAtivo(void) { return !spTelefone(); }
static Uint32 baT(void) { if (!baRel) baRel = SDL_GetTicks() | 1u; return baRel; }
static void baAvancar(float dt) {
  Uint32 ms = dt > 0.0f ? (Uint32)(dt * 1000.0f + 0.5f) : 0u;
  if (ms > 100u) ms = 100u;
  baT(); baRel += ms; if (!baRel) baRel = 1u;
}
static void baAoAbrir(void) {
  baAbriu = baT(); baFechou = 0; baVoz = 0; baVozIn = baVozOut = 0;
  v7_trans_ja(&baCorpoH, BA_CORPO_H);
}
static void baAoFechar(void) { if (baAbriu && !baFechou) baFechou = baT(); }

static float kLargura24(const char *s);
static void baVozPasso(void);
static void baDesenhar(Uint32 t);
