#define NF_W          1920.0f
#define NF_H          1080.0f
#define NF_GUT        68.0f
#define NF_BAR        88.0f
#define NF_HERO_H     780.0f
#define NF_ROWS_UP    36.0f
#define NF_CARD_W     328.0f
#define NF_CARD_H     485.0f
#define NF_EXP_W      862.0f
#define NF_COL_W      384.0f
#define NF_COL_H      216.0f
#define NF_GAP        14.0f
#define NF_TIT_H      42.0f
#define NF_PAD        16.0f
#define NF_ROW_GAP    30.0f
#define NF_PEEK       26.0f
#define NF_RAIO_PX    0.0f
#define NF_BG_R       (11.0f / 255.0f)
#define NF_BG_G       (11.0f / 255.0f)
#define NF_BG_B       (13.0f / 255.0f)
#define NF_SUP_R      (24.0f / 255.0f)
#define NF_SUP_G      (24.0f / 255.0f)
#define NF_SUP_B      (29.0f / 255.0f)
#define NF_ROJO_R     (229.0f / 255.0f)
#define NF_ROJO_G     (9.0f / 255.0f)
#define NF_ROJO_B     (20.0f / 255.0f)

static float nfScrollY;
static float nfScrollX[MAX_FIL];
static int nfScrollXPronto[MAX_FIL];
static float nfExp;
static int nfExpR = -1, nfExpC = -1;
static int nfHeroBtn;
static float nfHeroMix = 1.0f;
static int nfHeroAnt = -1;
static Uint32 nfUltQuadro;
static int nfRolado;
static Uint32 nfMlRoladoEm;

int home_notflix_rolado(void) {
  if (layoutHome() != HOME_LAYOUT_NOTFLIX) return 0;
  if (nfMlRoladoEm && SDL_GetTicks() - nfMlRoladoEm < 200u) return 1;
  return nfRolado && !detail_aberto();
}

static int nfAtivo(void) {
  return layoutHome() == HOME_LAYOUT_NOTFLIX;
}

static const char *nfT(const char *pt, const char *es, const char *en) {
  int lg = ajustes_idioma();
  return lg == IDIOMA_PT ? pt : lg == IDIOMA_ES ? es : en;
}

static float nfRaio(float w, float h) {
  float m = w < h ? w : h;
  return m > 0.0f ? NF_RAIO_PX / m : 0.0f;
}

static int nfFileiraColecao(int r) {
  return fileiras[r].tipo == FILEIRA_CATALOGOS;
}

static int nfFileiraContinuar(int r) {
  return fileiras[r].tipo == FILEIRA_CONTINUE || fileiras[r].tipo == FILEIRA_RETORNO ||
         !strcmp(fileiras[r].chave, "continue_watching");
}

static float nfCartaoW(int r) { return nfFileiraColecao(r) ? NF_COL_W : NF_CARD_W; }
static float nfCartaoH(int r) { return nfFileiraColecao(r) ? NF_COL_H : NF_CARD_H; }

static int nfColunas(int r) {
  return fileiras[r].stackN ? fileiras[r].stackN : fileiras[r].n;
}

static int nfExpande(int r) {
  return !nfFileiraColecao(r) && fileiras[r].tipo != FILEIRA_SOCIAL;
}

static float nfInfoH(int r) {
  if (!nfExpande(r)) return 0.0f;
  return nfFileiraContinuar(r) ? 92.0f : 158.0f;
}

static float nfAlturaFileira(int r, int ativa) {
  return NF_TIT_H + NF_PAD + nfCartaoH(r) + NF_PAD + (ativa ? nfInfoH(r) : 0.0f) + NF_ROW_GAP;
}

static void nfTipo(const CatItem *ci, char *dst, size_t n) {
  dst[0] = 0;
  if (!ci) return;
  if (!strcmp(ci->tipo, "movie")) snprintf(dst, n, "%s", nfT("Filme", "Película", "Movie"));
  else if (!strcmp(ci->tipo, "series")) snprintf(dst, n, "%s", nfT("Série", "Serie", "Series"));
}

