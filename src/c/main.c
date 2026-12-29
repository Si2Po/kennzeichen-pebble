// Kennzeichen: Kürzel mit dem Finger zeichnen, merken, später von Hand mit dem Kennzeichensammler abgleichen.
#include <pebble.h>
#include "erkennung.h"
#include "orte.h"
#include "stimme.h"

#define PAUSE_MS 650      // so lange nach dem letzten Strich gilt ein Zeichen als fertig
#define MAX_CODE 5
#define MAX_EINTRAEGE 150
#define JE_BLOCK 15       // Einträge je Speicherblock (höchstens 256 Bytes)
#define OBEN 52           // Höhe des Kennzeichens
#define BLAU 54           // Breite des Landesfelds im Kennzeichen
#define UNTEN 24          // Höhe der Hinweiszeile

enum { P_ANZAHL = 1, P_LAND = 2, P_TON = 3, P_TASTATUR = 4, P_AKTUELL = 5, P_BLOCK = 10 };

// ---- Länder ----
// art: L = nur Buchstaben, Z = nur Ziffern, M = beides
typedef struct { const char *k, *name; char art; } Land;
static const Land LAENDER[] = {
  {"D", "Deutschland", 'L'}, {"A", "Österreich", 'L'}, {"CH", "Schweiz", 'L'}, {"PL", "Polen", 'M'},
  {"F", "Frankreich", 'F'}, {"I", "Italien", 'L'}, {"NL", "Niederlande", 'M'}, {"B", "Belgien", 'M'},
  {"L", "Luxemburg", 'M'}, {"DK", "Dänemark", 'M'}, {"CZ", "Tschechien", 'M'}, {"SK", "Slowakei", 'L'},
  {"H", "Ungarn", 'M'}, {"SLO", "Slowenien", 'L'}, {"HR", "Kroatien", 'L'}, {"BIH", "Bosnien", 'M'},
  {"SRB", "Serbien", 'L'}, {"MNE", "Montenegro", 'L'}, {"NMK", "Nordmazedonien", 'L'}, {"RKS", "Kosovo", 'Z'},
  {"AL", "Albanien", 'M'}, {"GR", "Griechenland", 'L'}, {"BG", "Bulgarien", 'L'}, {"RO", "Rumänien", 'L'},
  {"MD", "Moldau", 'L'}, {"UA", "Ukraine", 'L'}, {"BY", "Belarus", 'Z'}, {"RUS", "Russland", 'Z'},
  {"LT", "Litauen", 'M'}, {"LV", "Lettland", 'M'}, {"EST", "Estland", 'M'}, {"FIN", "Finnland", 'M'},
  {"S", "Schweden", 'M'}, {"N", "Norwegen", 'L'}, {"IS", "Island", 'M'}, {"UK", "Großbritannien", 'L'},
  {"IRL", "Irland", 'L'}, {"E", "Spanien", 'M'}, {"P", "Portugal", 'M'}, {"AND", "Andorra", 'M'},
  {"MC", "Monaco", 'M'}, {"RSM", "San Marino", 'M'}, {"V", "Vatikan", 'M'}, {"FL", "Liechtenstein", 'M'},
  {"M", "Malta", 'M'}, {"CY", "Zypern", 'M'}, {"TR", "Türkei", 'Z'}, {"GE", "Georgien", 'M'},
  {"AM", "Armenien", 'M'}, {"AZ", "Aserbaidschan", 'Z'},
  {"DE", "Deutschland", 'L'}, {"GB", "Großbritannien", 'L'},  // andere Schreibweise, siehe land_finden
};

static const Land *land_finden(const char *k) {
  if (!strcmp(k, "DE")) k = "D";
  if (!strcmp(k, "GB")) k = "UK";
  for (unsigned i = 0; i < ARRAY_LENGTH(LAENDER); i++) if (!strcmp(LAENDER[i].k, k)) return &LAENDER[i];
  return NULL;
}

// Aussehen des Schilds, nur was von "weiß, schwarze Schrift, links Blau" abweicht (heutige normale Pkw-Schilder)
enum { OHNE_BLAU = 1, BLAU_RECHTS = 2, RAND = 4, STREIFEN = 8, KREUZ = 16 };  // RAND rundum, STREIFEN oben und unten, beides rot
typedef struct { const char *k; uint8_t grund, schrift, art; } Schild;
static const Schild SCHILDER[] = {
  {"NL", GColorYellowARGB8, GColorBlackARGB8, 0},
  {"L", GColorYellowARGB8, GColorBlackARGB8, 0},
  {"UK", GColorYellowARGB8, GColorBlackARGB8, 0},  // hinten gelb, vorne weiß
  {"A", GColorWhiteARGB8, GColorBlackARGB8, STREIFEN},
  {"DK", GColorWhiteARGB8, GColorBlackARGB8, RAND},
  {"B", GColorWhiteARGB8, GColorDarkCandyAppleRedARGB8, RAND},
  {"F", GColorWhiteARGB8, GColorBlackARGB8, BLAU_RECHTS},
  {"I", GColorWhiteARGB8, GColorBlackARGB8, BLAU_RECHTS},
  {"AL", GColorWhiteARGB8, GColorBlackARGB8, BLAU_RECHTS},
  {"CH", GColorWhiteARGB8, GColorBlackARGB8, OHNE_BLAU | KREUZ},
  {"FL", GColorBlackARGB8, GColorWhiteARGB8, OHNE_BLAU},
  {"IS", GColorWhiteARGB8, GColorDukeBlueARGB8, OHNE_BLAU},
  {"MC", GColorWhiteARGB8, GColorVividCeruleanARGB8, OHNE_BLAU},
  {"RSM", GColorWhiteARGB8, GColorVividCeruleanARGB8, OHNE_BLAU},
  {"AND", GColorWhiteARGB8, GColorBlackARGB8, OHNE_BLAU},
  {"V", GColorWhiteARGB8, GColorBlackARGB8, OHNE_BLAU},
  {"BY", GColorWhiteARGB8, GColorBlackARGB8, OHNE_BLAU},
  {"RUS", GColorWhiteARGB8, GColorBlackARGB8, OHNE_BLAU},
  {"AM", GColorWhiteARGB8, GColorBlackARGB8, OHNE_BLAU},
  {"AZ", GColorWhiteARGB8, GColorBlackARGB8, OHNE_BLAU},
};
static const Schild *schild_finden(const char *k) {
  static const Schild NORMAL = {"", GColorWhiteARGB8, GColorBlackARGB8, 0};
  for (unsigned i = 0; i < ARRAY_LENGTH(SCHILDER); i++) if (!strcmp(SCHILDER[i].k, k)) return &SCHILDER[i];
  return &NORMAL;
}

