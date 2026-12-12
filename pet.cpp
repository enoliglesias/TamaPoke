#include "pet.h"
#include "dex.h"
#include "audio.h"
#include "battle.h"
#include <limits>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

void Pet::begin() {
  prefs.begin("tamapoke", false);
  if (!prefs.getBool("init", false)) {
    prefs.putBool("init", true);
    newEgg();
  } else {
    load();
  }
  lastTick = millis();
  syncAnchorEpoch = prefs.getUInt("seen", 0);
  syncAnchorMs = lastTick;
  syncAnchorReady = true;
}

void Pet::newEgg() {
  ceremony = CER_NONE;
  neglectTicks = 0;
  weight = 0;
  speciesId = -1;
  prevSpeciesId = -1;
  if (adoptDex) {  // chosen in the Pokedex
    eggTarget = adoptDex;
    eggShiny = isShinyRegistered(adoptDex);
    starterPick = false;
    adoptDex = 0;
  } else {
    eggTarget = pickEggSpecies();  // especie oculta segun rareza y pokedex
    starterPick = (registeredCount() == 0);  // primera partida: el jugador elige inicial
    // sorteo shiny: 1/48 base, mejor con despedida y con racha/vinculo altos
    int shinyBase = (lastEnd == CER_FAREWELL ? 24 : 48) - careBonus();
    if (shinyBase < 8) shinyBase = 8;
    eggShiny = (random(shinyBase) == 0);
  }
  eggTaps = 0;
  fullness = 80;
  joy = 80;
  energy = 80;
  hygiene = 100;
  poops = 0;
  ageMinutes = 0;
  careMistakes = 0;
  stageStartMin = 0;
  stageMistakes = 0;
  mistakeCooldown = 0;
  sleeping = false;
  save();
}

// progresion offline: el tiempo paso aunque estuviera apagado, pero con
// piedad — las barras bajan con suelo en 15 (vuelve hambriento, no muerto),
// sin descuidos ni escapadas en ausencia
static uint8_t dropTo(uint8_t v, uint8_t d, uint8_t fl) {
  if (v <= fl) return v;
  return (v - fl > d) ? v - d : fl;
}

void Pet::setClock(uint32_t nowEpoch) {
  syncAnchorEpoch = nowEpoch;
  syncAnchorMs = millis();
  syncAnchorReady = true;
  lastSeenEpoch = nowEpoch;
  if (nowEpoch) save();  // persiste ya: un corte de luz no pierde la referencia
}

void Pet::shiftCalendar(int32_t days) {
  if (!lastCareDay || !days) return;
  const int64_t d = (int64_t)lastCareDay + days;
  lastCareDay = d > 0 ? (uint32_t)d : 0;
  save();
}

void Pet::syncClock(uint32_t nowEpoch) {
  uint32_t seen = syncAnchorReady ? syncAnchorEpoch : prefs.getUInt("seen", 0);
  uint32_t liveMs = syncAnchorReady ? millis() - syncAnchorMs : 0;
  lastSeenEpoch = nowEpoch;
  if (nowEpoch == 0) return;
  uint32_t mins = clockOfflineMinutes(seen, nowEpoch, liveMs);
  syncAnchorEpoch = nowEpoch;
  syncAnchorMs = millis();
  syncAnchorReady = true;
  if (mins < 2 || ceremony != CER_NONE || starterPick) {
    save();  // primera vez, sin tiempo que aplicar o aun eligiendo inicial
    return;
  }
  if (mins > 14UL * 24 * 60) mins = 14UL * 24 * 60;  // tope: 2 semanas

  uint32_t homeMins = 0;
  for (uint32_t i = 0; i < mins; i++) {
    if (away()) {  // the minutes on the trip only age it; it comes home at its time
      if (nowEpoch - (mins - 1 - i) * 60 < tripBack) {
        ageMinutes++;
        continue;
      }
      endTrip();
    }
    homeMins++;
    ageMinutes++;
    if (isEgg()) {
      if (ageMinutes >= 3) hatch();  // eclosiona en tu ausencia
      continue;
    }
    if (sleeping) {  // descanso: baja lento y con suelo, igual que en vivo
      energy = clamp100(energy + 6);
      if (ageMinutes % 2 == 0) {
        fullness = dropTo(fullness, 1, 30);
        joy = dropTo(joy, 1, 35);
      }
      if (ageMinutes % 3 == 0) hygiene = dropTo(hygiene, 1, 45);
      continue;
    }
    fullness = dropTo(fullness, 2, 15);
    energy = dropTo(energy, 1, 15);
    hygiene = dropTo(hygiene, 1, 15);
    joy = dropTo(joy, 1, 15);
  }
  if (!isEgg()) {
    if (!sleeping) {  // durmiendo no ensucia
      uint8_t p = poops + homeMins / 240;
      poops = p > 3 ? 3 : p;
    }
    // la evolucion NO se aplica offline: queda lista y la dispara el usuario
    // tocando al bicho cuando vuelve (para que vea la transformacion)
  }
  if (away() && nowEpoch >= tripBack) endTrip();
  Serial.printf("offline: %u min aplicados (nv.%u)\n", mins, level());
  save();
}

void Pet::update(uint32_t nowMs) {
  // fin de ceremonia: la criatura se va y queda un huevo nuevo
  if (ceremony != CER_NONE && !timeLeft(ceremonyUntil)) {
    newEgg();
    return;
  }
  while (nowMs - lastTick >= PET_TICK_MS) {
    lastTick += PET_TICK_MS;
    tick();
  }
  if (away() && lastSeenEpoch >= tripBack) endTrip();
}

