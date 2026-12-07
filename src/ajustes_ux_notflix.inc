#define NFA_NAV_X    68.0f
#define NFA_NAV_W    440.0f
#define NFA_TOPO     112.0f
#define NFA_NAV_H    88.0f
#define NFA_NAV_P    116.0f
#define NFA_X        540.0f
#define NFA_DIR      1852.0f
#define NFA_FIM      1056.0f
#define NFA_LIN_MIN  128.0f
#define NFA_SUB_LH   38.0f

static float nfaRolagem, nfaRolNav;
static int nfaSecVista = -1;
static Uint32 nfaTick, nfaNavDesde;
static int nfaNavFoco = -2;


static const char *nfaT(const char *pt, const char *es, const char *en) {
  int lg = ajustes_idioma();
  return lg == IDIOMA_PT ? pt : lg == IDIOMA_ES ? es : en;
}

static int nfaSecMostrada(void) {
  int s = (focoIndice && uxIndice >= 2) ? uxIndice - 2 : secAtual;
  if (s < 0) s = 0;
  if (s >= nSecoes) s = nSecoes - 1;
  return s;
}

static void nfaMaiusc(const char *src, char *dst, size_t n) {
  size_t i = 0, j = 0;
  while (src[i] && j + 2 < n) {
    unsigned char c = (unsigned char)src[i];
    if (c >= 'a' && c <= 'z') { dst[j++] = (char)(c - 32); i++; }
    else if (c == 0xC3 && src[i + 1]) {
      unsigned char d = (unsigned char)src[i + 1];
      if (d >= 0xA0 && d <= 0xBE && d != 0xB7) d = (unsigned char)(d - 0x20);
      dst[j++] = (char)c; dst[j++] = (char)d; i += 2;
    } else dst[j++] = src[i++];
  }
  dst[j] = 0;
}

static const char *nfaSubtitulo(int i, char *buf, size_t n) {
  buf[0] = 0;
  if (TELA[i].tipo == IT_OPC) {
    const char *aj = ajudaOpcao(TELA[i].op);
    return aj && aj[0] ? i18n(aj) : NULL;
  }
  if (TELA[i].tipo == IT_MAIS) {
    maisContar(secDoItem[i], buf, n);
    return buf[0] ? buf : NULL;
  }
  if (TELA[i].sub && TELA[i].sub[0]) return i18n(TELA[i].sub);
  return NULL;
}

static float nfaLargTexto(void) { return NFA_DIR - NFA_X - 64.0f - 300.0f; }

static float nfaAltura(int i, int primeiro) {
  char b[200];
  const char *s;
  float h;
  if (TELA[i].tipo == IT_ROT) return (primeiro ? 0.0f : 32.0f) + 36.0f + 16.0f;
  s = nfaSubtitulo(i, b, sizeof b);
  h = 40.0f + 46.0f;
  if (s) h += 4.0f + txt_bloco_corta(TXT_NF_AJ_SUB, s, 255, 255, 255, 0, 0, nfaLargTexto(), NFA_SUB_LH, 0.0f, 2);
  return h < NFA_LIN_MIN ? NFA_LIN_MIN : h;
}

static void nfaToggle(int op, float xDir, float yc, int ligado, int foco, float a) {
  float on = aj2PilulaOn(op, ligado);
  GfxRect r = { xDir - 80.0f, yc - 22.0f, 80.0f, 44.0f };
  float off = foco ? 142.0f : 58.0f, offB = foco ? 150.0f : 66.0f;
  float t0 = 196.0f / 255.0f, tb = 204.0f / 255.0f;
  gfx_cor(r, 0.5f, anim_mistura(off, 229.0f, on) / 255.0f, anim_mistura(off, 9.0f, on) / 255.0f,
          anim_mistura(offB, 20.0f, on) / 255.0f, a);
  gfx_cor((GfxRect){ r.x + 4.0f + on * 36.0f, r.y + 4.0f, 36.0f, 36.0f }, 0.5f,
          anim_mistura(t0, 1.0f, on), anim_mistura(t0, 1.0f, on), anim_mistura(tb, 1.0f, on), a);
}