// ---- Gemerkte Kennzeichen ----
typedef struct { char land[4]; char code[MAX_CODE + 1]; uint8_t fertig, frei; uint32_t zeit; } Eintrag;
static Eintrag s_liste[MAX_EINTRAEGE];
static int s_anz;

static void handy_melden(void);

static bool speichern(int ab) {
  bool gut = true;
  for (int b = ab / JE_BLOCK; b * JE_BLOCK < s_anz; b++) {
    int n = s_anz - b * JE_BLOCK;
    if (n > JE_BLOCK) n = JE_BLOCK;
    int groesse = n * sizeof(Eintrag);
    if (persist_write_data(P_BLOCK + b, &s_liste[b * JE_BLOCK], groesse) != groesse) gut = false;
  }
  if (gut) gut = persist_write_int(P_ANZAHL, s_anz) >= 0;
  handy_melden();
  return gut;
}

static void laden(void) {
  int n = persist_read_int(P_ANZAHL);
  if (n > MAX_EINTRAEGE) n = MAX_EINTRAEGE;
  for (int b = 0; b * JE_BLOCK < n; b++) {
    int k = n - b * JE_BLOCK;
    if (k > JE_BLOCK) k = JE_BLOCK;
    int gelesen = persist_read_data(P_BLOCK + b, &s_liste[b * JE_BLOCK], k * sizeof(Eintrag));
    if (gelesen < (int)(k * sizeof(Eintrag))) { if (gelesen > 0) s_anz += gelesen / sizeof(Eintrag); return; }
    s_anz += k;
  }
}

static void loeschen(int i) {
  memmove(&s_liste[i], &s_liste[i + 1], (s_anz - i - 1) * sizeof(Eintrag));
  s_anz--;
  speichern(i);
}

// ---- Zeichnen ----
static Window *s_fenster, *s_listenfenster, *s_menuefenster, *s_hilfefenster;
static Layer *s_flaeche;
static MenuLayer *s_menu;
static ErkPunkt s_pkt[ERK_MAX_PUNKTE];
static int s_pn, s_strich;
static bool s_malt, s_landmodus, s_ton = true;
static bool s_standardwahl;  // die Länderwahl legt das Standardland fest
static bool s_land_neu;      // Land eben gewählt, noch nichts gespeichert: OK ohne Kürzel speichert nur das Land
static char s_standard[4] = "D", s_land[4] = "D", s_code[MAX_CODE + 1], s_kurz[4];
static char s_vor[ERK_VORSCHLAEGE];
static int s_vor_n, s_vor_i;
static char s_status[ORT_MAX];
static char s_ort[ORT_MAX];         // Kreis zum Kürzel, bleibt nach dem Speichern stehen
static const char *s_bundesland = "";
static AppTimer *s_pause;
// Tastatur: 3 x 4 Felder. Erst Gruppe antippen, dann groß den Buchstaben. Ziffern gehen direkt.
static const char *const GRUPPEN[9] = {"ABC", "DEF", "GHI", "JKL", "MNO", "PQRS", "TUV", "WXYZ", "aou"};
static bool s_tastatur, s_ziffern, s_schild;  // s_schild: Finger liegt auf dem Kennzeichen
static int s_gruppe = -1, s_taste = -1;        // offene Gruppe, gerade gedrücktes Feld

static char *eingabe(void) { return s_landmodus ? s_kurz : s_code; }

// Umlaute sind intern a, o, u
static const char *anzeige(const char *s) {
  static char t[MAX_CODE * 2 + 1];
  char *z = t;
  for (; *s && z < t + sizeof(t) - 2; s++) {
    const char *u = *s == 'a' ? "Ä" : *s == 'o' ? "Ö" : *s == 'u' ? "Ü" : NULL;
    if (u) { *z++ = u[0]; *z++ = u[1]; } else *z++ = *s;
  }
  *z = 0;
  return t;
}

static void status(const char *t) {
  strncpy(s_status, t, sizeof(s_status) - 1);
  layer_mark_dirty(s_flaeche);
}

static void status_land(void) {
  const Land *l = land_finden(s_landmodus ? s_kurz : s_land);
  s_ort[0] = 0;
  if (!s_landmodus && s_code[0] && !strcmp(s_land, "D")) {
    char w[32], t[ORT_MAX + 8];
    if (orte_suche(s_code, s_ort, &s_bundesland)) {
      snprintf(t, sizeof(t), "%s: %s", orte_kurz(s_bundesland), s_ort);
      status(s_tastatur ? t : "Deutschland");  // beim Zeichnen steht der Ort groß in der Mitte
    } else {
      orte_weiter(s_code, w);
      status(w[0] ? "Noch kein ganzes Kürzel" : "Kürzel unbekannt");
    }
    return;
  }
  if (s_landmodus && !s_kurz[0]) {
    char t[40];
    snprintf(t, sizeof(t), "OK = zurück zu %s", s_standard);
    status(s_standardwahl ? "Standardland eingeben" : strcmp(s_land, s_standard) ? t : s_tastatur ? "Land wählen" : "Land zeichnen");
  }
  else status(l ? l->name : "Weiter zeichnen");
}

static void zeichnung_weg(void) {
  if (s_pause) { app_timer_cancel(s_pause); s_pause = NULL; }
  s_pn = s_strich = 0;
  s_gruppe = s_taste = -1;
  s_schild = false;
  s_malt = false;
}

static void erlaubte(char *aus) {
  aus[0] = 0;
  if (!s_landmodus) {
    const Land *l = land_finden(s_land);
    char art = l ? l->art : 'M';
    int max = !strcmp(s_land, "D") ? 3 : MAX_CODE;
    if ((int)strlen(s_code) >= max) return;
    if (art == 'L' || art == 'M') strcat(aus, "ABCDEFGHIJKLMNOPQRSTUVWXYZ");
    if (!strcmp(s_land, "D")) strcat(aus, "aou");
    if (art != 'L') strcat(aus, "0123456789");
    if (art == 'F') strcat(aus, "AB");  // Korsika: 2A, 2B
    return;
  }
  int n = strlen(s_kurz), m = 0;
  for (unsigned i = 0; i < ARRAY_LENGTH(LAENDER); i++) {
    const char *k = LAENDER[i].k;
    if (strncmp(k, s_kurz, n) || !k[n]) continue;
    if (!strchr(aus, k[n])) { aus[m++] = k[n]; aus[m] = 0; }
  }
}

// Deutschland: Zeichen, die zu einem echten Kürzel führen. false = keine Vorgabe
static bool wahrscheinlich(char aus[32]) {
  if (s_landmodus || strcmp(s_land, "D")) return false;
  orte_weiter(s_code, aus);
  return true;
}

static void zeichen_dazu(char z) {
  char *e = eingabe();
  int n = strlen(e);
  e[n] = z; e[n + 1] = 0;
  status_land();
  if (s_ton) stimme_sag(z);
}

