#define NFP_VOLTAR   100
#define NFP_X        96.0f
#define NFP_BARRA_Y  908.0f
#define NFP_PILULA_Y 976.0f
#define NFP_PILULA_H 52.0f
#define NFP_PLAY_D   84.0f
#define NFP_TOPO_Y   56.0f
#define NFP_TOPO_D   76.0f
#define NFP_VERM_R   (229.0f / 255.0f)
#define NFP_VERM_G   (9.0f / 255.0f)
#define NFP_VERM_B   (20.0f / 255.0f)

static int nfPilulaMem;
static float nfPausa;
static Uint32 nfPausaDesde, nfCarDesde, nfQuadro;

// O y do botao de pular com o OSD Notflix de pe: acima do play (NFP_BARRA_Y),
// sem tocar nos controles. Com o OSD escondido ele fica embaixo (ver ya).
static float nfSkipBtnY(float h) { return NFP_BARRA_Y - NFP_PLAY_D * 0.5f - 28.0f - h; }

static int nfPl(void) {
  return ajustes_home_layout() == HOME_LAYOUT_NOTFLIX && !ehCanal();
}

static const char *nfPlT(const char *pt, const char *es, const char *en) {
  int lg = ajustes_idioma();
  return lg == IDIOMA_PT ? pt : lg == IDIOMA_ES ? es : en;
}

static int nfTemAcao(int id) {
  PlrAcao a[PLR_NBTNS];
  int n = transporteAcoes(a), i;
  for (i = 0; i < n; i++) if (a[i].id == id) return a[i].habilitada ? 1 : 0;
  return -1;
}

static int nfTopoAcoes(int *v) {
  int n = 0;
  v[n++] = NFP_VOLTAR;
  if (nfTemAcao(PLR_REINICIAR) >= 0) v[n++] = PLR_REINICIAR;
  if (nfTemAcao(PLR_PROXIMO) > 0) v[n++] = PLR_PROXIMO;
  return n;
}

static int nfPilulas(int *v) {
  static const int ORDEM[] = { PLR_CC, PLR_AUDIO, PLR_FONTES, PLR_EPISODIOS, PLR_NESTE, PLR_ASPECTO, PLR_INFO };
  int n = 0, i;
  for (i = 0; i < (int)(sizeof ORDEM / sizeof ORDEM[0]); i++)
    if (nfTemAcao(ORDEM[i]) > 0) v[n++] = ORDEM[i];
  return n;
}

static const char *nfRotulo(int id) {
  switch (id) {
    case PLR_CC: return nfPlT("Legendas", "Subtítulos", "Subtitles");
    case PLR_AUDIO: return "Audio";
    case PLR_FONTES: return nfPlT("Fontes", "Fuentes", "Sources");
    case PLR_EPISODIOS: return epE > 0 ? nfPlT("Episódios", "Episodios", "Episodes") : nfPlT("Semelhantes", "Similares", "More like this");
    case PLR_NESTE: return nfPlT("Neste episódio", "En este episodio", "In this episode");
    case PLR_ASPECTO: return nfPlT("Tela", "Pantalla", "Screen");
    case PLR_INFO: return nfPlT("Informações", "Información", "Info");
    case PLR_REINICIAR: return nfPlT("Do começo", "Desde el inicio", "Start over");
    case PLR_PROXIMO: return nfPlT("Próximo episódio", "Siguiente episodio", "Next episode");
    case NFP_VOLTAR: return nfPlT("Voltar", "Atrás", "Back");
    default: return "";
  }
}

static int nfPilulaPara(int *v, int n) {
  if (n <= 0) return PLR_PLAY;
  if (nfPilulaMem >= n) nfPilulaMem = n - 1;
  if (nfPilulaMem < 0) nfPilulaMem = 0;
  return v[nfPilulaMem];
}

