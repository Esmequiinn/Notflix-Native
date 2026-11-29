#define NFD_X        96.0f
#define NFD_LOGO_W   600.0f
#define NFD_LOGO_H   160.0f
#define NFD_TXT_W    880.0f
#define NFD_ACOES_W  780.0f
#define NFD_LINHA_H  62.0f
#define NFD_LINHA_V  4.0f
#define NFD_JANELA   236.0f
#define NFD_FUNDO_R  (11.0f / 255.0f)
#define NFD_FUNDO_G  (11.0f / 255.0f)
#define NFD_FUNDO_B  (13.0f / 255.0f)
#define NFD_VERM_R   (229.0f / 255.0f)
#define NFD_VERM_G   (9.0f / 255.0f)
#define NFD_VERM_B   (20.0f / 255.0f)

static float nfdRolagem;
static int nfdRolIdx = -1;
static Uint32 nfdTick;

static int nfdAtivo(void) {
  return ajustes_home_layout() == HOME_LAYOUT_NOTFLIX && !carro;
}

static const char *nfdT(const char *pt, const char *es, const char *en) {
  int lg = ajustes_idioma();
  return lg == IDIOMA_PT ? pt : lg == IDIOMA_ES ? es : en;
}

static int nfdSecaoOculta(int r) {
  if (!nfdAtivo()) return 0;
  switch (r) {
    case SEC_ABAS_INFO: case SEC_AUD_ARCO: case SEC_AUD_RADAR: case SEC_AUD_DIGITAL:
    case SEC_NOTAS_EP: case SEC_TRAILERS: case SEC_COMENTARIOS: case SEC_ESTUDIOS:
    case SEC_FRASES: case SEC_DETALHES: case SEC_PROGTEMP: case SEC_MUSICAS:
      return 1;
    default:
      return 0;
  }
}

static const char *nfdCabecalho(int r) {
  switch (r) {
    case SEC_RELACIONADOS: return nfdT("Você também pode gostar", "También te podría gustar", "You might also like");
    case SEC_ELENCO: return nfdT("Criadores e elenco", "Creadores y reparto", "Creators and cast");
    case SEC_COLECAO: return nfdT("Coleção", "Colección", "Collection");
    case SEC_NOTAS: return nfdT("Avaliações", "Calificaciones", "Ratings");
    default: return NULL;
  }
}

static void nfdLayout(void) {
  static const int ORD[] = { SEC_TEMPORADAS, SEC_EPISODIOS, SEC_RELACIONADOS, SEC_ELENCO, SEC_COLECAO, SEC_NOTAS };
  float y = ehSerie() ? ANC(NV_DETP_G_TEMP) : ANC(NV_DETF_HERO_FIM);
  float gapTemp = ANC(NV_DETP_G_EP) - ANC(NV_DETP_G_TEMP) - NV_DETP_TEMP_H;
  int o, r;
  if (gapTemp < 8.0f) gapTemp = 8.0f;
  for (r = 0; r < N_SECOES; r++) {
    topoSec[r] = conteudoSec[r] = y;
    alvoSec[r] = NV_DETP_ALVO_FILEIRA;
  }
  for (o = 0; o < (int)(sizeof ORD / sizeof ORD[0]); o++) {
    const char *cab;
    r = ORD[o];
    topoSec[r] = conteudoSec[r] = y;
    if (!secaoPresente(r)) continue;
    if (r == SEC_TEMPORADAS) {
      conteudoSec[r] = y + ANC(NV_DETP_TEMP_Y) - ANC(NV_DETP_G_TEMP);
      y = conteudoSec[r] + NV_DETP_TEMP_H + 32.0f;
      continue;
    }
    cab = cabecalhoDe(r);
    if (cab) {
      conteudoSec[r] = y + NV_DETF_CAB_H + NV_DETF_CAB_GAP;
      y = conteudoSec[r];
    }
    y += alturaSecao(r) + (r == SEC_TEMPORADAS ? gapTemp : NV_DETF_SEC_GAP);
  }
  docFim = y - NV_DETF_SEC_GAP + NV_DETF_PAD_FIM;
  if (docFim < NV_TELA_H) docFim = NV_TELA_H;
  alvoSec[SEC_NOTAS] = alvoQueCabe(alturaSecao(SEC_NOTAS));
}

