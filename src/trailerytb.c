#include "trailerytb.h"
#include "rede.h"
#include "js.h"
#include "ajustes.h"
#include "perfiltv.h"
#include "tex_cache.h"
#include "memlog.h"
#include <SDL2/SDL.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define YT_MAX 16
#define YT_VAR 4
#define YT_URL 2048
#define YT_TTL 3600
#define YT_TTL_VAZIO 900
#define YT_BLOQUEIO 600
#define YT_CONFIG_TTL 3600
#define YT_CONFIG_TTL_RESERVA 300
#define YT_CHAVE_RESERVA "AIzaSyAO_FJ2SlqU8Q4STEHLGCilw_Y9_11qcW8"

typedef struct {
  char id[16];
  char mestre[YT_URL];
  int n;
  int alt[YT_VAR];
  char url[YT_VAR][YT_URL];
  long em;
  int emVoo, respondeu;
} Entrada;

typedef struct {
  const char *numero;
  const char *versao;
  const char *agente;
  const char *contexto;
} Cliente;

static const Cliente CLIENTES[] = {
  { "101", "1.02",
    "Mozilla/5.0 (Macintosh; Intel Mac OS X 15_7_3) AppleWebKit/605.1.15 (KHTML, like Gecko) Version/26.0 Safari/605.1.15",
    "{\"clientName\":\"VISIONOS\",\"clientVersion\":\"1.02\",\"deviceMake\":\"Apple\",\"deviceModel\":\"RealityDevice17,1\",\"osName\":\"visionOS\",\"osVersion\":\"26.5.23O471\",\"hl\":\"en\",\"gl\":\"US\"}" },
  { "5", "20.10.1",
    "com.google.ios.youtube/20.10.1 (iPhone16,2; U; CPU iOS 17_4 like Mac OS X)",
    "{\"clientName\":\"IOS\",\"clientVersion\":\"20.10.1\",\"deviceModel\":\"iPhone16,2\",\"osName\":\"iPhone\",\"osVersion\":\"17.4.0.21E219\",\"platform\":\"MOBILE\",\"hl\":\"en\",\"gl\":\"US\"}" },
  { "3", "20.10.35",
    "com.google.android.youtube/20.10.35 (Linux; U; Android 14; en_US) gzip",
    "{\"clientName\":\"ANDROID\",\"clientVersion\":\"20.10.35\",\"osName\":\"Android\",\"osVersion\":\"14\",\"platform\":\"MOBILE\",\"androidSdkVersion\":34,\"hl\":\"en\",\"gl\":\"US\"}" }
};
#define N_CLIENTES ((int)(sizeof CLIENTES / sizeof *CLIENTES))

static Entrada tab[YT_MAX];
static int nTab, prox;
static SDL_mutex *mtx;
static pthread_mutex_t cfgTrava = PTHREAD_MUTEX_INITIALIZER;
static char cfgChave[96], cfgVisitante[256];
static long cfgEm, cfgTtl, bloqueadoAte;
static char saida[YT_URL];

static void trancar(void)    { if (!mtx) mtx = SDL_CreateMutex(); SDL_LockMutex(mtx); }
static void destrancar(void) { SDL_UnlockMutex(mtx); }

int trailerytb_id_valido(const char *yt) {
  size_t i, n;
  if (!yt) return 0;
  n = strlen(yt);
  if (n < 6 || n > 15) return 0;
  for (i = 0; i < n; i++) {
    char c = yt[i];
    if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_' || c == '-'))
      return 0;
  }
  return 1;
}

static Entrada *achar(const char *yt) {
  int i;
  for (i = 0; i < nTab; i++) if (!strcmp(tab[i].id, yt)) return &tab[i];
  return NULL;
}

static Entrada *reservar(const char *yt) {
  Entrada *e = achar(yt);
  if (e) return e;
  if (nTab < YT_MAX) e = &tab[nTab++];
  else {
    int tentativas = YT_MAX;
    do { e = &tab[prox]; prox = (prox + 1) % YT_MAX; } while (e->emVoo && --tentativas);
  }
  memset(e, 0, sizeof *e);
  snprintf(e->id, sizeof e->id, "%s", yt);
  return e;
}

static int valido(const Entrada *e) {
  long idade = (long)time(NULL) - e->em;
  if (!e->respondeu) return 0;
  return idade < ((e->n || e->mestre[0]) ? YT_TTL : YT_TTL_VAZIO);
}