void Pet::tick() {
  if (ceremony != CER_NONE) return;  // el tiempo se detiene en la despedida
  if (starterPick) return;  // la partida no empieza hasta elegir inicial: si el
                            // tiempo corriera aqui, el huevo eclosionaria solo a
                            // los 3 min con la especie sorteada y se perderia la
                            // eleccion del jugador
  ageMinutes++;

  if (isEgg()) {
    if (ageMinutes >= 3) hatch();  // si no lo tocas, eclosiona solo a los 3 min
    return;
  }
  if (away()) {  // on an expedition its needs wait: it only ages
    if (++ticksSinceSave >= 5) pendingSave = true;
    return;
  }

  // el sueño es descanso: la energia se recupera y las necesidades bajan MUCHO
  // mas lento que despierto y con suelo (amanece pidiendo algo de mimo, no a
  // cero, sin descuidos ni escapadas). despierto: comida -2/min, hig/joy -1/min.
  // El peso aun se quema; la racha de buen cuidado (goodTicks) queda en pausa.
  if (sleeping) {
    energy = clamp100(energy + (nature == NAT_SLEEPY ? 8 : 6));  // a sleepyhead sleeps well
    if (weight > 0 && ageMinutes % 3 == 0) weight--;
    if (ageMinutes % 2 == 0) {                 // ~4x mas lento que despierto
      fullness = dropTo(fullness, 1, 30);
      joy = dropTo(joy, 1, 35);
    }
    if (ageMinutes % 3 == 0) hygiene = dropTo(hygiene, 1, 45);
    checkMedals();  // aun puede cruzar un nivel por edad mientras duerme
    if (++ticksSinceSave >= 5) pendingSave = true;
    return;
  }

  if (ageMinutes % MINUTES_PER_LEVEL == 0) sfxPlay(SFX_LEVEL);  // subio de nivel (despierto)

  fullness = clamp100(fullness - 2);
  energy = clamp100(energy - 1);
  if (fullness > 40 && poops < 3 && random(100) < 15) poops++;

  hygiene = clamp100(hygiene - 1 - 4 * poops);
  // el sobrepeso da pereza: la energia cae el doble
  if (weight > 50) energy = clamp100(energy - 1);
  if (weight > 0 && ageMinutes % 3 == 0) weight--;

  // its nature: each one runs short of one thing a little sooner
  if (ageMinutes % 3 == 0) {
    if (nature == NAT_SLEEPY) energy = clamp100(energy - 1);
    else if (nature == NAT_GLUTTON) fullness = clamp100(fullness - 1);
    else if (nature == NAT_PLAYFUL) joy = clamp100(joy - 1);
    else if (nature == NAT_VAIN && hygiene < 50) joy = clamp100(joy - 1);
  }
  // the weather: a little happier in the one it likes, a little less in the other
  if (ageMinutes % 10 == 0) {
    if (weatherFeel == WF_LIKES) joy = clamp100(joy + 2);
    else if (weatherFeel == WF_DISLIKES) joy = clamp100(joy - 1);
  }

  // la disciplina forja la defensa: 12 h seguidas bien cuidado = +1 DEF
  // (9 h for a calm one)
  if (lowestStat() >= 40) {
    if (++goodTicks >= (nature == NAT_CALM ? 540 : 720)) {
      goodTicks = 0;
      if (trDef < 100) trDef++;
    }
  } else {
    goodTicks = 0;
  }

  int dJoy = -1;
  if (fullness < 30) dJoy -= 2;
  if (hygiene < 30) dJoy -= 2;
  joy = clamp100(joy + dJoy);

  // Descuido: dejar una estadistica por los suelos cuenta como error de
  // cuidado (con enfriamiento para no contar el mismo descuido cada minuto)
  if (mistakeCooldown > 0) mistakeCooldown--;
  if (lowestStat() <= 10 && mistakeCooldown == 0) {
    if (careMistakes < 255) careMistakes++;  // uint8_t: con tope, que no vuelva a 0 (como #48)
    mistakeCooldown = 60;
    if (bond > 1) bond--;  // el descuido enfria el vinculo, pero sin arrasarlo:
                           // a -3 cada 30 min se perdia mucho mas de lo que se
                           // podia ganar en todo un dia y el vinculo se atascaba
  }

  checkMedals();  // la evolucion la dispara el usuario (canEvolveNow + tap), no el tick

  // abandono total: con TODO a cero durante una hora queda lista para escaparse;
  // NO se va sola, la dispara el usuario con el boton (final triste, lo presencia)
  if (fullness == 0 && joy == 0 && energy == 0 && hygiene == 0) {
    if (neglectTicks < RUNAWAY_TICKS) neglectTicks++;
  } else {
    neglectTicks = 0;  // un solo cuidado la salva
  }

  // ciclo completo (forma final + 7 dias): la despedida NO salta sola; queda
  // lista (canFarewellNow) y la dispara el usuario con el boton, para que la vea

  // autoguardado periodico: NO escribir a flash aqui (corre dentro del loop,
  // mientras se anima); solo marcar y dejar que el loop lo vuelque al atenuar
  if (++ticksSinceSave >= 5) pendingSave = true;
}

// vuelca el guardado periodico pendiente (lo llama el loop en un momento sin
// animacion para que el paron de la escritura a flash no se vea)
void Pet::flushSave() {
  if (pendingSave) save();
}

// quedan miembros sin registrar en la linea evolutiva de esta base?
bool Pet::lineHasUnregistered(int16_t base) const {
  int16_t cur = base;
  for (int guard = 0; cur >= 1 && cur <= 151 && guard < 6; guard++) {
    if (!isRegistered(cur)) return true;
    if (cur == DEX_EEVEE) {
      for (int16_t b = 134; b <= 136; b++)
        if (!isRegistered(b)) return true;
      return false;
    }
    cur = DEX_TBL[cur].evolvesTo;
  }
  return false;
}

uint8_t Pet::eggRarity() const {
  return (eggTarget >= 1 && eggTarget <= 151) ? DEX_TBL[eggTarget].rarity : R_COMUN;
}

// elige la especie del huevo: tirada de rareza (mejorada por una despedida
// completa, castigada por una escapada) y sesgo hacia lineas incompletas
int16_t Pet::pickEggSpecies() {
  // primera partida: inicial clasico
  if (registeredCount() == 0) {
    return CLASSIC_DEX[random(NUM_CLASSIC_DEX)];
  }

  uint8_t tier = R_COMUN;
  if (lastEnd != CER_RUNAWAY) {
    bool blessed = (lastEnd == CER_FAREWELL);
    int rare = (blessed ? 45 : 27) + careBonus();
    int leg = (registeredCount() >= 25) ? (blessed ? 10 : 3) + careBonus() / 3 : 0;
    int r = random(100);
    if (r < leg) tier = R_LEGENDARIO;
    else if (r < leg + rare) tier = R_RARO;
  }

  // candidatos del tier con linea incompleta; si no hay, baja de tier;
  // si la pokedex del tier esta completa, vale cualquiera del tier
  for (int pass = 0; pass < 2; pass++) {
    for (int t = tier; t >= R_COMUN; t--) {
      int16_t cand[80];
      int n = 0;
      for (int16_t d = 1; d <= 151 && n < 80; d++) {
        if (DEX_TBL[d].rarity != t) continue;
        if (pass == 0 && !lineHasUnregistered(d)) continue;
        cand[n++] = d;
      }
      if (n > 0) return cand[random(n)];
    }
  }
  return CLASSIC_DEX[random(NUM_CLASSIC_DEX)];  // inalcanzable, por si acaso
}

void Pet::registerSpecies(int16_t dex) {
  if (dex < 1 || dex > 151) return;
  dexReg[(dex - 1) >> 3] |= (1 << ((dex - 1) & 7));
  if (shiny) dexShinyReg[(dex - 1) >> 3] |= (1 << ((dex - 1) & 7));
}

// la racha y el vinculo mejoran el sorteo del huevo (0..~14)
int Pet::careBonus() const {
  int s = streak > 30 ? 30 : streak;
  return s / 3 + bond / 25;
}

// primer cuidado del dia: avanza la racha y afianza el vinculo
void Pet::registerCare() {
  if (isEgg() || ceremony != CER_NONE) return;
  uint32_t d = today();
  // sin reloj, o ya conto hoy. Un dia antes tambien: el reloj iba adelantado, paso la medianoche y
  // al ponerlo en hora volvio a ser ayer; ese dia ya se conto (sin esto la racha volvia a 1)
  if (d == 0 || d == lastCareDay || d + 1 == lastCareDay) return;
  if (lastCareDay == 0 || d == lastCareDay + 1) {
    streak++;
  } else {
    streak = 1;        // hubo un hueco de dias
    lastMilestone = 0;
  }
  lastCareDay = d;
  bondToday = 0;
  if (streak > bestStreak) bestStreak = streak;
  bond = clamp100(bond + 4);
  uint16_t ms = (streak >= 100) ? 100 : (streak >= 30) ? 30
              : (streak >= 7)   ? 7   : (streak >= 3)  ? 3 : 0;
  if (ms > lastMilestone) {
    lastMilestone = ms;
    milestoneUntil = millis() + 4500;
    diaryAdd(DK_STREAK, ms);
  }
  checkMedals();
  save();
}

void Pet::addBond(uint8_t amt) {
  if (bondToday >= 20) return;  // tope diario: el vinculo no se farmea
  bond = clamp100(bond + amt);
  bondToday += amt;
}