static void auswerten(void *ctx) {
  s_pause = NULL;
  char ok[48];
  erlaubte(ok);
  s_vor_n = 0;
  if (!ok[0]) { zeichnung_weg(); status("Mehr Zeichen gehen nicht"); vibes_double_pulse(); return; }
  int x0 = 999, x1 = 0, y0 = 999, y1 = 0;
  for (int i = 0; i < s_pn; i++) {
    if (s_pkt[i].x < x0) x0 = s_pkt[i].x;
    if (s_pkt[i].x > x1) x1 = s_pkt[i].x;
    if (s_pkt[i].y < y0) y0 = s_pkt[i].y;
    if (s_pkt[i].y > y1) y1 = s_pkt[i].y;
  }
  if (x1 - x0 < 20 && y1 - y0 < 20) { zeichnung_weg(); status("Bitte größer zeichnen"); return; }  // nur ein Tupfer
  char gern[32];
  s_vor_n = erk_erkenne(s_pkt, s_pn, ok, wahrscheinlich(gern) ? gern : NULL, s_vor);
  zeichnung_weg();
  if (!s_vor_n) { status("Nicht erkannt"); return; }
  s_vor_i = 0;
  zeichen_dazu(s_vor[0]);
}

// ---- Tastatur ----
static void ok(ClickRecognizerRef r, void *ctx);
static void land_an(ClickRecognizerRef r, void *ctx);
static bool rueckwaerts(void);

// Seite passend zum Land: nur Ziffern erlaubt -> Ziffern, keine erlaubt -> Buchstaben
static bool ziffern_seite(const char *erl) {
  bool z = strpbrk(erl, "0123456789") != NULL, b = strpbrk(erl, "ABCDEFGHIJKLMNOPQRSTUVWXYZaou") != NULL;
  return z && b ? s_ziffern : z || (!b && s_ziffern);
}

// Erlaubte Buchstaben einer Gruppe
static int gruppe_zeichen(int g, const char *erl, char *aus) {
  int n = 0;
  for (const char *c = GRUPPEN[g]; *c; c++) if (strchr(erl, *c)) aus[n++] = *c;
  aus[n] = 0;
  return n;
}

static GRect feld(int i) {
  GRect b = layer_get_bounds(s_flaeche);
  int hoch = b.size.h - OBEN - UNTEN, sp = s_gruppe >= 0 ? 2 : 3, ze = s_gruppe >= 0 ? 2 : 4;
  int x0 = b.size.w * (i % sp) / sp, x1 = b.size.w * (i % sp + 1) / sp;
  return GRect(x0 + 1, OBEN + hoch * (i / sp) / ze + 1, x1 - x0 - 2, hoch / ze - 2);
}

static int feld_bei(int x, int y) {
  for (int i = 0; i < (s_gruppe >= 0 ? 4 : 12); i++) {
    GRect f = feld(i);
    f.origin.x--; f.origin.y--; f.size.w += 2; f.size.h += 2;
    if (grect_contains_point(&f, &GPoint(x, y))) return i;
  }
  return -1;
}

// Beschriftung eines Feldes; false = geht gerade nicht
static bool feld_text(int i, const char *erl, char *aus) {
  aus[0] = 0;
  if (s_gruppe >= 0) {
    char g[5];
    int n = gruppe_zeichen(s_gruppe, erl, g);
    if (i < n) { aus[0] = g[i]; aus[1] = 0; }
    else if (i == 3) strcpy(aus, "<");
    return aus[0] != 0;
  }
  bool z = ziffern_seite(erl);
  if (i == 9) { strcpy(aus, z ? "ABC" : "123"); return strpbrk(erl, z ? "ABCDEFGHIJKLMNOPQRSTUVWXYZ" : "0123456789") != NULL; }
  if (i == 11) { strcpy(aus, "<"); return eingabe()[0] != 0; }
  if (z) { aus[0] = i == 10 ? '0' : '1' + i; aus[1] = 0; return strchr(erl, aus[0]) != NULL; }
  if (i == 10) { strcpy(aus, "OK"); return true; }
  char g[5];
  if (gruppe_zeichen(i, erl, g)) { strcpy(aus, g); return true; }
  strcpy(aus, GRUPPEN[i]);
  return false;
}

static void taste(int i) {
  char erl[48], t[6];
  erlaubte(erl);
  if (!feld_text(i, erl, t)) return;
  if (s_gruppe >= 0) {
    char g[5];
    bool buchstabe = i < gruppe_zeichen(s_gruppe, erl, g);
    s_gruppe = -1;
    if (buchstabe) zeichen_dazu(g[i]);
  } else if (i == 9) s_ziffern = !ziffern_seite(erl);
  else if (i == 11) rueckwaerts();
  else if (ziffern_seite(erl)) zeichen_dazu(t[0]);
  else if (i == 10) ok(NULL, NULL);
  else if (!t[1]) zeichen_dazu(t[0]);  // nur ein Buchstabe möglich: gleich nehmen
  else s_gruppe = i;
}

static void tastatur_malen(GContext *ctx) {
  char erl[48], t[6], gern[32];
  erlaubte(erl);
  bool vorgabe = wahrscheinlich(gern);
  for (int i = 0; i < (s_gruppe >= 0 ? 4 : 12); i++) {
    bool geht = feld_text(i, erl, t);
    if (!t[0]) continue;
    GRect f = feld(i);
    bool sonder = t[0] == '<' || (s_gruppe < 0 && i == 9) || !strcmp(t, "OK");
    graphics_context_set_fill_color(ctx, i == s_taste && geht ? GColorOrange : sonder ? GColorCobaltBlue :
                                    vorgabe && geht && !strpbrk(t, gern) ? GColorBlack : GColorDarkGray);  // schwarz: führt zu keinem echten Kürzel
    graphics_fill_rect(ctx, f, 5, GCornersAll);
    graphics_context_set_text_color(ctx, geht ? GColorWhite : GColorBlack);
    bool gross = !t[1];
    graphics_draw_text(ctx, anzeige(t), fonts_get_system_font(gross ? FONT_KEY_GOTHIC_28_BOLD : FONT_KEY_GOTHIC_24_BOLD),
                       GRect(f.origin.x, f.origin.y + f.size.h / 2 - (gross ? 20 : 17), f.size.w, 34),
                       GTextOverflowModeFill, GTextAlignmentCenter, NULL);
  }
}

static void umschalten(void) {
  zeichnung_weg();
  s_vor_n = 0;
  s_tastatur = !s_tastatur;
  persist_write_bool(P_TASTATUR, s_tastatur);
  handy_melden();
  if (s_code[0] || s_landmodus) status_land();
  else status(s_tastatur ? "Tastatur" : "Zeichnen");
}