static void nfGeneros(const CatItem *ci, char *dst, size_t n, int max) {
  const char *p;
  int k = 0;
  size_t u = 0;
  dst[0] = 0;
  if (!ci || !ci->genero[0]) return;
  p = ci->genero;
  while (*p && k < max) {
    const char *f = strstr(p, "\xc2\xb7");
    size_t len = f ? (size_t)(f - p) : strlen(p);
    char parte[64];
    size_t a = 0, b = len;
    while (a < b && p[a] == ' ') a++;
    while (b > a && p[b - 1] == ' ') b--;
    if (b - a >= sizeof parte) b = a + sizeof parte - 1;
    memcpy(parte, p + a, b - a);
    parte[b - a] = 0;
    if (parte[0] && strcmp(parte, "Programa de TV") && strcmp(parte, "Filme") &&
        strcmp(parte, "TV Show") && strcmp(parte, "Movie") && strcmp(parte, i18n("Programa de TV")) &&
        strcmp(parte, i18n("Filme"))) {
      int w = snprintf(dst + u, n - u, "%s%s", k ? " \xe2\x80\xa2 " : "", parte);
      if (w < 0 || (size_t)w >= n - u) break;
      u += (size_t)w;
      k++;
    }
    if (!f) break;
    p = f + 2;
  }
}

static void nfAno(const CatItem *ci, char *dst, size_t n) {
  const char *p;
  dst[0] = 0;
  if (!ci) return;
  for (p = ci->meta; *p; p++)
    if (p[0] >= '1' && p[0] <= '2' && p[1] >= '0' && p[1] <= '9' && p[2] >= '0' && p[2] <= '9' &&
        p[3] >= '0' && p[3] <= '9' && (p[4] < '0' || p[4] > '9')) {
      snprintf(dst, n, "%.4s", p);
      return;
    }
}

static void nfDuracao(const CatItem *ci, char *dst, size_t n) {
  const char *p, *m;
  int min = 0;
  dst[0] = 0;
  if (!ci) return;
  m = strstr(ci->meta, "min");
  if (!m) return;
  p = m;
  while (p > ci->meta && (p[-1] == ' ')) p--;
  while (p > ci->meta && p[-1] >= '0' && p[-1] <= '9') p--;
  min = atoi(p);
  if (min <= 0) return;
  if (min < 60) snprintf(dst, n, "%d min", min);
  else if (min % 60 == 0) snprintf(dst, n, "%d h", min / 60);
  else snprintf(dst, n, "%d h %d min", min / 60, min % 60);
}

static void nfMeta(const CatItem *ci, char *dst, size_t n) {
  char tipo[32], gen[64], ano[8], dur[32];
  const char *partes[5];
  int k = 0, i;
  size_t u = 0;
  nfTipo(ci, tipo, sizeof tipo);
  nfGeneros(ci, gen, sizeof gen, 1);
  nfAno(ci, ano, sizeof ano);
  nfDuracao(ci, dur, sizeof dur);
  if (tipo[0]) partes[k++] = tipo;
  if (gen[0]) partes[k++] = gen;
  if (ano[0]) partes[k++] = ano;
  if (dur[0]) partes[k++] = dur;
  if (ci && ci->classificacao[0]) partes[k++] = ci->classificacao;
  dst[0] = 0;
  for (i = 0; i < k; i++) {
    int w = snprintf(dst + u, n - u, "%s%s", i ? "   \xe2\x80\xa2   " : "", partes[i]);
    if (w < 0 || (size_t)w >= n - u) break;
    u += (size_t)w;
  }
}

static void nfArte(GfxRect r, const char *cam, GLuint t, float raio, float a) {
  if (!t || a <= 0.004f) return;
  gfx_card_forcar_cover_atual = 1.0f;
  gfx_tex_aspect_atual = tex_aspecto(cam);
  gfx_rect(r, t, GFX_CARD, 0.0f, 0.0f, 0.0f, raio, 0, 0, 0, a);
  gfx_tex_aspect_atual = 0.0f;
  gfx_card_forcar_cover_atual = 0.0f;
}

static void nfAnel(GfxRect r, float raio, float a) {
  GfxRect b = { r.x - 4.0f, r.y - 4.0f, r.w + 8.0f, r.h + 8.0f };
  float menor = b.w < b.h ? b.w : b.h;
  gfx_cor(b, menor > 0.0f ? (raio * (r.w < r.h ? r.w : r.h) + 4.0f) / menor : 0.0f,
          244 / 255.0f, 244 / 255.0f, 245 / 255.0f, a);
}