void Pet::checkMedals() {
  if (isEgg()) return;
  uint16_t before = medals;
  if (level() >= 10) medals |= MED_LV10;
  if (level() >= 25) medals |= MED_LV25;
  if (level() >= 50) medals |= MED_LV50;
  if (berryKnown) medals |= MED_BERRY;
  if (streak >= 7) medals |= MED_STREAK7;
  if (bond >= 100) medals |= MED_BOND;
  if (DEX_TBL[speciesId].evolvesTo == 0) medals |= MED_FINAL;
  if (weight == 0 && level() >= 5 && careMistakes == 0) medals |= MED_FIT;
  uint16_t gained = medals & ~before;
  if (gained) {
    for (uint16_t m = gained; m; m &= (m - 1)) totalMedals++;
    for (int i = 0; i < MED_COUNT; i++)
      if (gained & (1 << i)) diaryAdd(DK_MEDAL, (uint16_t)i);
    newMedal = gained;
    medalUntil = millis() + 4000;
    if (!sleeping) sfxPlay(SFX_MEDAL);
    save();
  }
}

void Pet::rename(const char *name) {
  strncpy(nick, name, sizeof(nick) - 1);
  nick[sizeof(nick) - 1] = 0;
  save();
}

static uint16_t calcStat(uint8_t base, uint8_t gene, uint16_t lvl, uint8_t tr) {
  return (uint16_t)base * gene / 100 + lvl + tr;
}

uint16_t Pet::atkStat() const {
  return isEgg() ? 0 : calcStat(DEX_TBL[speciesId].bAtk, geneAtk, level(), trAtk);
}
uint16_t Pet::defStat() const {
  return isEgg() ? 0 : calcStat(DEX_TBL[speciesId].bDef, geneDef, level(), trDef);
}
uint16_t Pet::speStat() const {
  return isEgg() ? 0 : calcStat(DEX_TBL[speciesId].bSpe, geneSpe, level(), trSpe);
}

uint16_t Pet::registeredCount() const {
  uint16_t n = 0;
  for (int i = 1; i <= 151; i++)
    if (isRegistered(i)) n++;
  return n;
}

// forma final que ya cumplio su ciclo (7 dias): lista para despedirse. La
// despedida la dispara el usuario con el boton (no salta sola, para que la vea)
bool Pet::canFarewellNow() const {
  return !isEgg() && !sleeping && ceremony == CER_NONE && !away() &&
         DEX_TBL[speciesId].evolvesTo == 0 && stageMinutes() >= FAREWELL_AGE_MIN;
}

// abandono total durante 1h: lista para escaparse. La dispara el usuario con el
// boton (final triste); cuidarla un solo tick la salva (neglectTicks se resetea)
bool Pet::canRunawayNow() const {
  return !isEgg() && !sleeping && ceremony == CER_NONE && !away() && neglectTicks >= RUNAWAY_TICKS;
}

void Pet::startFarewell() {
  if (isEgg() || ceremony != CER_NONE) return;
  fameAdd(CER_FAREWELL);
  const uint8_t genes[3] = { geneAtk, geneDef, geneSpe };
  uint8_t best = 0;
  for (uint8_t i = 1; i < 3; i++)
    if (genes[i] > genes[best]) best = i;
  heir = {};
  heir.trAtk = trAtk / 4;
  heir.trDef = trDef / 4;
  heir.trSpe = trSpe / 4;
  heir.geneStat = best;
  heir.geneVal = genes[best];
  heir.nature = nature;
  heir.dex = speciesId;
  heir.gen = generation;
  heir.set = 1;
  lastEnd = CER_FAREWELL;
  ceremony = CER_FAREWELL;
  ceremonyUntil = millis() + CEREMONY_MS;
  heartUntil = ceremonyUntil;  // corazones durante toda la despedida
  sfxPlay(SFX_BYE);
  save();
}

void Pet::startRunaway() {
  if (isEgg() || ceremony != CER_NONE) return;
  fameAdd(CER_RUNAWAY);
  heir = {};  // a pet that ran off leaves nothing behind
  lastEnd = CER_RUNAWAY;
  ceremony = CER_RUNAWAY;
  ceremonyUntil = millis() + CEREMONY_MS;
  sfxPlay(SFX_BYE);
  save();
}

void Pet::release() {
  if (isEgg() || ceremony != CER_NONE || away()) return;
  fameAdd(CER_RELEASE);
  heir = {};  // only a goodbye passes anything on
  lastEnd = CER_RELEASE;
  ceremony = CER_RELEASE;
  ceremonyUntil = millis() + CEREMONY_MS;
  heartUntil = ceremonyUntil;
  sfxPlay(SFX_BYE);
  save();
}

bool Pet::canAdopt(int16_t dex) const {
  if (dex < 1 || dex > 151 || ceremony != CER_NONE || starterPick || away()) return false;
  if (!isRegistered(dex) && !isSeen(dex)) return false;
  return isEgg() || dex != speciesId;  // an egg's own species is hidden: swapping to it is harmless
}

bool Pet::adopt(int16_t dex) {
  if (!canAdopt(dex)) return false;
  if (isEgg()) {
    eggTarget = dex;
    eggShiny = isShinyRegistered(dex);
    save();
    return true;
  }
  release();
  adoptDex = dex;
  return true;
}

void Pet::hatch() {
  speciesId = eggTarget;
  stageStartMin = ageMinutes;
  stageMistakes = careMistakes;
  shiny = eggShiny;
  // genes del individuo: 90-110% por stat (cada crianza es unica)
  geneAtk = 90 + random(21);
  geneDef = 90 + random(21);
  geneSpe = 90 + random(21);
  trAtk = trDef = trSpe = 0;
  nature = (uint8_t)random(NAT_COUNT);
  const bool heirs = heir.set;
  generation = 1;
  if (heirs) {  // the pet that said goodbye passes some of itself on
    trAtk = heir.trAtk;
    trDef = heir.trDef;
    trSpe = heir.trSpe;
    uint8_t &g = heir.geneStat == 0 ? geneAtk : heir.geneStat == 1 ? geneDef : geneSpe;
    if (heir.geneVal > g) g = heir.geneVal;
    if (random(100) < 50) nature = heir.nature < NAT_COUNT ? heir.nature : nature;
    generation = heir.gen < 65535 ? heir.gen + 1 : heir.gen;
  }
  berryKnown = false;
  bond = 0;          // vinculo, medallas y nombre son del individuo
  bondToday = 0;
  medals = 0;
  newMedal = 0;
  nick[0] = 0;
  wins = 0;
  weatherSeen = 0;
  birthdays = 0;
  memset(diary, 0, sizeof(diary));
  diaryAdd(DK_HATCH, (uint16_t)speciesId);
  if (heirs) diaryAdd(DK_HEIR, (uint16_t)heir.dex);
  heir = {};
  registerSpecies(speciesId);  // criado = registrado en la pokedex
  checkMedals();     // por si nace ya en forma final (legendario)
  sfxPlay(SFX_HATCH);
  save();
}

uint32_t Pet::stageLeftMinutes(uint32_t base) const {
  const uint8_t slips = careMistakes > stageMistakes ? careMistakes - stageMistakes : 0;
  uint32_t delay = (uint32_t)slips * MISTAKE_DELAY_MIN;
  if (delay > MISTAKE_DELAY_MAX) delay = MISTAKE_DELAY_MAX;
  const uint32_t need = base + delay, have = stageMinutes();
  return have >= need ? 0 : need - have;
}

uint32_t Pet::evolveLeftMinutes() const {
  if (isEgg() || DEX_TBL[speciesId].evolvesTo == 0) return 0;
  const uint32_t lvAt = (uint32_t)(DEX_TBL[speciesId].evolveLevel - 1) * MINUTES_PER_LEVEL;  // age at its level
  const uint32_t byLevel = ageMinutes >= lvAt ? 0 : lvAt - ageMinutes, byStage = stageLeftMinutes();
  return byLevel > byStage ? byLevel : byStage;
}

