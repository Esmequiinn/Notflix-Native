#define ML_MAX 400

static int mlRows, mlN[3], mlIt[3][ML_MAX];
static int mlR, mlC[3];
static float mlSx[3], mlSy, mlExp;
static int mlExpR = -1, mlExpC = -1;
static Uint32 mlExpDesde, mlQuadro;
static char mlTit[3][48];

static void mlMontar(const int *itens, int n) {
  int i, nm = 0, ns = 0, temF = 0, temS = 0;
  int lg = ajustes_idioma();
  if (n > ML_MAX) n = ML_MAX;
  for (i = 0; i < n; i++) {
    const CatItem *ci = cat_item(itens[i]);
    if (!ci) continue;
    if (!strcmp(ci->tipo, "movie")) temF = 1;
    else if (!strcmp(ci->tipo, "series") || !strcmp(ci->tipo, "tv")) temS = 1;
  }
  mlRows = 0;
  snprintf(mlTit[0], sizeof mlTit[0], "%s", lg == IDIOMA_PT ? "Minha lista" : lg == IDIOMA_ES ? "Mi lista" : "My List");
  mlN[0] = 0;
  for (i = 0; i < n; i++) if (cat_item(itens[i])) mlIt[0][mlN[0]++] = itens[i];
  mlRows = mlN[0] > 0 ? 1 : 0;
  if (temF && temS) {
    snprintf(mlTit[1], sizeof mlTit[1], "%s", lg == IDIOMA_PT ? "Filmes" : lg == IDIOMA_ES ? "Películas" : "Movies");
    snprintf(mlTit[2], sizeof mlTit[2], "%s", lg == IDIOMA_PT ? "Séries" : lg == IDIOMA_ES ? "Series" : "Series");
    for (i = 0; i < mlN[0]; i++) {
      const CatItem *ci = cat_item(mlIt[0][i]);
      if (!strcmp(ci->tipo, "movie")) mlIt[1][nm++] = mlIt[0][i];
      else mlIt[2][ns++] = mlIt[0][i];
    }
    mlN[1] = nm; mlN[2] = ns; mlRows = 3;
  }
  if (mlR >= mlRows) mlR = mlRows > 0 ? mlRows - 1 : 0;
  for (i = 0; i < 3; i++) if (mlC[i] >= mlN[i]) mlC[i] = mlN[i] > 0 ? mlN[i] - 1 : 0;
}

static float mlAltura(int r, int ativa) {
  return NF_TIT_H + NF_PAD + NF_CARD_H + NF_PAD + (ativa ? 158.0f : 0.0f) + NF_ROW_GAP;
}

int home_milista_tecla(SDL_Keycode k, const int *itens, int n, int *abrir) {
  mlMontar(itens, n);
  *abrir = -1;
  if (k == SDLK_ESCAPE || k == SDLK_AC_BACK || k == SDLK_BACKSPACE || k == SDLK_DELETE) return 1;
  if (mlRows == 0) return k == SDLK_UP ? 1 : 0;
  if (k == SDLK_UP) { if (mlR == 0) return 1; mlR--; return 0; }
  if (k == SDLK_DOWN) { if (mlR < mlRows - 1) mlR++; return 0; }
  if (k == SDLK_LEFT) { if (mlC[mlR] > 0) mlC[mlR]--; return 0; }
  if (k == SDLK_RIGHT) { if (mlC[mlR] < mlN[mlR] - 1) mlC[mlR]++; return 0; }
  if (k == SDLK_RETURN || k == SDLK_KP_ENTER) { *abrir = mlIt[mlR][mlC[mlR]]; return 0; }
  return 0;
}

static void mlFileira(int r, float y, int ativa, float dt, float u) {
  int n = mlN[r], c, fc = mlC[r];
  float cw = NF_CARD_W, ch = NF_CARD_H, passo = cw + NF_GAP, cardY = y + NF_TIT_H + NF_PAD;
  float e = (ativa && mlExpR == r) ? mlExp : 0.0f, expW = cw + (NF_EXP_W - cw) * e;
  if (n <= 0) return;
  mlSx[r] = ajustes_animacoes_reduzidas() ? (float)fc : anim_mola(mlSx[r], (float)fc, dt, 14.0f);
  if (fabsf(mlSx[r] - fc) < 0.002f) mlSx[r] = (float)fc;
  {
    TxtLinha t = txt_linha_corta(TXT_NF_ROW, mlTit[r], 244, 244, 245, 255, NF_W - 2.0f * NF_GUT);
    txt_desenhar(t, NF_GUT, y + (NF_TIT_H - t.h) * 0.5f);
  }
  for (c = 0; c < n; c++) {
    float x = NF_GUT + (c - mlSx[r]) * passo, w = cw;
    int foc = ativa && c == fc, idx = mlIt[r][c];
    const CatItem *ci = cat_item(idx);
    GfxRect card;
    const char *poster;
    GLuint tp;
    if (ativa && mlExpR == r && c > mlExpC) x += expW - cw;
    if (ativa && mlExpR == r && c == mlExpC) w = expW;
    if (x > NF_W) break;
    if (x + w < -40.0f) continue;
    card = (GfxRect){ x, cardY, w, ch };
    if (foc) nfAnel(card, 0.0f, 1.0f);
    gfx_cor(card, 0.0f, NF_SUP_R, NF_SUP_G, NF_SUP_B, 1.0f);
    if (!ci) continue;
    poster = arte_por_identidade(idx, 0);
    tp = poster ? tex_obter_larg(poster, cw) : 0;
    if (ativa && mlExpR == r && c == mlExpC && e > 0.01f) {
      const char *fundo = arte_por_identidade(idx, 1);
      GLuint tf = fundo ? tex_obter_larg(fundo, NF_EXP_W) : 0;
      if (tf) nfArte(card, fundo, tf, 0.0f, 1.0f); else nfArte(card, poster, tp, 0.0f, 1.0f);
      gfx_veu_css((GfxRect){ card.x, card.y + card.h * 0.45f, card.w, card.h * 0.55f }, 0, 0.0f, 1.0f, 0.75f);
      if (ci->logo[0]) nfLogo(ci, card.x + 20.0f, card.y + card.h - 18.0f, card.w * 0.62f, 150.0f, e);
      else {
        TxtLinha l = txt_linha_corta(TXT_NF_CARD_TIT, ci->titulo, 255, 255, 255, 255, card.w - 40.0f);
        txt_desenhar_alpha(l, card.x + 20.0f, card.y + card.h - l.h - 24.0f, e);
      }
    } else if (tp) nfArte(card, poster, tp, 0.0f, 1.0f);
    else {
      TxtLinha l = txt_linha_corta(TXT_NF_SUB, ci->titulo, 244, 244, 245, 255, cw - 32.0f);
      txt_desenhar(l, card.x + 16.0f, card.y + card.h - l.h - 16.0f);
    }
    if (foc) nfInfo(ci, 0, card.x, card.y + card.h + 14.0f);
  }
  (void)u;
}

