#pragma once
#include <Arduino.h>
#include <Preferences.h>
#include "clockzone.h"

// 1 tick = 1 minuto de juego. Baja este valor para probar mas rapido
// (p. ej. 5000UL = las estadisticas caen 12x mas rapido).
#define PET_TICK_MS 60000UL
// Minutos de juego por nivel. Baja a 1 para ver subir de nivel al momento.
#define MINUTES_PER_LEVEL 60
// Each stage lasts at least STAGE_MIN_MINUTES of play before it can evolve,
// even once its level is reached, so the small forms stay a while; each
// slip-up made in the stage adds MISTAKE_DELAY_MIN, up to MISTAKE_DELAY_MAX.
#define STAGE_MIN_MINUTES (3UL * 24 * 60)
#define MISTAKE_DELAY_MIN (12UL * 60)
#define MISTAKE_DELAY_MAX (3UL * 24 * 60)
// The last day before it can evolve it shows it: sparkles now and then.
#define EVOLVE_SOON_MIN (24UL * 60)
#define EAT_ANIM_MS 2500UL
#define HEART_MS 1500UL
#define EVOLVE_ANIM_MS 5200UL              // animacion de evolucion (mas larga = mas epica)
#define CEREMONY_MS 10000UL                // duracion de la despedida en pantalla
#define FAREWELL_AGE_MIN (3UL * 24 * 60)   // se despide tras 3 dias de juego en su forma final
#define RUNAWAY_TICKS 60                   // se escapa tras 1 h con TODO a cero

// milisegundos que faltan hasta `deadline` (0 si ya paso, o si deadline==0:
// "temporizador inactivo"). Todos los temporizadores del juego (dialogos,
// animaciones) se guardan como un instante absoluto "deadline = millis() +
// duracion" y se comparaban con millis() < deadline / millis() > deadline;
// eso se rompe cuando millis() da la vuelta a los ~49,7 dias de uptime. La
// resta sin signo, reinterpretada como con signo, es segura frente a esa
// vuelta mientras el intervalo real sea muy inferior a ~24,8 dias (aqui el
// temporizador mas largo son ~12 s), sin cambiar como se guarda el deadline.
static inline uint32_t timeLeft(uint32_t deadline) {
  if (!deadline) return 0;
  int32_t left = (int32_t)(deadline - millis());
  return left > 0 ? (uint32_t)left : 0;
}

// ceremonias de fin de ciclo
enum : uint8_t { CER_NONE = 0, CER_FAREWELL, CER_RUNAWAY, CER_RELEASE };

enum PetMood : uint8_t { MOOD_HAPPY, MOOD_SAD, MOOD_EATING, MOOD_SLEEPING };

// medallas del individuo (bitmask)
enum : uint16_t {
  MED_LV10 = 1 << 0, MED_LV25 = 1 << 1, MED_LV50 = 1 << 2,
  MED_BERRY = 1 << 3, MED_STREAK7 = 1 << 4, MED_BOND = 1 << 5,
  MED_FINAL = 1 << 6, MED_FIT = 1 << 7,
};
#define MED_COUNT 8

// The nature a pet hatches with: it shapes its day a little (see natureOf...).
enum Nature : uint8_t { NAT_CALM, NAT_SLEEPY, NAT_GLUTTON, NAT_PLAYFUL, NAT_VAIN, NAT_COUNT };

// What a diary line records; `arg` says which (species, medal, score...).
enum DiaryKind : uint8_t {
  DK_NONE, DK_HATCH, DK_EVOLVE, DK_MEDAL, DK_GAME_HI, DK_SACK_HI, DK_SHIELD_HI,
  DK_STREAK, DK_BERRY, DK_WIN, DK_WEATHER, DK_TRIP, DK_BIRTHDAY, DK_HEIR, DK_BADGE, DK_COUNT
};
struct DiaryEntry {
  uint32_t when;  // UTC epoch, 0 with no clock
  uint8_t kind;   // DiaryKind
  uint8_t pad;
  uint16_t arg;
};
#define DIARY_LEN 12

// What a pet that said goodbye leaves to the next egg: a quarter of its
// training, its best gene (geneStat 0 ATK, 1 DEF, 2 SPE), a chance of its
// nature, and its line (its generation, the next one's less one).
struct Heir {
  uint8_t trAtk, trDef, trSpe;
  uint8_t geneStat, geneVal;
  uint8_t nature;
  int16_t dex;      // the parent, for the diary
  uint16_t gen;
  uint8_t set;      // 0: nothing to pass on
  uint8_t pad;
};