bool Pet::evolvingSoon() const {
  if (isEgg() || sleeping || away() || DEX_TBL[speciesId].evolvesTo == 0) return false;
  const uint32_t left = evolveLeftMinutes();
  return left > 0 && left <= EVOLVE_SOON_MIN;
}

// ¿se dan ya las condiciones para evolucionar? Su nivel, que la etapa haya
// durado lo suyo (STAGE_MIN_MINUTES, mas medio dia por descuido de la etapa) y
// que este bien cuidado en ese momento (ninguna estadistica por debajo de 40).
// NO evoluciona sola: la dispara el usuario tocando al bicho (evolve()), para
// que vea la transformacion.
bool Pet::canEvolveNow() const {
  if (isEgg() || sleeping || ceremony != CER_NONE || away()) return false;
  const DexEntry &d = DEX_TBL[speciesId];
  if (d.evolvesTo == 0) return false;
  return level() >= (uint16_t)d.evolveLevel && stageLeftMinutes() == 0 && lowestStat() >= 40;
}

void Pet::evolve() {
  if (!canEvolveNow()) return;
  const DexEntry &d = DEX_TBL[speciesId];
  prevSpeciesId = speciesId;
  int16_t next = d.evolvesTo;
  if (speciesId == DEX_EEVEE) {
    // rama de Eevee: prefiere la evolucion que falte en la pokedex
    int16_t opts[3];
    int n = 0;
    for (int16_t b = 134; b <= 136; b++)
      if (!isRegistered(b)) opts[n++] = b;
    next = n > 0 ? opts[random(n)] : (int16_t)(134 + random(3));
  }
  becomes(next);
}

void Pet::becomes(int16_t next) {
  prevSpeciesId = speciesId;
  speciesId = next;
  stageStartMin = ageMinutes;
  stageMistakes = careMistakes;
  registerSpecies(speciesId);
  diaryAdd(DK_EVOLVE, (uint16_t)speciesId);
  sfxPlay(SFX_EVOLVE);
  evolveUntil = millis() + EVOLVE_ANIM_MS;
  save();
}

// The gen 1 stone evolutions (Eevee three times, one per branch).
static const struct { uint8_t dex, stone, to; } STONE_EVO[] = {
  { 25, ST_THUNDER, 26 }, { 30, ST_MOON, 31 }, { 33, ST_MOON, 34 }, { 35, ST_MOON, 36 },
  { 37, ST_FIRE, 38 }, { 39, ST_MOON, 40 }, { 44, ST_LEAF, 45 }, { 58, ST_FIRE, 59 },
  { 61, ST_WATER, 62 }, { 70, ST_LEAF, 71 }, { 90, ST_WATER, 91 }, { 102, ST_LEAF, 103 },
  { 120, ST_WATER, 121 }, { 133, ST_WATER, 134 }, { 133, ST_THUNDER, 135 }, { 133, ST_FIRE, 136 },
};

int16_t stoneEvolution(int16_t dex, uint8_t st) {
  for (const auto &e : STONE_EVO)
    if (e.dex == dex && e.stone == st) return e.to;
  return 0;
}

bool Pet::canStoneEvolve(uint8_t st) const {
  if (isEgg() || sleeping || ceremony != CER_NONE || away() || st >= ST_COUNT || !stones[st]) return false;
  if (!stoneEvolution(speciesId, st)) return false;
  return level() >= (uint16_t)STONE_MIN_LEVEL && stageLeftMinutes(STONE_STAGE_MINUTES) == 0 && lowestStat() >= 40;
}

bool Pet::canStoneEvolve() const { return stoneToOffer() >= 0; }

bool Pet::wantStoneButton() const {
  return canStoneEvolve() && (!canEvolveNow() || speciesId == DEX_EEVEE) && level() > evoDeclinedLv;
}

int8_t Pet::stoneToOffer() const {
  for (uint8_t st = 0; st < ST_COUNT; st++)
    if (canStoneEvolve(st)) return (int8_t)st;
  return -1;
}

bool Pet::evolveWithStone(uint8_t st) {
  if (!canStoneEvolve(st)) return false;
  stones[st]--;
  becomes(stoneEvolution(speciesId, st));
  return true;
}

int8_t Pet::miniStone(uint8_t game, bool worthy) {
  if (!worthy || game >= MG_COUNT || isEgg() || ceremony != CER_NONE) return -1;
  const uint32_t d = today();
  if (d != stoneDay) {
    stoneDay = d;
    stoneGames = 0;
  }
  if (stoneGames & (1 << game)) return -1;
  uint8_t room[ST_COUNT], n = 0;
  for (uint8_t st = 0; st < ST_COUNT; st++)
    if (stones[st] < STONE_MAX) room[n++] = st;
  if (!n) return -1;  // the bag is full
  stoneGames |= 1 << game;
  const uint8_t st = room[random(n)];
  stones[st]++;
  save();
  return (int8_t)st;
}

bool Pet::canTrip() const {
  return !isEgg() && !sleeping && ceremony == CER_NONE && !away() && !tripReport && lastSeenEpoch &&
         energy >= 50 && fullness >= 40;
}

bool Pet::startTrip(uint8_t place, uint8_t choice) {
  if (!canTrip() || place > 5 || choice >= TRIP_CHOICES) return false;
  tripPlace = place;
  tripHours = TRIP_HOURS[choice];
  tripBack = lastSeenEpoch + tripHours * 3600UL;
  poops = 0;  // it leaves its corner clean behind
  registerCare();
  save();
  return true;
}

// Home: a stone more likely the longer the trip (30%, 70%, always), one to
// three species met in its biome, some speed, and it comes back tired and hungry.
bool Pet::recallTrip() {
  if (!away()) return false;
  const uint32_t len = tripHours * 3600UL, start = tripBack - len;
  const uint32_t gone = lastSeenEpoch > start ? lastSeenEpoch - start : 0;
  endTrip(gone >= len ? 1000 : (uint16_t)(gone * 1000ULL / len));
  return true;
}

void Pet::endTrip(uint16_t share) {
  const uint8_t k = tripHours >= 8 ? 2 : tripHours >= 3 ? 1 : 0;
  static const uint8_t STONE_PCT[3] = { 30, 70, 100 }, TRAIN[3] = { 1, 3, 6 }, TIRE[3] = { 20, 30, 40 };
  if (share > 1000) share = 1000;
  const auto part = [share](uint8_t full) { return (uint8_t)(full * share / 1000); };
  TripLoot l;
  l.place = tripPlace;
  l.hours = tripHours;
  if ((uint8_t)random(100) < part(STONE_PCT[k])) {
    uint8_t room[ST_COUNT], n = 0;
    for (uint8_t st = 0; st < ST_COUNT; st++)
      if (stones[st] < STONE_MAX) room[n++] = st;
    if (n) {
      l.stone = (int8_t)room[random(n)];
      stones[l.stone]++;
    }
  }
  const uint8_t kinds = part(k + 1);
  for (uint8_t i = 0; i < kinds; i++) {
    const int16_t d = battle::wildPick(tripPlace, level(), (uint32_t)random(0x7FFFFFFF));
    bool dup = !d;
    for (uint8_t j = 0; j < i && !dup; j++) dup = l.seen[j] == d;
    if (dup) continue;
    l.seen[i] = d;
    markSeen(d);
  }
  const uint8_t before = trSpe;
  trSpe = trSpe + part(TRAIN[k]) > 100 ? 100 : trSpe + part(TRAIN[k]);
  l.trained = trSpe - before;
  energy = dropTo(energy, part(TIRE[k]), 10);
  fullness = dropTo(fullness, part(TIRE[k] - 5), 15);
  tripLoot = l;
  tripBack = 0;
  tripReport = true;
  addBond(3);
  diaryAdd(DK_TRIP, tripPlace);
  save();
}

