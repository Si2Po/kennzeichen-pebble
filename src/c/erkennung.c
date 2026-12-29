// Punktwolken-Vergleich nach dem Verfahren "$P": Reihenfolge und Richtung der Striche sind egal.
#include "erkennung.h"
#include <string.h>

#define N 32
#ifndef NACHTEIL
#define NACHTEIL 25  // Aufschlag in Prozent für nicht bevorzugte Zeichen
#endif

typedef struct { char z; const char *form; } Vorlage;
#ifndef RICHTUNG
#define RICHTUNG 250  // wie stark die Strichrichtung zählt (Größe der Zeichnung = 1000)
#endif
typedef struct { int16_t x, y, rx, ry; } Pkt;  // rx/ry: Strichrichtung, vorwärts und rückwärts gleich

// Striche auf einem Feld 0..100 (x nach rechts, y nach unten), "|" trennt Striche
static const Vorlage VORLAGEN[] = {
  {'A', "0,100 50,0 100,100|20,65 80,65"},
  {'A', "0,100 35,0 70,100|12,65 58,65"},
  {'B', "0,0 0,100|0,0 50,0 70,10 70,38 50,50 0,50|50,50 80,62 80,88 55,100 0,100"},
  {'C', "90,15 65,0 35,0 10,20 0,50 10,80 35,100 65,100 90,85"},
  {'C', "60,8 35,0 12,15 0,50 12,85 35,100 60,92"},
  {'D', "0,0 0,100|0,0 40,0 75,20 85,50 75,80 40,100 0,100"},
  {'D', "0,0 0,100|0,0 30,5 55,28 60,50 55,72 30,95 0,100"},
  {'E', "0,0 0,100|0,0 70,0|0,50 60,50|0,100 70,100"},
  {'E', "80,10 50,0 20,8 15,30 45,48 10,60 5,85 40,100 80,90"},
  {'F', "0,0 0,100|0,0 70,0|0,48 55,48"},
  {'G', "90,15 65,0 35,0 10,20 0,50 10,80 35,100 70,98 90,80 90,55 55,55"},
  {'G', "80,12 50,0 15,15 0,50 15,88 45,100 78,85 78,55 50,55|78,55 78,100"},
  {'H', "0,0 0,100|80,0 80,100|0,50 80,50"},
  {'H', "0,0 0,100|55,0 55,100|0,50 55,50"},
  {'I', "0,0 0,100"},
  {'I', "0,0 60,0|30,0 30,100|0,100 60,100"},
  {'J', "60,0 60,75 45,98 20,98 0,80"},
  {'J', "20,0 90,0|60,0 60,75 45,98 20,98 0,80"},
  {'K', "0,0 0,100|70,0 0,55|15,45 75,100"},
  {'K', "0,0 0,100|60,0 0,50 60,100"},
  {'L', "0,0 0,100 65,100"},
  {'M', "0,100 0,0 50,60 100,0 100,100"},
  {'M', "0,100 20,0 50,70 80,0 100,100"},
  {'N', "0,100 0,0 80,100 80,0"},
  {'O', "50,0 20,10 0,50 20,90 50,100 80,90 100,50 80,10 50,0"},
  {'O', "35,0 10,12 0,50 10,88 35,100 60,88 70,50 60,12 35,0"},
  {'P', "0,0 0,100|0,0 50,0 72,12 72,40 50,52 0,52"},
  {'Q', "50,0 20,10 0,50 20,90 50,100 80,90 100,50 80,10 50,0|60,65 100,105"},
  {'R', "0,0 0,100|0,0 50,0 72,12 72,40 50,52 0,52|30,52 75,100"},
  {'S', "80,12 55,0 25,3 8,22 20,42 60,55 80,72 70,93 40,100 5,88"},
  {'T', "0,0 90,0|45,0 45,100"},
  {'U', "0,0 0,65 15,92 40,100 65,92 80,65 80,0"},
  {'V', "0,0 45,100 90,0"},
  {'V', "0,0 32,100 64,0"},
  {'W', "0,0 25,100 50,30 75,100 100,0"},
  {'W', "0,0 25,100 50,0 75,100 100,0"},
  {'X', "0,0 80,100|80,0 0,100"},
  {'Y', "0,0 45,50|90,0 45,50 45,100"},
  {'Y', "0,0 45,50|90,0 20,100"},
  {'Z', "0,0 80,0 0,100 80,100"},
  {'Z', "0,0 80,0 0,100 80,100|15,50 65,50"},
  {'0', "35,0 10,12 0,50 10,88 35,100 60,88 70,50 60,12 35,0"},
  {'0', "50,0 20,10 0,50 20,90 50,100 80,90 100,50 80,10 50,0"},
  {'1', "0,30 40,0 40,100"},
  {'1', "0,0 0,100"},
  {'2', "0,20 20,2 50,0 72,18 65,42 0,100 80,100"},
  {'3', "5,10 35,0 65,10 65,35 35,48 72,60 72,88 40,100 0,90"},
  {'4', "50,0 0,65 80,65|55,35 55,100"},
  {'4', "0,0 0,50 70,50|70,0 70,100"},
  {'5', "70,0 10,0 5,45 45,40 75,60 70,88 40,100 0,90"},
  {'6', "65,0 25,25 3,65 15,95 45,100 70,85 70,62 45,50 10,62"},
  {'7', "0,0 75,0 25,100"},
  {'7', "0,0 75,0 25,100|15,50 70,50"},
  {'8', "40,48 10,30 15,8 40,0 65,8 70,30 40,48 5,70 10,92 40,100 70,92 78,70 40,48"},
  {'9', "70,30 50,50 20,48 3,28 15,5 45,0 68,12 70,30 62,70 35,100"},
  {'9', "70,30 50,50 20,48 3,28 15,5 45,0 68,12 70,30 70,100"},
};
#define ANZ ((int)(sizeof(VORLAGEN) / sizeof(VORLAGEN[0])))