static void nfLogo(const CatItem *ci, float x, float yBase, float maxW, float maxH, float a) {
  const char *url;
  GLuint t;
  float asp, w, h;
  if (!ci || !ci->logo[0] || a <= 0.004f) return;
  url = artehero_logo_sessao_larg(ci, maxW);
  t = url ? tex_obter_logo_larg(url, maxW) : 0;
  if (!t) return;
  asp = tex_aspecto(url);
  if (asp <= 0.0f) asp = 3.0f;
  w = maxW; h = w / asp;
  if (h > maxH) { h = maxH; w = h * asp; }
  gfx_tex_aspect_atual = 0.0f;
  gfx_rect((GfxRect){ x, yBase - h, w, h }, t, GFX_TEXTO, 0, 0, 0, 0.0f, 1, 1, 1, a);
}


static void nfPublicar(int idx, GfxRect r, const char *arte, float u) {
  const CatItem *ci = idx >= 0 ? cat_item(idx) : NULL;
  itemFoco.indice = idx;
  itemFoco.rect = (GfxRect){ r.x / u, r.y / u, r.w / u, r.h / u };
  itemFoco.arte = arte;
  itemFoco.titulo = ci ? ci->titulo : NULL;
  itemFoco.genero = ci ? ci->genero : NULL;
  itemFoco.meta = ci ? ci->meta : NULL;
  temItemFoco = idx >= 0;
  if (temItemFoco) publicarItemFoco();
  ancoraFoco = itemFoco.rect;
  temAncoraFoco = 1;
}

static void nfHeroTroca(Uint32 agora) {
  if (heroDesejado >= 0 && heroDesejado != heroAtual) {
    const char *arteD = arte_por_identidade(heroDesejado, 2);
    int pronta = !arteD || tex_obter_hero(arteD) || tex_falhou(arteD) ||
                 agora - heroDesejadoEm > 2500u;
    if (pronta) {
      heroAnterior = heroAtual;
      heroAtual = heroDesejado;
      heroDesejado = -1;
      heroDirDesejado = 0;
      nfHeroAnt = heroAnterior;
      nfHeroMix = ajustes_animacoes_reduzidas() ? 1.0f : 0.0f;
      heroTrocaEm = SDL_GetTicks() + NV_HERO_INTERVALO_MS;
    }
  }
}

static void nfBotao(float x, float y, const char *rot, int primario, int sel, int icone, float a, float *w) {
  TxtLinha l = txt_linha(TXT_NF_BTN, rot, 255, 255, 255, 255);
  float bw = 32.0f + 36.0f + 12.0f + l.w + 32.0f, bh = 72.0f;
  GfxRect r = { x, y, bw, bh };
  float tr = primario ? NF_BG_R : 244 / 255.0f, tg = primario ? NF_BG_G : 244 / 255.0f, tb = primario ? NF_BG_B : 245 / 255.0f;
  if (sel) gfx_cor((GfxRect){ x - 10.0f, y - 10.0f, bw + 20.0f, bh + 20.0f }, 14.0f / (bh + 20.0f), 244 / 255.0f, 244 / 255.0f, 245 / 255.0f, a);
  if (sel) gfx_cor((GfxRect){ x - 6.0f, y - 6.0f, bw + 12.0f, bh + 12.0f }, 10.0f / (bh + 12.0f), NF_BG_R, NF_BG_G, NF_BG_B, a);
  if (primario) gfx_cor(r, 6.0f / bh, 244 / 255.0f, 244 / 255.0f, 245 / 255.0f, a);
  else gfx_cor(r, 6.0f / bh, 0.45f, 0.45f, 0.48f, 0.62f * a);
  if (icone == 0) gfx_rect((GfxRect){ x + 36.0f, y + bh * 0.5f - 15.0f, 26.0f, 30.0f }, 0, GFX_PLAY, 0, 0, 0, 0, tr, tg, tb, a);
  else {
    gfx_anel((GfxRect){ x + 32.0f, y + bh * 0.5f - 17.0f, 34.0f, 34.0f }, 0.5f, 3.0f, tr, tg, tb, a);
    { TxtLinha i = txt_linha(TXT_NF_KIND, "i", 255, 255, 255, 255);
      txt_desenhar_tom(i, x + 49.0f - i.w * 0.5f, y + bh * 0.5f - i.h * 0.5f, tr, tg, tb, a); }
  }
  txt_desenhar_tom(l, x + 32.0f + 36.0f + 12.0f, y + (bh - l.h) * 0.5f, tr, tg, tb, a);
  if (w) *w = bw;
}