static int nfTecla(SDL_Keycode k, int rep) {
  int topo[3], nt = nfTopoAcoes(topo), pil[8], np = nfPilulas(pil), pos = -1, i;
  int ok = k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE;
  if (nfTop >= 0) {
    if (nfTop >= nt) nfTop = nt - 1;
    if (k == SDLK_LEFT) { if (nfTop > 0) nfTop--; }
    else if (k == SDLK_RIGHT) { if (nfTop < nt - 1) nfTop++; }
    else if (k == SDLK_DOWN) { nfTop = -1; botao = PLR_PLAY; barraFoco = 0; }
    else if (k == SDLK_UP) { nfTop = -1; esconderControles(); return 1; }
    else if (ok) {
      int id = topo[nfTop];
      if (id == NFP_VOLTAR) { saindo = 1; pediuSair = 1; nfTop = -1; return 1; }
      nfTop = -1; botao = PLR_PLAY; barraFoco = 0;
      ativarBotao(id, rep);
    } else return 0;
    acordar();
    return 1;
  }
  if (barraFoco) {
    if (k == SDLK_UP) {
      if (!skipFoco && trechoPulavel(NULL)) skipFoco = 1;
      else { barraFoco = 0; skipFoco = 0; nfTop = 0; }
      acordar();
      return 1;
    }
    if (k == SDLK_DOWN) {
      barraFoco = 0;
      botao = nfPilulaPara(pil, np);
      acordar();
      return 1;
    }
    return 0;
  }
  if (botao == PLR_PLAY) {
    if (k == SDLK_RIGHT) { if (duracaoSeg > 0.0f) barraFoco = 1; acordar(); return 1; }
    if (k == SDLK_LEFT) { acordar(); return 1; }
    if (k == SDLK_UP) {
      if (trechoPulavel(NULL)) { skipFoco = 1; barraFoco = 1; }
      else nfTop = 0;
      acordar();
      return 1;
    }
    if (k == SDLK_DOWN) { botao = nfPilulaPara(pil, np); acordar(); return 1; }
    return 0;
  }
  for (i = 0; i < np; i++) if (pil[i] == botao) pos = i;
  if (pos < 0) { botao = PLR_PLAY; acordar(); return ok ? 0 : 1; }
  if (k == SDLK_LEFT) { if (pos > 0) { botao = pil[pos - 1]; nfPilulaMem = pos - 1; } acordar(); return 1; }
  if (k == SDLK_RIGHT) { if (pos < np - 1) { botao = pil[pos + 1]; nfPilulaMem = pos + 1; } acordar(); return 1; }
  if (k == SDLK_UP) { nfPilulaMem = pos; botao = PLR_PLAY; acordar(); return 1; }
  if (k == SDLK_DOWN) { nfPilulaMem = pos; esconderControles(); return 1; }
  return 0;
}

static void nfAvisoImagem(const char *texto, int n, int k, Uint32 resta) {
  float ant = gfx_escala(), a = resta < 250u ? resta / 250.0f : 1.0f, w, x, y = 48.0f, h = 76.0f;
  TxtLinha l = txt_linha(TXT_NF_AJ_LIN, texto, 255, 255, 255, 255);
  float pontosW = n > 1 ? n * 12.0f + (n - 1) * 10.0f : 0.0f;
  int i;
  gfx_escala_sair(1.0f);
  w = 32.0f + 36.0f + 18.0f + l.w + (pontosW > 0.0f ? 28.0f + pontosW : 0.0f) + 36.0f;
  x = (1920.0f - w) * 0.5f;
  gfx_cor((GfxRect){ x, y, w, h }, 0.0f, 20 / 255.0f, 20 / 255.0f, 22 / 255.0f, 0.94f * a);
  gfx_cor((GfxRect){ x, y, 6.0f, h }, 0.0f, NFP_VERM_R, NFP_VERM_G, NFP_VERM_B, a);
  gfx_icone((GfxRect){ x + 32.0f, y + (h - 36.0f) * 0.5f, 36.0f, 36.0f }, "pl_ratio", 1.0f, 1.0f, 1.0f, a);
  txt_desenhar_alpha(l, x + 32.0f + 36.0f + 18.0f, y + (h - l.h) * 0.5f, a);
  if (pontosW > 0.0f) {
    float px = x + 32.0f + 36.0f + 18.0f + l.w + 28.0f;
    for (i = 0; i < n; i++) {
      float c = i == k ? 1.0f : 0.4f;
      gfx_cor((GfxRect){ px + i * 22.0f, y + (h - 12.0f) * 0.5f, 12.0f, 12.0f }, 0.0f, c, c, c, a);
    }
  }
  gfx_escala_sair(ant);
}