// A pet gone, in the hall of fame: how far it got and how it ended.
struct FameEntry {
  uint32_t when;    // UTC epoch of its end, 0 with no clock
  int16_t dex;
  uint16_t level, days, gen;
  uint8_t end;      // CER_FAREWELL, CER_RUNAWAY or CER_RELEASE
  uint8_t shiny;
  uint8_t medals;   // how many it earned
  uint8_t pad;
  char nick[12];
};
#define FAME_LEN 8

// How the weather sits with the pet, set by the scene every minute.
// The P4 Knob's minigames (minigames.h), for Pet::miniResult.
enum MiniGame : uint8_t { MG_RACE, MG_MOLE, MG_CATCH, MG_BALLOON, MG_RESCUE, MG_COUNT };
// The stat a battle won trains most (in the order of battle::Style).
enum TrainFocus : uint8_t { TF_ATK, TF_DEF, TF_SPE, TF_NONE };
enum WeatherFeel : int8_t { WF_DISLIKES = -1, WF_NONE = 0, WF_LIKES = 1 };

// Evolution stones: the player's, kept from one pet to the next, up to
// STONE_MAX of each. A stone evolves a species that takes it from
// STONE_MIN_LEVEL on, well cared for and once half its stage has passed
// (STONE_STAGE_MINUTES), instead of waiting for the whole stage; Eevee's picks
// its branch.
enum Stone : uint8_t { ST_FIRE, ST_WATER, ST_THUNDER, ST_LEAF, ST_MOON, ST_COUNT };
#define STONE_MIN_LEVEL 16
#define STONE_STAGE_MINUTES (STAGE_MIN_MINUTES / 2)
#define STONE_MAX 9
// What `dex` becomes with stone `st`, or 0 if it does not take that stone.
int16_t stoneEvolution(int16_t dex, uint8_t st);

// Expeditions: the pet goes off to a biome for the hours the player sets, from
// TRIP_MIN_HOURS to TRIP_MAX_HOURS (TRIP_DEFAULT_HOURS to begin with). Its needs
// wait while it is away (it still ages), and it comes back with what it found
// once the real clock reaches its return. What it brings grows in steps: from
// 3 hours and from 8.
#define TRIP_MIN_HOURS 1
#define TRIP_MAX_HOURS 24
#define TRIP_DEFAULT_HOURS 3
// The chance, in percent, that a whole trip of `hours` brings a stone.
inline uint8_t tripStonePct(uint8_t hours) { return hours >= 8 ? 100 : hours >= 3 ? 70 : 30; }
struct TripLoot {
  uint8_t place = 0, hours = 0;
  int8_t stone = -1;              // a Stone, or -1
  uint8_t trained = 0;            // speed training points it came back with
  int16_t seen[3] = { 0, 0, 0 };  // species met on the way (0: none)
};

// Music heard for a while makes it dance: this many times a day count for joy.
#define DANCE_PER_DAY 5