static void nfWordmark(float x, float y, float h, float a) {
  const char *cam = logoapp_caminho(LOGO_NOVO, LOGO_F_HORIZONTAL);
  GLuint t = cam && cam[0] ? tex_obter_larg(cam, h * 4.0f) : 0;
  float asp;
  if (!t) return;
  asp = tex_aspecto(cam);
  if (asp <= 0.0f) asp = 3.5f;
  gfx_tex_aspect_atual = 0.0f;
  gfx_rect((GfxRect){ x, y, h * asp, h }, t, GFX_TEXTO, 0, 0, 0, 0.0f, 1, 1, 1, a);
}

static void nfHeroArte(GfxRect r, const char *cam, GLuint t, float a) {
  if (!t || a <= 0.004f) return;
  gfx_recorte(r.x, r.y < 0.0f ? 0.0f : r.y, r.w, r.y < 0.0f ? r.h + r.y : r.h);
  nfArte((GfxRect){ r.x, r.y - (NF_H - r.h) * 0.2f, r.w, NF_H }, cam, t, 0.0f, a);
  gfx_sem_recorte();
}

static void nfFatos(const CatItem *ci, char *dst, size_t n) {
  char ano[8], dur[32];
  nfAno(ci, ano, sizeof ano);
  nfDuracao(ci, dur, sizeof dur);
  snprintf(dst, n, "%s%s%s", ano, ano[0] && dur[0] ? " \xc2\xb7 " : "", dur);
}

