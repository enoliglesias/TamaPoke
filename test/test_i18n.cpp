// Consistencia de las traducciones (i18n.cpp).
#include "framework.h"
#include "shim/Arduino.h"
#include "shim/Preferences.h"
#include "../i18n.h"
#include "../pet.h"  // MED_COUNT
#include <ctype.h>
#include <string.h>
#include <vector>

static const char *LANG_NAME[LANG_COUNT] = { "ES", "EN", "FR", "DE", "IT", "PT", "JA", "KO", "NL" };

// extrae la firma de los especificadores de printf de una cadena: "%lud" -> "lu"
static std::vector<std::string> specs(const char *s) {
  std::vector<std::string> out;
  const char *p = s;
  while (*p) {
    if (*p != '%') { p++; continue; }
    p++;
    if (*p == '%') { p++; continue; }   // %% es un literal
    std::string sig;
    while (*p && strchr("-+ #0", *p)) p++;             // banderas
    while (*p && isdigit((unsigned char)*p)) p++;      // ancho
    if (*p == '.') { p++; while (*p && isdigit((unsigned char)*p)) p++; }
    while (*p && strchr("lhzjt", *p)) { sig += *p; p++; }  // modificador
    if (!*p) { out.push_back(sig + "<incompleto>"); break; }
    sig += *p++;
    out.push_back(sig);
  }
  return out;
}

static std::string joinSpecs(const std::vector<std::string> &v) {
  std::string s;
  for (size_t i = 0; i < v.size(); i++) { if (i) s += ","; s += "%" + v[i]; }
  return s.empty() ? "(sin formato)" : s;
}

// firma esperada de cada cadena con formato, sacada de las llamadas del sketch
struct ExpectedFmt { StrId id; const char *sig; };
static const ExpectedFmt EXPECTED[] = {
  { S_POKEDEX_FMT,     "%u" },
  { S_NAME_FMT,        "%s,%s,%u" },
  { S_RELEASE_FMT,     "%s" },
  { S_HITS_FMT,        "%u" },
  { S_STR_GAIN_FMT,    "%u" },
  { S_RECORD_FMT,      "%u" },
  { S_SCORE_FMT,       "%u" },
  { S_STREAK_DAYS_FMT, "%u" },
  { S_STREAK_FMT,      "%u,%u" },
  { S_INFO_FMT,        "%s,%lu" },
  { S_MEDALS_FMT,      "%d,%d" },
  { S_REC_FMT,         "%u" },
  { S_LVL_FMT,         "%u" },
  { S_NEXT_LVL_FMT,    "%u,%u" },
  { S_EVO_IN_FMT,      "%s" },
  { S_MISTAKES_FMT,    "%u" },
  { S_FAREWELL_BTN,    "%s" },
  { S_RUNAWAY_BTN,     "%s" },
  { S_RESTORE_FMT,     "%s,%u" },
  { S_D_HATCH,         "%s" },
  { S_D_EVOLVE,        "%s" },
  { S_D_MEDAL,         "%s" },
  { S_D_GAME,          "%u" },
  { S_D_SACK,          "%u" },
  { S_D_SHIELD,        "%u" },
  { S_D_STREAK,        "%u" },
  { S_D_BERRY,         "%s" },
  { S_D_WIN,           "%s" },
  { S_WILD_FMT,        "%s" },
  { S_BT_GUARDS_FMT,   "%s" },
  { S_WINS_FMT,        "%u" },
  { S_SEEN_FMT,        "%u" },
  { S_BLOCKS_FMT,      "%u" },
  { S_DEF_GAIN_FMT,    "%u" },
  { S_BT_STREAK_FMT,   "%u" },
  { S_SPAR_FMT,        "%s" },
  { S_RACE_LOST_FMT,   "%s" },
  { S_TIME_FMT,        "%u,%u" },
  { S_BEST_TIME_FMT,   "%u,%u" },
  { S_MOLE_HINT_FMT,   "%s" },
  { S_SPE_GAIN_FMT,    "%u" },
  { S_BT_ATTACKS_FMT,  "%s" },
  { S_ADOPT_FMT,       "%s" },
  { S_ADOPT_NOTE_FMT,  "%s" },
  { S_STONE_FITS_FMT,  "%s" },
  { S_STONE_HINT_FMT,  "%u" },
  { S_STONE_NONE_FMT,  "%s" },
  { S_STONE_WAIT_FMT,  "%s" },
  { S_STONE_ASK_FMT,   "%s" },
  { S_NEW_STONE_FMT,   "%s" },
  { S_TRIP_BACK_FMT,   "%u,%u" },
  { S_TRIP_HOME_FMT,   "%s" },
  { S_TRIP_STONE_FMT,  "%u" },
  { S_TRIP_SEEN_FMT,   "%s" },
  { S_DANCE_FMT,       "%u,%u" },
  { S_BIRTHDAY_FMT,    "%u" },
  { S_D_TRIP,          "%s" },
  { S_D_BDAY,          "%u" },
  { S_RECALL_ASK_FMT,  "%s" },
  { S_RESCUE_WON_FMT,  "%s" },
  { S_RESCUE_LOST_FMT, "%s" },
  { S_RANK_FMT,        "%s" },
  { S_LEADER_FMT,      "%s" },
  { S_LEADER_FROM_FMT, "%u" },
  { S_LEADER_SENDS_FMT, "%s,%s" },
  { S_BADGE_WON_FMT,   "%s" },
  { S_D_BADGE,         "%s" },
  { S_FAME_LINE_FMT,   "%u,%s" },
  { S_GEN_FMT,         "%u" },
  { S_D_HEIR,          "%s" },
};
static const int NUM_EXPECTED = (int)(sizeof(EXPECTED) / sizeof(EXPECTED[0]));