static void nfSpinner(float cx, float cy, float d, Uint32 agora, float a) {
  GfxRect r = { cx - d * 0.5f, cy - d * 0.5f, d, d };
  float ini = (float)(agora % 900u) / 900.0f;
  gfx_anel(r, 0.5f, 7.0f, 1.0f, 1.0f, 1.0f, 0.14f * a);
  gfx_arco(r, 7.0f, ini, 0.25f, NFP_VERM_R, NFP_VERM_G, NFP_VERM_B, a);
}

static void nfCarregando(Uint32 agora) {
  float ant = gfx_escala(), t, pct;
  char txt[16];
  TxtLinha l;
  if (!nfCarDesde || agora - nfQuadro > 1500u) nfCarDesde = agora;
  nfQuadro = agora;
  t = (float)(agora - nfCarDesde);
  pct = 92.0f * (1.0f - expf(-t / 7000.0f));
  if (pct > 99.0f) pct = 99.0f;
  gfx_escala_sair(1.0f);
  gfx_cor((GfxRect){ 0, 0, 1920.0f, 1080.0f }, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f);
  nfSpinner(960.0f, 540.0f, 104.0f, agora, 1.0f);
  snprintf(txt, sizeof txt, "%d%%", (int)pct);
  l = txt_linha(TXT_NF_SUB, txt, 255, 255, 255, 255);
  txt_desenhar(l, 960.0f - l.w * 0.5f, 540.0f - l.h * 0.5f);
  gfx_escala_sair(ant);
}

static void nfErro(float a) {
  float ant = gfx_escala(), y, bw[2], tot, x;
  const char *tit = nfPlT("Não foi possível reproduzir", "No se pudo reproducir", "Playback failed");
  const char *msg = erroTitulo[0] ? erroTitulo : nfPlT("Esta fonte não abriu.", "Esta fuente no abrió.", "This source did not open.");
  const char *rot[2];
  TxtLinha lt, lm, ld;
  int i;
  rot[0] = nfPlT("Outras fontes", "Otras fuentes", "Other sources");
  rot[1] = nfPlT("Voltar", "Atrás", "Back");
  gfx_escala_sair(1.0f);
  gfx_cor((GfxRect){ 0, 0, 1920.0f, 1080.0f }, 0.0f, 0.0f, 0.0f, 0.0f, 0.94f * a);
  lt = txt_linha_corta(TXT_ILHA_PERGUNTA, tit, 255, 255, 255, 255, 1600.0f);
  lm = txt_linha_corta(TXT_ILHA_CORPO, msg, 209, 209, 209, 255, 1600.0f);
  ld = txt_linha_corta(TXT_ILHA_TEXTO, erroDica, 184, 184, 184, 255, 1600.0f);
  y = 540.0f - (lt.h + 20.0f + lm.h + (erroDica[0] ? 14.0f + ld.h : 0.0f) + 40.0f + 56.0f) * 0.5f;
  txt_desenhar_alpha(lt, 960.0f - lt.w * 0.5f, y, a);
  y += lt.h + 20.0f;
  txt_desenhar_alpha(lm, 960.0f - lm.w * 0.5f, y, a);
  y += lm.h;
  if (erroDica[0]) { y += 14.0f; txt_desenhar_alpha(ld, 960.0f - ld.w * 0.5f, y, a); y += ld.h; }
  y += 40.0f;
  for (i = 0; i < 2; i++) {
    TxtLinha l = txt_linha(TXT_AJ_NOME, rot[i], 255, 255, 255, 255);
    bw[i] = l.w + 56.0f < 220.0f ? 220.0f : l.w + 56.0f;
  }
  tot = bw[0] + 12.0f + bw[1];
  x = 960.0f - tot * 0.5f;
  for (i = 0; i < 2; i++) {
    int f = erroBotao == i, c = f ? 0 : 255;
    GfxRect r = { x, y, bw[i], 56.0f };
    TxtLinha l = txt_linha(TXT_AJ_NOME, rot[i], c, c, c, 255);
    gfx_cor(r, 0.25f, 1.0f, 1.0f, 1.0f, (f ? 1.0f : 0.16f) * a);
    txt_desenhar_alpha(l, x + (bw[i] - l.w) * 0.5f, y + (56.0f - l.h) * 0.5f, a);
    x += bw[i] + 12.0f;
  }
  gfx_escala_sair(ant);
}