class Pet {
public:
  // Estadisticas 0..100
  uint8_t fullness = 80;  // comida
  uint8_t joy = 80;       // felicidad
  uint8_t energy = 80;    // energia
  uint8_t hygiene = 100;  // limpieza
  uint8_t poops = 0;      // cacas en pantalla (max 3)
  uint8_t weight = 0;     // 0-100: las chuches engordan, el minijuego quema
  // genes (90-110%, se tiran al eclosionar) y entrenamiento (0-100)
  uint8_t geneAtk = 100, geneDef = 100, geneSpe = 100;
  uint8_t trAtk = 0, trDef = 0, trSpe = 0;
  bool berryKnown = false;  // ya descubrio su baya favorita
  bool shiny = false;       // variante de color rara (se sortea en el huevo)
  uint32_t ageMinutes = 0;
  int16_t speciesId = -1;      // numero de Pokedex (1-151), -1 = huevo
  int16_t prevSpeciesId = -1;  // para la animacion de evolucion
  uint8_t careMistakes = 0;   // descuidos: los de la etapa retrasan la evolucion
  uint32_t stageStartMin = 0; // ageMinutes when the current form began (hatch or evolution)
  uint8_t stageMistakes = 0;  // careMistakes when it began: the stage's own are the rest
  bool sleeping = false;
  uint32_t lastSeenEpoch = 0;   // ultima hora RTC vista (para progresion offline)
  uint8_t ceremony = CER_NONE;  // despedida/escapada/liberacion en curso
  uint8_t lastEnd = CER_NONE;   // como acabo la anterior (afecta al huevo)
  uint8_t dexReg[19] = { 0 };       // pokedex de criados (bitmap 151 bits)
  uint8_t dexShinyReg[19] = { 0 };  // criados en version shiny
  // racha de cuidado diario (del jugador: persiste entre crianzas)
  uint16_t streak = 0, bestStreak = 0;
  uint32_t lastCareDay = 0;
  // vinculo (del bicho: sube lento con cuidado, se resetea al nacer otro)
  uint8_t bond = 0;
  char nick[12] = "";    // apodo (vacio = nombre de especie)
  // medallas: del individuo + contador acumulado entre todas las crianzas
  uint16_t medals = 0, totalMedals = 0;
  uint16_t newMedal = 0;   // recien conseguida(s), para celebrar
  uint16_t lastMilestone = 0;  // hito de racha ya celebrado
  uint16_t gameHi = 0;     // record del minijuego (del jugador)
  uint16_t strHi = 0;      // record de golpes al saco
  uint16_t shieldHi = 0;   // best run of blocks with the shield (the player's)
  // records of the P4 Knob's minigames (the player's): the race's best winning
  // time in tenths of a second (0: never won), and the best scores
  uint16_t raceBest = 0, moleHi = 0, catchHi = 0, balloonHi = 0;
  uint16_t rescueBest = 0;  // the quickest rescue, in tenths of a second
  uint8_t stones[ST_COUNT] = {};  // the player's bag of evolution stones
  uint8_t stoneGames = 0;         // bit per MiniGame that has given a stone today...
  uint32_t stoneDay = 0;          // ...this day (clockLocalDay)
  // the expedition: where, for how long, and the epoch it comes home (0: home)
  uint8_t tripPlace = 0, tripHours = 0;
  uint32_t tripBack = 0;
  bool tripReport = false;  // back from one and its loot not yet seen
  TripLoot tripLoot;        // what the last one brought
  uint16_t birthdays = 0;   // days of life celebrated (this pet's)
  uint8_t dances = 0;       // dances that counted on danceDay
  uint32_t danceDay = 0;
  uint8_t nature = NAT_CALM;
  uint16_t wins = 0;       // wild encounters won (this pet's)
  uint8_t weatherSeen = 0; // bit per skymath::Weather this pet has lived through
  uint8_t dexSeen[19] = { 0 };  // met in the wild (the player's): 151 bits
  uint16_t generation = 1;  // of its line: 1, or one more than the pet it inherited from
  uint8_t badges = 0;       // the league's leaders beaten (the player's): a bit each, in order
  DiaryEntry diary[DIARY_LEN] = {};  // oldest first; unused ones have kind DK_NONE
  FameEntry fame[FAME_LEN] = {};     // oldest first; unused ones have dex 0
  Heir heir = {};                    // what the egg on its way inherits

  void begin();                 // carga estado de NVS (o crea el primer huevo)
  void update(uint32_t nowMs);  // llamar en cada loop()

  // Acciones (botones tactiles)
  void feed();              // baya roja (compatibilidad)
  void feedBerry(uint8_t color);  // 0 cherries, 1 banana, 2 watermelon (once red, blue, green berries)
  void feedCandy();
  bool lovesBerry(uint8_t color) const {
    return !isEgg() && (speciesId % 3) == color;  // gusto oculto por especie
  }
  void playResult(uint16_t fullScore);  // recompensa del minijuego (entrena VEL)
  // The end of a round of one of the P4 Knob's minigames (MG_RACE, MG_MOLE,
  // MG_CATCH, MG_BALLOON, MG_RESCUE): the rewards of the ball game for `effort`
  // (0-255), `food` points of fullness, and the game's record from `score` (for
  // the race and the rescue, the winning time in tenths of a second; 0 when it
  // lost). The balloon trains the defence, the rescue the strength, the others
  // the speed. Returns true on a new record.
  bool miniResult(uint8_t game, uint16_t score, uint8_t effort, uint8_t food);
  // A round good enough (`worthy`) earns a random stone, once a day per game.
  // Returns the Stone put in the bag, or -1 for none.
  int8_t miniStone(uint8_t game, bool worthy);