static int nfdAcoes(int *v) {
  int n = 0;
  const CatItem *ci = cat_item(idx);
  v[n++] = NFD_PLAY;
  if (temInicio()) v[n++] = NFD_INICIO;
  if (ehSerie() && secaoColunas(SEC_EPISODIOS) > 0) v[n++] = NFD_EPIS;
  if (secaoColunas(SEC_RELACIONADOS) > 0) v[n++] = NFD_SIMIL;
  if (temTrailer()) v[n++] = NFD_TRAILER;
  v[n++] = NFD_FONTES;
  if (ci) v[n++] = NFD_LISTA;
  if (ci && !ehSerie()) v[n++] = NFD_VISTO;
  return n;
}

static void nfdFocarSecao(int r) {
  int alvo;
  if (secaoColunas(r) <= 0) return;
  if (r == SEC_EPISODIOS) { sincronizarEpisodioPadrao(); epEscolhido = 1; }
  alvo = r == SEC_EPISODIOS ? foco.colunaLembrada[r] : 0;
  if (alvo >= secaoColunas(r)) alvo = secaoColunas(r) - 1;
  if (alvo < 0) alvo = 0;
  foco.fileira = r;
  foco.coluna = alvo;
  nivel = 1;
}

static void nfdExecutar(int pos, Uint32 dur) {
  int v[NFD_N], n = nfdAcoes(v);
  if (pos < 0 || pos >= n) return;
  switch (v[pos]) {
    case NFD_PLAY:
      if (dur >= NV_HOLD_MS) pedFontes = 1; else pedReproduzir = 1;
      break;
    case NFD_INICIO: pedDoInicio = 1; break;
    case NFD_EPIS: nfdFocarSecao(SEC_EPISODIOS); break;
    case NFD_SIMIL: nfdFocarSecao(SEC_RELACIONADOS); break;
    case NFD_TRAILER: tocarTrailerCheio(0); break;
    case NFD_FONTES: pedFontes = 1; break;
    case NFD_LISTA: pedMarcar = 1; break;
    case NFD_VISTO: {
      const CatItem *ci = cat_item(idx);
      pedAssistido = 1;
      snprintf(pedAssistidoId, sizeof pedAssistidoId, "%s", ci ? ci->imdb : "");
      break; }
    default: break;
  }
}

static int nfdTecla(SDL_Keycode k) {
  int v[NFD_N], n = nfdAcoes(v);
  if (botao >= n) botao = n - 1;
  if (botao < 0) botao = 0;
  if (k == SDLK_UP) { if (botao > 0) botao--; return 1; }
  if (k == SDLK_DOWN) {
    if (botao < n - 1) { botao++; return 1; }
    return 0;
  }
  if (k == SDLK_LEFT || k == SDLK_RIGHT) return 1;
  return 0;
}

static void nfdFundo(float aEntrada) {
  GfxRect tela = { 0, 0, NV_TELA_W, NV_TELA_H };
  const char *arte = arteDe(idx);
  GLuint tex = arte ? tex_obter_hero(arte) : 0;
  float ant = gfx_escala(), a = aEntrada * (1.0f - pg);
  gfx_cor(tela, 0.0f, NFD_FUNDO_R, NFD_FUNDO_G, NFD_FUNDO_B, 1.0f);
  if (!tex || a <= 0.004f) return;
  gfx_escala_sair(1.0f);
  {
    GfxRect r = { 0.0f, 0.0f, 1920.0f, 1080.0f };
    gfx_card_forcar_cover_atual = 1.0f;
    gfx_tex_aspect_atual = tex_aspecto(arte);
    gfx_rect(r, tex, GFX_CARD, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 0, a);
    gfx_tex_aspect_atual = 0.0f;
    gfx_card_forcar_cover_atual = 0.0f;
    gfx_veu_css(r, 2, 0.0f, 0.64f, 0.94f * a);
    gfx_veu_css(r, 1, 0.0f, 0.20f, 0.50f * a);
    gfx_veu_css(r, 0, 0.0f, 0.40f, 0.92f * a);
  }
  gfx_escala_sair(ant);
}

static void nfdWordmark(float y, float a) {
  const char *cam = logoapp_caminho(LOGO_NOVO, LOGO_F_HORIZONTAL);
  GLuint t = cam && cam[0] ? tex_obter_larg(cam, 160.0f) : 0;
  float asp;
  if (!t || a <= 0.004f) return;
  asp = tex_aspecto(cam);
  if (asp <= 0.0f) asp = 3.5f;
  gfx_tex_aspect_atual = 0.0f;
  gfx_rect((GfxRect){ 68.0f, y, 36.0f * asp, 36.0f }, t, GFX_TEXTO, 0, 0, 0, 0.0f, 1, 1, 1, a);
}