static int entre(const char *texto, const char *marca, char *dst, size_t tam) {
  const char *p = strstr(texto, marca), *f;
  size_t n;
  if (!p) return 0;
  p += strlen(marca);
  f = strchr(p, '"');
  if (!f) return 0;
  n = (size_t)(f - p);
  if (!n || n >= tam) return 0;
  memcpy(dst, p, n);
  dst[n] = 0;
  return 1;
}

static void configurar(int forcar, char *chave, size_t tc, char *visitante, size_t tv) {
  long agora = (long)time(NULL);
  pthread_mutex_lock(&cfgTrava);
  if (forcar || !cfgEm || agora - cfgEm >= cfgTtl) {
    static const char *const cabs[] = {
      "User-Agent: Mozilla/5.0 (Linux; Android 12; Android TV) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/133.0.0.0 Safari/537.36",
      "Accept-Language: en-US,en;q=0.9",
      NULL };
    char *pagina = rede_baixar_com("https://www.youtube.com/watch?v=dQw4w9WgXcQ&hl=en", 12, cabs);
    char k[96] = "", v[256] = "";
    if (pagina) {
      entre(pagina, "\"INNERTUBE_API_KEY\":\"", k, sizeof k);
      entre(pagina, "\"VISITOR_DATA\":\"", v, sizeof v);
      free(pagina);
    }
    if (k[0]) {
      snprintf(cfgChave, sizeof cfgChave, "%s", k);
      snprintf(cfgVisitante, sizeof cfgVisitante, "%s", v);
      cfgTtl = YT_CONFIG_TTL;
    } else if (!cfgChave[0]) {
      snprintf(cfgChave, sizeof cfgChave, "%s", YT_CHAVE_RESERVA);
      cfgVisitante[0] = 0;
      cfgTtl = YT_CONFIG_TTL_RESERVA;
    } else cfgTtl = YT_CONFIG_TTL_RESERVA;
    cfgEm = agora;
  }
  snprintf(chave, tc, "%s", cfgChave);
  snprintf(visitante, tv, "%s", cfgVisitante);
  pthread_mutex_unlock(&cfgTrava);
}

static int atributo(const char *linha, const char *nome, char *dst, size_t tam) {
  char busca[32];
  const char *p;
  size_t n = 0;
  snprintf(busca, sizeof busca, "%s=", nome);
  p = strstr(linha, busca);
  if (!p) return 0;
  p += strlen(busca);
  if (*p == '"') {
    p++;
    while (p[n] && p[n] != '"' && n + 1 < tam) n++;
  } else {
    while (p[n] && p[n] != ',' && p[n] != '\r' && p[n] != '\n' && n + 1 < tam) n++;
  }
  memcpy(dst, p, n);
  dst[n] = 0;
  return 1;
}

static void variantes(const char *mestre, const char *agente, Entrada *e) {
  const char *cabs[3] = { NULL, NULL, NULL };
  char ua[256];
  char *corpo, *linha, *ctx = NULL;
  e->n = 0;
  snprintf(ua, sizeof ua, "User-Agent: %s", agente);
  cabs[0] = ua;
  corpo = rede_baixar_com(mestre, 10, cabs);
  if (!corpo) return;
  for (linha = strtok_r(corpo, "\n", &ctx); linha; linha = strtok_r(NULL, "\n", &ctx)) {
    char codecs[160] = "", res[32] = "", *url;
    const char *x;
    int alt = 0, i, j;
    if (strncmp(linha, "#EXT-X-STREAM-INF:", 18)) continue;
    url = strtok_r(NULL, "\n", &ctx);
    if (!url) break;
    url[strcspn(url, "\r")] = 0;
    if (!url[0] || url[0] == '#' || strncmp(url, "http", 4)) continue;
    atributo(linha, "CODECS", codecs, sizeof codecs);
    if (strstr(codecs, "vp09") || strstr(codecs, "av01") || strstr(codecs, "hev1") || strstr(codecs, "hvc1")) continue;
    if (!strstr(codecs, "mp4a") || strstr(linha, "AUDIO=\"")) continue;
    if (atributo(linha, "RESOLUTION", res, sizeof res) && (x = strchr(res, 'x'))) alt = atoi(x + 1);
    if (alt <= 0) continue;
    for (i = 0; i < e->n && e->alt[i] > alt; i++) ;
    if (i < e->n && e->alt[i] == alt) continue;
    if (e->n >= YT_VAR) { if (i >= YT_VAR) continue; e->n = YT_VAR - 1; }
    for (j = e->n; j > i; j--) { e->alt[j] = e->alt[j - 1]; memcpy(e->url[j], e->url[j - 1], YT_URL); }
    e->alt[i] = alt;
    snprintf(e->url[i], YT_URL, "%s", url);
    e->n++;
  }
  free(corpo);
}