  // Evolving with a stone (see Stone): whether stone `st` can be used now, and
  // whether any can. The button is offered when one can and the level alone
  // would not do it yet (always for Eevee, whose stone picks the branch), until
  // declined at this level, as the evolve button.
  bool canStoneEvolve(uint8_t st) const;
  bool canStoneEvolve() const;
  bool wantStoneButton() const;
  int8_t stoneToOffer() const;  // the first stone that can be used, or -1
  // Spends stone `st` and starts the evolution. False, with nothing changed, if it cannot.
  bool evolveWithStone(uint8_t st);

  // Expeditions. It can go when awake, fed (fullness >= 40), rested (energy
  // >= 50), with the clock set and not in the middle of something else.
  bool canTrip() const;
  // Sends it to biome `place` (0-5) for `hours` (TRIP_MIN_HOURS..TRIP_MAX_HOURS).
  bool startTrip(uint8_t place, uint8_t hours);
  bool away() const { return tripBack != 0; }
  // Calls it home before its time: back at once with the share of the loot,
  // the training and the tiredness that its time away earned. False if home.
  bool recallTrip();
  // The loot of the return has been shown.
  void tripSeen() { tripReport = false; save(); }

  // Birthdays: one for each day of life, celebrated by blowing the candles.
  uint16_t ageDays() const { return (uint16_t)(ageMinutes / 1440); }
  bool birthdayDue() const;
  bool blowCandles();  // false if there is no birthday to celebrate now

  // A dance to music: joy, up to DANCE_PER_DAY times a day. True if it counted.
  bool danceReward();
  uint8_t dancesToday() const { return today() == danceDay ? dances : 0; }
  uint8_t trainStrength(uint16_t hits);  // saco de entrenamiento (entrena FUE)
  // The shield game: each rock blocked trains the defence. Returns the gain.
  uint8_t trainDefense(uint16_t blocks);
  // A battle's end. A win trains all three stats a little, and the one of
  // `focus` (how it fought: TF_ATK, TF_DEF or TF_SPE) two more; the first win
  // over a species goes in the diary. A loss only tires. Returns whether it
  // counted (false for an egg etc.).
  bool battleEnd(bool won, int16_t wildDex, uint8_t focus = TF_NONE);
  // Met in the wild: the Pokedex shows it as seen.
  void markSeen(int16_t dex);
  bool isSeen(int16_t dex) const {
    return dex >= 1 && dex <= 151 && (dexSeen[(dex - 1) >> 3] & (1 << ((dex - 1) & 7)));
  }
  // The scene's weather as the pet takes it (set every minute while awake), and
  // the kind of weather (skymath::Weather) for its first-time diary line.
  void feelWeather(int8_t feel, uint8_t kind);
  // Diary lines in order, oldest first; `n` from 0. Null past the last one.
  const DiaryEntry *diaryAt(uint8_t n) const;
  uint8_t diaryCount() const;
  // The hall of fame: the last FAME_LEN pets gone, oldest first; `n` from 0.
  // Null past the last one.
  const FameEntry *fameAt(uint8_t n) const;
  uint8_t fameCount() const;
  // The league's leader `leader` (0-7) beaten: its badge, a diary line and
  // bond. False if it is not the next one in order, or for an egg etc.
  bool leagueWin(uint8_t leader);

  // stats de combate: base real de gen 1 x genes + nivel + entrenamiento
  uint16_t atkStat() const;
  uint16_t defStat() const;
  uint16_t speStat() const;
  void play();
  void toggleLight();  // dormir / despertar
  void clean();
  void caress();  // tocar al bicho
  void eggTap();  // tocar el huevo: 3 toques y eclosiona
  void newEgg();   // empezar de cero con un inicial aleatorio
  void release();  // soltar (pulsacion larga + confirmar)
  // Brings back a Pokemon from the Pokedex, one raised or met in the wild: the
  // pet being raised goes with the release ceremony and an egg of `dex` comes
  // after it (an egg is swapped at once), shiny if one was raised shiny. It is a
  // new one, at level 1: the Pokedex keeps species, not the pets. False, with
  // nothing changed, for a species neither raised nor met, the one being raised,
  // during a ceremony or before the first starter is picked.
  bool canAdopt(int16_t dex) const;
  bool adopt(int16_t dex);
  void syncClock(uint32_t nowEpoch);  // aplica el tiempo transcurrido apagado
  void setClock(uint32_t nowEpoch);   // fija la hora sin aplicar progresion
  // The date was corrected by hand by `days`: the care calendar moves with it,
  // so the streak is not broken by a wrong date being put right.
  void shiftCalendar(int32_t days);
  void startFarewell();  // tambien usable desde la consola serie (BYE)
  void startRunaway();   // tambien usable desde la consola serie (RUN)