static Pkt s_vorl[ANZ][N];

static int32_t wurzel(uint32_t v) {
  uint32_t r = 0, b = 1u << 30;
  while (b > v) b >>= 2;
  while (b) {
    if (v >= r + b) { v -= r + b; r = (r >> 1) + b; } else r >>= 1;
    b >>= 2;
  }
  return r;
}

static int32_t abstand(int32_t dx, int32_t dy) { return wurzel(dx * dx + dy * dy); }

// Auf N gleichmäßig verteilte Punkte bringen, Größe und Lage angleichen
static bool normieren(const ErkPunkt *p, int n, Pkt *aus) {
  if (n < 2) return false;
  int32_t minx = p[0].x, maxx = minx, miny = p[0].y, maxy = miny;
  for (int i = 1; i < n; i++) {
    if (p[i].x < minx) minx = p[i].x;
    if (p[i].x > maxx) maxx = p[i].x;
    if (p[i].y < miny) miny = p[i].y;
    if (p[i].y > maxy) maxy = p[i].y;
  }
  int32_t g = maxx - minx > maxy - miny ? maxx - minx : maxy - miny;
  if (g < 1) return false;
  #define SX(i) ((p[i].x - minx) * 1000 / g)
  #define SY(i) ((p[i].y - miny) * 1000 / g)
  int32_t lang = 0;
  for (int i = 1; i < n; i++)
    if (p[i].strich == p[i - 1].strich) lang += abstand(SX(i) - SX(i - 1), SY(i) - SY(i - 1));
  if (lang < 1) return false;
  int k = 0;
  int32_t weg = 0;
  for (int i = 1; i < n && k < N; i++) {
    if (p[i].strich != p[i - 1].strich) continue;
    int32_t x0 = SX(i - 1), y0 = SY(i - 1), dx = SX(i) - x0, dy = SY(i) - y0, d = abstand(dx, dy);
    while (k < N && d > 0) {
      int32_t ziel = lang * k / (N - 1);
      if (ziel > weg + d) break;
      int32_t t = ziel - weg;
      aus[k].x = x0 + dx * t / d;
      aus[k].y = y0 + dy * t / d;
      aus[k].rx = (dx * dx - dy * dy) / d * RICHTUNG / d;
      aus[k].ry = 2 * dx * dy / d * RICHTUNG / d;
      k++;
    }
    weg += d;
  }
  while (k < N) { aus[k].x = SX(n - 1); aus[k].y = SY(n - 1);
    aus[k].rx = k ? aus[k - 1].rx : 0; aus[k].ry = k ? aus[k - 1].ry : 0; k++; }
  int32_t mx = 0, my = 0;
  for (int i = 0; i < N; i++) { mx += aus[i].x; my += aus[i].y; }
  mx /= N; my /= N;
  for (int i = 0; i < N; i++) { aus[i].x -= mx; aus[i].y -= my; }
  return true;
}