static void progressivo(const char *corpo, char *dst, size_t tam) {
  const char *fim = corpo + strlen(corpo), *p;
  int melhor = -1;
  for (p = js_array(corpo, fim, "formats"); p; p = js_prox(js_fim(p))) {
    const char *pe = js_fim(p);
    char mime[96] = "", u[YT_URL] = "";
    int alt;
    if (!pe) break;
    js_texto(p, pe, "mimeType", mime, sizeof mime);
    if (!strstr(mime, "video/mp4") || !strstr(mime, "avc1")) continue;
    if (!js_texto(p, pe, "url", u, sizeof u)) continue;
    alt = (int)js_num(p, pe, "height", 0);
    if (alt > melhor) { melhor = alt; snprintf(dst, tam, "%s", u); }
  }
}

static int pedirCliente(const char *yt, const Cliente *c, const char *chave, const char *visitante,
                        Entrada *e, int *login, int *barrado) {
  char url[256], corpoPedido[1024], nomeCab[64], versaoCab[64], uaCab[256], visCab[300], status[48] = "", motivo[256] = "";
  const char *cabs[9];
  char *corpo;
  int st = 0, k = 0;
  const char *ps;
  snprintf(url, sizeof url, "https://www.youtube.com/youtubei/v1/player?key=%s&prettyPrint=false", chave);
  snprintf(corpoPedido, sizeof corpoPedido,
           "{\"videoId\":\"%s\",\"contentCheckOk\":true,\"racyCheckOk\":true,\"context\":{\"client\":%s},"
           "\"playbackContext\":{\"contentPlaybackContext\":{\"html5Preference\":\"HTML5_PREF_WANTS\"}}}",
           yt, c->contexto);
  snprintf(nomeCab, sizeof nomeCab, "X-YouTube-Client-Name: %s", c->numero);
  snprintf(versaoCab, sizeof versaoCab, "X-YouTube-Client-Version: %s", c->versao);
  snprintf(uaCab, sizeof uaCab, "User-Agent: %s", c->agente);
  cabs[k++] = "Content-Type: application/json";
  cabs[k++] = nomeCab;
  cabs[k++] = versaoCab;
  cabs[k++] = uaCab;
  cabs[k++] = "Origin: https://www.youtube.com";
  cabs[k++] = "Accept-Language: en-US,en;q=0.9";
  if (visitante[0]) { snprintf(visCab, sizeof visCab, "X-Goog-Visitor-Id: %s", visitante); cabs[k++] = visCab; }
  cabs[k] = NULL;
  corpo = rede_postar_st(url, 10, cabs, corpoPedido, &st);
  if (st == 429) {
    printf("[trailer] ytb cli=%s http=429 bloqueado\n", c->numero); fflush(stdout);
    free(corpo); *barrado = 1; return 0;
  }
  if (!corpo || st < 200 || st >= 300) {
    printf("[trailer] ytb cli=%s http=%d corpo=%d\n", c->numero, st, corpo ? (int)strlen(corpo) : -1); fflush(stdout);
    free(corpo); return 0;
  }
  ps = strstr(corpo, "\"playabilityStatus\"");
  if (ps) {
    const char *ab = strchr(ps, '{');
    const char *pf = ab ? js_fim(ab) : NULL;
    js_texto(ps, pf, "status", status, sizeof status);
    js_texto(ps, pf, "reason", motivo, sizeof motivo);
  }
  if (!strcmp(status, "LOGIN_REQUIRED")) {
    printf("[trailer] ytb cli=%s login_required %.50s\n", c->numero, motivo); fflush(stdout);
    if (strstr(motivo, "bot")) *barrado = 1;
    else (*login)++;
    free(corpo);
    return 0;
  }
  if (status[0] && strcmp(status, "OK")) {
    printf("[trailer] ytb cli=%s play=%s %.50s\n", c->numero, status, motivo); fflush(stdout);
    free(corpo); return 0;
  }
  if (js_texto(corpo, NULL, "hlsManifestUrl", e->mestre, sizeof e->mestre) && e->mestre[0]) {
    free(corpo);
    variantes(e->mestre, c->agente, e);
    printf("[trailer] ytb cli=%s hls ok, %d variante(s) avc1\n", c->numero, e->n); fflush(stdout);
    return 1;
  }
  { int temFmt = strstr(corpo, "\"formats\"") != NULL, temAdap = strstr(corpo, "\"adaptiveFormats\"") != NULL;
    progressivo(corpo, e->mestre, sizeof e->mestre);
    printf("[trailer] ytb cli=%s sem hls (formats=%d adaptive=%d) prog=%s\n",
           c->numero, temFmt, temAdap, e->mestre[0] ? "avc1" : "nenhum"); fflush(stdout); }
  free(corpo);
  return e->mestre[0] != 0;
}