static void nfdGenero(char *dst, size_t n) {
  const char *g = generoDe(idx), *p;
  dst[0] = 0;
  if (!g) return;
  p = g;
  while (*p) {
    const char *f = strstr(p, "\xc2\xb7");
    size_t len = f ? (size_t)(f - p) : strlen(p), a = 0, b = len;
    char parte[64];
    while (a < b && p[a] == ' ') a++;
    while (b > a && p[b - 1] == ' ') b--;
    if (b - a >= sizeof parte) b = a + sizeof parte - 1;
    memcpy(parte, p + a, b - a);
    parte[b - a] = 0;
    if (parte[0] && strcmp(parte, "Programa de TV") && strcmp(parte, "Filme") &&
        strcmp(parte, "TV Show") && strcmp(parte, "Movie") && strcmp(parte, i18n("Programa de TV")) &&
        strcmp(parte, i18n("Filme"))) {
      snprintf(dst, n, "%s", parte);
      return;
    }
    if (!f) break;
    p = f + 2;
  }
}

static float nfdMeta(float x, float y, float a) {
  char ano[32], dur[64], gen[64], comp[64];
  const char *partes[3];
  int k = 0, i, nota = notaDe(idx);
  const CatItem *ci = cat_item(idx);
  float cx = x, h = 36.0f;
  partirMeta(fichaDe(idx), ano, sizeof ano, dur, sizeof dur);
  { char cru[64]; snprintf(cru, sizeof cru, "%s", dur); desc_duracao_txt(cru, dur, sizeof dur); }
  nfdGenero(gen, sizeof gen);
  comp[0] = 0;
  if (ehSerie()) {
    int nt = nTemps();
    if (nt == 1) snprintf(comp, sizeof comp, "%s", nfdT("1 temporada", "1 temporada", "1 season"));
    else if (nt > 1) snprintf(comp, sizeof comp, nfdT("%d temporadas", "%d temporadas", "%d seasons"), nt);
  } else snprintf(comp, sizeof comp, "%s", dur);
  if (ano[0]) partes[k++] = ano;
  if (gen[0]) partes[k++] = gen;
  if (comp[0]) partes[k++] = comp;
  for (i = 0; i < k; i++) {
    TxtLinha l = txt_linha(TXT_NF_META, partes[i], 244, 244, 245, 255);
    if (i) {
      TxtLinha d = txt_linha(TXT_NF_META, "\xe2\x80\xa2", 180, 180, 186, 255);
      txt_desenhar_alpha(d, cx + 12.0f, y + (h - d.h) * 0.5f, a);
      cx += 12.0f + d.w + 12.0f;
    }
    txt_desenhar_alpha(l, cx, y + (h - l.h) * 0.5f, a);
    cx += l.w;
  }
  if (ci && ci->classificacao[0]) {
    TxtLinha c = txt_linha(TXT_NF_SUB, ci->classificacao, 244, 244, 245, 255);
    GfxRect b = { cx + (k ? 18.0f : 0.0f), y + 2.0f, c.w + 20.0f, h - 4.0f };
    gfx_anel(b, 4.0f / b.h, 2.0f, 1.0f, 1.0f, 1.0f, 0.7f * a);
    txt_desenhar_alpha(c, b.x + 10.0f, b.y + (b.h - c.h) * 0.5f, a);
    cx = b.x + b.w;
  }
  if (nota > 0) {
    float bx = cx + (cx > x ? 22.0f : 0.0f);
    desenhaSeloImdb(bx, y + h * 0.5f, nota, a);
  }
  return (k || (ci && ci->classificacao[0]) || nota > 0) ? h : 0.0f;
}

static int nfdEpisodioRetomado(int *t, int *e, const CatEp **out) {
  int de = 0, i, n;
  *out = NULL;
  if (!ehSerie() || !episodioPadrao(t, e, &de) || *t < 0 || *e <= 0) return 0;
  if (de < 2 && !(*t != 1 || *e != 1)) return 0;
  n = cat_n_episodios(idx);
  for (i = 0; i < n; i++) {
    const CatEp *ep = cat_episodio(idx, i);
    if (ep && ep->temporada == *t && ep->episodio == *e) { *out = ep; break; }
  }
  return 1;
}