static void nfDesenharHero(float y0, float dt, Uint32 agora, float u) {
  GfxRect r = { 0.0f, y0, NF_W, NF_HERO_H };
  const CatItem *ci = cat_item_exato(heroAtual);
  const char *arteA = arte_por_identidade(heroAtual, 2);
  GLuint tA = arteA ? tex_obter_hero(arteA) : 0;
  float aTrailer = (heroTrailerFade > 0.005f && heroTrailerItem == heroAtual && !heroTrailerNoCartao) ? heroTrailerFade : 0.0f;
  float aArte = 1.0f;
  GfxRect furo = r;
  (void)agora;
  heroPreBuscarInfo(heroAtual);
  nfHeroMix = anim_mola(nfHeroMix, 1.0f, dt, 6.0f);
  if (furo.y < 0.0f) { furo.h += furo.y; furo.y = 0.0f; }
  if (aTrailer >= 0.995f) { gfx_furo(furo); aArte = 1.0f - aTrailer; }
  if (nfHeroMix < 0.995f && nfHeroAnt >= 0 && nfHeroAnt != heroAtual) {
    const char *arteB = arte_por_identidade(nfHeroAnt, 2);
    GLuint tB = arteB ? tex_obter_hero(arteB) : 0;
    nfHeroArte(r, arteB, tB, aArte * (1.0f - nfHeroMix));
  }
  nfHeroArte(r, arteA, tA, aArte * (nfHeroAnt >= 0 ? nfHeroMix : 1.0f));
  if (aTrailer > 0.0f && aTrailer < 0.995f) gfx_furo_alfa(furo, aTrailer);
  heroArteRect = (GfxRect){ r.x / u, r.y / u, r.w / u, r.h / u };
  gfx_veu_css((GfxRect){ 0.0f, y0, NF_W * 0.75f, NF_HERO_H }, 2, 0.0f, 1.0f, 0.92f);
  gfx_veu_css((GfxRect){ 0.0f, y0 + NF_HERO_H * 0.58f, NF_W, NF_HERO_H * 0.42f + 2.0f }, 0, 0.0f, 1.0f, 1.0f);
  if (!ci) return;
  {
    float x = NF_GUT, y = y0 + NF_HERO_H - 64.0f - 72.0f, w0 = 0.0f, w1 = 0.0f, hDesc = 0.0f;
    char gen[128], tipo[32], fatos[64];
    const char *logoUrl = ci->logo[0] ? artehero_logo_sessao_larg(ci, 560.0f) : NULL;
    GLuint tl = logoUrl ? tex_obter_logo_larg(logoUrl, 560.0f) : 0;
    nfGeneros(ci, gen, sizeof gen, 3);
    nfTipo(ci, tipo, sizeof tipo);
    nfFatos(ci, fatos, sizeof fatos);
    nfBotao(x, y, i18n("Reproduzir"), 1, focoHero && nfHeroBtn == 0 && !menu_aberto(), 0, 1.0f, &w0);
    nfBotao(x + w0 + 20.0f, y, i18n("Mais informações"), 0, focoHero && nfHeroBtn == 1 && !menu_aberto(), 1, 1.0f, &w1);
    y -= 14.0f;
    if (ci->sinopse[0]) {
      hDesc = txt_bloco_corta(TXT_NF_DESC, ci->sinopse, 244, 244, 245, x, 0.0f, 772.0f, 36.0f, 0.0f, 3);
      y -= hDesc;
      txt_bloco_corta(TXT_NF_DESC, ci->sinopse, 244, 244, 245, x, y, 772.0f, 36.0f, 1.0f, 3);
      y -= 14.0f;
    }
    if (gen[0]) {
      TxtLinha g = txt_linha_corta(TXT_NF_GEN, gen, 196, 196, 204, 255, 772.0f);
      y -= g.h;
      txt_desenhar(g, x, y);
      y -= 8.0f;
    }
    if (fatos[0]) {
      TxtLinha f = txt_linha_corta(TXT_NF_GEN, fatos, 196, 196, 204, 255, 772.0f);
      y -= f.h;
      txt_desenhar(f, x, y);
      y -= 8.0f;
    }
    y -= 6.0f;
    if (tl) {
      float asp = tex_aspecto(logoUrl), lw = 560.0f, lh;
      if (asp <= 0.0f) asp = 3.0f;
      lh = lw / asp;
      if (lh > 148.0f) { lh = 148.0f; lw = lh * asp; }
      y -= lh;
      gfx_tex_aspect_atual = 0.0f;
      gfx_rect((GfxRect){ x, y, lw, lh }, tl, GFX_TEXTO, 0, 0, 0, 0.0f, 1, 1, 1, 1.0f);
    } else if (ci->titulo[0]) {
      float hb = txt_bloco_corta(TXT_NF_HERO_TIT, ci->titulo, 244, 244, 245, x, 0.0f, 772.0f, 80.0f, 0.0f, 2);
      y -= hb;
      txt_bloco_corta(TXT_NF_HERO_TIT, ci->titulo, 244, 244, 245, x, y, 772.0f, 80.0f, 1.0f, 2);
    }
    y -= 14.0f;
    if (tipo[0]) {
      char up[48];
      size_t i;
      TxtLinha k;
      for (i = 0; tipo[i] && i + 1 < sizeof up; i++) up[i] = (tipo[i] >= 'a' && tipo[i] <= 'z') ? (char)(tipo[i] - 32) : tipo[i];
      up[i] = 0;
      k = txt_linha(TXT_NF_KIND, up, 244, 244, 245, 255);
      y -= 28.0f;
      nfWordmark(x, y + 2.0f, 24.0f, 1.0f);
      txt_desenhar(k, x + 24.0f * 3.6f + 12.0f, y + (28.0f - k.h) * 0.5f);
    }
    {
      int n = heroNLista(), pos = heroPosDe(heroAtual), i;
      if (n > 1) {
        float mw = 68.0f, mg = 10.0f, total;
        float mx, my = y0 + NF_HERO_H - 72.0f - 24.0f;
        if (n > 12) mw = 24.0f;
        total = n * mw + (n - 1) * mg;
        mx = NF_W - NF_GUT - total;
        for (i = 0; i < n; i++)
          gfx_cor((GfxRect){ mx + i * (mw + mg), my, mw, 6.0f }, 0.0f,
                  i == pos ? 244 / 255.0f : 196 / 255.0f, i == pos ? 244 / 255.0f : 196 / 255.0f,
                  i == pos ? 245 / 255.0f : 204 / 255.0f, i == pos ? 1.0f : 0.55f);
      }
    }
    if (focoHero) nfPublicar(heroAtual, r, arteA, u);
  }
}