static void nfaNav(int sec, float dt, float a) {
  int s;
  float alvo = 0.0f, total = nSecoes * NFA_NAV_P - (NFA_NAV_P - NFA_NAV_H), vis = NFA_FIM - NFA_TOPO;
  int foco0 = focoIndice && uxTopo < 0 && uxIndice >= 2;
  {
    int fa = foco0 ? uxIndice - 2 : -1;
    if (fa != nfaNavFoco) { nfaNavFoco = fa; nfaNavDesde = SDL_GetTicks(); }
  }
  if (total > vis) {
    alvo = sec * NFA_NAV_P + NFA_NAV_H * 0.5f - vis * 0.5f;
    if (alvo < 0.0f) alvo = 0.0f;
    if (alvo > total - vis) alvo = total - vis;
  }
  nfaRolNav = ajustes_animacoes_reduzidas() ? alvo : anim_mola(nfaRolNav, alvo, dt, 14.0f);
  gfx_recorte(0.0f, NFA_TOPO, NFA_NAV_X + NFA_NAV_W + 8.0f, NFA_FIM - NFA_TOPO);
  for (s = 0; s < nSecoes; s++) {
    float y = NFA_TOPO + s * NFA_NAV_P - nfaRolNav;
    GfxRect r = { NFA_NAV_X, y, NFA_NAV_W, NFA_NAV_H };
    int foco = foco0 && s == uxIndice - 2, sel = s == sec;
    float c = foco ? 0.0f : sel ? 1.0f : 196.0f / 255.0f, cb = foco ? 0.0f : sel ? 1.0f : 204.0f / 255.0f;
    const char *ic = TELA[secIni[s]].icone;
    TxtLinha l;
    if (y + NFA_NAV_H < NFA_TOPO || y > NFA_FIM) continue;
    if (foco) gfx_cor(r, 8.0f / r.h, 1.0f, 1.0f, 1.0f, a);
    else if (sel) gfx_cor((GfxRect){ r.x + 4.0f, r.y + r.h * 0.5f - 22.0f, 6.0f, 44.0f }, 0.0f, 229 / 255.0f, 9 / 255.0f, 20 / 255.0f, a);
    if (ic && ic[0]) gfx_icone((GfxRect){ r.x + 32.0f, r.y + 26.0f, 36.0f, 36.0f }, ic, c, c, cb, (foco || sel ? 1.0f : 0.76f) * a);
    gfx_icone((GfxRect){ r.x + r.w - 24.0f - 36.0f, r.y + 26.0f, 36.0f, 36.0f }, "aj_chevron-right", c, c, cb, 0.76f * a);
    {
      float lx = r.x + 32.0f + 36.0f + 20.0f, lw = r.x + r.w - 24.0f - 36.0f - 12.0f - lx;
      l = txt_linha(TXT_NF_AJ_NAV, i18n(TELA[secIni[s]].titulo), 255, 255, 255, 255);
      if (foco && l.w > lw) {
        float vao = 64.0f, ciclo = l.w + vao, vel = 60.0f;
        float tt = (SDL_GetTicks() - nfaNavDesde) / 1000.0f - 1.2f, off = 0.0f;
        if (tt > 0.0f) off = fmodf(tt * vel, ciclo + vel * 1.5f);
        if (off > ciclo) off = 0.0f;
        float y0 = r.y < NFA_TOPO ? NFA_TOPO : r.y, y1 = r.y + r.h > NFA_FIM ? NFA_FIM : r.y + r.h;
        gfx_recorte(lx, y0, lw, y1 - y0);
        txt_desenhar_tom(l, lx - off, r.y + (r.h - l.h) * 0.5f, c, c, cb, a);
        if (off > 0.0f) txt_desenhar_tom(l, lx - off + ciclo, r.y + (r.h - l.h) * 0.5f, c, c, cb, a);
        gfx_recorte(0.0f, NFA_TOPO, NFA_NAV_X + NFA_NAV_W + 8.0f, NFA_FIM - NFA_TOPO);
      } else {
        l = txt_linha_corta(TXT_NF_AJ_NAV, i18n(TELA[secIni[s]].titulo), 255, 255, 255, 255, lw);
        txt_desenhar_tom(l, lx, r.y + (r.h - l.h) * 0.5f, c, c, cb, a);
      }
    }
  }
  gfx_sem_recorte();
}


static void nfaChipTexto(int t, char *b, size_t n) {
  char d[96];
  b[0] = d[0] = 0;
  if (t == AJ2_T_RESOLVER) snprintf(b, n, "%s", i18n("Resolver um problema"));
  else if (t == AJ2_T_TOUR) snprintf(b, n, "%s", i18n("O que o Nuvio faz?"));
  else aj2TopoTexto(t, b, n, d, sizeof d);
  (void)d;
}