static void touch(const TouchEvent *ev, void *ctx) {
  // Tipp auf das Landesfeld: Land ändern. Tipp auf den Rest des Kennzeichens: Zeichnen <-> Tastatur.
  // Nicht mitten in einer Zeichnung.
  static bool s_landfeld;
  if (ev->type == TouchEvent_Touchdown) { s_schild = ev->y < OBEN && !s_pn; s_landfeld = ev->x < 3 + BLAU; }
  if (s_schild) {
    if (ev->type == TouchEvent_Liftoff) {
      s_schild = false;
      if (ev->y < OBEN && (ev->x < 3 + BLAU) == s_landfeld) { if (s_landfeld) land_an(NULL, NULL); else umschalten(); }
    }
    return;
  }
  if (s_tastatur) {
    int i = feld_bei(ev->x, ev->y);
    if (ev->type == TouchEvent_Touchdown) s_taste = i;
    else if (ev->type == TouchEvent_PositionUpdate) { if (i == s_taste) return; s_taste = -1; }
    else { int t = s_taste; s_taste = -1; if (t >= 0 && t == i) taste(t); }
    layer_mark_dirty(s_flaeche);
    return;
  }
  if (ev->type == TouchEvent_Touchdown) {
    if (ev->y < OBEN) return;
    if (s_pause) { app_timer_cancel(s_pause); s_pause = NULL; }
    if (s_pn > ERK_MAX_PUNKTE - 2) return;
    s_malt = true;
    s_pkt[s_pn++] = (ErkPunkt){ev->x, ev->y, s_strich};
  } else if (!s_malt) {
    return;
  } else if (ev->type == TouchEvent_PositionUpdate) {
    int dx = ev->x - s_pkt[s_pn - 1].x, dy = ev->y - s_pkt[s_pn - 1].y;
    if (dx * dx + dy * dy < 16 || s_pn >= ERK_MAX_PUNKTE - 1) return;
    s_pkt[s_pn++] = (ErkPunkt){ev->x, ev->y, s_strich};
  } else {
    if (s_pn == 1 || s_pkt[s_pn - 2].strich != s_strich) {  // nur getippt: Punkt über Ä, Ö, Ü
      s_pkt[s_pn] = s_pkt[s_pn - 1]; s_pkt[s_pn].x++; s_pn++;
    }
    s_strich++;
    s_malt = false;
    s_pause = app_timer_register(PAUSE_MS, auswerten, NULL);
  }
  layer_mark_dirty(s_flaeche);
}

// Die große Schrift kennt keine Umlaute: Grundbuchstabe schreiben, Punkte selbst setzen
static void code_malen(GContext *ctx, GRect r, GColor farbe) {
  GFont f = fonts_get_system_font(FONT_KEY_BITHAM_42_BOLD);
  int breite[MAX_CODE], ges = 0, n = strlen(s_code);
  for (int i = 0; i < n; i++) {
    char t[2] = {s_code[i] >= 'a' ? s_code[i] - 32 : s_code[i], 0};
    breite[i] = graphics_text_layout_get_content_size(t, f, GRect(0, 0, 100, 60), GTextOverflowModeFill, GTextAlignmentLeft).w;
    ges += breite[i];
  }
  int x = r.origin.x + (r.size.w - ges) / 2;
  graphics_context_set_fill_color(ctx, farbe);
  graphics_context_set_text_color(ctx, farbe);
  for (int i = 0; i < n; i++) {
    char t[2] = {s_code[i] >= 'a' ? s_code[i] - 32 : s_code[i], 0};
    graphics_draw_text(ctx, t, f, GRect(x, r.origin.y, breite[i] + 4, r.size.h), GTextOverflowModeFill, GTextAlignmentLeft, NULL);
    if (s_code[i] >= 'a') {
      graphics_fill_circle(ctx, GPoint(x + breite[i] / 2 - 7, 8), 3);
      graphics_fill_circle(ctx, GPoint(x + breite[i] / 2 + 7, 8), 3);
    }
    x += breite[i];
  }
}