static const char *expectedSig(int id) {
  for (int i = 0; i < NUM_EXPECTED; i++)
    if ((int)EXPECTED[i].id == id) return EXPECTED[i].sig;
  return "(sin formato)";
}

TEST(i18n, ningun_idioma_tiene_huecos) {
  for (int lang = 0; lang < LANG_COUNT; lang++) {
    gLang = (Lang)lang;
    for (int id = 0; id < STR_COUNT; id++) {
      const char *s = T((StrId)id);
      char where[64];
      snprintf(where, sizeof(where), "[%s][id %d]", LANG_NAME[lang], id);
      CHECK_MSG(s != NULL, where);
      if (s) CHECK_MSG(s[0] != 0, std::string("cadena vacia ") + where);
    }
  }
  gLang = LANG_DEFAULT;
}

// La fuente del firmware (glcdfont.h de Arduino_GFX) es una tabla CP437 de 256
// glifos, asi que SI admite acentos, pero cada uno tiene que ocupar UN byte: la
// UI centra con strlen(t)*6, y un caracter UTF-8 de dos bytes descuadraria la
// etiqueta. Este test no prohibe los bytes altos, prohibe el UTF-8.
TEST(i18n, los_acentos_van_en_un_solo_byte_no_en_utf8) {
  // secuencias de arranque de UTF-8 multibyte: 0xC2-0xDF, 0xE0-0xEF, 0xF0-0xF4
  auto arranqueUtf8 = [](unsigned char c) {
    return (c >= 0xC2 && c <= 0xDF) || (c >= 0xE0 && c <= 0xEF) || (c >= 0xF0 && c <= 0xF4);
  };
  for (int lang = 0; lang < LANG_COUNT; lang++) {
    if (LANG_IS_CJK(lang)) continue;  // los CJK van en UTF-8 a proposito, con fuente U8g2
    gLang = (Lang)lang;
    for (int id = 0; id < STR_COUNT; id++) {
      const char *s = T((StrId)id);
      if (!s) continue;
      for (const char *c = s; *c; c++) {
        unsigned char u = (unsigned char)*c;
        if (u < 128) continue;                 // ASCII: siempre vale
        if (!arranqueUtf8(u)) continue;        // byte alto suelto: es CP437, vale
        // un arranque UTF-8 solo es sospechoso si le sigue un byte de
        // continuacion (0x80-0xBF): entonces son dos glifos donde deberia ir uno
        unsigned char sig = (unsigned char)*(c + 1);
        char msg[200];
        snprintf(msg, sizeof(msg),
                 "parece UTF-8 (0x%02X 0x%02X) en [%s][id %d]: los acentos van en octal, "
                 "un byte por caracter, o se descuadra el centrado", u, sig, LANG_NAME[lang], id);
        CHECK_MSG(!(sig >= 0x80 && sig <= 0xBF), msg);
      }
    }
  }
  gLang = LANG_DEFAULT;
}