void home_milista_desenhar(const int *itens, int n, Uint32 agora) {
  float ant = gfx_escala(), u = gfx_escala_txt(), dt, alvo = 0.0f, y;
  int r;
  if (u <= 0.0f) u = 1.0f;
  dt = mlQuadro ? (agora - mlQuadro) / 1000.0f : 0.016f;
  if (dt > 0.1f || dt < 0.0f) dt = 0.016f;
  mlQuadro = agora;
  mlMontar(itens, n);
  gfx_escala_sair(1.0f);
  gfx_cor((GfxRect){ 0, 0, NF_W, NF_H }, 0.0f, NF_BG_R, NF_BG_G, NF_BG_B, 1.0f);
  if (mlRows == 0) {
    int lg = ajustes_idioma();
    TxtLinha t = txt_linha(TXT_NF_PERFIL_TIT, lg == IDIOMA_PT ? "Sua lista está vazia" : lg == IDIOMA_ES ? "Tu lista está vacía" : "Your list is empty", 244, 244, 245, 255);
    TxtLinha s = txt_linha(TXT_NF_DESC, lg == IDIOMA_PT ? "Adicione filmes e séries para vê-los aqui." : lg == IDIOMA_ES ? "Agrega películas y series para verlas aquí." : "Add movies and series to see them here.", 196, 196, 204, 255);
    txt_desenhar(t, (NF_W - t.w) * 0.5f, 440.0f);
    txt_desenhar(s, (NF_W - s.w) * 0.5f, 440.0f + t.h + 16.0f);
    gfx_escala_sair(ant);
    return;
  }
  {
    int idx = mlIt[mlR][mlC[mlR]];
    const char *f = arte_por_identidade(idx, 1);
    int pronta = !f || tex_obter_larg(f, NF_EXP_W) || tex_falhou(f);
    if (mlExpR != mlR || mlExpC != mlC[mlR]) { mlExpR = mlR; mlExpC = mlC[mlR]; mlExpDesde = agora; mlExp = 0.0f; }
    if (pronta || agora - mlExpDesde > 1500u) mlExp = ajustes_animacoes_reduzidas() ? 1.0f : anim_mola(mlExp, 1.0f, dt, 18.0f);
    if (mlExp > 0.995f) mlExp = 1.0f;
  }
  y = NF_BAR + 8.0f;
  for (r = 0; r < mlRows; r++) {
    if (r == mlR) { alvo = y - (NF_BAR + 8.0f + (r > 0 ? NF_PEEK : 0.0f)); break; }
    y += mlAltura(r, 0);
  }
  if (alvo < 0.0f) alvo = 0.0f;
  mlSy = ajustes_animacoes_reduzidas() ? alvo : anim_mola(mlSy, alvo, dt, NV_MOLA_SCROLL * 1.6f);
  if (fabsf(mlSy - alvo) < 0.5f) mlSy = alvo;
  nfMlRoladoEm = mlSy > 4.0f ? (SDL_GetTicks() | 1u) : 0u;
  y = NF_BAR + 8.0f - mlSy;
  gfx_recorte(0.0f, mlSy > 4.0f ? NF_BAR : 0.0f, NF_W, NF_H);
  for (r = 0; r < mlRows; r++) {
    float h = mlAltura(r, r == mlR);
    if (y > NF_H) break;
    if (y + h > 0.0f) mlFileira(r, y, r == mlR, dt, u);
    y += h;
  }
  gfx_sem_recorte();
  {
    int c;
    for (c = mlC[mlR]; c < mlC[mlR] + 8 && c < mlN[mlR]; c++) {
      const char *p = arte_por_identidade(mlIt[mlR][c], 0);
      if (p && tex_lookahead_pedir(p, NF_CARD_W)) break;
    }
  }
  gfx_escala_sair(ant);
}