  bool isEgg() const { return speciesId < 0; }
  uint8_t eggCracks() const { return eggTaps; }
  bool eating() const { return timeLeft(eatUntil) > 0; }
  bool showHeart() const { return timeLeft(heartUntil) > 0; }
  bool evolving() const { return timeLeft(evolveUntil) > 0; }
  float evolveT() const {     // progreso de la animacion de evolucion 0..1
    return 1.0f - (float)timeLeft(evolveUntil) / (float)EVOLVE_ANIM_MS;
  }
  // Play time in the current form, and how much more it needs before it may
  // evolve (0 once it has lasted long enough): `base` is the stage's minimum,
  // STONE_STAGE_MINUTES for a stone, and the stage's slip-ups add to it.
  uint32_t stageMinutes() const { return ageMinutes - stageStartMin; }
  uint32_t stageLeftMinutes(uint32_t base = STAGE_MIN_MINUTES) const;
  // Minutes until the usual evolution is possible by level and stage time
  // (0 when both are met), and whether that is within the last day: the
  // sparkles that say it is coming. Neither looks at the bars.
  uint32_t evolveLeftMinutes() const;
  bool evolvingSoon() const;
  bool canEvolveNow() const;  // condiciones de evolucion cumplidas (lista)
  void evolve();              // dispara la transformacion (la llama un toque del usuario)
  bool canFarewellNow() const;  // forma final + 3 dias en ella: lista para despedirse (boton)
  bool canRunawayNow() const;   // abandono total 1h: lista para escaparse (boton triste)
  // el usuario decide en un dialogo; "mantener/quedaros" pospone y re-ofrece luego
  bool wantEvolveButton() const { return canEvolveNow() && level() > evoDeclinedLv; }
  bool wantFarewellButton() const { return canFarewellNow() && ageMinutes >= farDeclinedAge; }
  void declineEvolve() { evoDeclinedLv = level() + 1440 / MINUTES_PER_LEVEL - 1; }  // re-ofrece dentro de 1 dia
  void declineFarewell() { farDeclinedAge = ageMinutes + 1440; } // re-ofrece dentro de 1 dia
  // primera partida: el jugador elige inicial (Bulbasaur/Charmander/Squirtle)
  bool awaitingStarter() const { return starterPick; }
  void chooseStarter(int16_t dex) { eggTarget = dex; starterPick = false; save(); }
  void factoryReset() { prefs.clear(); }  // borra la NVS (test: comando serie WIPE)
  void dbgRunawayReady() { fullness = joy = energy = hygiene = 0; neglectTicks = RUNAWAY_TICKS; }  // test
  // uint16_t, no uint8_t: con MINUTES_PER_LEVEL=60 el nivel son las horas, asi
  // que un uint8_t da la vuelta a 0 en el nivel 256, a los ~10,6 dias. Y eso se
  // alcanza jugando normal, porque "quedaros juntos" permite posponer la
  // despedida indefinidamente. Se topa en 999 en vez de desbordar.
  uint16_t level() const {
    uint32_t lv = 1 + ageMinutes / MINUTES_PER_LEVEL;
    return lv > 999 ? 999 : (uint16_t)lv;
  }
  bool isRegistered(int16_t dex) const {
    return dex >= 1 && dex <= 151 && (dexReg[(dex - 1) >> 3] & (1 << ((dex - 1) & 7)));
  }
  bool isShinyRegistered(int16_t dex) const {
    return dex >= 1 && dex <= 151 && (dexShinyReg[(dex - 1) >> 3] & (1 << ((dex - 1) & 7)));
  }
  uint16_t registeredCount() const;
  bool lineHasUnregistered(int16_t base) const;
  uint8_t eggRarity() const;       // rareza del huevo actual (sin revelar especie)
  int16_t pickEggSpecies();        // publica para poder simular tiradas (EGGS)
  uint8_t lowestStat() const { return min(min(fullness, joy), min(energy, hygiene)); }
  PetMood mood() const;
  // progreso de la ceremonia de despedida/escapada, 0..1 (para animarla)
  float ceremonyT() const {
    if (ceremony == CER_NONE) return 0.0f;
    return 1.0f - (float)timeLeft(ceremonyUntil) / (float)CEREMONY_MS;
  }