static void nfdRotuloPlay(char *rot, size_t n, int *pct, char *falta, size_t nf) {
  const CatItem *ci = cat_item(idx);
  int t = 0, e = 0, de = 0, durMin;
  char ano[32], dur[64];
  *pct = 0;
  falta[0] = 0;
  partirMeta(fichaDe(idx), ano, sizeof ano, dur, sizeof dur);
  durMin = minutosDe(dur);
  if (ehSerie() && episodioPadrao(&t, &e, &de) && t >= 0 && e > 0 && (de == 2 || t != 1 || e != 1)) {
    snprintf(rot, n, "%s %s%d:E%d", de == 2 ? nfdT("Retomar", "Reanudar", "Resume") : nfdT("Assistir", "Ver", "Play"),
             nfdT("T", "T", "S"), t, e);
  } else if (!ehSerie() && ci && ci->progresso > 0 && ci->progresso < ajustes_cw_concluido()) {
    snprintf(rot, n, "%s", nfdT("Retomar", "Reanudar", "Resume"));
  } else {
    snprintf(rot, n, "%s", nfdT("Assistir", "Reproducir", "Play"));
    return;
  }
  if (ci && ci->progresso > 0 && ci->progresso < 100 && (!ehSerie() || de == 2)) {
    *pct = ci->progresso < 2 ? 2 : ci->progresso > 98 ? 98 : ci->progresso;
    if (ci->restanteMin > 0 || durMin > 0) {
      int m = ci->restanteMin > 0 ? ci->restanteMin : (durMin * (100 - ci->progresso) + 99) / 100;
      if (m >= 60) snprintf(falta, nf, nfdT("Restam %d h %d min", "Quedan %d h %d min", "%d h %d min left"), m / 60, m % 60);
      else snprintf(falta, nf, nfdT("Restam %d min", "Quedan %d min", "%d min left"), m > 0 ? m : 1);
    }
  }
}

static void nfdLinha(int acao, GfxRect r, int foco, float a) {
  float tr = foco ? 20 / 255.0f : 1.0f, tg = tr, tb = tr;
  float ta = foco ? 1.0f : 0.82f;
  const char *ic = NULL, *rot = NULL;
  char buf[96], falta[48] = "";
  int pct = 0;
  TxtEstilo est = TXT_NF_NAV;
  if (foco) gfx_cor(r, 0.5f, 1.0f, 1.0f, 1.0f, a);
  switch (acao) {
    case NFD_PLAY: nfdRotuloPlay(buf, sizeof buf, &pct, falta, sizeof falta); rot = buf; est = TXT_NF_BTN; break;
    case NFD_INICIO: ic = "aj_rotate-ccw-clock"; rot = nfdT("Assistir do começo", "Ver desde el principio", "Play from the beginning"); break;
    case NFD_EPIS: ic = "aj_list-video"; rot = nfdT("Episódios e mais", "Episodios y más", "Episodes & more"); break;
    case NFD_SIMIL: ic = "aj_layout-dashboard"; rot = nfdT("Títulos semelhantes", "Más títulos similares", "More like this"); break;
    case NFD_TRAILER: ic = "aj_clapperboard"; rot = nfdT("Ver trailer", "Ver tráiler", "Watch trailer"); break;
    case NFD_FONTES: ic = "aj_layers"; rot = nfdT("Escolher fonte", "Elegir fuente", "Choose source"); break;
    case NFD_LISTA: {
      int na = biblioteca_na_lista(idx);
      ic = na ? "aj_check" : "aj_plus";
      rot = na ? nfdT("Na minha lista", "En Mi lista", "In My List") : nfdT("Adicionar à minha lista", "Agregar a Mi lista", "Add to My List");
      break; }
    case NFD_VISTO: ic = "aj_eye"; rot = nfdT("Marcar como assistido", "Marcar como visto", "Mark as watched"); break;
    default: return;
  }
  {
    float ix = r.x + 28.0f, cy = r.y + r.h * 0.5f, tx = ix + 34.0f + 22.0f;
    TxtLinha l = txt_linha(est, rot, 255, 255, 255, 255);
    if (acao == NFD_PLAY)
      gfx_rect((GfxRect){ ix + 6.0f, cy - 14.0f, 24.0f, 28.0f }, 0, GFX_PLAY, 0, 0, 0, 0, tr, tg, tb, ta * a);
    else
      gfx_icone((GfxRect){ ix + 1.0f, cy - 16.0f, 32.0f, 32.0f }, ic, tr, tg, tb, ta * a);
    txt_desenhar_tom(l, tx, cy - l.h * 0.5f, tr, tg, tb, ta * a);
    tx += l.w;
    if (pct > 0) {
      GfxRect tri = { tx + 22.0f, cy - 2.0f, 200.0f, 4.0f };
      gfx_cor(tri, 0.0f, 0.5f, 0.5f, 0.5f, 0.6f * a);
      gfx_cor((GfxRect){ tri.x, tri.y, tri.w * pct / 100.0f, tri.h }, 0.0f, NFD_VERM_R, NFD_VERM_G, NFD_VERM_B, a);
      tx = tri.x + tri.w;
    }
    if (falta[0]) {
      TxtLinha f = txt_linha(TXT_NF_SUB, falta, 255, 255, 255, 255);
      txt_desenhar_tom(f, tx + 14.0f, cy - f.h * 0.5f, tr, tg, tb, 0.8f * ta * a);
    }
  }
}