// un %u de mas o de menos en una traduccion es una lectura de basura de la pila
TEST(i18n, los_formatos_coinciden_en_todos_los_idiomas) {
  for (int id = 0; id < STR_COUNT; id++) {
    gLang = LANG_EN;
    std::vector<std::string> ref = specs(T((StrId)id));
    for (int lang = 0; lang < LANG_COUNT; lang++) {
      gLang = (Lang)lang;
      std::vector<std::string> got = specs(T((StrId)id));
      char msg[256];
      snprintf(msg, sizeof(msg), "[%s][id %d] \"%s\": %s en vez de %s (EN)", LANG_NAME[lang], id,
               T((StrId)id), joinSpecs(got).c_str(), joinSpecs(ref).c_str());
      CHECK_MSG(got == ref, msg);
    }
  }
  gLang = LANG_DEFAULT;
}

// ...y ademas tienen que cuadrar con lo que pasa el sketch en cada llamada
TEST(i18n, los_formatos_cuadran_con_las_llamadas_del_sketch) {
  for (int lang = 0; lang < LANG_COUNT; lang++) {
    gLang = (Lang)lang;
    for (int id = 0; id < STR_COUNT; id++) {
      std::string got = joinSpecs(specs(T((StrId)id)));
      const char *want = expectedSig(id);
      char msg[256];
      snprintf(msg, sizeof(msg), "[%s][id %d] \"%s\": %s, se esperaba %s", LANG_NAME[lang], id,
               T((StrId)id), got.c_str(), want);
      CHECK_MSG(got == want, msg);
    }
  }
  gLang = LANG_DEFAULT;
}

TEST(i18n, las_medallas_estan_en_todos_los_idiomas) {
  for (int lang = 0; lang < LANG_COUNT; lang++) {
    gLang = (Lang)lang;
    // los topes de longitud van en BYTES, que solo equivalen a caracteres con la
    // fuente CP437. En CJK cada kana ocupa 3 bytes y el limite real es de anchura
    // en pantalla, que aqui no se puede medir: eso se comprueba en la placa.
    const bool cjk = LANG_IS_CJK(lang);
    for (int m = 0; m < MED_COUNT; m++) {
      const char *n = medalName(m), *l = medalLabel(m), *d = medalDesc(m);
      char where[64];
      snprintf(where, sizeof(where), "[%s][medalla %d]", LANG_NAME[lang], m);
      CHECK_MSG(n && n[0], std::string("medalName vacio ") + where);
      CHECK_MSG(l && l[0], std::string("medalLabel vacio ") + where);
      CHECK_MSG(d && d[0], std::string("medalDesc vacio ") + where);
      // la etiqueta corta va en una casilla de la cuadricula de medallas
      if (!cjk && l) CHECK_MSG(strlen(l) <= 6, std::string("etiqueta demasiado larga ") + where + ": " + l);
      if (!cjk && n) CHECK_MSG(strlen(n) <= 12, std::string("nombre demasiado largo ") + where + ": " + n);
      if (!cjk && d) CHECK_MSG(strlen(d) <= 16, std::string("descripcion demasiado larga ") + where + ": " + d);
    }
  }
  gLang = LANG_DEFAULT;
}

TEST(i18n, las_medallas_no_llevan_acentos) {
  for (int lang = 0; lang < LANG_COUNT; lang++) {
    if (LANG_IS_CJK(lang)) continue;  // los CJK van en UTF-8 con fuente U8g2
    gLang = (Lang)lang;
    for (int m = 0; m < MED_COUNT; m++) {
      const char *tab[3] = { medalName(m), medalLabel(m), medalDesc(m) };
      for (int t = 0; t < 3; t++)
        for (const char *c = tab[t]; c && *c; c++)
          CHECK_MSG((unsigned char)*c < 128, std::string("no ASCII: ") + tab[t]);
    }
  }
  gLang = LANG_DEFAULT;
}