static void nfInfo(const CatItem *ci, int continuar, float x, float y) {
  float w;
  if (!ci) return;
  if (x > NF_W - NF_GUT - 640.0f) x = NF_W - NF_GUT - 640.0f;
  if (x < NF_GUT) x = NF_GUT;
  w = NF_W - NF_GUT - x;
  if (w > 1100.0f) w = 1100.0f;
  if (continuar) {
    char cab[256], sub[64];
    if (!strcmp(ci->tipo, "series") && ci->episodio > 0)
      snprintf(cab, sizeof cab, "%s%d:E%d%s%s", nfT("T", "T", "S"), ci->temporada, ci->episodio,
               ci->nomeEpisodio[0] ? "  \xe2\x80\xa2  " : "", ci->nomeEpisodio);
    else snprintf(cab, sizeof cab, "%s", ci->titulo);
    {
      TxtLinha c = txt_linha_corta(TXT_NF_ROW, cab, 244, 244, 245, 255, w);
      txt_desenhar(c, x, y);
      y += c.h + 6.0f;
    }
    sub[0] = 0;
    if (ci->restanteMin > 0) {
      if (ci->restanteMin >= 60)
        snprintf(sub, sizeof sub, "%s %d h %d min", nfT("Restam", "Queda", "Left:"), ci->restanteMin / 60, ci->restanteMin % 60);
      else snprintf(sub, sizeof sub, "%s %d min", nfT("Restam", "Queda", "Left:"), ci->restanteMin);
    }
    if (sub[0]) {
      TxtLinha s = txt_linha(TXT_NF_SUB, sub, 196, 196, 204, 255);
      txt_desenhar(s, x, y);
    }
    return;
  }
  {
    char meta[256];
    nfMeta(ci, meta, sizeof meta);
    if (meta[0]) {
      TxtLinha m = txt_linha_corta(TXT_NF_META, meta, 244, 244, 245, 255, w);
      txt_desenhar(m, x, y);
      y += m.h + 8.0f;
    }
    if (ci->sinopse[0]) txt_bloco_corta(TXT_NF_DESC, ci->sinopse, 244, 244, 245, x, y, w, 34.0f, 1.0f, 3);
  }
}