static void *buscar(void *arg) {
  char yt[16], chave[96], visitante[256];
  Entrada lida;
  Entrada *e;
  int achou = 0, tentativa, barrado = 0;
  snprintf(yt, sizeof yt, "%s", (const char *)arg);
  free(arg);
  memset(&lida, 0, sizeof lida);
  if ((long)time(NULL) >= bloqueadoAte) {
    configurar(0, chave, sizeof chave, visitante, sizeof visitante);
    for (tentativa = 0; tentativa < 2 && !achou && !barrado; tentativa++) {
      int i, login = 0;
      for (i = 0; i < N_CLIENTES && !achou && !barrado; i++)
        achou = pedirCliente(yt, &CLIENTES[i], chave, visitante, &lida, &login, &barrado);
      if (achou || login < N_CLIENTES) break;
      configurar(1, chave, sizeof chave, visitante, sizeof visitante);
    }
    if (barrado) bloqueadoAte = (long)time(NULL) + YT_BLOQUEIO;
  }
  printf("[trailer] youtube %s: %s%s (%d variantes)\n", yt,
         achou ? "ok " : barrado ? "bloqueado " : "sem trailer ",
         lida.n ? "variante" : lida.mestre[0] ? "mestre" : "", lida.n);
  fflush(stdout);
  trancar();
  e = reservar(yt);
  e->emVoo = 0;
  e->respondeu = 1;
  e->em = (long)time(NULL);
  if (achou) {
    memcpy(e->mestre, lida.mestre, sizeof e->mestre);
    e->n = lida.n;
    memcpy(e->alt, lida.alt, sizeof e->alt);
    memcpy(e->url, lida.url, sizeof e->url);
  } else {
    e->mestre[0] = 0;
    e->n = 0;
  }
  destrancar();
  return NULL;
}

void trailerytb_pedir(const char *yt) {
  Entrada *e;
  pthread_t f;
  char *arg;
  if (!trailerytb_id_valido(yt)) return;
  trancar();
  e = reservar(yt);
  if (e->emVoo || valido(e)) { destrancar(); return; }
  e->emVoo = 1;
  e->respondeu = 0;
  destrancar();
  arg = strdup(yt);
  if (!arg) { trancar(); e->emVoo = 0; destrancar(); return; }
  if (pthread_create(&f, NULL, buscar, arg) == 0) pthread_detach(f);
  else { free(arg); trancar(); e->emVoo = 0; destrancar(); }
}

const char *trailerytb_url(const char *yt) {
  Entrada *e;
  const char *r = NULL;
  if (!trailerytb_id_valido(yt)) return NULL;
  trancar();
  e = achar(yt);
  if (e && valido(e)) {
    if (e->n) {
      long mem = 0;
      int k;
      tex_orcamento_info(NULL, &mem, NULL, NULL);
      k = (memlog_android_fraco() ? ptv_trailer_indice_duro : ptv_trailer_indice)(
          ptv_plataforma(), mem, ajustes_trailer_qualidade(), e->alt, e->n);
      if (k >= 0 && k < e->n) {
        snprintf(saida, sizeof saida, "%s", e->url[k]);
        r = saida;
      }
    }
    if (!r && e->mestre[0]) {
      snprintf(saida, sizeof saida, "%s", e->mestre);
      r = saida;
    }
  }
  destrancar();
  return r;
}

int trailerytb_respondeu(const char *yt) {
  Entrada *e;
  int r;
  if (!trailerytb_id_valido(yt)) return 1;
  trancar();
  e = achar(yt);
  r = e && e->respondeu;
  destrancar();
  return r;
}