bool Pet::birthdayDue() const {
  return !isEgg() && !sleeping && ceremony == CER_NONE && !away() && ageDays() > birthdays;
}

bool Pet::blowCandles() {
  if (!birthdayDue()) return false;
  birthdays = ageDays();
  joy = clamp100(joy + 20);
  heartUntil = millis() + HEART_MS;
  addBond(5);
  diaryAdd(DK_BIRTHDAY, birthdays);
  registerCare();
  save();
  return true;
}

bool Pet::danceReward() {
  if (isEgg() || sleeping || ceremony != CER_NONE || away()) return false;
  const uint32_t d = today();
  if (d != danceDay) {
    danceDay = d;
    dances = 0;
  }
  if (dances >= DANCE_PER_DAY) return false;
  dances++;
  joy = clamp100(joy + 6);
  heartUntil = millis() + HEART_MS;
  addBond(1);
  registerCare();
  pendingSave = true;
  return true;
}

void Pet::feed() {
  feedBerry(0);
}

void Pet::feedBerry(uint8_t color) {
  if (ceremony != CER_NONE || away()) return;
  if (isEgg() || sleeping) return;
  if (lovesBerry(color)) {
    fullness = clamp100(fullness + 35);
    joy = clamp100(joy + 10);
    heartUntil = millis() + HEART_MS;  // "le encanta!"
    if (!berryKnown) diaryAdd(DK_BERRY, color);
    berryKnown = true;                 // descubierto: se muestra en la ficha
    addBond(2);
  } else {
    fullness = clamp100(fullness + 25);
  }
  if (nature == NAT_GLUTTON) joy = clamp100(joy + 5);  // food is its joy
  eatUntil = millis() + EAT_ANIM_MS;
  registerCare();
  save();
}

void Pet::feedCandy() {
  if (ceremony != CER_NONE || away()) return;
  if (isEgg() || sleeping) return;
  fullness = clamp100(fullness + 10);
  joy = clamp100(joy + (nature == NAT_GLUTTON ? 17 : 12));
  weight = clamp100(weight + 12);  // las chuches pasan factura
  eatUntil = millis() + EAT_ANIM_MS;
  registerCare();
  save();
}

void Pet::playResult(uint16_t fullScore) {
  if (ceremony != CER_NONE || isEgg()) return;
  // el record guarda la puntuacion entera; las recompensas, topadas a 255 como antes (#48)
  playReward(fullScore > 255 ? 255 : (uint8_t)fullScore);
  if (fullScore > gameHi) {  // nuevo record
    gameHi = fullScore;
    if (fullScore >= 10) diaryAdd(DK_GAME_HI, fullScore);
  }
  save();
}

bool Pet::miniResult(uint8_t game, uint16_t score, uint8_t effort, uint8_t food) {
  if (ceremony != CER_NONE || isEgg() || away() || game >= MG_COUNT) return false;
  playReward(effort, game == MG_BALLOON ? &trDef : game == MG_RESCUE ? &trAtk : &trSpe);
  fullness = clamp100(fullness + food);
  bool best = false;
  if (game == MG_RACE || game == MG_RESCUE) {  // the quickest win: lower is better, and 0 is a loss
    uint16_t &quickest = game == MG_RACE ? raceBest : rescueBest;
    best = score && (!quickest || score < quickest);
    if (best) quickest = score;
  } else {
    uint16_t &hi = game == MG_MOLE ? moleHi : game == MG_CATCH ? catchHi : balloonHi;
    best = score > hi;
    if (best) hi = score;
  }
  save();
  return best;
}

void Pet::playReward(uint8_t score, uint8_t *train) {
  // jugar entrena la velocidad, and a playful one learns from it a quarter faster
  uint8_t &tr = train ? *train : trSpe;
  uint16_t v = tr + (nature == NAT_PLAYFUL ? score / 4 : score / 5);
  tr = v > 100 ? 100 : (uint8_t)v;
  joy = clamp100(joy + 5 + (score > 15 ? 30 : score * 2) + (nature == NAT_PLAYFUL ? 10 : 0));
  energy = dropTo(energy, 10 + score / 2, 5);
  fullness = dropTo(fullness, 5, 5);
  int burn = (int)weight - score * 2;  // el ejercicio quema peso
  weight = burn > 0 ? burn : 0;
  if (score >= 5) heartUntil = millis() + HEART_MS;
  addBond(2);
  registerCare();
}

// saco de entrenamiento: los golpes entrenan la fuerza. Devuelve la subida.
uint8_t Pet::trainStrength(uint16_t hits) {
  if (ceremony != CER_NONE || isEgg()) return 0;
  // ~4 golpes = 1 punto de entrenamiento (3 for a glutton, who has the build for it)
  uint16_t raw = hits / (nature == NAT_GLUTTON ? 3 : 4);
  uint8_t gain = raw > 18 ? 18 : (uint8_t)raw;  // tope por sesion: la FUE se forja a fuego lento
  uint8_t antes = trAtk;
  uint16_t v = (uint16_t)trAtk + gain;
  trAtk = v > 100 ? 100 : (uint8_t)v;
  gain = trAtk - antes;             // lo que de verdad entro: al topar en 100 la
                                    // pantalla anunciaba +18 aunque cupieran menos
  energy = dropTo(energy, 12, 5);   // cansa
  fullness = dropTo(fullness, 5, 5);
  int burn = (int)weight - hits / 3;  // tambien quema peso
  weight = burn > 0 ? burn : 0;
  joy = clamp100(joy + 6);
  if (hits >= 20) heartUntil = millis() + HEART_MS;
  if (hits > strHi) {               // record de golpes
    strHi = hits;
    if (hits >= 20) diaryAdd(DK_SACK_HI, hits);
  }
  addBond(2);
  registerCare();
  save();
  return gain;
}

// The shield game: about four blocks make a point of training, as with the bag.
uint8_t Pet::trainDefense(uint16_t blocks) {
  if (ceremony != CER_NONE || isEgg()) return 0;
  uint16_t raw = blocks / 4;
  uint8_t gain = raw > 18 ? 18 : (uint8_t)raw;
  uint8_t before = trDef;
  uint16_t v = (uint16_t)trDef + gain;
  trDef = v > 100 ? 100 : (uint8_t)v;
  gain = trDef - before;
  energy = dropTo(energy, 12, 5);
  fullness = dropTo(fullness, 5, 5);
  joy = clamp100(joy + 6);
  if (blocks >= 20) heartUntil = millis() + HEART_MS;
  if (blocks > shieldHi) {
    shieldHi = blocks;
    if (blocks >= 15) diaryAdd(DK_SHIELD_HI, blocks);
  }
  addBond(2);
  registerCare();
  save();
  return gain;
}