static float nfaChips(float y0, float a) {
  float x = NFA_X, y = y0, cromo = 24.0f + 30.0f + 12.0f + 28.0f;
  int k, n = 0;
  char b[200];
  for (k = 0; k < NFA_NCHIP; k++) {
    int t = NFA_CHIPS[k], foco = uxTopo == t;
    float c = foco ? 0.0f : 1.0f;
    TxtLinha l;
    GfxRect r;
    if (!aj2TopoVisivel(t)) continue;
    nfaChipTexto(t, b, sizeof b);
    l = txt_linha_corta(TXT_NF_AJ_SUB, b, 255, 255, 255, 255, 460.0f);
    r = (GfxRect){ x, y, cromo + l.w, 56.0f };
    if (n > 0 && r.x + r.w > NFA_DIR) { x = NFA_X; y += 56.0f + 14.0f; r.x = x; r.y = y; }
    n++;
    x = r.x + r.w + 14.0f;
    if (a <= 0.0f) continue;
    if (foco) gfx_cor(r, 8.0f / r.h, 1.0f, 1.0f, 1.0f, a);
    else gfx_cor(r, 8.0f / r.h, 38 / 255.0f, 38 / 255.0f, 44 / 255.0f, a);
    gfx_icone((GfxRect){ r.x + 24.0f, r.y + 13.0f, 30.0f, 30.0f }, aj2TopoIcone(t), c, c, c, a);
    txt_desenhar_tom(l, r.x + 24.0f + 30.0f + 12.0f, r.y + (r.h - l.h) * 0.5f, c, c, c, a);
  }
  return n ? y - y0 + 56.0f : 0.0f;
}

static void nfaLinha(int i, float y, float h, int primeiro, int foco, float a) {
  GfxRect r = { NFA_X, y, NFA_DIR - NFA_X, h };
  float tx = r.x + 32.0f, xd = r.x + r.w - 32.0f, cy = y + h * 0.5f;
  float cr = foco ? 0.0f : 1.0f, sr = foco ? 60 / 255.0f : 196 / 255.0f, sb = foco ? 68 / 255.0f : 204 / 255.0f;
  float va = 1.0f, ty;
  const char *rot, *sub;
  char vb[200], sbuf[200];
  int seta = 0;
  if (TELA[i].tipo == IT_ROT) {
    TxtLinha l = txt_linha_corta(TXT_NF_AJ_GRP, i18n(TELA[i].titulo), 244, 244, 245, 255, r.w);
    txt_desenhar_alpha(l, NFA_X, y + (primeiro ? 0.0f : 32.0f) + (36.0f - l.h) * 0.5f, a);
    return;
  }
  if (foco) gfx_cor(r, 8.0f / r.h, 1.0f, 1.0f, 1.0f, a);
  else gfx_cor((GfxRect){ r.x, y + h - 2.0f, r.w, 2.0f }, 0.0f, 38 / 255.0f, 38 / 255.0f, 44 / 255.0f, a);
  vb[0] = 0;
  sub = nfaSubtitulo(i, sbuf, sizeof sbuf);
  float sh = sub ? 4.0f + txt_bloco_corta(TXT_NF_AJ_SUB, sub, 255, 255, 255, 0, 0, nfaLargTexto(), NFA_SUB_LH, 0.0f, 2) : 0.0f;
  float vcy = cy - sh * 0.5f;
  if (TELA[i].tipo == IT_OPC) {
    int op = TELA[i].op, tipo = ajTipo(op);
    if (inativa(op)) va = 0.45f;
    rot = i18n(rotuloOpcao(op));
    if (tipo == AJL_TOG) {
      nfaToggle(op, xd, vcy, lig(op), foco, va * a);
      xd -= 80.0f + 20.0f;
    } else {
      snprintf(vb, sizeof vb, "%s", textoValor(op));
      seta = tipo != AJL_LER;
    }
  } else if (TELA[i].tipo == IT_MAIS) {
    rot = nfaT("Mais opções", "Más opciones", "More options");
    seta = 1;
  } else {
    rot = i18n(TELA[i].titulo);
    seta = 1;
  }
  if (seta) {
    gfx_icone((GfxRect){ xd - 36.0f, vcy - 18.0f, 36.0f, 36.0f }, "aj_chevron-right", cr, cr, cr, 0.76f * va * a);
    xd -= 36.0f + 20.0f;
  }
  if (vb[0]) {
    TxtLinha v = txt_linha_corta(TXT_NF_AJ_VAL, vb, 255, 255, 255, 255, 460.0f);
    txt_desenhar_tom(v, xd - v.w, vcy - v.h * 0.5f, foco ? 0.0f : sr, foco ? 0.0f : sr, foco ? 0.0f : sb, va * a);
    xd -= v.w + 24.0f;
  }
  {
    TxtLinha l = txt_linha_corta(TXT_NF_AJ_LIN, rot, 255, 255, 255, 255, xd - tx);
    ty = cy - (46.0f + sh) * 0.5f;
    txt_desenhar_tom(l, tx, ty + (46.0f - l.h) * 0.5f, cr, cr, cr, va * a);
    if (sub) {
      int sR = (int)(sr * 255.0f), sB = (int)(sb * 255.0f);
      txt_bloco_corta(TXT_NF_AJ_SUB, sub, sR, sR, sB, tx, ty + 46.0f + 4.0f, nfaLargTexto(), NFA_SUB_LH, va * a, 2);
    }
  }
}