static void nfdAquecer(void) {
  static int idxQ = -1, txtPasso;
  int n = ehSerie() ? epVisiveis() : 0, nr = extras_n_relacionados(), i;
  const CatItem *serie = cat_item(idx);
  if (idxQ != idx) { idxQ = idx; txtPasso = 0; }
  for (i = 0; i < 5 && i < n; i++) {
    const CatEp *ep = cat_episodio(idx, epAbsoluto(i));
    const char *arte = ep && ep->thumb[0] ? ep->thumb : serie && serie->backdrop[0] ? serie->backdrop : NULL;
    if (arte && tex_lookahead_pedir(arte, NFD_EP_W)) return;
  }
  for (i = 0; i < 5 && i < nr; i++) {
    const char *fu = extras_relacionado_fundo(i);
    const char *arte = fu[0] ? fu : extras_relacionado_poster(i);
    if (arte[0] && tex_lookahead_pedir(arte, REL_CARD_W)) return;
  }
  if (txtPasso < 6 && txtPasso < n) {
    const CatEp *ep = cat_episodio(idx, epAbsoluto(txtPasso));
    char b[64];
    snprintf(b, sizeof b, i18n("EPISÓDIO %d"), ep ? ep->episodio : txtPasso + 1);
    txt_linha(TXT_CAPTION2, b, 164, 169, 176, 255);
    if (ep && ep->nome[0]) txt_bloco_corta(TXT_NF_AJ_GRP, ep->nome, 255, 255, 255, 0, 0, NFD_EP_W, 34.0f, 0.0f, 2);
    if (ep && ep->data[0]) {
      const char *d = ep->data;
      if (!ajustes_data_completa() && strlen(d) >= 4) d += strlen(d) - 4;
      txt_linha_corta(TXT_CAPTION, d, 170, 174, 182, 255, NFD_EP_W);
    }
    txtPasso++;
    return;
  }
  if (txtPasso < 12 && txtPasso - 6 < nr) {
    int k = txtPasso - 6;
    if (k >= 0) {
      txt_linha_corta(TXT_NF_AJ_VAL, extras_relacionado_titulo(k), 255, 255, 255, 255, REL_CARD_W);
      if (extras_relacionado_ano(k)[0]) txt_linha(TXT_CAPTION, extras_relacionado_ano(k), 170, 174, 182, 255);
    }
    txtPasso++;
  }
}

