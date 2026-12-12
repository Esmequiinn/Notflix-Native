#include "fonteresolv.h"
#include "rede.h"
#include <pthread.h>
#include <stdio.h>
#include <string.h>

static pthread_mutex_t mu = PTHREAD_MUTEX_INITIALIZER;
static char urlVista[2048], cabVista[2048], finalVista[2048];
static int pronto;

static void *fio(void *a) {
  char u[sizeof urlVista], c[sizeof cabVista], fim[sizeof finalVista];
  const char *vetor[8];
  char *l, *ctx = NULL;
  int nc = 0, status = 0, ok;
  (void)a;
  pthread_mutex_lock(&mu);
  memcpy(u, urlVista, sizeof u);
  memcpy(c, cabVista, sizeof c);
  pthread_mutex_unlock(&mu);
  fim[0] = 0;
  for (l = strtok_r(c, "\n", &ctx); l && nc < 7; l = strtok_r(NULL, "\n", &ctx)) vetor[nc++] = l;
  vetor[nc] = NULL;
  ok = rede_url_final_cab(u, 6, nc ? vetor : NULL, fim, sizeof fim, &status);
  pthread_mutex_lock(&mu);
  if (!strcmp(u, urlVista)) {
    if (ok && fim[0] && strcmp(fim, u)) snprintf(finalVista, sizeof finalVista, "%s", fim);
    else finalVista[0] = 0;
    pronto = 1;
  }
  pthread_mutex_unlock(&mu);
  return NULL;
}

void fonteresolv_iniciar(const char *url, const char *headers) {
  pthread_t t;
  if (!url || !url[0] || strlen(url) >= sizeof urlVista) return;
  if (strstr(url, ".m3u8") || strstr(url, ".mpd")) return;
  pthread_mutex_lock(&mu);
  if (!strcmp(url, urlVista)) { pthread_mutex_unlock(&mu); return; }
  snprintf(urlVista, sizeof urlVista, "%s", url);
  snprintf(cabVista, sizeof cabVista, "%s", headers ? headers : "");
  finalVista[0] = 0;
  pronto = 0;
  pthread_mutex_unlock(&mu);
  if (pthread_create(&t, NULL, fio, NULL) == 0) pthread_detach(t);
}

const char *fonteresolv_url(const char *url) {
  static char saida[2048];
  saida[0] = 0;
  if (!url) return NULL;
  pthread_mutex_lock(&mu);
  if (pronto && !strcmp(url, urlVista) && finalVista[0]) snprintf(saida, sizeof saida, "%s", finalVista);
  pthread_mutex_unlock(&mu);
  return saida[0] ? saida : NULL;
}
