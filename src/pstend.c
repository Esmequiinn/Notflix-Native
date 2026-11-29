#include "pstend.h"
#include "rede.h"
#include "js.h"
#include "descoberta.h"
#include "ajustes.h"
#include "idiomacod.h"
#include <SDL2/SDL.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PST_MAX 10
#define PST_GEN_MAX 64

typedef struct {
  char fundo[300];
  char logo[300];
  char titulo[160];
  char generos[160];
} Tend;

typedef struct { int id; char nome[48]; } Genero;

static Tend itens[PST_MAX];
static int nItens;
static SDL_atomic_t pronto;
static int pedido;
static Genero generos[PST_GEN_MAX];
static int nGeneros;

static const char *idioma(void) {
  int lg = ajustes_idioma();
  return lg == IDIOMA_PT ? "pt-BR" : lg == IDIOMA_ES ? "es-MX" : "en-US";
}

static void carregarGeneros(const char *chave, const char *tipo) {
  char url[400];
  char *corpo;
  const char *p, *fim;
  snprintf(url, sizeof url, "https://api.themoviedb.org/3/genre/%s/list?api_key=%s&language=%s", tipo, chave, idioma());
  corpo = rede_baixar(url, 10);
  if (!corpo) return;
  fim = corpo + strlen(corpo);
  for (p = js_array(corpo, fim, "genres"); p && nGeneros < PST_GEN_MAX; p = js_prox(js_fim(p))) {
    const char *pe = js_fim(p);
    int id;
    if (!pe) break;
    id = (int)js_num(p, pe, "id", 0);
    if (id <= 0) continue;
    generos[nGeneros].id = id;
    generos[nGeneros].nome[0] = 0;
    js_texto(p, pe, "name", generos[nGeneros].nome, sizeof generos[nGeneros].nome);
    nGeneros++;
  }
  free(corpo);
}

static const char *nomeGenero(int id) {
  int i;
  for (i = 0; i < nGeneros; i++) if (generos[i].id == id) return generos[i].nome;
  return NULL;
}

static void montarGeneros(const char *obj, const char *fim, char *dst, size_t n) {
  const char *p = strstr(obj, "\"genre_ids\"");
  int k = 0;
  size_t u = 0;
  dst[0] = 0;
  if (!p || p > fim) return;
  p = strchr(p, '[');
  if (!p || p > fim) return;
  p++;
  while (*p && *p != ']' && p < fim && k < 3) {
    int id = atoi(p);
    const char *nome = id > 0 ? nomeGenero(id) : NULL;
    if (nome && nome[0]) {
      int w = snprintf(dst + u, n - u, "%s%s", k ? " \xe2\x80\xa2 " : "", nome);
      if (w < 0 || (size_t)w >= n - u) break;
      u += (size_t)w;
      k++;
    }
    while (*p && *p != ',' && *p != ']') p++;
    if (*p == ',') p++;
  }
}

static void logoDe(const char *chave, const char *tipo, long id, char *dst, size_t n) {
  char url[400], caminho[160] = "";
  char *corpo;
  const char *p, *fim;
  dst[0] = 0;
  snprintf(url, sizeof url, "https://api.themoviedb.org/3/%s/%ld/images?api_key=%s&include_image_language=%.2s,en,null",
           tipo, id, chave, idioma());
  corpo = rede_baixar(url, 10);
  if (!corpo) return;
  fim = corpo + strlen(corpo);
  p = js_array(corpo, fim, "logos");
  if (p) {
    const char *melhor = NULL;
    const char *q;
    for (q = p; q; q = js_prox(js_fim(q))) {
      const char *qe = js_fim(q);
      char lg[8] = "";
      if (!qe) break;
      js_texto(q, qe, "iso_639_1", lg, sizeof lg);
      if (!strncmp(lg, idioma(), 2)) { melhor = q; break; }
      if (!melhor && !strcmp(lg, "en")) melhor = q;
    }
    if (!melhor) melhor = p;
    js_texto(melhor, js_fim(melhor), "file_path", caminho, sizeof caminho);
  }
  free(corpo);
  if (caminho[0] && strstr(caminho, ".svg") == NULL)
    snprintf(dst, n, "https://image.tmdb.org/t/p/w500%s", caminho);
}

static void *buscar(void *arg) {
  const char *chave = desc_chave_tmdb_reserva();
  char url[400];
  char *corpo;
  const char *p, *fim;
  Tend lidos[PST_MAX];
  int n = 0;
  (void)arg;
  if (!chave || !chave[0]) return NULL;
  carregarGeneros(chave, "movie");
  carregarGeneros(chave, "tv");
  snprintf(url, sizeof url, "https://api.themoviedb.org/3/trending/all/week?api_key=%s&language=%s", chave, idioma());
  corpo = rede_baixar(url, 12);
  if (!corpo) return NULL;
  fim = corpo + strlen(corpo);
  memset(lidos, 0, sizeof lidos);
  for (p = js_array(corpo, fim, "results"); p && n < PST_MAX; p = js_prox(js_fim(p))) {
    const char *pe = js_fim(p);
    char fundo[160] = "", tipo[16] = "";
    long id;
    if (!pe) break;
    js_texto(p, pe, "media_type", tipo, sizeof tipo);
    if (strcmp(tipo, "movie") && strcmp(tipo, "tv")) continue;
    js_texto(p, pe, "backdrop_path", fundo, sizeof fundo);
    if (!fundo[0]) continue;
    id = (long)js_num(p, pe, "id", 0);
    snprintf(lidos[n].fundo, sizeof lidos[n].fundo, "https://image.tmdb.org/t/p/w1280%s", fundo);
    if (!js_texto(p, pe, "title", lidos[n].titulo, sizeof lidos[n].titulo))
      js_texto(p, pe, "name", lidos[n].titulo, sizeof lidos[n].titulo);
    montarGeneros(p, pe, lidos[n].generos, sizeof lidos[n].generos);
    if (id > 0) logoDe(chave, tipo, id, lidos[n].logo, sizeof lidos[n].logo);
    n++;
  }
  free(corpo);
  memcpy(itens, lidos, sizeof itens);
  nItens = n;
  SDL_AtomicSet(&pronto, 1);
  printf("[pstend] %d titulos em tendencia\n", n);
  fflush(stdout);
  return NULL;
}

void pstend_pedir(void) {
  pthread_t t;
  if (pedido) return;
  pedido = 1;
  if (pthread_create(&t, NULL, buscar, NULL) == 0) pthread_detach(t);
}

int pstend_n(void) { return SDL_AtomicGet(&pronto) ? nItens : 0; }

static const Tend *item(int i) {
  if (!SDL_AtomicGet(&pronto) || i < 0 || i >= nItens) return NULL;
  return &itens[i];
}

const char *pstend_fundo(int i)   { const Tend *t = item(i); return t ? t->fundo : NULL; }
const char *pstend_logo(int i)    { const Tend *t = item(i); return t && t->logo[0] ? t->logo : NULL; }
const char *pstend_titulo(int i)  { const Tend *t = item(i); return t ? t->titulo : NULL; }
const char *pstend_generos(int i) { const Tend *t = item(i); return t ? t->generos : NULL; }