static void nfdHero(float a, float desloc) {
  const CatItem *ci = cat_item(idx);
  float ant = gfx_escala(), u = gfx_escala_txt();
  float dy, yBase, y, hSin = 0.0f, hCast = 0.0f, hMeta = 36.0f, hEp = 0.0f, dt;
  int v[NFD_N], n, i, t = 0, e = 0, retom;
  const CatEp *ep = NULL;
  const char *sin;
  char epTit[200] = "", cast[200] = "";
  Uint32 agora = SDL_GetTicks();
  if (a <= 0.005f || !ci) return;
  if (u <= 0.0f) u = 1.0f;
  dt = nfdTick ? (agora - nfdTick) / 1000.0f : 0.016f;
  if (dt > 0.1f) dt = 0.1f;
  nfdTick = agora;
  n = nfdAcoes(v);
  if (botao >= n) botao = n - 1;
  if (botao < 0) botao = 0;
  dy = desloc * u;
  gfx_escala_sair(1.0f);
  nfdWordmark(32.0f + dy, a);
  retom = nfdEpisodioRetomado(&t, &e, &ep);
  if (retom && ep && (ep->nome[0] || ep->sinopse[0])) {
    snprintf(epTit, sizeof epTit, "%s%d:E%d%s%s%s", nfdT("T", "T", "S"), t, e,
             ep->nome[0] ? " \xe2\x80\x9c" : "", ep->nome, ep->nome[0] ? "\xe2\x80\x9d" : "");
    sin = ep->sinopse[0] ? ep->sinopse : NULL;
  } else sin = sinopseDe(idx);
  if (epTit[0]) hEp = 38.0f + 10.0f;
  if (sin && sin[0]) hSin = txt_bloco_corta(TXT_NF_DESC, sin, 244, 244, 245, 0, 0, NFD_TXT_W, 36.0f, 0.0f, 3);
  if (ci->nElenco > 0) {
    size_t uu = 0;
    int k;
    uu = (size_t)snprintf(cast, sizeof cast, "%s ", nfdT("Elenco:", "Protagonistas:", "Starring:"));
    for (k = 0; k < ci->nElenco && k < 3 && uu < sizeof cast; k++)
      uu += (size_t)snprintf(cast + uu, sizeof cast - uu, "%s%s", k ? ", " : "", ci->elenco[k].nome);
    hCast = 32.0f;
  }
  yBase = 1080.0f - 84.0f - NFD_JANELA + dy;
  y = yBase;
  if (hCast > 0.0f) y -= 24.0f + hCast;
  if (hSin > 0.0f) y -= 12.0f + hSin;
  y -= hEp;
  y -= 16.0f + hMeta;
  {
    const char *lg = logoDe(idx);
    GLuint tl = lg ? tex_obter_logo_larg(lg, NFD_LOGO_W) : 0;
    float yl = y - 22.0f;
    if (tl) {
      float asp = tex_aspecto(lg), w = NFD_LOGO_W, h;
      if (asp <= 0.0f) asp = 3.0f;
      h = w / asp;
      if (h > NFD_LOGO_H) { h = NFD_LOGO_H; w = h * asp; }
      gfx_tex_aspect_atual = 0.0f;
      gfx_rect((GfxRect){ NFD_X, yl - h, w, h }, tl, GFX_TEXTO, 0, 0, 0, 0.0f, 1, 1, 1, a);
    } else {
      float yt = yl;
      float hb = txt_bloco_corta(TXT_NF_HERO_TIT, tituloDe(idx), 255, 255, 255, 0, 0, 1000.0f, 76.0f, 0.0f, 2);
      txt_bloco_corta(TXT_NF_HERO_TIT, tituloDe(idx), 255, 255, 255, NFD_X, yt - hb, 1000.0f, 76.0f, a, 2);
    }
  }
  nfdMeta(NFD_X, y, a);
  y += hMeta + 16.0f;
  if (epTit[0]) {
    TxtLinha l = txt_linha_corta(TXT_NF_ROW, epTit, 244, 244, 245, 255, NFD_TXT_W);
    txt_desenhar_alpha(l, NFD_X, y, a);
    y += hEp;
  }
  if (hSin > 0.0f) {
    txt_bloco_corta(TXT_NF_DESC, sin, 244, 244, 245, NFD_X, y, NFD_TXT_W, 36.0f, a, 3);
    y += hSin + 12.0f;
  }
  if (hCast > 0.0f) {
    TxtLinha l = txt_linha_corta(TXT_NF_SUB, cast, 196, 196, 204, 255, NFD_TXT_W);
    txt_desenhar_alpha(l, NFD_X, y, a);
  }
  {
    float passo = NFD_LINHA_H + NFD_LINHA_V, alvo;
    int primeiro = botao - 1;
    if (primeiro > n - 3) primeiro = n - 3;
    if (primeiro < 0) primeiro = 0;
    alvo = primeiro * passo;
    if (nfdRolIdx != idx) { nfdRolagem = alvo; nfdRolIdx = idx; }
    nfdRolagem = alvo;
    if (fabsf(nfdRolagem - alvo) < 0.5f) nfdRolagem = alvo;
    gfx_recorte(NFD_X - 8.0f, yBase < 0.0f ? 0.0f : yBase, NFD_ACOES_W + 16.0f, NFD_JANELA);
    for (i = 0; i < n; i++) {
      float ry = yBase + i * passo - nfdRolagem, rel = ry - yBase + NFD_LINHA_H * 0.5f, f = 1.0f;
      int focado = nivel == 0 && !focoAmigos && i == botao;
      if (ry + NFD_LINHA_H < yBase || ry > yBase + NFD_JANELA) continue;
      if (!focado && rel > NFD_JANELA * 0.74f)
        f = 1.0f - 0.85f * (rel - NFD_JANELA * 0.74f) / (NFD_JANELA * 0.26f);
      if (f < 0.15f) f = 0.15f;
      nfdLinha(v[i], (GfxRect){ NFD_X, ry, NFD_ACOES_W, NFD_LINHA_H }, focado, a * f);
      if (a > 0.3f) ponteiro_alvo(NFD_X / u, ry / u, NFD_ACOES_W / u, NFD_LINHA_H / u, ponteiroDetalhe, NULL, -1, i);
    }
    gfx_sem_recorte();
  }
  if (nivel == 0) nfdAquecer();
  gfx_escala_sair(ant);
}