static void nfParental(float tg, float total, const char *classif) {
  float ant = gfx_escala(), x = 96.0f, y = 210.0f, a, h;
  int i, np = parental_n(), n0 = classif && classif[0] ? 1 : 0;
  if (np < 1) return;
  a = anim_clamp(tg / 0.3f, 0.0f, 1.0f);
  if (total - tg < 0.3f) a = anim_clamp((total - tg) / 0.3f, 0.0f, 1.0f);
  if (a <= 0.004f) return;
  gfx_escala_sair(1.0f);
  h = (float)(np + n0) * 36.0f + (float)(np + n0 - 1) * 4.0f;
  gfx_cor((GfxRect){ x, y, 6.0f, h * a }, 3.0f / (h * a > 6.0f ? h * a : 6.0f), NFP_VERM_R, NFP_VERM_G, NFP_VERM_B, a);
  if (n0) {
    TxtLinha l = txt_linha(TXT_AJ_NOME, classif, 255, 255, 255, 255);
    txt_desenhar_alpha(l, x + 26.0f, y + (36.0f - l.h) * 0.5f, a);
  }
  for (i = 0; i < np; i++) {
    float yi = y + (float)(i + n0) * 40.0f;
    float ai = a * anim_clamp((tg - 0.1f * (float)(i + n0)) / 0.2f, 0.0f, 1.0f);
    const char *gv = parental_gravidade(i);
    TxtLinha lr = txt_linha(TXT_G22M, parental_rotulo(i), 255, 255, 255, 217);
    TxtLinha ls = txt_linha(TXT_G22M, " \xc2\xb7 ", 255, 255, 255, 102);
    TxtLinha lg = txt_linha(TXT_G22M, gv ? gv : "", 255, 255, 255, 128);
    float xx = x + 26.0f;
    if (total - tg < 0.3f) ai = a;
    if (ai <= 0.004f) continue;
    txt_desenhar_alpha(lr, xx, yi + (36.0f - lr.h) * 0.5f, ai); xx += lr.w;
    if (gv && gv[0]) {
      txt_desenhar_alpha(ls, xx, yi + (36.0f - ls.h) * 0.5f, ai); xx += ls.w;
      txt_desenhar_alpha(lg, xx, yi + (36.0f - lg.h) * 0.5f, ai);
    }
  }
  gfx_escala_sair(ant);
}

static void nfBuffer(Uint32 agora) {
  float ant = gfx_escala();
  gfx_escala_sair(1.0f);
  nfSpinner(960.0f, 540.0f, 104.0f, agora, 1.0f);
  gfx_escala_sair(ant);
}

static void nfEpisodioLinha(char *dst, size_t n) {
  const char *sep = strstr(linhaEp, " \xc2\xb7 ");
  dst[0] = 0;
  if (epE <= 0) return;
  if (sep && sep[4]) snprintf(dst, n, "%s%d: E%d \xc2\xab%s\xc2\xbb", nfPlT("T", "T", "S"), epT, epE, sep + 4);
  else snprintf(dst, n, "%s%d: E%d", nfPlT("T", "T", "S"), epT, epE);
}

static void nfPausaDesenhar(const CatItem *c, float a) {
  char lin[260];
  float y = 300.0f;
  if (a <= 0.004f || !c) return;
  gfx_veu_css((GfxRect){ 0, 0, 1920.0f, 1080.0f }, 2, 0.0f, 0.70f, 0.60f * a);
  {
    const char *marca = artehero_logo_sessao(c);
    GLuint t = marca ? tex_obter_larg_qualquer(marca, 620) : 0;
    if (t) {
      float asp = tex_aspecto(marca), w = 620.0f, h;
      if (asp <= 0.0f) asp = 3.0f;
      h = w / asp;
      if (h > 220.0f) { h = 220.0f; w = h * asp; }
      gfx_tex_aspect_atual = 0.0f;
      gfx_rect((GfxRect){ NFP_X, y + 220.0f - h, w, h }, t, GFX_TEXTO, 0, 0, 0, 0.0f, 1, 1, 1, a);
      y += 220.0f;
    } else {
      float h = txt_bloco_corta(TXT_NF_HERO_TIT, c->titulo, 255, 255, 255, 0, 0, 760.0f, 80.0f, 0.0f, 2);
      txt_bloco_corta(TXT_NF_HERO_TIT, c->titulo, 255, 255, 255, NFP_X, y, 760.0f, 80.0f, a, 2);
      y += h;
    }
  }
  nfEpisodioLinha(lin, sizeof lin);
  if (lin[0]) {
    TxtLinha l = txt_linha_corta(TXT_NF_ROW, lin, 255, 255, 255, 255, 760.0f);
    txt_desenhar_alpha(l, NFP_X, y + 24.0f, a);
  }
}

