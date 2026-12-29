#include <pebble.h>
#include "orte.h"

typedef struct __attribute__((packed)) { char code[3]; uint8_t lang; uint16_t ab; } Zeile;
static Zeile *s_z;
static uint16_t s_n;

void orte_start(void) {
  ResHandle h = resource_get_handle(RESOURCE_ID_ORTE);
  resource_load_byte_range(h, 0, (uint8_t *)&s_n, 2);
  s_z = malloc(s_n * sizeof(Zeile));
  if (!s_z || resource_load_byte_range(h, 2, (uint8_t *)s_z, s_n * sizeof(Zeile)) != s_n * sizeof(Zeile)) s_n = 0;
}

bool orte_suche(const char *code, char text[ORT_MAX], const char **land) {
  text[0] = 0;
  *land = "";
  int l = 0, r = s_n - 1;
  while (l <= r) {
    int m = (l + r) / 2, v = strncmp(code, s_z[m].code, 3);
    if (v < 0) r = m - 1;
    else if (v > 0) l = m + 1;
    else {
      if (strlen(code) > 3) return false;
      size_t n = resource_load_byte_range(resource_get_handle(RESOURCE_ID_ORTE), 2 + s_n * sizeof(Zeile) + s_z[m].ab, (uint8_t *)text, s_z[m].lang);
      text[n] = 0;
      char *t = strchr(text, '\n');
      if (t) { *t = 0; *land = t + 1; }
      return true;
    }
  }
  return false;
}

void orte_weiter(const char *anfang, char aus[32]) {
  int n = strlen(anfang), m = 0;
  aus[0] = 0;
  if (n > 2) return;
  for (int i = 0; i < s_n; i++) {
    char c = s_z[i].code[n];
    if (strncmp(anfang, s_z[i].code, n) || !c || strchr(aus, c)) continue;
    aus[m++] = c; aus[m] = 0;
  }
}

const char *orte_kurz(const char *land) {
  static const char *const K[][2] = {
    {"Baden-Württemberg, Sachsen-Anhalt", "BW/ST"}, {"Baden-Württemberg", "BW"}, {"Bayern", "BY"}, {"Berlin", "BE"}, {"Brandenburg", "BB"},
    {"Bremen", "HB"}, {"Hamburg", "HH"}, {"Hessen", "HE"}, {"Mecklenburg-Vorpommern", "MV"}, {"Niedersachsen", "NI"},
    {"Nordrhein-Westfalen", "NW"}, {"Rheinland-Pfalz", "RP"}, {"Saarland", "SL"}, {"Sachsen", "SN"}, {"Sachsen-Anhalt", "ST"},
    {"Schleswig-Holstein", "SH"}, {"Thüringen", "TH"}, {"bundesweit", "Bund"} };
  for (unsigned i = 0; i < ARRAY_LENGTH(K); i++) if (!strcmp(K[i][0], land)) return K[i][1];
  return land;
}