  // racha / vinculo / medallas / nombre
  void rename(const char *name);
  bool hasMedal(uint16_t m) const { return medals & m; }
  bool showMedal() const { return timeLeft(medalUntil) > 0; }
  bool showMilestone() const { return timeLeft(milestoneUntil) > 0; }
  int careBonus() const;  // mejora del huevo por racha + vinculo

  // guardado periodico diferido: tick() marca pendiente y el loop lo vuelca
  // cuando la pantalla esta atenuada/apagada (la escritura a flash congela
  // ~1s ambos cores: asi no se ve ni corta el tactil)
  bool savePending() const { return pendingSave; }
  // ultima hora real persistida; sirve para resembrar un RTC que perdio la hora
  uint32_t savedEpoch() { return prefs.getUInt("seen", 0); }
  void flushSave();

  // The whole save as text, for a copy on the SD card: a header line, then one
  // "key=value" line per field (the same keys as the NVS), byte arrays in hex.
  // Returns its length, or 0 if it does not fit in `cap`.
  size_t exportSave(char *out, size_t cap);
  // Puts back a copy made by exportSave() and saves it. The clock is left as it
  // is, so restoring an old copy does not age the pet. Fields the copy lacks (an
  // older version) keep their value. False, with nothing changed, if the text is
  // not a copy or a value in it is out of range.
  bool importSave(const char *text);
  // Reads a copy's species, level and nickname without restoring it.
  static bool peekSave(const char *text, int16_t &dex, uint16_t &lv, char *nick, size_t cap);

private:
  Preferences prefs;
  uint32_t lastTick = 0;
  uint32_t syncAnchorEpoch = 0, syncAnchorMs = 0;
  bool syncAnchorReady = false;
  uint32_t eatUntil = 0;
  uint32_t heartUntil = 0;
  uint32_t evolveUntil = 0;
  int16_t eggTarget = 1;       // dex oculto que saldra del huevo
  bool eggShiny = false;       // sorpresa sorteada al crear el huevo
  // The species adopt() asked for, laid by the next newEgg() (0: drawn as usual).
  // Not saved: a restart during the ceremony keeps the pet, so it forgets this too.
  int16_t adoptDex = 0;
  uint8_t eggTaps = 0;
  uint8_t mistakeCooldown = 0;
  uint8_t ticksSinceSave = 0;
  bool pendingSave = false;     // guardado periodico pendiente de volcar
  uint16_t evoDeclinedLv = 0;   // "mantener forma": no ofrecer evolucion hasta pasar este nivel (un dia)
  uint32_t farDeclinedAge = 0;  // "quedaros juntos": no ofrecer despedida hasta esta edad
  bool starterPick = false;     // primera partida: esperando que el jugador elija inicial
  uint8_t neglectTicks = 0;
  uint16_t goodTicks = 0;  // racha bien cuidado: forja la DEF
  uint32_t ceremonyUntil = 0;
  uint8_t bondToday = 0;       // tope diario de subida de vinculo
  uint32_t medalUntil = 0;     // celebracion de medalla en pantalla
  uint32_t milestoneUntil = 0; // celebracion de hito de racha
  int8_t weatherFeel = WF_NONE;

  uint32_t today() const { return clockLocalDay(lastSeenEpoch); }
  void diaryAdd(uint8_t kind, uint16_t arg);
  void fameAdd(uint8_t end);  // the pet that ends now, into the hall of fame
  void playReward(uint8_t score, uint8_t *train = nullptr);  // a round of play; trains speed unless told
  void becomes(int16_t next);  // the evolution itself, by level or by stone
  void endTrip(uint16_t share = 1000);  // home from the expedition, with `share` per mille of its loot
  template <class V> void saveFields(V &v);
  void registerCare();   // primer cuidado del dia: racha + vinculo
  void addBond(uint8_t amt);
  void checkMedals();
  void tick();
  void hatch();
  void registerSpecies(int16_t dex);
  void save();
  void load();
  static uint8_t clamp100(int v) { return v < 0 ? 0 : (v > 100 ? 100 : v); }
};