static void nfdMoldura(GfxRect p, float a) {
  float e = 4.0f;
  if (a <= 0.01f) return;
  gfx_cor((GfxRect){ p.x, p.y, p.w, e }, 0.0f, 1.0f, 1.0f, 1.0f, a);
  gfx_cor((GfxRect){ p.x, p.y + p.h - e, p.w, e }, 0.0f, 1.0f, 1.0f, 1.0f, a);
  gfx_cor((GfxRect){ p.x, p.y + e, e, p.h - 2.0f * e }, 0.0f, 1.0f, 1.0f, 1.0f, a);
  gfx_cor((GfxRect){ p.x + p.w - e, p.y + e, e, p.h - 2.0f * e }, 0.0f, 1.0f, 1.0f, 1.0f, a);
}

static void nfdArteCapa(GfxRect r, const char *arte, GLuint t, float a) {
  if (t) {
    gfx_tex_aspect_atual = tex_aspecto(arte);
    gfx_rect(r, t, GFX_CARD, 1.0f, 0, 0, 0.0f, 0, 0, 0, a);
    gfx_tex_aspect_atual = 0.0f;
  } else if (arte && arte[0] && !tex_falhou(arte)) gfx_esqueleto(r, 0.0f, 0.133f, 0.133f, 0.133f, a);
  else gfx_cor(r, 0.0f, 0.133f, 0.133f, 0.133f, a);
}