static void malen(Layer *layer, GContext *ctx) {
  GRect b = layer_get_bounds(layer);
  int w = b.size.w, h = b.size.h;
  graphics_context_set_fill_color(ctx, GColorBlack);
  graphics_fill_rect(ctx, b, 0, GCornerNone);
  // Kennzeichen
  const Schild *sch = schild_finden(s_land);
  GColor grund = (GColor){.argb = sch->grund}, schrift = (GColor){.argb = sch->schrift};
  GRect tafel = GRect(3, 3, w - 6, OBEN - 6), feld_l = GRect(3, 3, BLAU, OBEN - 6);
  int rechts = sch->art & BLAU_RECHTS ? 14 : 0;
  graphics_context_set_fill_color(ctx, grund);
  graphics_fill_rect(ctx, tafel, 6, GCornersAll);
  if (rechts) {
    graphics_context_set_fill_color(ctx, GColorCobaltBlue);
    graphics_fill_rect(ctx, GRect(w - 3 - rechts, 3, rechts, OBEN - 6), 6, GCornersRight);
  }
  GColor landfarbe = GColorWhite;
  if (s_landmodus || !(sch->art & OHNE_BLAU)) {
    graphics_context_set_fill_color(ctx, s_landmodus ? GColorOrange : GColorCobaltBlue);
    graphics_fill_rect(ctx, feld_l, 6, GCornersLeft);
  } else {  // kein Blau: dünne Linie, damit das Feld zum Antippen sichtbar bleibt
    landfarbe = schrift;
    graphics_context_set_fill_color(ctx, GColorLightGray);
    graphics_fill_rect(ctx, GRect(2 + BLAU, 9, 1, OBEN - 18), 0, GCornerNone);
  }
  if (gcolor_equal(grund, GColorBlack)) {  // schwarzes Schild auf schwarzem Grund: Rand zeigen
    graphics_context_set_stroke_color(ctx, GColorLightGray);
    graphics_context_set_stroke_width(ctx, 1);
    graphics_draw_round_rect(ctx, tafel, 6);
  }
  graphics_context_set_stroke_color(ctx, GColorRed);
  if (sch->art & RAND) {
    graphics_context_set_stroke_width(ctx, 3);
    graphics_draw_round_rect(ctx, grect_inset(tafel, GEdgeInsets(1)), 5);
  }
  if (sch->art & STREIFEN) {  // Österreich: rot-weiß-rot oben und unten
    graphics_context_set_fill_color(ctx, GColorRed);
    int x = 3 + BLAU, b2 = w - 8 - x;
    graphics_fill_rect(ctx, GRect(x, 3, b2, 2), 0, GCornerNone);
    graphics_fill_rect(ctx, GRect(x, 7, b2, 2), 0, GCornerNone);
    graphics_fill_rect(ctx, GRect(x, OBEN - 9, b2, 2), 0, GCornerNone);
    graphics_fill_rect(ctx, GRect(x, OBEN - 5, b2, 2), 0, GCornerNone);
  }
  graphics_context_set_text_color(ctx, landfarbe);
  if (!s_landmodus && sch->art & KREUZ) {  // Schweiz: Wappen über dem Landeszeichen
    graphics_context_set_fill_color(ctx, GColorRed);
    graphics_fill_rect(ctx, GRect(20, 7, 20, 20), 3, GCornersAll);
    graphics_context_set_fill_color(ctx, GColorWhite);
    graphics_fill_rect(ctx, GRect(28, 10, 4, 14), 0, GCornerNone);
    graphics_fill_rect(ctx, GRect(23, 15, 14, 4), 0, GCornerNone);
    graphics_draw_text(ctx, s_land, fonts_get_system_font(FONT_KEY_GOTHIC_18_BOLD), GRect(3, 24, BLAU, 22),
                       GTextOverflowModeFill, GTextAlignmentCenter, NULL);
  } else {
    graphics_draw_text(ctx, s_landmodus ? (s_kurz[0] ? s_kurz : "?") : s_land, fonts_get_system_font(FONT_KEY_GOTHIC_28_BOLD),
                       GRect(3, 6, BLAU, 34), GTextOverflowModeFill, GTextAlignmentCenter, NULL);
  }
  code_malen(ctx, GRect(3 + BLAU, 0, w - 6 - BLAU - rechts, 48), schrift);
  // Zeichen rechts im Kennzeichen: worauf ein Tipp umschaltet
  int r0 = w - rechts;
  GColor still = gcolor_equal(grund, GColorBlack) ? GColorLightGray : GColorDarkGray;
  if (strlen(s_code) < 3) {
    if (s_tastatur) {
      graphics_context_set_stroke_color(ctx, still);
      graphics_context_set_stroke_width(ctx, 3);
      graphics_draw_line(ctx, GPoint(r0 - 22, 32), GPoint(r0 - 12, 18));
      graphics_draw_line(ctx, GPoint(r0 - 22, 32), GPoint(r0 - 23, 36));
    } else {
      graphics_context_set_fill_color(ctx, still);
      for (int i = 0; i < 12; i++) graphics_fill_rect(ctx, GRect(r0 - 25 + i % 3 * 6, 14 + i / 3 * 6, 4, 4), 0, GCornerNone);
    }
  }
  if (s_tastatur) tastatur_malen(ctx);
  // Zeichnung
  graphics_context_set_stroke_color(ctx, GColorYellow);
  graphics_context_set_stroke_width(ctx, 5);
  for (int i = 1; i < s_pn; i++)
    if (s_pkt[i].strich == s_pkt[i - 1].strich)
      graphics_draw_line(ctx, GPoint(s_pkt[i - 1].x, s_pkt[i - 1].y), GPoint(s_pkt[i].x, s_pkt[i].y));
  // andere Vorschläge für das letzte Zeichen
  if (!s_pn && s_vor_n > 1 && eingabe()[0]) {
    graphics_context_set_text_color(ctx, GColorLightGray);
    char t[2] = {s_vor[(s_vor_i + 1) % s_vor_n], 0};
    static char z[24];
    snprintf(z, sizeof(z), "Oben: %s?", anzeige(t));
    graphics_draw_text(ctx, z, fonts_get_system_font(FONT_KEY_GOTHIC_24), GRect(0, OBEN, w - 6, 30),
                       GTextOverflowModeFill, GTextAlignmentRight, NULL);
  }
  graphics_context_set_text_color(ctx, GColorWhite);
  if (!s_tastatur && !s_pn && !s_landmodus && s_ort[0]) {
    GFont f = fonts_get_system_font(strlen(s_ort) > 60 ? FONT_KEY_GOTHIC_18_BOLD : FONT_KEY_GOTHIC_24_BOLD);
    GRect r = GRect(6, OBEN + 26, w - 12, 78);
    int hoch = graphics_text_layout_get_content_size(s_ort, f, r, GTextOverflowModeTrailingEllipsis, GTextAlignmentCenter).h;
    graphics_draw_text(ctx, s_ort, f, r, GTextOverflowModeTrailingEllipsis, GTextAlignmentCenter, NULL);
    graphics_context_set_text_color(ctx, GColorPastelYellow);
    graphics_draw_text(ctx, s_bundesland, fonts_get_system_font(FONT_KEY_GOTHIC_18), GRect(4, r.origin.y + hoch + 4, w - 8, 40),
                       GTextOverflowModeTrailingEllipsis, GTextAlignmentCenter, NULL);
    graphics_context_set_text_color(ctx, GColorWhite);
  }
  graphics_draw_text(ctx, s_status, fonts_get_system_font(FONT_KEY_GOTHIC_18_BOLD), GRect(2, h - UNTEN, w - 4, UNTEN),
                     GTextOverflowModeTrailingEllipsis, GTextAlignmentCenter, NULL);
}

// ---- Knöpfe beim Zeichnen ----
static void leeren(void) {
  zeichnung_weg();
  s_code[0] = s_kurz[0] = 0;
  s_landmodus = s_standardwahl = s_land_neu = false;
  s_vor_n = 0;
}

static void land_setzen(const char *k) {
  strcpy(s_land, k);
  persist_write_string(P_AKTUELL, s_land);
  s_landmodus = s_standardwahl = false;
  s_code[0] = s_kurz[0] = 0;
  s_vor_n = 0;
  s_land_neu = strcmp(s_land, s_standard) != 0;
}

static void anderer(ClickRecognizerRef r, void *ctx) {
  if (s_tastatur) { taste(9); layer_mark_dirty(s_flaeche); return; }  // ABC <-> 123
  char *e = eingabe();
  int n = strlen(e);
  if (!n || s_vor_n < 2 || s_pn) return;
  s_vor_i = (s_vor_i + 1) % s_vor_n;
  e[n - 1] = s_vor[s_vor_i];
  status_land();
  if (s_ton) stimme_sag(s_vor[s_vor_i]);
}

static void land_an(ClickRecognizerRef r, void *ctx) {
  zeichnung_weg();
  s_landmodus = !s_landmodus;
  s_standardwahl = false;
  s_kurz[0] = 0;
  s_vor_n = 0;
  vibes_short_pulse();
  status_land();
}

static void standard_setzen(const char *k) {
  strcpy(s_standard, k);
  persist_write_string(P_LAND, s_standard);
  handy_melden();
  land_setzen(k);
  char t[48];
  snprintf(t, sizeof(t), "Standard: %s", land_finden(k)->name);
  vibes_short_pulse();
  status_land();
  status(t);
}

static bool land_uebernehmen(void) {
  if (!s_kurz[0] && !s_standardwahl && strcmp(s_land, s_standard)) {  // nichts eingegeben: zurück zum Standardland
    land_setzen(s_standard);
    status_land();
    return true;
  }
  const Land *l = land_finden(s_kurz);
  if (!l) { status("Land gibt es nicht"); vibes_double_pulse(); return false; }
  if (s_standardwahl) { standard_setzen(l->k); return true; }
  land_setzen(l->k);
  status_land();
  return true;
}