static int32_t wolke(const Pkt *a, const Pkt *b, int start, int32_t best) {
  uint32_t frei = 0xFFFFFFFFu;
  int32_t summe = 0;
  for (int k = 0; k < N; k++) {
    int i = (start + k) % N, bj = 0;
    int32_t bd = INT32_MAX;
    for (int j = 0; j < N; j++) {
      if (!(frei & (1u << j))) continue;
      int32_t dx = a[i].x - b[j].x, dy = a[i].y - b[j].y, rx = a[i].rx - b[j].rx, ry = a[i].ry - b[j].ry;
      int32_t d = dx * dx + dy * dy + rx * rx + ry * ry;
      if (d < bd) { bd = d; bj = j; }
    }
    frei &= ~(1u << bj);
    summe += (N - k) * wurzel(bd);
    if (summe >= best) return best;
  }
  return summe;
}

static int32_t vergleich(const Pkt *a, const Pkt *b) {
  int32_t best = INT32_MAX;
  for (int s = 0; s < N; s += 5) {
    best = wolke(a, b, s, best);
    best = wolke(b, a, s, best);
  }
  return best;
}

void erk_start(void) {
  for (int v = 0; v < ANZ; v++) {
    ErkPunkt p[40];
    int n = 0, strich = 0;
    const char *f = VORLAGEN[v].form;
    while (*f && n < 40) {
      int w[2] = {0, 0};
      for (int c = 0; c < 2; c++) {
        while (*f >= '0' && *f <= '9') w[c] = w[c] * 10 + (*f++ - '0');
        if (c == 0 && *f == ',') f++;
      }
      p[n].x = w[0]; p[n].y = w[1]; p[n].strich = strich; n++;
      if (*f == '|') strich++;
      if (*f) f++;
    }
    normieren(p, n, s_vorl[v]);
  }
}

// Kleine Striche ganz oben sind Umlaut-Punkte: zählen und aus der Zeichnung nehmen
static int punkte_weg(const ErkPunkt *p, int n, ErkPunkt *aus, int *anz) {
  int32_t miny = p[0].y, maxy = miny, minx = p[0].x, maxx = minx;
  for (int i = 1; i < n; i++) {
    if (p[i].y < miny) miny = p[i].y;
    if (p[i].y > maxy) maxy = p[i].y;
    if (p[i].x < minx) minx = p[i].x;
    if (p[i].x > maxx) maxx = p[i].x;
  }
  int32_t g = maxx - minx > maxy - miny ? maxx - minx : maxy - miny;
  int tupfer = 0, m = 0;
  for (int i = 0; i < n;) {
    int j = i;
    int32_t ax = p[i].x, bx = ax, ay = p[i].y, by = ay;
    while (j < n && p[j].strich == p[i].strich) {
      if (p[j].x < ax) ax = p[j].x;
      if (p[j].x > bx) bx = p[j].x;
      if (p[j].y < ay) ay = p[j].y;
      if (p[j].y > by) by = p[j].y;
      j++;
    }
    bool klein = (bx - ax) * 5 <= g && (by - ay) * 5 <= g;
    if (klein) { if (by < miny + (maxy - miny) * 2 / 5) tupfer++; }
    else for (int k = i; k < j; k++) aus[m++] = p[k];
    i = j;
  }
  *anz = m;
  return tupfer;
}

int erk_erkenne(const ErkPunkt *p, int n, const char *erlaubt, const char *bevorzugt, char *aus) {
  static ErkPunkt rein[ERK_MAX_PUNKTE];
  Pkt a[N];
  int m = 0;
  if (n < 2) return 0;
  if (n > ERK_MAX_PUNKTE) n = ERK_MAX_PUNKTE;
  int tupfer = punkte_weg(p, n, rein, &m);
  if (!normieren(rein, m, a)) return 0;
  int32_t wert[ERK_VORSCHLAEGE];
  int anz = 0;
  for (int v = 0; v < ANZ; v++) {
    char z = VORLAGEN[v].z;
    if (tupfer >= 2) z = z == 'A' ? 'a' : z == 'O' ? 'o' : z == 'U' ? 'u' : 0;
    if (!z || !strchr(erlaubt, z)) continue;
    int32_t d = vergleich(a, s_vorl[v]);
    if (bevorzugt && !strchr(bevorzugt, z)) d += d / 100 * NACHTEIL;
    int i = 0;
    while (i < anz && aus[i] != z) i++;
    if (i < anz) {              // Buchstabe ist schon dabei: nur besser werden
      if (d >= wert[i]) continue;
    } else if (anz < ERK_VORSCHLAEGE) i = anz++;
    else { i = anz - 1; if (d >= wert[i]) continue; }
    while (i > 0 && wert[i - 1] > d) { wert[i] = wert[i - 1]; aus[i] = aus[i - 1]; i--; }
    wert[i] = d; aus[i] = z;
  }
  return anz;
}
