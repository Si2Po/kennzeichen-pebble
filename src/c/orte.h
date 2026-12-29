#pragma once
// Deutsche Kürzel mit Kreis und Bundesland (resources/orte.bin, erzeugt von werkzeug/orte.py)
#include <stdbool.h>
#define ORT_MAX 160
void orte_start(void);
// Text "Kreis\0", *land zeigt auf das Bundesland dahinter. false = Kürzel unbekannt
bool orte_suche(const char *code, char text[ORT_MAX], const char **land);
// Zeichen, mit denen es nach diesem Anfang weitergehen kann
void orte_weiter(const char *anfang, char aus[32]);
const char *orte_kurz(const char *land);  // "Bayern" -> "BY"