static void ok(ClickRecognizerRef r, void *ctx) {
  if (s_pause) { app_timer_cancel(s_pause); auswerten(NULL); }  // letztes Zeichen gleich mitnehmen
  if (s_landmodus) { land_uebernehmen(); return; }
  // Ohne Kürzel nur speichern, wenn das Land gerade gewählt wurde (das Land selbst zählt im Kennzeichensammler auch)
  if (!s_code[0] && !s_land_neu) { status("Erst Kürzel eingeben"); return; }
  char t[48];
  for (int i = 0; i < s_anz; i++)
    if (!strcmp(s_liste[i].land, s_land) && !strcmp(s_liste[i].code, s_code)) {
      snprintf(t, sizeof(t), "%s %s: schon notiert", s_land, anzeige(s_code));
      leeren(); status(t); vibes_double_pulse();
      return;
    }
  if (s_anz >= MAX_EINTRAEGE) { status("Liste voll: erst abgleichen"); vibes_double_pulse(); return; }
  Eintrag *e = &s_liste[s_anz++];
  memset(e, 0, sizeof(*e));
  strcpy(e->land, s_land); strcpy(e->code, s_code);
  e->zeit = time(NULL);
  if (!speichern(s_anz - 1)) { s_anz--; status("Speichern ging nicht"); vibes_long_pulse(); return; }
  snprintf(t, sizeof(t), "%s %s gespeichert", s_land, anzeige(s_code));
  leeren(); status(t); vibes_short_pulse();
  if (s_ton) stimme_sag('+');
}

static void ok_lang(ClickRecognizerRef r, void *ctx) {
  if (!s_landmodus) return;
  const Land *l = land_finden(s_kurz);
  if (l) standard_setzen(l->k);
  else { status("Land gibt es nicht"); vibes_double_pulse(); }
}

static bool rueckwaerts(void) {  // false = nichts mehr zurückzunehmen
  s_vor_n = 0;
  if (s_pn || s_gruppe >= 0) { zeichnung_weg(); layer_mark_dirty(s_flaeche); return true; }
  char *e = eingabe();
  if (e[0]) { e[strlen(e) - 1] = 0; status_land(); return true; }
  if (s_landmodus) { s_landmodus = s_standardwahl = false; status_land(); return true; }
  return false;
}

static void zurueck(ClickRecognizerRef r, void *ctx) { if (!rueckwaerts()) window_stack_pop(true); }

static void liste_auf(ClickRecognizerRef r, void *ctx) { window_stack_push(s_listenfenster, true); }

static void menue_auf(ClickRecognizerRef r, void *ctx) { window_stack_push(s_menuefenster, true); }

static void knoepfe(void *ctx) {
  window_single_click_subscribe(BUTTON_ID_UP, anderer);
  window_long_click_subscribe(BUTTON_ID_UP, 500, land_an, NULL);
  window_single_click_subscribe(BUTTON_ID_SELECT, ok);
  window_long_click_subscribe(BUTTON_ID_SELECT, 600, ok_lang, NULL);
  window_single_click_subscribe(BUTTON_ID_DOWN, menue_auf);
  window_long_click_subscribe(BUTTON_ID_DOWN, 500, liste_auf, NULL);
  window_single_click_subscribe(BUTTON_ID_BACK, zurueck);
}

static void f_laden(Window *f) {
  Layer *w = window_get_root_layer(f);
  s_flaeche = layer_create(layer_get_bounds(w));
  layer_set_update_proc(s_flaeche, malen);
  layer_add_child(w, s_flaeche);
  status_land();
}
static void f_da(Window *f) {
  touch_service_subscribe(touch, NULL);
  if (!touch_service_is_enabled()) status("Touch ist aus (Einstellungen)");
}
static void f_fort(Window *f) { touch_service_unsubscribe(); zeichnung_weg(); }
static void f_weg(Window *f) { layer_destroy(s_flaeche); }

// ---- Liste zum Abgleichen ----
static int fertige(void) { int n = 0; for (int i = 0; i < s_anz; i++) n += s_liste[i].fertig; return n; }
static uint16_t m_zeilen(MenuLayer *m, uint16_t s, void *c) { return s_anz ? s_anz + (fertige() > 0) : 1; }
static int16_t m_kopfhoehe(MenuLayer *m, uint16_t s, void *c) { return 22; }
static void m_kopf(GContext *ctx, const Layer *z, uint16_t s, void *c) {
  static char t[40];
  snprintf(t, sizeof(t), "Noch abzugleichen: %d", s_anz - fertige());
  menu_cell_basic_header_draw(ctx, z, t);
}
static void m_zeile(GContext *ctx, const Layer *z, MenuIndex *ix, void *c) {
  char t[60], u[ORT_MAX + 8], ort[ORT_MAX];
  const char *bl;
  if (!s_anz) { menu_cell_basic_draw(ctx, z, "Noch leer", "Erst ein Kürzel eingeben", NULL); return; }
  if (ix->row >= s_anz) {
    snprintf(u, sizeof(u), "%d Einträge", fertige());
    menu_cell_basic_draw(ctx, z, "Fertige löschen", u, NULL);
    return;
  }
  const Eintrag *e = &s_liste[s_anz - 1 - ix->row];
  time_t zeit = e->zeit;
  strftime(u, sizeof(u), "%d.%m.%Y %H:%M", localtime(&zeit));
  snprintf(t, sizeof(t), "%s  %s", e->land, e->code[0] ? anzeige(e->code) : "(nur Land)");
  if (!strcmp(e->land, "D") && e->code[0] && orte_suche(e->code, ort, &bl)) {
    snprintf(t + strlen(t), sizeof(t) - strlen(t), "  (%s)", orte_kurz(bl));
    strftime(u, sizeof(u), "%d.%m. ", localtime(&zeit));
    strcat(u, ort);
  }
  GRect b = layer_get_bounds(z);
  bool hell = menu_cell_layer_is_highlighted(z);
  menu_cell_basic_draw(ctx, z, t, u, NULL);
  if (e->fertig) {
    graphics_context_set_stroke_color(ctx, hell ? GColorWhite : GColorIslamicGreen);
    graphics_context_set_stroke_width(ctx, 4);
    int x = b.size.w - 28, y = b.size.h / 2;
    graphics_draw_line(ctx, GPoint(x, y), GPoint(x + 6, y + 7));
    graphics_draw_line(ctx, GPoint(x + 6, y + 7), GPoint(x + 18, y - 8));
  }
}
static void m_ok(MenuLayer *m, MenuIndex *ix, void *c) {
  if (!s_anz) return;
  if (ix->row < s_anz) {
    int i = s_anz - 1 - ix->row;
    s_liste[i].fertig = !s_liste[i].fertig;
    speichern(i);
  } else {
    int n = 0;
    for (int i = 0; i < s_anz; i++) if (!s_liste[i].fertig) s_liste[n++] = s_liste[i];
    s_anz = n;
    speichern(0);
    menu_layer_set_selected_index(m, MenuIndex(0, 0), MenuRowAlignTop, false);
  }
  menu_layer_reload_data(m);
}
static void m_lang(MenuLayer *m, MenuIndex *ix, void *c) {
  if (ix->row >= s_anz) return;
  loeschen(s_anz - 1 - ix->row);
  vibes_short_pulse();
  menu_layer_reload_data(m);
}
static void l_laden(Window *f) {
  Layer *w = window_get_root_layer(f);
  s_menu = menu_layer_create(layer_get_bounds(w));
  menu_layer_set_callbacks(s_menu, NULL, (MenuLayerCallbacks){
    .get_num_rows = m_zeilen, .get_header_height = m_kopfhoehe, .draw_header = m_kopf,
    .draw_row = m_zeile, .select_click = m_ok, .select_long_click = m_lang });
  menu_layer_set_highlight_colors(s_menu, GColorCobaltBlue, GColorWhite);
  menu_layer_set_click_config_onto_window(s_menu, f);
  layer_add_child(w, menu_layer_get_layer(s_menu));
}
static void l_weg(Window *f) { menu_layer_destroy(s_menu); }