TEST(i18n, el_idioma_se_guarda_y_se_recupera) {
  mockNvsReset();
  setLang(LANG_DE);
  CHECK_EQ((int)gLang, (int)LANG_DE);
  gLang = LANG_ES;
  loadLang();
  CHECK_EQ((int)gLang, (int)LANG_DE);
  gLang = LANG_DEFAULT;
}

TEST(i18n, sin_ajuste_guardado_arranca_en_el_idioma_por_defecto) {
  mockNvsReset();
  gLang = LANG_IT;
  loadLang();
  CHECK_EQ((int)gLang, (int)LANG_DEFAULT);
  gLang = LANG_DEFAULT;
}

TEST(i18n, un_idioma_invalido_en_la_nvs_no_rompe_nada) {
  mockNvsReset();
  Preferences p;
  p.begin("tamapoke", false);
  p.putUChar("lang", 200);  // valor corrupto
  p.end();
  gLang = LANG_ES;
  loadLang();
  CHECK_EQ((int)gLang, (int)LANG_DEFAULT);
  gLang = LANG_DEFAULT;
}

TEST(i18n, weekdays_and_months_are_complete_in_every_language) {
  for (int lang = 0; lang < LANG_COUNT; lang++) {
    gLang = (Lang)lang;
    char w[16], where[64];
    snprintf(where, sizeof(where), "[%s]", LANG_NAME[lang]);
    for (int i = 0; i < 7; i++) CHECK_MSG(listItem(S_WEEKDAYS, i, w, sizeof(w)), where);
    CHECK_MSG(!listItem(S_WEEKDAYS, 7, w, sizeof(w)), where);
    for (int i = 0; i < 12; i++) CHECK_MSG(listItem(S_MONTHS, i, w, sizeof(w)), where);
    CHECK_MSG(!listItem(S_MONTHS, 12, w, sizeof(w)), where);
    char d[48];
    dateLabel(d, sizeof(d), 2, 12, 8);
    CHECK_MSG(strlen(d) > 4 && !strchr(T(S_DATE_FMT), '%'), where);
  }
  gLang = LANG_DEFAULT;
}

TEST(i18n, dateLabel_follows_each_languages_order) {
  char d[48];
  gLang = LANG_ES;
  dateLabel(d, sizeof(d), 2, 12, 8);
  CHECK_EQ(std::string(d), std::string("MAR 8 DIC"));
  gLang = LANG_EN;
  dateLabel(d, sizeof(d), 2, 12, 8);
  CHECK_EQ(std::string(d), std::string("TUE DEC 8"));
  gLang = LANG_DE;
  dateLabel(d, sizeof(d), 0, 1, 31);
  CHECK_EQ(std::string(d), std::string("SO 31. JAN"));
  gLang = LANG_JA;
  dateLabel(d, sizeof(d), 2, 12, 8);
  CHECK_EQ(std::string(d), std::string("12\xE3\x81\x8C\xE3\x81\xA4" "8\xE3\x81\xAB\xE3\x81\xA1 (\xE3\x81\x8B)"));
  // without the weekday
  gLang = LANG_ES;
  dateLabel(d, sizeof(d), -1, 12, 8);
  CHECK_EQ(std::string(d), std::string("8 DIC"));
  gLang = LANG_EN;
  dateLabel(d, sizeof(d), -1, 12, 8);
  CHECK_EQ(std::string(d), std::string("DEC 8"));
  gLang = LANG_JA;
  dateLabel(d, sizeof(d), -1, 12, 8);
  CHECK_EQ(std::string(d), std::string("12\xE3\x81\x8C\xE3\x81\xA4" "8\xE3\x81\xAB\xE3\x81\xA1"));
  // a short buffer cuts it, never overflows
  gLang = LANG_EN;
  dateLabel(d, 5, 2, 12, 8);
  CHECK_EQ(std::string(d), std::string("TUE "));
  gLang = LANG_DEFAULT;
}

TEST(i18n, setLang_rechaza_valores_fuera_de_rango) {
  mockNvsReset();
  setLang(LANG_FR);
  setLang((Lang)LANG_COUNT);
  CHECK_EQ((int)gLang, (int)LANG_FR);
  setLang((Lang)250);
  CHECK_EQ((int)gLang, (int)LANG_FR);
  gLang = LANG_DEFAULT;
}