static void nfDesenharFileira(int r, float y, int ativa, float dt, Uint32 agora, float u) {
  int n = nfColunas(r), c, fc;
  float cw = nfCartaoW(r), ch = nfCartaoH(r), passo = cw + NF_GAP, cardY = y + NF_TIT_H + NF_PAD;
  float e = (ativa && nfExpR == r) ? nfExp : 0.0f;
  float expW = cw + (NF_EXP_W - cw) * e;
  const char *tit = fileiras[r].titulo;
  if (n <= 0) return;
  fc = ativa ? foco.coluna : colunaDaFileira(r);
  if (fc >= n) fc = n - 1;
  if (fc < 0) fc = 0;
  if (!nfScrollXPronto[r]) { nfScrollX[r] = (float)fc; nfScrollXPronto[r] = 1; }
  nfScrollX[r] = ajustes_animacoes_reduzidas() ? (float)fc : anim_mola(nfScrollX[r], (float)fc, dt, 14.0f);
  if (fabsf(nfScrollX[r] - fc) < 0.002f) nfScrollX[r] = (float)fc;
  {
    TxtLinha t = txt_linha_corta(TXT_NF_ROW, tit, 244, 244, 245, 255, NF_W - 2.0f * NF_GUT);
    txt_desenhar(t, NF_GUT, y + (NF_TIT_H - t.h) * 0.5f);
  }
  for (c = 0; c < n; c++) {
    float x = NF_GUT + (c - nfScrollX[r]) * passo;
    int foc = ativa && c == foco.coluna && !focoHero && !menu_aberto();
    float w = cw;
    int idx;
    const CatItem *ci;
    GfxRect card;
    float raio;
    if (ativa && nfExpR == r && c > nfExpC) x += expW - cw;
    if (ativa && nfExpR == r && c == nfExpC) w = expW;
    if (x > NF_W) break;
    if (x + w < -40.0f) continue;
    card = (GfxRect){ x, cardY, w, ch };
    raio = nfRaio(w, ch);
    if (foc) nfAnel(card, raio, 1.0f);
    if (nfFileiraColecao(r)) {
      const ColFolder *folder = col_folder(fileiras[r].folders[c]);
      const char *arte = folder ? col_capa(folder) : NULL;
      GLuint t = arte && arte[0] ? tex_obter_larg(arte, cw) : 0;
      gfx_cor(card, raio, NF_SUP_R, NF_SUP_G, NF_SUP_B, 1.0f);
      nfArte(card, arte, t, raio, 1.0f);
      if (!t && folder) {
        TxtLinha l = txt_linha_corta(TXT_NF_CARD_TIT, folder->title, 244, 244, 245, 255, w - 40.0f);
        txt_desenhar(l, x + 20.0f, cardY + ch - l.h - 20.0f);
      }
      if (foc) {
        ancoraFoco = (GfxRect){ card.x / u, card.y / u, card.w / u, card.h / u };
        temAncoraFoco = 1;
      }
      continue;
    }
    idx = fileiraItemIndice(&fileiras[r], c);
    ci = idx >= 0 ? cat_item(idx) : NULL;
    gfx_cor(card, raio, NF_SUP_R, NF_SUP_G, NF_SUP_B, 1.0f);
    if (!ci) continue;
    {
      int abre = ativa && nfExpR == r && c == nfExpC && e > 0.01f;
      const char *poster = arte_por_identidade(idx, 0);
      GLuint tp = poster ? tex_obter_larg(poster, cw) : 0;
      float aTrailer = 0.0f;
      if (abre) {
        const char *fundo = arte_por_identidade(idx, nfFileiraContinuar(r) ? 3 : 1);
        GLuint tf = fundo ? tex_obter_larg(fundo, NF_EXP_W) : 0;
        if (foc && e >= 0.999f) {
          int naTela = card.x >= 0.0f && card.y >= 0.0f && card.x + card.w <= NF_W && card.y + card.h <= NF_H;
          cartaoTrailerItem = idx;
          cartaoTrailerRect = (GfxRect){ card.x / u, card.y / u, card.w / u, card.h / u };
          cartaoTrailerPode = naTela;
          cartaoTrailerServe = naTela;
          aTrailer = cartaoTrailerAlpha(idx, agora);
        }
        if (aTrailer > 0.004f) gfx_furo_raio(card, raio);
        if (tf) nfArte(card, fundo, tf, raio, 1.0f - aTrailer);
        else nfArte(card, poster, tp, raio, 1.0f - aTrailer);
        gfx_veu_css((GfxRect){ card.x, card.y + card.h * 0.45f, card.w, card.h * 0.55f }, 0, 0.0f, 1.0f, 0.75f);
        if (ci->logo[0]) nfLogo(ci, card.x + 20.0f, card.y + card.h - 18.0f - (nfFileiraContinuar(r) ? 10.0f : 0.0f),
                                card.w * 0.62f, nfFileiraContinuar(r) ? 96.0f : 150.0f, e);
        else {
          TxtLinha l = txt_linha_corta(TXT_NF_CARD_TIT, ci->titulo, 255, 255, 255, 255, card.w - 40.0f);
          txt_desenhar_alpha(l, card.x + 20.0f, card.y + card.h - l.h - 24.0f, e);
        }
      } else nfArte(card, poster, tp, raio, 1.0f);
      if (nfFileiraContinuar(r) && ci->progresso > 0) {
        float p = ci->progresso / 100.0f;
        GfxRect barra = { card.x, card.y + card.h - 6.0f, card.w, 6.0f };
        if (p > 1.0f) p = 1.0f;
        gfx_cor(barra, 0.0f, 0.5f, 0.5f, 0.5f, 0.55f);
        gfx_cor((GfxRect){ barra.x, barra.y, barra.w * p, barra.h }, 0.0f, NF_ROJO_R, NF_ROJO_G, NF_ROJO_B, 1.0f);
      }
      if (foc) {
        nfPublicar(idx, card, poster, u);
        nfInfo(ci, nfFileiraContinuar(r), card.x, card.y + card.h + 14.0f);
      }
    }
  }
}

static void nfPrefetch(int rFoco) {
  int dr, c, r;
  for (dr = 0; dr <= 2; dr++) {
    r = (rFoco < 0 ? 0 : rFoco) + dr;
    if (r < 0 || r >= nFileiras || nfFileiraColecao(r) || fileiras[r].n <= 0) continue;
    {
      int base = r == rFoco ? foco.coluna : colunaDaFileira(r);
      for (c = base; c < base + 8 && c < nfColunas(r); c++) {
        int idx = fileiraItemIndice(&fileiras[r], c);
        const char *p = idx >= 0 ? arte_por_identidade(idx, 0) : NULL;
        if (p && tex_lookahead_pedir(p, NF_CARD_W)) return;
        if (r == rFoco && c <= base + 1) {
          const char *f = idx >= 0 ? arte_por_identidade(idx, nfFileiraContinuar(r) ? 3 : 1) : NULL;
          if (f && tex_lookahead_pedir(f, NF_EXP_W)) return;
        }
      }
    }
  }
}