bool Pet::battleEnd(bool won, int16_t wildDex, uint8_t focus) {
  if (ceremony != CER_NONE || isEgg() || sleeping || away()) return false;
  const bool newFoe = !isSeen(wildDex);
  markSeen(wildDex);
  energy = dropTo(energy, 8, 5);
  fullness = dropTo(fullness, 4, 5);
  if (won) {
    if (trAtk < 100) trAtk++;
    if (trDef < 100) trDef++;
    if (trSpe < 100) trSpe++;
    uint8_t *tr = focus == TF_ATK ? &trAtk : focus == TF_DEF ? &trDef : focus == TF_SPE ? &trSpe : nullptr;
    if (tr) *tr = *tr > 98 ? 100 : *tr + 2;
    joy = clamp100(joy + 15);
    if (wins < 65535) wins++;
    heartUntil = millis() + HEART_MS;
    if (newFoe) diaryAdd(DK_WIN, (uint16_t)wildDex);
    addBond(3);
  }
  registerCare();
  save();
  return true;
}

void Pet::markSeen(int16_t dex) {
  if (dex >= 1 && dex <= 151) dexSeen[(dex - 1) >> 3] |= (1 << ((dex - 1) & 7));
}

void Pet::feelWeather(int8_t feel, uint8_t kind) {
  weatherFeel = feel;
  if (isEgg() || sleeping || ceremony != CER_NONE || kind < 2 || kind > 7) return;
  if (weatherSeen & (1 << kind)) return;
  weatherSeen |= 1 << kind;  // rain, snow or a storm, the first time it is out in it
  diaryAdd(DK_WEATHER, kind);
  pendingSave = true;
}

void Pet::diaryAdd(uint8_t kind, uint16_t arg) {
  uint8_t n = diaryCount();
  if (n == DIARY_LEN) {  // full: the oldest line goes
    memmove(diary, diary + 1, sizeof(DiaryEntry) * (DIARY_LEN - 1));
    n--;
  }
  diary[n].when = lastSeenEpoch;
  diary[n].kind = kind;
  diary[n].pad = 0;
  diary[n].arg = arg;
}

void Pet::fameAdd(uint8_t end) {
  uint8_t n = fameCount();
  if (n == FAME_LEN) {  // full: the oldest goes
    memmove(fame, fame + 1, sizeof(FameEntry) * (FAME_LEN - 1));
    n--;
  }
  FameEntry &f = fame[n];
  f = {};
  f.when = lastSeenEpoch;
  f.dex = speciesId;
  f.level = level();
  f.days = ageDays();
  f.gen = generation;
  f.end = end;
  f.shiny = shiny;
  for (uint16_t m = medals; m; m &= m - 1) f.medals++;
  strncpy(f.nick, nick, sizeof(f.nick) - 1);
}

uint8_t Pet::fameCount() const {
  uint8_t n = 0;
  while (n < FAME_LEN && fame[n].dex > 0) n++;
  return n;
}

const FameEntry *Pet::fameAt(uint8_t n) const { return n < fameCount() ? &fame[n] : nullptr; }

bool Pet::leagueWin(uint8_t leader) {
  if (leader >= 8 || isEgg() || ceremony != CER_NONE || away()) return false;
  if ((badges & (1 << leader)) || (leader && !(badges & (1 << (leader - 1))))) return false;
  badges |= 1 << leader;
  diaryAdd(DK_BADGE, leader);
  joy = clamp100(joy + 20);
  addBond(5);
  save();
  return true;
}

uint8_t Pet::diaryCount() const {
  uint8_t n = 0;
  while (n < DIARY_LEN && diary[n].kind != DK_NONE) n++;
  return n;
}

const DiaryEntry *Pet::diaryAt(uint8_t n) const {
  return n < diaryCount() ? &diary[n] : nullptr;
}

void Pet::play() {
  if (ceremony != CER_NONE || away()) return;
  if (isEgg() || sleeping) return;
  joy = clamp100(joy + 25);
  energy = clamp100(energy - 10);
  fullness = clamp100(fullness - 5);
  heartUntil = millis() + HEART_MS;
  addBond(2);
  registerCare();
  save();
}

void Pet::toggleLight() {
  if (ceremony != CER_NONE || away()) return;
  if (isEgg()) return;
  sleeping = !sleeping;
  save();
}

void Pet::clean() {
  if (ceremony != CER_NONE || away()) return;
  poops = 0;
  hygiene = 100;
  if (nature == NAT_VAIN && !isEgg()) joy = clamp100(joy + 15);  // it loves being clean
  addBond(1);
  registerCare();
  save();
}

void Pet::caress() {
  if (ceremony != CER_NONE || away()) return;
  if (isEgg() || sleeping) return;
  joy = clamp100(joy + 5);
  heartUntil = millis() + HEART_MS;
  addBond(1);
  registerCare();
}

void Pet::eggTap() {
  if (!isEgg()) return;
  if (++eggTaps >= 3) hatch();
  else save();
}

PetMood Pet::mood() const {
  if (sleeping) return MOOD_SLEEPING;
  if (eating()) return MOOD_EATING;
  if (lowestStat() < 25) return MOOD_SAD;
  return MOOD_HAPPY;
}

void Pet::save() {
  ticksSinceSave = 0;
  pendingSave = false;
  prefs.putUChar("full", fullness);
  prefs.putUChar("joy", joy);
  prefs.putUChar("ene", energy);
  prefs.putUChar("hyg", hygiene);
  prefs.putUChar("poop", poops);
  prefs.putUChar("wgt", weight);
  prefs.putUChar("gatk", geneAtk);
  prefs.putUChar("gdef", geneDef);
  prefs.putUChar("gspe", geneSpe);
  prefs.putUChar("tatk", trAtk);
  prefs.putUChar("tdef", trDef);
  prefs.putUChar("tspe", trSpe);
  prefs.putBool("bk", berryKnown);
  prefs.putBool("shy", shiny);
  prefs.putBool("eshy", eggShiny);
  prefs.putBool("stpk", starterPick);
  prefs.putBytes("dexsh", dexShinyReg, sizeof(dexShinyReg));
  prefs.putUInt("age", ageMinutes);
  prefs.putShort("dexn", speciesId);
  prefs.putShort("eggT2", eggTarget);
  prefs.putUChar("crack", eggTaps);
  prefs.putUChar("mist", careMistakes);
  prefs.putUInt("stst", stageStartMin);
  prefs.putUChar("stmi", stageMistakes);
  prefs.putBool("sleep", sleeping);
  prefs.putUChar("lend", lastEnd);
  if (lastSeenEpoch) prefs.putUInt("seen", lastSeenEpoch);
  prefs.putBytes("dexreg", dexReg, sizeof(dexReg));
  prefs.putUShort("strk", streak);
  prefs.putUShort("bstrk", bestStreak);
  prefs.putUInt("cday", lastCareDay);
  prefs.putUChar("bond", bond);
  prefs.putUShort("medal", medals);
  prefs.putUShort("tmedal", totalMedals);
  prefs.putUShort("mstone", lastMilestone);
  prefs.putUShort("ghi", gameHi);
  prefs.putUShort("shi", strHi);
  prefs.putString("nick", nick);
  prefs.putUShort("dhi", shieldHi);
  prefs.putUShort("rbest2", raceBest);
  prefs.putUShort("rsbest", rescueBest);
  prefs.putUShort("mhi", moleHi);
  prefs.putUShort("chi", catchHi);
  prefs.putUShort("bhi", balloonHi);
  prefs.putBytes("stones", stones, sizeof(stones));
  prefs.putUChar("stg", stoneGames);
  prefs.putUInt("stday", stoneDay);
  prefs.putUChar("tplace", tripPlace);
  prefs.putUChar("thours", tripHours);
  prefs.putUInt("tback", tripBack);
  prefs.putBool("trep", tripReport);
  prefs.putBytes("tloot", &tripLoot, sizeof(tripLoot));
  prefs.putUShort("bday", birthdays);
  prefs.putUChar("dance", dances);
  prefs.putUInt("dday", danceDay);
  prefs.putUChar("natr", nature);
  prefs.putUShort("wins", wins);
  prefs.putUChar("wseen", weatherSeen);
  prefs.putBytes("dexseen", dexSeen, sizeof(dexSeen));
  prefs.putBytes("diary", diary, sizeof(diary));
  prefs.putUShort("gen", generation);
  prefs.putUChar("badges", badges);
  prefs.putBytes("fame", fame, sizeof(fame));
  prefs.putBytes("heir", &heir, sizeof(heir));
}

