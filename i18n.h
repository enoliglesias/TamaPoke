#pragma once
#include <Arduino.h>

// Idiomas soportados. La fuente 5x7 de Arduino_GFX es una tabla CP437 completa
// (256 glifos), asi que SI hay acentos, dieresis y enes: van como byte suelto en
// octal (\240 a, \244 n~, \202 e, \204 a"...), nunca en UTF-8, porque la UI centra
// con strlen(t)*6 y un caracter de dos bytes descuadraria las etiquetas.
// No estan en CP437: las mayusculas acentuadas salvo E (\220), ni a~/o~ del portugues.
enum Lang : uint8_t { LANG_ES = 0, LANG_EN, LANG_FR, LANG_DE, LANG_IT, LANG_PT,
                     LANG_JA, LANG_KO, LANG_NL, LANG_COUNT };
// idiomas que necesitan una fuente U8g2 y texto UTF-8 en vez de la tabla CP437
#define LANG_IS_CJK(l) ((l) == LANG_JA || (l) == LANG_KO)
#define LANG_DEFAULT LANG_EN  // idioma por defecto: ingles

extern Lang gLang;  // idioma activo (definido en i18n.cpp)

// IDs de cadena. El orden debe coincidir con la tabla STRINGS de i18n.cpp.
enum StrId : uint16_t {
  // estado del bicho (statusMsg)
  S_EVOLVING, S_EATING, S_LIKES, S_HUNGRY, S_NEEDS_BATH,
  S_EXHAUSTED, S_SAD, S_CHUBBY, S_IS_SHINY, S_HAPPY,
  // ceremonias de despedida
  S_FAREWELL, S_RUNAWAY, S_GOODBYE,
  // huevo
  S_EGG_HDR, S_EGG_LEGEND, S_EGG_RARE, S_EGG_TOUCH, S_EGG_MOVES, S_EGG_ALMOST,
  // formatos compartidos
  S_POKEDEX_FMT,   // "POKEDEX %u/151"
  S_NAME_FMT,      // "%s%s Nv.%u"
  // dialogo soltar
  S_RELEASE_FMT, S_YES, S_NO,
  // minijuego y saco
  S_HITS_FMT, S_STR_GAIN_FMT, S_NEW_RECORD, S_RECORD_FMT, S_HIT_FAST,
  S_SCORE_FMT, S_GREAT_JOY, S_PLUS_JOY,
  // reloj / ajustes
  S_SET_TIME, S_HOUR, S_MIN, S_DAY, S_MONTH, S_YEAR, S_CLOCK_CANCEL, S_LANG_LABEL,
  // celebracion
  S_MEDAL_BANNER, S_GREAT, S_STREAK_DAYS_FMT,
  // ficha: perfil
  S_STREAK_FMT, S_VIN, S_BERRY_UNK, S_BERRY_RED, S_BERRY_BLUE, S_BERRY_GREEN,
  S_INFO_FMT, S_RENAME_HINT,
  // ficha: combate
  S_BATTLE, S_STAT_ATK, S_STAT_DEF, S_STAT_SPE, S_STAT_WGT, S_TRAIN_STR,
  // ficha: medallas
  S_MEDALS_FMT,
  // teclado y galeria
  S_NAME,
  // barras
  S_BAR_FOOD, S_BAR_JOY, S_BAR_ENE, S_BAR_HYG,
  // marcador en vivo del minijuego
  S_REC_FMT,
  // ficha: pagina de progreso
  S_PROGRESS, S_LVL_FMT, S_NEXT_LVL_FMT, S_EVO_LABEL, S_FINAL_FORM,
  S_EVO_READY, S_EVO_BLOCKED, S_EVO_IN_FMT, S_MISTAKES_FMT,
  // interruptor de sonido (ajustes)
  S_SND_ON, S_SND_OFF,
  S_EVO_TAP,        // texto del boton de evolucion
  S_FAREWELL_BTN,   // texto del boton de despedida (lleva el nombre: "%s ...")
  S_RUNAWAY_BTN,    // texto del boton de escapada por abandono (final triste)
  // dialogos de decision (evolucionar/mantener, despedirse/quedaros)
  S_EVO_Q, S_EVO_KEEP, S_FAR_Q, S_FAR_GO, S_FAR_STAY,
  S_CHOOSE_STARTER,  // titulo de la eleccion del inicial (primera vez)
  S_NO_SPRITES, S_LOAD_SPRITES,  // aviso cuando falta el sprite en la SD
  S_HOLD_EXIT,  // 1.75C strength training: deliberate one-second exit
  S_SLEEPY, S_GOOD_MORNING,  // the pet's evening and morning (P4 Knob)
  S_WEEKDAYS,  // seven short names from Sunday, separated by spaces
  S_MONTHS,    // twelve, the same way
  S_DATE_FMT,  // how dateLabel() orders them: w weekday, d day, m month; anything else as it is
  // copies of the save on the SD card (HAS_SAVE_BACKUP)
  S_BACKUP, S_BACKUP_LINK, S_BACKUP_NOW, S_RESTORE, S_SURE, S_NO_BACKUP, S_BACKUP_DONE,
  S_BACKUP_FAIL, S_RESTORE_FMT,
  // the pet's nature: names, what each is like, what each asks for
  S_NAT_CALM, S_NAT_SLEEPY, S_NAT_GLUTTON, S_NAT_PLAYFUL, S_NAT_VAIN, S_NATD_CALM,
  S_NATD_SLEEPY, S_NATD_GLUTTON, S_NATD_PLAYFUL, S_NATD_VAIN, S_WANT_FOOD, S_WANT_PLAY,
  S_WANT_BATH,
  // what it says about the weather (daylife::WeatherTalk order)
  S_WT_LOVES_RAIN, S_WT_HATES_RAIN, S_WT_COLD, S_WT_LOVES_SNOW, S_WT_SCARED,
  S_WT_LOVES_STORM, S_WT_SUN,
  // the diary page (DiaryKind order after the title)
  S_DIARY, S_D_HATCH, S_D_EVOLVE, S_D_MEDAL, S_D_GAME, S_D_SACK, S_D_SHIELD, S_D_STREAK,
  S_D_BERRY, S_D_WIN, S_D_RAIN, S_D_SNOW, S_D_STORM,
  // wild encounters (HAS_ENCOUNTERS)
  S_WILD_FMT, S_ATTACK, S_GUARD, S_RUN, S_BT_SUPER, S_BT_WEAK, S_BT_GUARDS_FMT, S_BT_WON,
  S_BT_LOST, S_BT_FLED, S_BT_TIRED, S_WINS_FMT, S_SEEN_FMT,
  // the shield game (HAS_SHIELD_GAME)
  S_BLOCKS_FMT, S_DEF_GAIN_FMT, S_TURN_SHIELD, S_TRAIN,
  // sparring from the card (HAS_ENCOUNTERS)
  S_FIGHT, S_BT_CRIT, S_BT_STREAK_FMT, S_SPAR_FMT,
  // the game menu and its minigames (HAS_GAME_MENU)
  S_GM_RACE, S_GM_BERRY, S_RACE_SPIN, S_RACE_JUMP, S_RACE_GO, S_RACE_TIRED,
  S_RACE_LOST_FMT, S_TIME_FMT, S_BEST_TIME_FMT, S_MOLE_HINT_FMT, S_CATCH_HINT, S_SPE_GAIN_FMT,
  // battle narration (HAS_ENCOUNTERS)
  S_BT_ATTACKS_FMT,
  // bringing a Pokemon back from the Pokedex: the button, the question, who leaves
  S_ADOPT, S_ADOPT_FMT, S_ADOPT_NOTE_FMT,
  // evolution stones and the bag; expeditions; the balloon game; the microphone; birthdays
  S_GM_BALLOON, S_GM_TRIP, S_STONE_FIRE, S_STONE_WATER, S_STONE_THUNDER, S_STONE_LEAF, S_STONE_MOON,
  S_BAG, S_STONE_FITS_FMT, S_STONE_HINT_FMT, S_STONE_NONE_FMT, S_STONE_WAIT_FMT, S_USE_STONE, S_STONE_ASK_FMT, S_WHICH_STONE,
  S_NEW_STONE_FMT, S_BIOME_0, S_BIOME_1, S_BIOME_2, S_BIOME_3, S_BIOME_4, S_BIOME_5,
  S_TRIP_BACK_FMT, S_TRIP_GO, S_TRIP_NOT_NOW, S_AWAY, S_TRIP_HOME_FMT, S_TRIP_NO_STONE, S_TRIP_STONE_FMT, S_TRIP_STONE_SURE,
  S_TRIP_SEEN_FMT, S_TAP_ON, S_HEARD_YOU, S_DANCING, S_DANCE_FMT, S_BLOW_CANDLES, S_BIRTHDAY_FMT,
  S_HAPPY_BDAY, S_BDAY_GIFT, S_BLOW, S_BALLOON_HINT, S_D_TRIP, S_D_BDAY,
  S_RECALL, S_RECALL_ASK_FMT, S_RECALL_NOTE1, S_RECALL_NOTE2,
  S_BIRTHDAY_ONE, S_D_BDAY_ONE,
  // the river rescue (HAS_GAME_MENU)
  S_GM_RESCUE, S_RESCUE_HINT, S_EASE_OFF, S_RESCUE_WON_FMT, S_RESCUE_LOST_FMT, S_ROPE_SNAPPED, S_RESCUE_GIFT,
  // the league (HAS_ENCOUNTERS): its leaders' types and the trainer ranks in order; the hall of fame; heirs
  S_LEAGUE, S_LG_TYPE_0, S_LG_TYPE_1, S_LG_TYPE_2, S_LG_TYPE_3, S_LG_TYPE_4, S_LG_TYPE_5, S_LG_TYPE_6,
  S_LG_TYPE_7, S_RANK_0, S_RANK_1, S_RANK_2, S_RANK_3, S_RANK_4, S_RANK_5, S_RANK_FMT, S_LEADER_FMT,
  S_LEADER_FROM_FMT, S_CHALLENGE, S_LEADER_SENDS_FMT, S_BADGE_WON_FMT, S_ALL_BADGES, S_D_BADGE,
  S_FAME, S_END_FAREWELL, S_END_RUNAWAY, S_END_RELEASE, S_FAME_LINE_FMT, S_GEN_FMT, S_D_HEIR,
  // the settings page
  S_SETTINGS,
  STR_COUNT
};

const char *T(StrId id);       // texto en el idioma activo
const char *medalName(int i);  // banner de medalla (MED_COUNT)
const char *medalLabel(int i); // etiqueta corta de medalla
const char *medalDesc(int i);  // descripcion larga de medalla
// Word `n` (from 0) of a space-separated list string such as S_WEEKDAYS, copied
// into `out`; false (and "") if the list is shorter or the word does not fit.
bool listItem(StrId id, int n, char *out, size_t cap);
// A short date in the active language, e.g. "MAR 8 DIC" or "TUE DEC 8".
// `wday` 0..6 from Sunday, or -1 to leave it out ("8 DIC", "DEC 8"); `mon`
// 1..12. Cut short if `cap` is too small.
void dateLabel(char *out, size_t cap, int wday, int mon, int day);

void loadLang();             // lee el idioma de NVS (llamar en setup)
void setLang(Lang l);        // cambia y persiste el idioma
