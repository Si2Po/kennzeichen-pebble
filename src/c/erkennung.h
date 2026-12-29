#pragma once
// Erkennt einen gezeichneten Buchstaben oder eine Ziffer. Ohne pebble.h, damit es auch am Rechner testbar ist.
#include <stdbool.h>
#include <stdint.h>

#define ERK_MAX_PUNKTE 400
#define ERK_VORSCHLAEGE 5

typedef struct { int16_t x, y; uint8_t strich; } ErkPunkt;

void erk_start(void);  // Vorlagen vorbereiten, einmal beim Start
// erlaubt: Zeichen, die in Frage kommen ("ABC1"). Ergebnis: beste Vorschläge zuerst.
// Umlaute kommen als 'a', 'o', 'u' zurück (Punkte über A, O, U).
// bevorzugt: Zeichen, die wahrscheinlicher sind (NULL = alle gleich). Andere gewinnen nur, wenn sie klar besser passen.
int erk_erkenne(const ErkPunkt *p, int n, const char *erlaubt, const char *bevorzugt, char *aus);