void Pet::load() {
  fullness = prefs.getUChar("full", 80);
  joy = prefs.getUChar("joy", 80);
  energy = prefs.getUChar("ene", 80);
  hygiene = prefs.getUChar("hyg", 100);
  poops = prefs.getUChar("poop", 0);
  weight = prefs.getUChar("wgt", 0);
  geneAtk = prefs.getUChar("gatk", 0);
  geneDef = prefs.getUChar("gdef", 0);
  geneSpe = prefs.getUChar("gspe", 0);
  if (geneAtk == 0) {  // mascota anterior a los genes: tirada unica ahora
    geneAtk = 90 + random(21);
    geneDef = 90 + random(21);
    geneSpe = 90 + random(21);
  }
  trAtk = prefs.getUChar("tatk", 0);
  trDef = prefs.getUChar("tdef", 0);
  trSpe = prefs.getUChar("tspe", 0);
  berryKnown = prefs.getBool("bk", false);
  shiny = prefs.getBool("shy", false);
  eggShiny = prefs.getBool("eshy", false);
  starterPick = prefs.getBool("stpk", false);
  prefs.getBytes("dexsh", dexShinyReg, sizeof(dexShinyReg));
  ageMinutes = prefs.getUInt("age", 0);
  if (prefs.isKey("dexn")) {
    speciesId = prefs.getShort("dexn", -1);
    eggTarget = prefs.getShort("eggT2", 4);
  } else {
    // migracion desde la version con indices de flash (0-8)
    static const uint8_t OLD2DEX[9] = { 4, 5, 6, 1, 2, 3, 7, 8, 9 };
    int8_t old = prefs.getChar("spec", -1);
    speciesId = (old >= 0 && old < 9) ? OLD2DEX[old] : -1;
    int8_t oldT = prefs.getChar("eggT", 0);
    eggTarget = (oldT >= 0 && oldT < 9) ? OLD2DEX[oldT] : 4;
  }
  eggTaps = prefs.getUChar("crack", 0);
  careMistakes = prefs.getUChar("mist", 0);
  // a save from before stages: the current form starts its stage now
  stageStartMin = prefs.getUInt("stst", ageMinutes);
  stageMistakes = prefs.getUChar("stmi", careMistakes);
  if (stageStartMin > ageMinutes) stageStartMin = ageMinutes;
  sleeping = prefs.getBool("sleep", false);
  lastEnd = prefs.getUChar("lend", CER_NONE);
  prefs.getBytes("dexreg", dexReg, sizeof(dexReg));
  streak = prefs.getUShort("strk", 0);
  bestStreak = prefs.getUShort("bstrk", 0);
  lastCareDay = prefs.getUInt("cday", 0);
  bond = prefs.getUChar("bond", 0);
  medals = prefs.getUShort("medal", 0);
  totalMedals = prefs.getUShort("tmedal", 0);
  lastMilestone = prefs.getUShort("mstone", 0);
  gameHi = prefs.getUShort("ghi", 0);
  strHi = prefs.getUShort("shi", 0);
  prefs.getString("nick", nick, sizeof(nick));
  shieldHi = prefs.getUShort("dhi", 0);
  // "rbest2": the times of the straight race, which the lap race's ("rbest") do not compare with
  raceBest = prefs.getUShort("rbest2", 0);
  rescueBest = prefs.getUShort("rsbest", 0);
  moleHi = prefs.getUShort("mhi", 0);
  catchHi = prefs.getUShort("chi", 0);
  balloonHi = prefs.getUShort("bhi", 0);
  prefs.getBytes("stones", stones, sizeof(stones));
  for (uint8_t &s : stones)
    if (s > STONE_MAX) s = STONE_MAX;
  stoneGames = prefs.getUChar("stg", 0);
  stoneDay = prefs.getUInt("stday", 0);
  tripPlace = prefs.getUChar("tplace", 0);
  tripHours = prefs.getUChar("thours", 0);
  tripBack = prefs.getUInt("tback", 0);
  tripReport = prefs.getBool("trep", false);
  prefs.getBytes("tloot", &tripLoot, sizeof(tripLoot));
  // a pet from before birthdays starts counting from today, not with a backlog of them
  birthdays = prefs.isKey("bday") ? prefs.getUShort("bday", 0) : ageDays();
  dances = prefs.getUChar("dance", 0);
  danceDay = prefs.getUInt("dday", 0);
  // a pet from before natures gets its own now, once, like the genes above
  nature = prefs.isKey("natr") ? prefs.getUChar("natr", NAT_CALM) : (uint8_t)random(NAT_COUNT);
  if (nature >= NAT_COUNT) nature = NAT_CALM;
  wins = prefs.getUShort("wins", 0);
  weatherSeen = prefs.getUChar("wseen", 0);
  prefs.getBytes("dexseen", dexSeen, sizeof(dexSeen));
  prefs.getBytes("diary", diary, sizeof(diary));
  generation = prefs.getUShort("gen", 1);
  badges = prefs.getUChar("badges", 0);
  prefs.getBytes("fame", fame, sizeof(fame));
  prefs.getBytes("heir", &heir, sizeof(heir));
  // siembra: la mascota actual cuenta como criada (guardados antiguos)
  if (speciesId >= 1) registerSpecies(speciesId);
}

// ---------- the save as text (a copy on the SD card) ----------

static const char SAVE_HEADER[] = "TamaPoke save 1";

// Every field of the save under its NVS key, for exportSave() and importSave().
// "seen" (the clock) is left out on purpose: restoring a copy must not age the
// pet. save() and load() keep their own lists, with their defaults and
// migrations; test_pet checks that this one names every key save() writes.
template <class V> void Pet::saveFields(V &v) {
  v.num("full", fullness);
  v.num("joy", joy);
  v.num("ene", energy);
  v.num("hyg", hygiene);
  v.num("poop", poops);
  v.num("wgt", weight);
  v.num("gatk", geneAtk);
  v.num("gdef", geneDef);
  v.num("gspe", geneSpe);
  v.num("tatk", trAtk);
  v.num("tdef", trDef);
  v.num("tspe", trSpe);
  v.num("bk", berryKnown);
  v.num("shy", shiny);
  v.num("eshy", eggShiny);
  v.num("stpk", starterPick);
  v.bytes("dexsh", dexShinyReg, sizeof(dexShinyReg));
  v.num("age", ageMinutes);
  v.num("dexn", speciesId);
  v.num("eggT2", eggTarget);
  v.num("crack", eggTaps);
  v.num("mist", careMistakes);
  v.num("stst", stageStartMin);
  v.num("stmi", stageMistakes);
  v.num("sleep", sleeping);
  v.num("lend", lastEnd);
  v.bytes("dexreg", dexReg, sizeof(dexReg));
  v.num("strk", streak);
  v.num("bstrk", bestStreak);
  v.num("cday", lastCareDay);
  v.num("bond", bond);
  v.num("medal", medals);
  v.num("tmedal", totalMedals);
  v.num("mstone", lastMilestone);
  v.num("ghi", gameHi);
  v.num("shi", strHi);
  v.str("nick", nick, sizeof(nick));
  v.num("dhi", shieldHi);
  v.num("rbest2", raceBest);
  v.num("rsbest", rescueBest);
  v.num("mhi", moleHi);
  v.num("chi", catchHi);
  v.num("bhi", balloonHi);
  v.bytes("stones", stones, sizeof(stones));
  v.num("stg", stoneGames);
  v.num("stday", stoneDay);
  v.num("tplace", tripPlace);
  v.num("thours", tripHours);
  v.num("tback", tripBack);
  v.num("trep", tripReport);
  v.bytes("tloot", &tripLoot, sizeof(tripLoot));
  v.num("bday", birthdays);
  v.num("dance", dances);
  v.num("dday", danceDay);
  v.num("natr", nature);
  v.num("wins", wins);
  v.num("wseen", weatherSeen);
  v.bytes("dexseen", dexSeen, sizeof(dexSeen));
  v.bytes("diary", diary, sizeof(diary));
  v.num("gen", generation);
  v.num("badges", badges);
  v.bytes("fame", fame, sizeof(fame));
  v.bytes("heir", &heir, sizeof(heir));
}