// ---- Übersicht ----
enum { Z_LISTE, Z_ZURUECK, Z_EINGABE, Z_STIMME, Z_STANDARD, Z_HILFE, Z_ANZAHL };
static MenuLayer *s_uebersicht;

static int u_zeile(int row) { return row > 0 && !strcmp(s_land, s_standard) ? row + 1 : row; }  // "Zurück zu" nur bei anderem Land
static uint16_t u_zeilen(MenuLayer *m, uint16_t s, void *c) { return Z_ANZAHL - !strcmp(s_land, s_standard); }
static void u_malen(GContext *ctx, const Layer *z, MenuIndex *ix, void *c) {
  char t[40] = "", u[60] = "";
  switch (u_zeile(ix->row)) {
    case Z_LISTE: strcpy(t, "Liste"); snprintf(u, sizeof(u), "%d offen, %d fertig", s_anz - fertige(), fertige()); break;
    case Z_ZURUECK: snprintf(t, sizeof(t), "Zurück zu %s", s_standard); snprintf(u, sizeof(u), "Gerade: %s", land_finden(s_land)->name); break;
    case Z_EINGABE: strcpy(t, "Eingabe"); strcpy(u, s_tastatur ? "Tastatur" : "Zeichnen"); break;
    case Z_STIMME: strcpy(t, "Stimme"); strcpy(u, !s_ton ? "aus" : speaker_is_muted() ? "an, aber Uhr ist stumm" : "an"); break;
    case Z_STANDARD: strcpy(t, "Standardland"); snprintf(u, sizeof(u), "%s", land_finden(s_standard)->name); break;
    default: strcpy(t, "Hilfe"); strcpy(u, "Tasten und Bedienung");
  }
  menu_cell_basic_draw(ctx, z, t, u, NULL);
}
static void u_ok(MenuLayer *m, MenuIndex *ix, void *c) {
  switch (u_zeile(ix->row)) {
    case Z_LISTE: window_stack_push(s_listenfenster, true); break;
    case Z_ZURUECK: land_setzen(s_standard); status_land(); window_stack_pop(true); break;
    case Z_EINGABE: umschalten(); break;
    case Z_STIMME: s_ton = !s_ton; persist_write_bool(P_TON, s_ton); handy_melden(); if (!s_ton) stimme_ende(); break;
    case Z_STANDARD:
      zeichnung_weg();
      s_kurz[0] = 0; s_vor_n = 0;
      s_landmodus = s_standardwahl = true;
      status_land();
      window_stack_pop(true);
      break;
    default: window_stack_push(s_hilfefenster, true);
  }
  menu_layer_reload_data(m);
}
static void u_laden(Window *f) {
  Layer *w = window_get_root_layer(f);
  s_uebersicht = menu_layer_create(layer_get_bounds(w));
  menu_layer_set_callbacks(s_uebersicht, NULL, (MenuLayerCallbacks){ .get_num_rows = u_zeilen, .draw_row = u_malen, .select_click = u_ok });
  menu_layer_set_highlight_colors(s_uebersicht, GColorCobaltBlue, GColorWhite);
  menu_layer_set_click_config_onto_window(s_uebersicht, f);
  layer_add_child(w, menu_layer_get_layer(s_uebersicht));
}
static void u_da(Window *f) { menu_layer_reload_data(s_uebersicht); }
static void u_weg(Window *f) { menu_layer_destroy(s_uebersicht); }

// ---- Hilfe ----
static const char HILFE[] =
  "EINGEBEN\n"
  "Zeichnen und kurz warten. Tipp aufs weiße Schild: Tastatur oder Zeichnen.\n\n"
  "LAND\n"
  "Blaues Feld antippen, Land eingeben, OK. Es bleibt, bis du es änderst.\n"
  "Zurück zum Standard: blaues Feld antippen, dann gleich OK.\n\n"
  "TASTEN\n"
  "Oben: anderer Vorschlag, bei der Tastatur ABC/123\n"
  "Oben lang: Land\n"
  "Mitte: OK, speichern\n"
  "Unten: Übersicht\n"
  "Unten lang: Liste\n"
  "Zurück: letztes Zeichen löschen, sonst beenden\n\n"
  "LISTE\n"
  "Mitte: abhaken\n"
  "Mitte lang: Eintrag löschen\n"
  "Ganz unten: fertige löschen\n";
static ScrollLayer *s_rollen;
static TextLayer *s_hilfe;
static void h_laden(Window *f) {
  Layer *w = window_get_root_layer(f);
  GRect b = layer_get_bounds(w);
  s_rollen = scroll_layer_create(b);
  scroll_layer_set_click_config_onto_window(s_rollen, f);
  s_hilfe = text_layer_create(GRect(6, 2, b.size.w - 12, 2000));
  text_layer_set_font(s_hilfe, fonts_get_system_font(FONT_KEY_GOTHIC_24));
  text_layer_set_text(s_hilfe, HILFE);
  int hoch = text_layer_get_content_size(s_hilfe).h + 12;
  text_layer_set_size(s_hilfe, GSize(b.size.w - 12, hoch));
  scroll_layer_set_content_size(s_rollen, GSize(b.size.w, hoch));
  scroll_layer_add_child(s_rollen, text_layer_get_layer(s_hilfe));
  layer_add_child(w, scroll_layer_get_layer(s_rollen));
}
static void h_weg(Window *f) { text_layer_destroy(s_hilfe); scroll_layer_destroy(s_rollen); }

