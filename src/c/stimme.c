#include <pebble.h>
#include "stimme.h"
#ifdef PBL_SPEAKER
#include "stimme_daten.h"

#define LAUT 90
#define BLOCK 256  // Bytes ADPCM je Häppchen = 512 Töne

static const int16_t STUFEN[89] = {7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552,1707,1878,2066,2272,2499,2749,3024,3327,3660,4026,4428,4871,5358,5894,6484,7132,7845,8630,9493,10442,11487,12635,13899,15289,16818,18500,20350,22385,24623,27086,29794,32767};
static const int8_t SCHRITT[8] = {-1, -1, -1, -1, 2, 4, 6, 8};

static AppTimer *s_timer;
static bool s_offen;
static uint32_t s_pos, s_rest;
static int32_t s_wert, s_stufe;
static int16_t s_ton[BLOCK * 2];
static uint32_t s_voll, s_weg;  // Bytes in s_ton, davon schon abgegeben

static int16_t entpacke(uint8_t c) {
  int32_t st = STUFEN[s_stufe], d = st >> 3;
  if (c & 4) d += st;
  if (c & 2) d += st >> 1;
  if (c & 1) d += st >> 2;
  s_wert += c & 8 ? -d : d;
  if (s_wert > 32767) s_wert = 32767;
  if (s_wert < -32768) s_wert = -32768;
  s_stufe += SCHRITT[c & 7];
  if (s_stufe < 0) s_stufe = 0;
  if (s_stufe > 88) s_stufe = 88;
  return s_wert;
}

static void nachschub(void *ctx) {
  s_timer = NULL;
  for (;;) {
    if (s_weg == s_voll) {
      if (!s_rest) { speaker_stream_close(); s_offen = false; return; }
      uint8_t roh[BLOCK];
      uint32_t n = s_rest < BLOCK ? s_rest : BLOCK;
      n = resource_load_byte_range(resource_get_handle(RESOURCE_ID_STIMME), s_pos, roh, n);
      if (!n) { s_rest = 0; continue; }
      s_pos += n; s_rest -= n;
      for (uint32_t i = 0; i < n; i++) { s_ton[2 * i] = entpacke(roh[i] & 15); s_ton[2 * i + 1] = entpacke(roh[i] >> 4); }
      s_voll = n * 4; s_weg = 0;
    }
    uint32_t w = speaker_stream_write((uint8_t *)s_ton + s_weg, s_voll - s_weg);
    s_weg += w;
    if (s_weg < s_voll) { s_timer = app_timer_register(15, nachschub, NULL); return; }
  }
}

void stimme_ende(void) {
  if (s_timer) { app_timer_cancel(s_timer); s_timer = NULL; }
  if (s_offen || speaker_get_status() != SpeakerStatusIdle) speaker_stop();
  s_offen = false;
}

void stimme_sag(char zeichen) {
  stimme_ende();
  if (speaker_is_muted()) return;
  for (unsigned i = 0; i < ARRAY_LENGTH(CLIPS); i++) {
    if (CLIPS[i].z != zeichen) continue;
    if (!speaker_stream_open(SpeakerPcmFormat_16kHz_16bit, LAUT)) { APP_LOG(APP_LOG_LEVEL_WARNING, "Lautsprecher nicht frei"); return; }
    s_offen = true;
    s_pos = CLIPS[i].ab; s_rest = CLIPS[i].lang;
    s_wert = s_stufe = 0; s_voll = s_weg = 0;
    nachschub(NULL);
    return;
  }
}
#else  // Pebble Round 2 hat keinen Lautsprecher
void stimme_ende(void) {}
void stimme_sag(char zeichen) {}
#endif
