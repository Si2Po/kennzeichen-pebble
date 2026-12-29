// Test am Rechner: verwackelte, gedrehte, verzerrte Zeichnungen erkennen.
// gcc -O2 -o test/erkennung-test test/erkennung-test.c -lm && test/erkennung-test
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "../src/c/erkennung.c"
#ifndef WDH
#define WDH 60  // Wiederholungen je Vorlage
#endif
static double zf(double r) { return ((double)rand() / RAND_MAX * 2 - 1) * r; }
static int mal(const char *f, ErkPunkt *p, double wackel, int umlaut) {
  double w = zf(0.14), sx = 1 + zf(0.25), sh = zf(0.12), px = 0, py = 0; int n = 0, s = 0, neu = 1;
  while (*f) {
    int x = strtol(f, (char **)&f, 10); f++; int y = strtol(f, (char **)&f, 10);
    double X = x * sx + sh * y + zf(wackel), Y = y + zf(wackel);
    double qx = X * cos(w) - Y * sin(w) + 50, qy = X * sin(w) + Y * cos(w) + 60;
    int k = neu ? 1 : 1 + hypot(qx - px, qy - py) / 6;
    for (int i = 1; i <= k && n < 380; i++) {
      double t = (double)i / k;
      p[n++] = (ErkPunkt){neu ? qx : px + (qx - px) * t + zf(1), neu ? qy : py + (qy - py) * t + zf(1), s};
    }
    px = qx; py = qy; neu = 0;
    if (*f == '|') { s++; neu = 1; }
    if (*f) f++;
  }
  if (umlaut) for (int d = 0; d < 2; d++) { s++; for (int i = 0; i < 3; i++) p[n++] = (ErkPunkt){70 + d * 35 + i, 35 + i, s}; }
  return n;
}
static int lauf(const char *name, const char *erl, double wackel) {
  int ok = 0, top3 = 0, ges = 0, fehl[128][128] = {{0}};
  for (int v = 0; v < ANZ; v++) if (strchr(erl, VORLAGEN[v].z)) for (int r = 0; r < WDH; r++) {
    ErkPunkt p[400]; char a[ERK_VORSCHLAEGE]; int n = mal(VORLAGEN[v].form, p, wackel, 0), k = erk_erkenne(p, n, erl, NULL, a); char z = VORLAGEN[v].z;
    ges++; if (k && a[0] == z) ok++; else if (k) fehl[(int)z][(int)a[0]]++;
    for (int i = 0; i < k && i < 3; i++) if (a[i] == z) { top3++; break; }
  }
  printf("%s, Wackeln %.0f: %.1f %% richtig, %.1f %% unter den ersten 3 |", name, wackel, 100.0 * ok / ges, 100.0 * top3 / ges);
  for (int a = 0; a < 128; a++) for (int b = 0; b < 128; b++) if (fehl[a][b] * 12 > WDH) printf(" %c->%c %d", a, b, fehl[a][b]);
  puts(""); return ok * 100 / ges;
}
// Echte deutsche Kürzel Zeichen für Zeichen, mit und ohne Hilfe durch die Kürzel-Liste (resources/orte.bin)
static int kuerzel(const char *B, double wackel) {
  static unsigned char o[40000]; FILE *f = fopen("resources/orte.bin", "rb"); if (!f || !fread(o, 1, sizeof o, f)) return 0; fclose(f);
  int anz = o[0] | o[1] << 8, ok[2] = {0}, ges = 0, fremd = 0, fges = 0;
  for (int r = 0; r < 4 * WDH; r++) {
    const char *c = (char *)o + 2 + 6 * (rand() % anz);
    for (int i = 0; i < 3 && c[i]; i++) {
      char bev[40] = ""; int m = 0;
      for (int j = 0; j < anz; j++) { const char *d = (char *)o + 2 + 6 * j; if (!strncmp(c, d, i) && d[i] && !strchr(bev, d[i])) { bev[m++] = d[i]; bev[m] = 0; } }
      for (int art = 0; art < 2; art++) {  // art 1: ein Zeichen, das nicht zur Liste passt
        char z = c[i]; if (art) { z = B[rand() % 26]; if (strchr(bev, z)) continue; }
        int v; do v = rand() % ANZ; while (VORLAGEN[v].z != (z >= 'a' ? z - 32 : z));
        ErkPunkt p[400]; char a[5]; int n = mal(VORLAGEN[v].form, p, wackel, z >= 'a');
        if (art) { fges++; fremd += erk_erkenne(p, n, B, bev, a) && a[0] == z; continue; }
        ges++; ok[0] += erk_erkenne(p, n, B, NULL, a) && a[0] == z; ok[1] += erk_erkenne(p, n, B, bev, a) && a[0] == z;
      }
    }
  }
  printf("Echte Kürzel, Wackeln %.0f: ohne Liste %.1f %%, mit Liste %.1f %% | Zeichen außerhalb der Liste: %.1f %%\n", wackel, 100.0 * ok[0] / ges, 100.0 * ok[1] / ges, 100.0 * fremd / fges);
  return ok[1] >= ok[0];
}
int main(void) {
  srand(7); erk_start();
  const char *B = "ABCDEFGHIJKLMNOPQRSTUVWXYZaou", *Z = "0123456789";
  int gut = 1;
  gut &= lauf("Buchstaben", B, 5) >= 95; gut &= lauf("Buchstaben", B, 9) >= 88;
  gut &= lauf("Ziffern", Z, 5) >= 95; gut &= lauf("Ziffern", Z, 9) >= 88;
  int um = 0, ug = 0;
  for (int v = 0; v < ANZ; v++) if (strchr("AOU", VORLAGEN[v].z)) for (int r = 0; r < WDH; r++) {
    ErkPunkt p[400]; char a[5]; int n = mal(VORLAGEN[v].form, p, 5, 1); ug++; um += erk_erkenne(p, n, B, NULL, a) && a[0] == VORLAGEN[v].z + 32; }
  printf("Umlaute: %.1f %%\n", 100.0 * um / ug); gut &= um * 100 / ug >= 95;
  gut &= kuerzel(B, 5); gut &= kuerzel(B, 9);
  puts(gut ? "OK" : "FEHLER"); return !gut;
}