// ---- Handy (Einstellungsseite), Aufbau der Nachrichten in src/pkjs/index.js ----
static bool s_handy;          // Handy-Teil läuft und hat sich gemeldet
static int s_melde_ab = -1;   // nächster Eintrag, der gemeldet wird; -1 = nichts zu tun
static bool s_unterwegs;
static AppTimer *s_meldung;

static void melden(void *ctx) {
  s_meldung = NULL;
  DictionaryIterator *it;
  if (s_melde_ab < 0 || s_unterwegs) return;
  if (app_message_outbox_begin(&it) != APP_MSG_OK) { s_meldung = app_timer_register(300, melden, NULL); return; }
  if (s_melde_ab > s_anz) s_melde_ab = 0;
  int n = s_anz - s_melde_ab;
  if (n > JE_BLOCK) n = JE_BLOCK;
  dict_write_uint8(it, MESSAGE_KEY_Cmd, 1);
  dict_write_int32(it, MESSAGE_KEY_Anz, s_anz);
  dict_write_int32(it, MESSAGE_KEY_Ab, s_melde_ab);
  if (n) dict_write_data(it, MESSAGE_KEY_Daten, (uint8_t *)&s_liste[s_melde_ab], n * sizeof(Eintrag));
  dict_write_cstring(it, MESSAGE_KEY_Land, s_standard);
  dict_write_uint8(it, MESSAGE_KEY_Ton, s_ton);
  dict_write_uint8(it, MESSAGE_KEY_Tastatur, s_tastatur);
  if (app_message_outbox_send() != APP_MSG_OK) { s_meldung = app_timer_register(300, melden, NULL); return; }
  s_unterwegs = true;
  s_melde_ab = s_melde_ab + n < s_anz ? s_melde_ab + n : -1;
}
// Etwas hat sich geändert: kurz sammeln, dann alles von vorn melden
static void handy_melden(void) {
  if (!s_handy) return;
  s_melde_ab = 0;
  if (s_meldung) app_timer_cancel(s_meldung);
  s_meldung = app_timer_register(200, melden, NULL);
}
static void gesendet(DictionaryIterator *it, void *c) { s_unterwegs = false; if (!s_meldung) melden(NULL); }
static void nicht_gesendet(DictionaryIterator *it, AppMessageResult r, void *c) {
  s_unterwegs = false;
  s_handy = false;  // Handy weg: es holt sich den Stand beim nächsten Start selbst
  s_melde_ab = -1;
}

static void empfangen(DictionaryIterator *it, void *c) {
  Tuple *cmd = dict_find(it, MESSAGE_KEY_Cmd), *t;
  if (!cmd) return;
  s_handy = true;
  if (cmd->value->uint8 == 2) {
    if ((t = dict_find(it, MESSAGE_KEY_Ton))) { s_ton = t->value->uint8 != 0; persist_write_bool(P_TON, s_ton); if (!s_ton) stimme_ende(); }
    if ((t = dict_find(it, MESSAGE_KEY_Tastatur)) && (t->value->uint8 != 0) != s_tastatur) umschalten();
    const Land *l = NULL;
    if ((t = dict_find(it, MESSAGE_KEY_Land)) && t->type == TUPLE_CSTRING) l = land_finden(t->value->cstring);
    if (l && strcmp(l->k, s_standard)) {
      bool mit = !strcmp(s_land, s_standard) && !s_code[0];  // ein bewusst gewähltes anderes Land bleibt
      strcpy(s_standard, l->k);
      persist_write_string(P_LAND, s_standard);
      if (mit) land_setzen(s_standard);
    }
    status_land();
    status("Vom Handy übernommen");
  } else if (cmd->value->uint8 == 3 && (t = dict_find(it, MESSAGE_KEY_Daten))) {
    for (int o = 0; o + (int)sizeof(Eintrag) <= t->length; o += sizeof(Eintrag)) {
      Eintrag e;
      memcpy(&e, t->value->data + o, sizeof(e));
      e.land[sizeof(e.land) - 1] = e.code[sizeof(e.code) - 1] = 0;
      for (int i = 0; i < s_anz; i++) {
        if (strcmp(s_liste[i].land, e.land) || strcmp(s_liste[i].code, e.code)) continue;
        if (e.fertig < 2) s_liste[i].fertig = e.fertig;
        else { memmove(&s_liste[i], &s_liste[i + 1], (s_anz - i - 1) * sizeof(Eintrag)); s_anz--; }
        break;
      }
    }
    speichern(0);
  }
  if (cmd->value->uint8 == 1) handy_melden();
  if (window_is_loaded(s_listenfenster)) menu_layer_reload_data(s_menu);
  if (window_is_loaded(s_menuefenster)) menu_layer_reload_data(s_uebersicht);
}

int main(void) {
  erk_start();
  orte_start();
  laden();
  if (persist_exists(P_LAND)) persist_read_string(P_LAND, s_standard, sizeof(s_standard));
  if (!land_finden(s_standard)) strcpy(s_standard, "D");
  if (persist_exists(P_AKTUELL)) persist_read_string(P_AKTUELL, s_land, sizeof(s_land));
  if (!persist_exists(P_AKTUELL) || !land_finden(s_land)) strcpy(s_land, s_standard);
  if (persist_exists(P_TON)) s_ton = persist_read_bool(P_TON);
  s_tastatur = persist_read_bool(P_TASTATUR);
  s_fenster = window_create();
  window_set_background_color(s_fenster, GColorBlack);
  window_set_touch_bridge_disabled(s_fenster, true);
  window_set_click_config_provider(s_fenster, knoepfe);
  window_set_window_handlers(s_fenster, (WindowHandlers){ .load = f_laden, .appear = f_da, .disappear = f_fort, .unload = f_weg });
  s_listenfenster = window_create();
  window_set_window_handlers(s_listenfenster, (WindowHandlers){ .load = l_laden, .unload = l_weg });
  s_menuefenster = window_create();
  window_set_window_handlers(s_menuefenster, (WindowHandlers){ .load = u_laden, .appear = u_da, .unload = u_weg });
  s_hilfefenster = window_create();
  window_set_window_handlers(s_hilfefenster, (WindowHandlers){ .load = h_laden, .unload = h_weg });
  app_touch_navigation_enable(true);  // Wischen und Tippen in Übersicht, Liste und Hilfe (falls in der Uhr eingeschaltet)
  window_stack_push(s_fenster, true);
  app_message_register_inbox_received(empfangen);
  app_message_register_outbox_sent(gesendet);
  app_message_register_outbox_failed(nicht_gesendet);
  app_message_open(512, 512);
  app_event_loop();
  stimme_ende();
  window_destroy(s_listenfenster);
  window_destroy(s_menuefenster);
  window_destroy(s_hilfefenster);
  window_destroy(s_fenster);
}