static void nfdEpisodio(GfxRect r, int c, float f, float a) {
  const CatEp *ep = cat_episodio(idx, epAbsoluto(c));
  const CatItem *serie = cat_item(idx);
  GfxRect th = { r.x, r.y, r.w, NFD_EP_TH };
  const char *arte = (ep && ep->thumb[0]) ? ep->thumb : (serie && serie->backdrop[0] ? serie->backdrop : NULL);
  GLuint t = arte ? tex_obter_larg(arte, th.w) : 0;
  float ft = anim_clamp(f, 0.0f, 1.0f), y0, x, my;
  int watched, num, nota = 0, st, ei, i;
  char buf[64], fallback[48], dur[32] = "";
  const char *nome;
  if (!t && ep && ep->thumb[0] && arte == ep->thumb && tex_falhou(arte) && serie && serie->backdrop[0]) {
    GLuint t3 = tex_obter_larg(serie->backdrop, th.w);
    if (t3) { arte = serie->backdrop; t = t3; }
  }
  watched = ep && serie && serie->imdb[0] && vistoep_estado(serie->imdb, ep->temporada, ep->episodio) == 1;
  if (t && ajustes_desfocar_nao_assistidos() && !watched) {
    GLuint tb = gfx_desfocado(t, arte);
    t = tb;
  }
  nfdArteCapa(th, arte, t, a);
  if (serie && ep && !watched && serie->temporada == ep->temporada && serie->episodio == ep->episodio &&
      serie->progresso > 0 && serie->progresso < 100) {
    GfxRect tr = { th.x, th.y + th.h - 6.0f, th.w, 6.0f };
    gfx_cor(tr, 0.0f, 0.35f, 0.35f, 0.37f, a);
    tr.w *= serie->progresso / 100.0f;
    gfx_cor(tr, 0.0f, NFD_VERM_R, NFD_VERM_G, NFD_VERM_B, a);
  }
  if (watched) desenhaAssistidoEpisodio(th, a);
  nfdMoldura(th, ft * a);
  num = ep ? ep->episodio : c + 1;
  y0 = th.y + th.h + 20.0f;
  snprintf(buf, sizeof buf, i18n("EPISÓDIO %d"), num);
  { TxtLinha l = txt_linha(TXT_CAPTION2, buf, 164, 169, 176, 255);
    txt_desenhar_alpha(l, r.x, y0, a); }
  snprintf(fallback, sizeof fallback, i18n("Episódio %d"), num);
  nome = (ep && ep->nome[0]) ? ep->nome : fallback;
  txt_bloco_corta(TXT_NF_AJ_GRP, nome, 255, 255, 255, r.x, y0 + 30.0f, r.w, 34.0f, a * (0.88f + 0.12f * ft), 2);
  my = y0 + 30.0f + 68.0f + 10.0f;
  x = r.x;
  if (ep && ep->duracao[0]) desc_duracao_txt(ep->duracao, dur, sizeof dur);
  if (dur[0]) {
    TxtLinha l = txt_linha(TXT_CAPTION, dur, 220, 222, 228, 255);
    txt_desenhar_alpha(l, x, my + (30.0f - l.h) * 0.5f, a);
    x += l.w + 20.0f;
  }
  if (ep) for (st = 0; st < extras_n_temporadas(); st++) {
    if (extras_temporada_numero(st) != ep->temporada) continue;
    for (ei = 0; ei < extras_n_eps(st); ei++)
      if (extras_ep_numero(st, ei) == ep->episodio) { nota = extras_ep_nota(st, ei); break; }
    break;
  }
  { const int fontes[] = { EX_IMDB, EX_TRAKT, EX_TMDB };
    const int notas[] = { ep ? ep->notaImdb : 0, nota, ep ? ep->nota : 0 };
    for (i = 0; i < 3; i++)
      if (notas[i] > 0 && ajustes_nota_episodio(fontes[i]) && x < r.x + r.w - 90.0f)
        x += desenhaNotaEpisodio(x, my, fontes[i], notas[i], a) + 8.0f; }
  if (ep && ep->data[0]) {
    const char *d = ep->data;
    TxtLinha l;
    if (!ajustes_data_completa() && strlen(d) >= 4) d += strlen(d) - 4;
    if (x > r.x) x += 12.0f;
    l = txt_linha_corta(TXT_CAPTION, d, 170, 174, 182, 255, fmaxf(0.0f, r.x + r.w - x));
    txt_desenhar_alpha(l, x, my + (30.0f - l.h) * 0.5f, a);
  }
  if (epNaoExibido(ep)) {
    TxtLinha l = txt_linha_corta(TXT_CAPTION2, i18n("NÃO EXIBIDO"), 245, 199, 77, 255, r.w);
    txt_desenhar_alpha(l, r.x + r.w - l.w, y0, a);
  }
}

static void nfdRelacionados(float x, float y, float a, int primeiro, int limite) {
  int n = extras_n_relacionados(), i;
  int naLista = relNaLista();
  int foc = relIndice();
  for (i = primeiro; i < n && i < limite && i < EX_REL_MAX; i++) {
    float cx = x + (i - primeiro) * (REL_CARD_W + REL_CARD_GAP);
    GfxRect r = { cx, y, REL_CARD_W, REL_CARD_H };
    int aceso = naLista && i == foc;
    const char *fu = extras_relacionado_fundo(i);
    const char *po = posterprov_card(extras_relacionado_imdb(i), 0, ehSerie() ? "series" : "movie",
                                     extras_relacionado_poster(i));
    const char *arte = fu[0] ? fu : po;
    const char *ano = extras_relacionado_ano(i);
    GLuint t = arte[0] ? tex_obter_larg(arte, REL_CARD_W) : 0;
    float fRel = (aceso && i < N_ITENS) ? animFoco[SEC_RELACIONADOS][i] : 0.0f;
    if (aceso) { relFocoRect = r; snprintf(relFocoArte, sizeof relFocoArte, "%s", arte); }
    nfdArteCapa(r, arte, t, a);
    nfdMoldura(r, anim_clamp(fRel, 0.0f, 1.0f) * a);
    { TxtLinha lt = txt_linha_corta(TXT_NF_AJ_VAL, extras_relacionado_titulo(i), 255, 255, 255, 255, REL_CARD_W);
      txt_desenhar_alpha(lt, cx, y + REL_CARD_H + 16.0f, a * (aceso ? 1.0f : 0.88f));
      if (ano[0]) {
        TxtLinha la = txt_linha(TXT_CAPTION, ano, 170, 174, 182, 255);
        txt_desenhar_alpha(la, cx, y + REL_CARD_H + 16.0f + 44.0f, a);
      } }
  }
}