static void nfDesenhar(Uint32 agora) {
  float ant = gfx_escala(), u = gfx_escala_txt(), dt, alvoY, y;
  int r, rFoco = (!focoHero && foco.fileira >= 0 && foco.fileira < nFileiras) ? foco.fileira : -1;
  float pd = detail_progresso();
  if (u <= 0.0f) u = 1.0f;
  dt = nfUltQuadro ? (agora - nfUltQuadro) / 1000.0f : 0.016f;
  if (dt > 0.1f) dt = 0.1f;
  if (dt < 0.0f) dt = 0.0f;
  nfUltQuadro = agora;
  temItemFoco = 0;
  temAncoraFoco = 0;
  cartaoTrailerItem = -1; cartaoTrailerPode = cartaoTrailerServe = 0;
  gfx_escala_sair(1.0f);
  gfx_cor((GfxRect){ 0, 0, NF_W, NF_H }, 0.0f, NF_BG_R, NF_BG_G, NF_BG_B, 1.0f);
  if (heroDesejado < 0 && heroNLista() > 0 && heroPosDe(heroAtual) < 0) {
    heroDesejado = heroIdxEm(0);
    heroDesejadoEm = agora;
  }
  nfHeroTroca(agora);
  if (rFoco >= 0 && nfExpande(rFoco) && !menu_aberto()) {
    int idxF = fileiraItemIndice(&fileiras[rFoco], foco.coluna);
    const char *fundoF = idxF >= 0 ? arte_por_identidade(idxF, nfFileiraContinuar(rFoco) ? 3 : 1) : NULL;
    int pronta = !fundoF || tex_obter_larg(fundoF, NF_EXP_W) || tex_falhou(fundoF);
    if (nfExpR != rFoco || nfExpC != foco.coluna) {
      nfExpR = rFoco; nfExpC = foco.coluna; nfExpDesde = agora;
      nfExp = 0.0f;
    }
    if (pronta || agora - nfExpDesde > 1500u)
      nfExp = ajustes_animacoes_reduzidas() ? 1.0f : anim_mola(nfExp, 1.0f, dt, 18.0f);
    if (nfExp > 0.995f) nfExp = 1.0f;
  } else {
    nfExp = 0.0f;
    nfExpR = nfExpC = -1;
  }
  alvoY = 0.0f;
  y = NF_HERO_H - NF_ROWS_UP;
  for (r = 0; r < nFileiras; r++) {
    if (r == rFoco) { alvoY = y - (NF_BAR + (r > 0 ? NF_PEEK : 0.0f)); break; }
    y += nfAlturaFileira(r, 0);
  }
  if (rFoco < 0) alvoY = 0.0f;
  nfScrollY = ajustes_animacoes_reduzidas() ? alvoY : anim_mola(nfScrollY, alvoY, dt, NV_MOLA_SCROLL * 1.6f);
  if (fabsf(nfScrollY - alvoY) < 0.5f) nfScrollY = alvoY;
  nfRolado = nfScrollY > NF_HERO_H * 0.5f;
  if (pd >= 0.996f) { gfx_escala_sair(ant); return; }
  if (NF_HERO_H - nfScrollY > 0.0f && cat_n() > 0) nfDesenharHero(-nfScrollY, dt, agora, u);
  else heroArteRect = (GfxRect){ 0.0f, -NF_HERO_H / u, NF_W / u, NF_HERO_H / u };
  y = NF_HERO_H - NF_ROWS_UP - nfScrollY;
  for (r = 0; r < nFileiras; r++) {
    float h = nfAlturaFileira(r, r == rFoco);
    if (y > NF_H) break;
    if (y + h > 0.0f && fileiras[r].n > 0) nfDesenharFileira(r, y, r == rFoco, dt, agora, u);
    y += h;
  }
  nfPrefetch(rFoco);
  gfx_escala_sair(ant);
}