namespace {

struct SaveWriter {
  char *out;
  size_t cap, len = 0;
  bool ok = true;
  SaveWriter(char *o, size_t c) : out(o), cap(c) {}
  void put(const char *fmt, ...) {
    if (!ok) return;
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(out + len, cap - len, fmt, ap);
    va_end(ap);
    if (n < 0 || (size_t)n >= cap - len) ok = false;
    else len += (size_t)n;
  }
  template <class T> void num(const char *k, T &x) { put("%s=%lld\n", k, (long long)x); }
  void bytes(const char *k, const void *p, size_t n) {
    put("%s=", k);
    for (size_t i = 0; i < n; i++) put("%02x", ((const uint8_t *)p)[i]);
    put("\n");
  }
  void str(const char *k, const char *s, size_t) { put("%s=%s\n", k, s); }
};

// Finds each key's line in a copy. With `apply` false it only checks the values;
// with it true it also stores them.
struct SaveReader {
  const char *text;
  bool apply;
  bool ok = true;
  SaveReader(const char *t, bool a) : text(t), apply(a) {}

  // the value after "key=" on the key's own line, and its length; null if absent
  const char *find(const char *k, size_t &len) const {
    const size_t kl = strlen(k);
    for (const char *p = text; p && *p;) {
      const char *eol = strchr(p, '\n');
      const size_t ll = eol ? (size_t)(eol - p) : strlen(p);
      if (ll > kl && strncmp(p, k, kl) == 0 && p[kl] == '=') {
        len = ll - kl - 1;
        if (len && p[kl + 1 + len - 1] == '\r') len--;
        return p + kl + 1;
      }
      p = eol ? eol + 1 : nullptr;
    }
    return nullptr;
  }
  static bool parseInt(const char *v, size_t n, long long &out) {
    if (!n || n > 20) return false;
    size_t i = 0;
    bool neg = v[0] == '-';
    if (neg) i = 1;
    if (i == n) return false;
    long long x = 0;
    for (; i < n; i++) {
      if (v[i] < '0' || v[i] > '9') return false;
      x = x * 10 + (v[i] - '0');
    }
    out = neg ? -x : x;
    return true;
  }
  template <class T> void num(const char *k, T &x) {
    size_t n;
    const char *v = find(k, n);
    if (!v) return;
    long long val;
    if (!parseInt(v, n, val) || val < (long long)std::numeric_limits<T>::min() ||
        val > (long long)std::numeric_limits<T>::max()) {
      ok = false;
      return;
    }
    if (apply) x = (T)val;
  }
  void num(const char *k, bool &x) {
    size_t n;
    const char *v = find(k, n);
    if (!v) return;
    if (n != 1 || (v[0] != '0' && v[0] != '1')) {
      ok = false;
      return;
    }
    if (apply) x = v[0] == '1';
  }
  static int hexDigit(char c) {
    return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10
         : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
  }
  void bytes(const char *k, void *p, size_t size) {
    size_t n;
    const char *v = find(k, n);
    if (!v) return;
    if (n != size * 2) {
      ok = false;
      return;
    }
    for (size_t i = 0; i < n; i++)
      if (hexDigit(v[i]) < 0) {
        ok = false;
        return;
      }
    if (apply)
      for (size_t i = 0; i < size; i++)
        ((uint8_t *)p)[i] = (uint8_t)(hexDigit(v[2 * i]) << 4 | hexDigit(v[2 * i + 1]));
  }
  void str(const char *k, char *s, size_t cap) {
    size_t n;
    const char *v = find(k, n);
    if (!v) return;
    if (n >= cap) {
      ok = false;
      return;
    }
    for (size_t i = 0; i < n; i++)
      if ((unsigned char)v[i] < 0x20) {
        ok = false;
        return;
      }
    if (apply) {
      memcpy(s, v, n);
      s[n] = 0;
    }
  }
};

bool isSaveCopy(const char *text) {
  const size_t hl = sizeof(SAVE_HEADER) - 1;
  return text && strncmp(text, SAVE_HEADER, hl) == 0 && (text[hl] == '\n' || text[hl] == '\r');
}

}  // namespace

size_t Pet::exportSave(char *out, size_t cap) {
  if (!out || cap == 0) return 0;
  SaveWriter w(out, cap);
  w.put("%s\n", SAVE_HEADER);
  saveFields(w);
  if (!w.ok) {
    out[0] = 0;
    return 0;
  }
  return w.len;
}

bool Pet::importSave(const char *text) {
  if (!isSaveCopy(text)) return false;
  size_t n;
  SaveReader check(text, false);
  if (!check.find("dexn", n) || !check.find("age", n)) return false;
  saveFields(check);
  if (!check.ok) return false;
  check.apply = true;  // the checks passed: now the values go in
  saveFields(check);
  if (speciesId < -1 || speciesId == 0 || speciesId > 151) speciesId = -1;
  // a copy from before stages: the current form starts its stage now
  if (!check.find("stst", n) || stageStartMin > ageMinutes) stageStartMin = ageMinutes;
  if (!check.find("stmi", n) || stageMistakes > careMistakes) stageMistakes = careMistakes;
  if (nature >= NAT_COUNT) nature = NAT_CALM;
  // whatever was on screen belonged to the pet being replaced
  ceremony = CER_NONE;
  adoptDex = 0;
  ceremonyUntil = eatUntil = heartUntil = evolveUntil = 0;
  medalUntil = milestoneUntil = 0;
  newMedal = 0;
  prevSpeciesId = -1;
  neglectTicks = 0;
  goodTicks = 0;
  mistakeCooldown = 0;
  evoDeclinedLv = 0;
  farDeclinedAge = 0;
  weatherFeel = WF_NONE;
  prefs.putBool("init", true);
  if (speciesId >= 1) registerSpecies(speciesId);
  save();
  return true;
}

bool Pet::peekSave(const char *text, int16_t &dex, uint16_t &lv, char *nickOut, size_t cap) {
  if (!isSaveCopy(text)) return false;
  SaveReader r(text, true);
  int16_t d = -2;
  uint32_t age = 0;
  char nk[12] = "";
  r.num("dexn", d);
  r.num("age", age);
  r.str("nick", nk, sizeof(nk));
  if (!r.ok || d == -2) return false;
  dex = d;
  const uint32_t l = 1 + age / MINUTES_PER_LEVEL;
  lv = l > 999 ? 999 : (uint16_t)l;
  if (nickOut && cap) {
    strncpy(nickOut, nk, cap - 1);
    nickOut[cap - 1] = 0;
  }
  return true;
}