static void nfaPagina(float a) {
  float ant = gfx_escala(), y, alvo, focoY = -1.0f, focoH = 0.0f, total, cab, dt;
  int sec = nfaSecMostrada(), i, ini, fim, prim;
  Uint32 agora = SDL_GetTicks();
  char tit[200];
  dt = nfaTick ? (agora - nfaTick) / 1000.0f : 0.016f;
  if (dt > 0.1f || dt < 0.0f) dt = 0.016f;
  nfaTick = agora;
  gfx_escala_sair(1.0f);
  gfx_cor((GfxRect){ 0, 0, 1920.0f, 1080.0f }, 0.0f, 11 / 255.0f, 11 / 255.0f, 13 / 255.0f, 1.0f);
  nfaNav(sec, dt, a);
  ini = secIni[sec] + 1;
  fim = secFim(sec);
  if (nfaSecVista != sec) { nfaSecVista = sec; nfaRolagem = 0.0f; }
  cab = 6.0f + 104.0f + (TELA[secIni[sec]].sub ? 12.0f + 42.0f : 0.0f) + 6.0f + 24.0f + (nfaChipsN() ? nfaChips(0.0f, 0.0f) + 32.0f : 0.0f);
  y = cab;
  prim = 1;
  for (i = ini; i < fim; i++) {
    int foco = !focoIndice && uxTopo < 0 && i == focoItem;
    float h;
    if (!visivel(i) || TELA[i].tipo == IT_SEC) continue;
    h = nfaAltura(i, prim);
    if (foco) { focoY = y; focoH = h; }
    y += h;
    prim = 0;
  }
  total = y + 24.0f;
  {
    float vis = NFA_FIM - NFA_TOPO;
    alvo = nfaRolagem;
    if (focoY < 0.0f) alvo = 0.0f;
    else {
      if (focoY - alvo < vis * 0.3f) alvo = focoY - vis * 0.3f;
      if (focoY + focoH - alvo > vis * 0.8f) alvo = focoY + focoH - vis * 0.8f;
    }
    if (alvo > total - vis) alvo = total - vis;
    if (alvo < 0.0f) alvo = 0.0f;
  }
  nfaRolagem = ajustes_animacoes_reduzidas() ? alvo : anim_mola(nfaRolagem, alvo, dt, 14.0f);
  if (fabsf(nfaRolagem - alvo) < 0.5f) nfaRolagem = alvo;
  gfx_recorte(NFA_X - 4.0f, NFA_TOPO, NFA_DIR - NFA_X + 8.0f, NFA_FIM - NFA_TOPO);
  y = NFA_TOPO - nfaRolagem;
  {
    TxtLinha l;
    float yh = y + 6.0f + 104.0f + (TELA[secIni[sec]].sub ? 12.0f + 42.0f : 0.0f) + 6.0f + 24.0f;
    if (nfaChipsN()) nfaChips(yh, a);
    nfaMaiusc(i18n(TELA[secIni[sec]].titulo), tit, sizeof tit);
    l = txt_linha_corta(TXT_NF_AJ_TIT, tit, 255, 255, 255, 255, NFA_DIR - NFA_X);
    txt_desenhar_alpha(l, NFA_X, y + 6.0f + (104.0f - l.h) * 0.5f, a);
    if (TELA[secIni[sec]].sub) {
      TxtLinha s2 = txt_linha_corta(TXT_NF_AJ_ROT, i18n(TELA[secIni[sec]].sub), 196, 196, 204, 255, NFA_DIR - NFA_X);
      txt_desenhar_alpha(s2, NFA_X, y + 6.0f + 104.0f + 12.0f + (42.0f - s2.h) * 0.5f, a);
    }
  }
  y += cab;
  prim = 1;
  for (i = ini; i < fim; i++) {
    int foco = !focoIndice && uxTopo < 0 && i == focoItem;
    float h;
    if (!visivel(i) || TELA[i].tipo == IT_SEC) continue;
    h = nfaAltura(i, prim);
    if (y + h >= NFA_TOPO && y <= NFA_FIM) nfaLinha(i, y, h, prim, foco, a);
    y += h;
    prim = 0;
  }
  gfx_sem_recorte();
  gfx_escala_sair(ant);
}