static void nfTopoBotao(int id, float x, int foco, float a) {
  GfxRect r = { x, NFP_TOPO_Y, NFP_TOPO_D, NFP_TOPO_D };
  const char *ic = id == NFP_VOLTAR ? "pl_chevron-left" : id == PLR_REINICIAR ? "pl_rotate-ccw" : "pl_skip-forward";
  if (foco) gfx_cor(r, 0.5f, 1.0f, 1.0f, 1.0f, 0.24f * a);
  gfx_icone((GfxRect){ x + 16.0f, NFP_TOPO_Y + 16.0f, 44.0f, 44.0f }, ic, 1.0f, 1.0f, 1.0f, a);
  if (foco) {
    char up[64];
    int i;
    snprintf(up, sizeof up, "%s", nfRotulo(id));
    for (i = 0; up[i]; i++) if (up[i] >= 'a' && up[i] <= 'z') up[i] = (char)(up[i] - 32);
    { TxtLinha l = txt_linha(TXT_NF_KIND, up, 255, 255, 255, 255);
      float lx = x + NFP_TOPO_D * 0.5f - l.w * 0.5f;
      if (lx < 24.0f) lx = 24.0f;
      txt_desenhar_alpha(l, lx, NFP_TOPO_Y + 88.0f, a); }
  }
}

static void nfOsd(Uint32 agora, float a, const CatItem *c) {
  float ant = gfx_escala(), eu = gfx_escala_ui();
  float ca = a * cheio, frac, bx = 0.0f, bw = 0.0f, xCur;
  int topo[3], nt = nfTopoAcoes(topo), pil[8], np = nfPilulas(pil), i;
  char t1[24], t2[24];
  int pausado = !tocando && comVideo && !scrubbing && !player_carregando() && !erroFonte;
  if (pausado) {
    if (!nfPausaDesde) nfPausaDesde = agora;
  } else nfPausaDesde = 0;
  nfPausa = anim_mola(nfPausa, (pausado && agora - nfPausaDesde > 1200u) ? 1.0f : 0.0f, 1.0f / 60.0f, 8.0f);
  if (nfPausa < 0.002f) nfPausa = 0.0f;
  gfx_escala_sair(1.0f);
  nfPausaDesenhar(c, nfPausa);
  if (a <= 0.005f) { gfx_escala_sair(ant); desenharAcoesEpisodio(); return; }
  gfx_veu_css((GfxRect){ 0, 0, 1920.0f, 300.0f }, 1, 1.2f, 1.0f, 0.70f * ca);
  gfx_veu_css((GfxRect){ 0, 1080.0f - 460.0f, 1920.0f, 460.0f }, 0, 1.2f, 1.0f, 0.85f * a);
  for (i = 0; i < nt; i++) nfTopoBotao(topo[i], 84.0f + i * 104.0f, nfTop == i, ca);
  if (c) {
    char lin[260];
    TxtLinha tl = txt_linha_corta(TXT_NF_ROW, c->titulo, 255, 255, 255, 255, 900.0f);
    txt_desenhar_alpha(tl, 1824.0f - tl.w, 60.0f, ca);
    nfEpisodioLinha(lin, sizeof lin);
    if (lin[0]) {
      TxtLinha l2 = txt_linha_corta(TXT_NF_META, lin, 255, 255, 255, 220, 900.0f);
      txt_desenhar_alpha(l2, 1824.0f - l2.w, 60.0f + tl.h + 4.0f, ca);
    }
  }
  {
    GfxRect pr = { NFP_X, NFP_BARRA_Y - NFP_PLAY_D * 0.5f, NFP_PLAY_D, NFP_PLAY_D };
    int fp = botao == PLR_PLAY && !barraFoco && nfTop < 0 && !skipFoco;
    float ic = fp ? 20 / 255.0f : 1.0f;
    gfx_cor(pr, 0.5f, 1.0f, 1.0f, 1.0f, (fp ? 1.0f : 0.2f) * a);
    gfx_icone((GfxRect){ pr.x + 23.0f, pr.y + 23.0f, 38.0f, 38.0f }, tocando ? "pl_pause-f" : "pl_play-f", ic, ic, ic, a);
  }
  frac = duracaoSeg > 0.0f ? anim_clamp(posVis / duracaoSeg, 0.0f, 1.0f) : 0.0f;
  plrui_tempo(t1, sizeof t1, posVisSolto ? posVis : posSeg);
  plrui_tempo(t2, sizeof t2, duracaoSeg);
  xCur = NFP_X + NFP_PLAY_D + 32.0f;
  {
    TxtLinha l1 = txt_linha(TXT_NF_META, t1, 255, 255, 255, 255);
    TxtLinha l2 = txt_linha(TXT_NF_META, t2, 255, 255, 255, 255);
    float w1 = l1.w > 96.0f ? l1.w : 96.0f, w2 = l2.w > 96.0f ? l2.w : 96.0f;
    int fb = barraFoco && !skipFoco && nfTop < 0;
    float h = fb ? 10.0f : 6.0f;
    float bufFrac = duracaoSeg > 0.0f ? anim_clamp(video_buffer_fim() / duracaoSeg, 0.0f, 1.0f) : 0.0f;
    txt_desenhar_alpha(l1, xCur, NFP_BARRA_Y - l1.h * 0.5f, a);
    bx = xCur + w1 + 24.0f;
    bw = 1824.0f - w2 - 24.0f - bx;
    txt_desenhar_alpha(l2, 1824.0f - l2.w, NFP_BARRA_Y - l2.h * 0.5f, a);
    gfx_cor((GfxRect){ bx, NFP_BARRA_Y - h * 0.5f, bw, h }, 0.5f, 1.0f, 1.0f, 1.0f, 0.35f * a);
    if (bufFrac > frac) gfx_cor((GfxRect){ bx, NFP_BARRA_Y - h * 0.5f, bw * bufFrac, h }, 0.5f, 1.0f, 1.0f, 1.0f, 0.20f * a);
    if (frac > 0.0f) gfx_cor((GfxRect){ bx, NFP_BARRA_Y - h * 0.5f, bw * frac, h }, 0.5f, NFP_VERM_R, NFP_VERM_G, NFP_VERM_B, a);
    if (fb) gfx_cor((GfxRect){ bx + bw * frac - 14.0f, NFP_BARRA_Y - 14.0f, 28.0f, 28.0f }, 0.5f, NFP_VERM_R, NFP_VERM_G, NFP_VERM_B, a);
  }
  if (np > 0 && ca > 0.004f) {
    float wt = 0.0f, x;
    TxtLinha ls[8];
    for (i = 0; i < np; i++) {
      ls[i] = txt_linha(TXT_NF_KIND, nfRotulo(pil[i]), 255, 255, 255, 255);
      wt += ls[i].w + 52.0f + (i ? 16.0f : 0.0f);
    }
    x = 960.0f - wt * 0.5f;
    for (i = 0; i < np; i++) {
      GfxRect r = { x, NFP_PILULA_Y, ls[i].w + 52.0f, NFP_PILULA_H };
      int f = botao == pil[i] && !barraFoco && nfTop < 0 && !skipFoco;
      float tc = f ? 20 / 255.0f : 1.0f;
      if (f) gfx_cor(r, 0.5f, 1.0f, 1.0f, 1.0f, ca);
      else gfx_cor(r, 0.5f, 120 / 255.0f, 135 / 255.0f, 160 / 255.0f, 0.42f * ca);
      txt_desenhar_tom(ls[i], r.x + 26.0f, r.y + (r.h - ls[i].h) * 0.5f, tc, tc, tc, ca);
      x += r.w + 16.0f;
    }
  }
  gfx_escala_sair(ant);
  {
    ESCALA_INI();
    seekrMiniatura(bx / eu, bw / eu, frac, NFP_BARRA_Y / eu, a);
    ESCALA_FIM();
  }
  desenharAcoesEpisodio();
}
