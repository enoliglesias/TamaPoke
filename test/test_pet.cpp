// Tests de la logica de la mascota (pet.cpp) sobre los shims del host.
#include "framework.h"
#include "shim/Arduino.h"
#include "../pet.h"
#include "../dex.h"
#include <string.h>

// ---------------------------------------------------------------- helpers
static void advance(Pet &p, uint32_t minutes) {
  for (uint32_t i = 0; i < minutes; i++) {
    mockAdvanceMillis(PET_TICK_MS);
    p.update(millis());
  }
}

// mascota recien eclosionada de la especie pedida, con la NVS limpia
static void makePet(Pet &p, int16_t dex) {
  mockNvsReset();
  mockSetMillis(0);
  p.begin();
  if (p.awaitingStarter()) p.chooseStarter(dex);
  p.eggTap();
  p.eggTap();
  p.eggTap();  // 3 toques = eclosion inmediata
}

static void setStats(Pet &p, uint8_t f, uint8_t j, uint8_t e, uint8_t h) {
  p.fullness = f; p.joy = j; p.energy = e; p.hygiene = h;
}

// ---------------------------------------------------------------- huevo
TEST(egg, primera_partida_pide_inicial) {
  mockNvsReset();
  Pet p;
  p.begin();
  CHECK(p.isEgg());
  CHECK(p.awaitingStarter());
  CHECK_EQ(p.eggCracks(), (uint8_t)0);
  CHECK_EQ(p.registeredCount(), (uint16_t)0);
  CHECK_EQ(p.ageMinutes, (uint32_t)0);
}

// regresion v1.3: el huevo eclosionaba solo a los 3 min mientras el jugador
// aun estaba eligiendo inicial, y se perdia la eleccion
TEST(egg, no_eclosiona_mientras_se_elige_inicial) {
  mockNvsReset();
  Pet p;
  p.begin();
  CHECK(p.awaitingStarter());
  advance(p, 600);  // 10 horas de juego
  CHECK_MSG(p.isEgg(), "el huevo NO debe eclosionar durante la eleccion");
  CHECK_EQ(p.ageMinutes, (uint32_t)0);
  p.chooseStarter(7);
  CHECK(!p.awaitingStarter());
  advance(p, 3);
  CHECK(!p.isEgg());
  CHECK_EQ(p.speciesId, (int16_t)7);
}

TEST(egg, eclosiona_sola_a_los_3_minutos) {
  mockNvsReset();
  Pet p;
  p.begin();
  p.chooseStarter(1);
  advance(p, 2);
  CHECK(p.isEgg());
  advance(p, 1);
  CHECK(!p.isEgg());
  CHECK_EQ(p.speciesId, (int16_t)1);
}

TEST(egg, tres_toques_eclosionan) {
  mockNvsReset();
  Pet p;
  p.begin();
  p.chooseStarter(4);
  p.eggTap();
  CHECK_EQ(p.eggCracks(), (uint8_t)1);
  CHECK(p.isEgg());
  p.eggTap();
  CHECK_EQ(p.eggCracks(), (uint8_t)2);
  CHECK(p.isEgg());
  p.eggTap();
  CHECK(!p.isEgg());
  CHECK_EQ(p.speciesId, (int16_t)4);
}

TEST(egg, eclosionar_sortea_genes_y_resetea_al_individuo) {
  Pet p;
  makePet(p, 4);
  CHECK_RANGE(p.geneAtk, 90, 110);
  CHECK_RANGE(p.geneDef, 90, 110);
  CHECK_RANGE(p.geneSpe, 90, 110);
  CHECK_EQ(p.trAtk, (uint8_t)0);
  CHECK_EQ(p.trDef, (uint8_t)0);
  CHECK_EQ(p.trSpe, (uint8_t)0);
  CHECK_EQ(p.bond, (uint8_t)0);
  CHECK_EQ(p.berryKnown, false);
  CHECK_STREQ(p.nick, "");
  CHECK_MSG(p.isRegistered(4), "criar = registrar en la pokedex");
  CHECK_EQ(p.registeredCount(), (uint16_t)1);
}

TEST(egg, tocar_huevo_no_hace_nada_si_ya_eclosiono) {
  Pet p;
  makePet(p, 4);
  uint8_t cracks = p.eggCracks();
  p.eggTap();
  CHECK_EQ(p.eggCracks(), cracks);
  CHECK_EQ(p.speciesId, (int16_t)4);
}

TEST(egg, rareza_del_huevo_es_valida) {
  mockNvsReset();
  Pet p;
  p.begin();
  CHECK_RANGE(p.eggRarity(), (uint8_t)R_COMUN, (uint8_t)R_LEGENDARIO);
}

// ---------------------------------------------------------------- comida
TEST(feed, baya_normal_sube_25_y_topa_en_100) {
  Pet p;
  makePet(p, 4);
  p.fullness = 50;
  uint8_t notLoved = (uint8_t)((p.speciesId + 1) % 3);
  p.feedBerry(notLoved);
  CHECK_EQ(p.fullness, (uint8_t)75);
  p.feedBerry(notLoved);
  CHECK_EQ(p.fullness, (uint8_t)100);  // 100 en vez de 105
}

TEST(feed, baya_favorita_sube_mas_y_da_corazon) {
  Pet p;
  makePet(p, 4);  // 4 % 3 == 1 -> le gusta la azul
  CHECK(p.lovesBerry(1));
  CHECK(!p.lovesBerry(0));
  CHECK(!p.lovesBerry(2));
  p.fullness = 10;
  p.joy = 10;
  p.feedBerry(1);
  CHECK_EQ(p.fullness, (uint8_t)45);
  CHECK_EQ(p.joy, (uint8_t)20);
  CHECK(p.berryKnown);
  CHECK(p.showHeart());
  CHECK(p.eating());
}

TEST(feed, chuche_engorda) {
  Pet p;
  makePet(p, 4);
  p.fullness = 50;
  p.joy = 50;
  p.feedCandy();
  CHECK_EQ(p.fullness, (uint8_t)60);
  CHECK_EQ(p.joy, (uint8_t)62);
  CHECK_EQ(p.weight, (uint8_t)12);
}

TEST(feed, dormido_o_huevo_no_come) {
  Pet p;
  makePet(p, 4);
  p.fullness = 40;
  p.toggleLight();  // a dormir
  CHECK(p.sleeping);
  p.feedBerry(1);
  p.feedCandy();
  CHECK_EQ(p.fullness, (uint8_t)40);

  Pet e;
  mockNvsReset();
  e.begin();
  e.chooseStarter(4);
  e.fullness = 40;
  e.feedBerry(0);
  CHECK_EQ(e.fullness, (uint8_t)40);
}

// ---------------------------------------------------------------- tick
TEST(tick, despierto_baja_comida_2_y_energia_1_por_minuto) {
  Pet p;
  makePet(p, 4);
  setStats(p, 100, 100, 100, 100);
  p.poops = 0;
  mockForceRandom(99);  // random(100) < 15 falso: sin cacas
  advance(p, 10);
  mockClearForcedRandom();
  CHECK_EQ(p.fullness, (uint8_t)80);
  CHECK_EQ(p.energy, (uint8_t)90);
  CHECK_EQ(p.hygiene, (uint8_t)90);
  CHECK_EQ(p.joy, (uint8_t)90);
  CHECK_EQ(p.ageMinutes, (uint32_t)10);
  CHECK_EQ(p.poops, (uint8_t)0);
}

TEST(tick, las_barras_nunca_bajan_de_cero) {
  Pet p;
  makePet(p, 4);
  setStats(p, 5, 3, 2, 1);
  advance(p, 30);
  CHECK_EQ(p.fullness, (uint8_t)0);
  CHECK_EQ(p.joy, (uint8_t)0);
  CHECK_EQ(p.energy, (uint8_t)0);
  CHECK_EQ(p.hygiene, (uint8_t)0);
}

TEST(tick, dormir_recupera_energia_con_suelos) {
  Pet p;
  makePet(p, 4);
  setStats(p, 100, 100, 10, 100);
  p.toggleLight();
  advance(p, 20);
  CHECK_MSG(p.energy == 100, "durmiendo la energia sube 6/min hasta 100");
  CHECK_MSG(p.fullness > 80, "durmiendo el hambre baja ~4x mas lento");
  advance(p, 2000);  // dormir muchisimo: los suelos protegen
  CHECK_MSG(p.fullness >= 30, "suelo de comida durmiendo = 30");
  CHECK_MSG(p.joy >= 35, "suelo de felicidad durmiendo = 35");
  CHECK_MSG(p.hygiene >= 45, "suelo de higiene durmiendo = 45");
  CHECK_EQ(p.careMistakes, (uint8_t)0);
}

TEST(tick, sobrepeso_se_quema_solo) {
  Pet p;
  makePet(p, 4);
  p.weight = 30;
  advance(p, 30);
  CHECK_EQ(p.weight, (uint8_t)20);  // -1 cada 3 minutos
}

// uint8_t: sin tope, el descuido 256 volvia a 0 y la mascota abandonada quedaba como perfecta
TEST(tick, los_descuidos_topan_en_255) {
  Pet p;
  makePet(p, 4);
  p.careMistakes = 254;
  setStats(p, 0, 0, 0, 0);
  advance(p, 1);
  CHECK_EQ(p.careMistakes, (uint8_t)255);
  advance(p, 61);
  CHECK_MSG(p.careMistakes == 255, "sin tope volvia a 0 y borraba todos los descuidos");
}

TEST(tick, descuido_cuenta_una_vez_por_hora) {
  Pet p;
  makePet(p, 4);
  setStats(p, 0, 0, 0, 0);
  advance(p, 1);
  CHECK_EQ(p.careMistakes, (uint8_t)1);
  advance(p, 50);
  CHECK_MSG(p.careMistakes == 1, "el enfriamiento evita contar el mismo descuido cada minuto");
  advance(p, 11);
  CHECK_EQ(p.careMistakes, (uint8_t)2);
}

// regresion v1.4: el descuido restaba 3 de vinculo cada 30 min y era imposible
// recuperarlo; ahora resta 1 y nunca lo deja en 0
TEST(tick, descuido_enfria_el_vinculo_sin_arrasarlo) {
  Pet p;
  makePet(p, 4);
  p.bond = 50;
  setStats(p, 0, 0, 0, 0);
  advance(p, 1);
  CHECK_EQ(p.bond, (uint8_t)49);
  p.bond = 1;
  advance(p, 61);
  CHECK_MSG(p.bond == 1, "el vinculo no cae por debajo de 1");
}

TEST(tick, buen_cuidado_12h_forja_defensa) {
  Pet p;
  makePet(p, 4);
  CHECK_EQ(p.trDef, (uint8_t)0);
  for (int h = 0; h < 720; h++) {  // mantener todo >= 40 durante 12 h
    setStats(p, 100, 100, 100, 100);
    advance(p, 1);
  }
  CHECK_EQ(p.trDef, (uint8_t)1);
}

// ---------------------------------------------------------------- niveles
TEST(level, un_nivel_por_hora_de_juego) {
  Pet p;
  makePet(p, 4);
  CHECK_EQ(p.level(), (uint8_t)1);
  p.ageMinutes = 59;
  CHECK_EQ(p.level(), (uint8_t)1);
  p.ageMinutes = 60;
  CHECK_EQ(p.level(), (uint8_t)2);
  p.ageMinutes = 24 * 60;
  CHECK_EQ(p.level(), (uint8_t)25);
}

// Arreglado en v1.8: level() era uint8_t y daba la vuelta a 0 a los ~10,6 dias
TEST(level, no_desborda_con_mascotas_longevas) {
  Pet p;
  makePet(p, 4);
  p.ageMinutes = 254 * 60;
  uint8_t before = p.level();
  CHECK_EQ(before, (uint8_t)255);
  p.ageMinutes = 255 * 60;  // nivel 256 -> deberia seguir subiendo (o saturar)
  CHECK_MSG(p.level() >= before, "el nivel nunca deberia bajar al envejecer");
}

// ---------------------------------------------------------------- evolucion
TEST(evolve, requiere_tiempo_de_etapa_y_buen_cuidado) {
  Pet p;
  makePet(p, 4);  // CHARMANDER: nivel 16, pero su etapa dura 3 dias
  p.ageMinutes = 15 * 60;  // nivel 16: ya no basta
  CHECK(!p.canEvolveNow());
  CHECK_EQ(p.evolveLeftMinutes(), STAGE_MIN_MINUTES - 15 * 60);
  p.ageMinutes = STAGE_MIN_MINUTES - 1;
  CHECK(!p.canEvolveNow());
  p.ageMinutes = STAGE_MIN_MINUTES;
  CHECK(p.canEvolveNow());
  CHECK_EQ(p.evolveLeftMinutes(), (uint32_t)0);
  p.fullness = 39;  // una barra por debajo de 40 lo bloquea
  CHECK(!p.canEvolveNow());
  p.fullness = 40;
  CHECK(p.canEvolveNow());
}

TEST(evolve, cada_descuido_de_la_etapa_retrasa_medio_dia) {
  Pet p;
  makePet(p, 4);
  p.ageMinutes = STAGE_MIN_MINUTES;
  p.careMistakes = 1;
  CHECK(!p.canEvolveNow());
  CHECK_EQ(p.stageLeftMinutes(), MISTAKE_DELAY_MIN);
  p.ageMinutes = STAGE_MIN_MINUTES + MISTAKE_DELAY_MIN;
  CHECK(p.canEvolveNow());
  // the slip-ups of an earlier stage do not count again
  p.ageMinutes = STAGE_MIN_MINUTES;
  p.careMistakes = 5;
  p.stageMistakes = 5;
  CHECK(p.canEvolveNow());
}

// Arreglado en v1.8: el cast a uint8_t de (evolveLevel + careMistakes) desbordaba;
// ahora el retraso por descuidos tiene tope
TEST(evolve, muchos_descuidos_retrasan_con_tope) {
  Pet p;
  makePet(p, 4);
  p.careMistakes = 250;
  p.ageMinutes = 9 * 60;
  CHECK_MSG(!p.canEvolveNow(), "con 250 descuidos no puede evolucionar a nivel 10");
  p.ageMinutes = STAGE_MIN_MINUTES;
  CHECK_EQ(p.stageLeftMinutes(), MISTAKE_DELAY_MAX);
  p.ageMinutes = STAGE_MIN_MINUTES + MISTAKE_DELAY_MAX;
  CHECK(p.canEvolveNow());
}

TEST(evolve, su_ultimo_dia_se_nota) {
  Pet p;
  makePet(p, 4);
  p.ageMinutes = STAGE_MIN_MINUTES - EVOLVE_SOON_MIN - 1;
  CHECK(!p.evolvingSoon());
  p.ageMinutes = STAGE_MIN_MINUTES - EVOLVE_SOON_MIN;
  CHECK(p.evolvingSoon());
  p.toggleLight();
  CHECK_MSG(!p.evolvingSoon(), "dormido no brilla");
  p.toggleLight();
  p.ageMinutes = STAGE_MIN_MINUTES;
  CHECK_MSG(!p.evolvingSoon(), "ya puede evolucionar: el aviso es el boton");
  Pet f;
  makePet(f, 6);  // CHARIZARD: no evoluciona
  f.ageMinutes = STAGE_MIN_MINUTES - EVOLVE_SOON_MIN;
  CHECK(!f.evolvingSoon());
}

TEST(evolve, no_evoluciona_dormido_ni_de_huevo_ni_en_ceremonia) {
  Pet p;
  makePet(p, 4);
  p.ageMinutes = STAGE_MIN_MINUTES;
  CHECK(p.canEvolveNow());
  p.toggleLight();
  CHECK(!p.canEvolveNow());
  p.toggleLight();
  p.startFarewell();
  CHECK(!p.canEvolveNow());

  Pet e;
  mockNvsReset();
  e.begin();
  CHECK(!e.canEvolveNow());
}

TEST(evolve, transforma_registra_y_anima) {
  Pet p;
  makePet(p, 4);
  p.ageMinutes = STAGE_MIN_MINUTES;
  p.careMistakes = 2;
  p.ageMinutes += 2 * MISTAKE_DELAY_MIN;
  p.evolve();
  CHECK_EQ(p.speciesId, (int16_t)5);
  CHECK_EQ(p.prevSpeciesId, (int16_t)4);
  // a new stage starts: Charmeleon waits its own three days
  CHECK_EQ(p.stageStartMin, p.ageMinutes);
  CHECK_EQ(p.stageMistakes, (uint8_t)2);
  CHECK(!p.canEvolveNow());
  CHECK(p.isRegistered(5));
  CHECK(p.evolving());
  CHECK_RANGE(p.evolveT(), 0.0f, 1.0f);
  mockAdvanceMillis(EVOLVE_ANIM_MS + 1);
  CHECK(!p.evolving());
}

TEST(evolve, forma_final_no_evoluciona) {
  Pet p;
  makePet(p, 6);  // CHARIZARD
  p.ageMinutes = 200 * 60;
  CHECK(!p.canEvolveNow());
  p.evolve();
  CHECK_EQ(p.speciesId, (int16_t)6);
}

TEST(evolve, eevee_se_ramifica_en_134_136) {
  for (int seed = 1; seed <= 12; seed++) {
    randomSeed(seed);
    Pet p;
    makePet(p, DEX_EEVEE);
    p.ageMinutes = STAGE_MIN_MINUTES;
    CHECK(p.canEvolveNow());
    p.evolve();
    CHECK_RANGE(p.speciesId, (int16_t)134, (int16_t)136);
    CHECK(p.isRegistered(p.speciesId));
  }
}

TEST(evolve, boton_de_evolucion_se_pospone_al_declinar) {
  Pet p;
  makePet(p, 4);
  p.ageMinutes = STAGE_MIN_MINUTES;
  CHECK(p.wantEvolveButton());
  p.declineEvolve();
  CHECK_MSG(!p.wantEvolveButton(), "'mantener forma' quita el boton");
  CHECK_MSG(p.canEvolveNow(), "pero la evolucion sigue disponible");
  p.ageMinutes += 23 * 60;  // sigue pequeno el resto del dia
  CHECK(!p.wantEvolveButton());
  p.ageMinutes += 60;  // un dia despues: se re-ofrece
  CHECK(p.wantEvolveButton());
}

// ---------------------------------------------------------------- stats
TEST(stats, formula_base_por_genes_mas_nivel_y_entreno) {
  Pet p;
  makePet(p, 4);  // CHARMANDER: atk 52, def 43, spe 65
  p.geneAtk = p.geneDef = p.geneSpe = 100;
  p.trAtk = p.trDef = p.trSpe = 0;
  p.ageMinutes = 0;  // nivel 1
  CHECK_EQ(p.atkStat(), (uint16_t)(52 + 1));
  CHECK_EQ(p.defStat(), (uint16_t)(43 + 1));
  CHECK_EQ(p.speStat(), (uint16_t)(65 + 1));
  p.ageMinutes = 9 * 60;  // nivel 10
  p.trAtk = 20;
  CHECK_EQ(p.atkStat(), (uint16_t)(52 + 10 + 20));
  p.geneAtk = 110;
  CHECK_EQ(p.atkStat(), (uint16_t)(52 * 110 / 100 + 10 + 20));
}

TEST(stats, el_huevo_no_tiene_stats) {
  mockNvsReset();
  Pet p;
  p.begin();
  CHECK_EQ(p.atkStat(), (uint16_t)0);
  CHECK_EQ(p.defStat(), (uint16_t)0);
  CHECK_EQ(p.speStat(), (uint16_t)0);
}

TEST(train, saco_da_un_punto_cada_4_golpes_con_tope) {
  Pet p;
  makePet(p, 4);
  CHECK_EQ(p.trainStrength(0), (uint8_t)0);
  CHECK_EQ(p.trainStrength(40), (uint8_t)10);
  CHECK_EQ(p.trAtk, (uint8_t)10);
  CHECK_MSG(p.trainStrength(1000) == 18, "tope de 18 por sesion");
  CHECK_EQ(p.strHi, (uint16_t)1000);
}

// Arreglado al portar la bateria: trainStrength() devolvia la subida teorica
TEST(train, el_saco_anuncia_lo_que_de_verdad_sube) {
  Pet p;
  makePet(p, 4);
  p.trAtk = 95;
  uint8_t before = p.trAtk;
  uint8_t gain = p.trainStrength(72);  // 72/4 = 18, pero solo caben 5
  CHECK_EQ(gain, (uint8_t)(p.trAtk - before));
}

TEST(train, entrenamiento_topa_en_100) {
  Pet p;
  makePet(p, 4);
  for (int i = 0; i < 20; i++) p.trainStrength(80);
  CHECK_EQ(p.trAtk, (uint8_t)100);
}

TEST(train, el_saco_cansa_y_quema_peso) {
  Pet p;
  makePet(p, 4);
  p.weight = 40;
  p.energy = 80;
  p.fullness = 80;
  p.trainStrength(30);
  CHECK_EQ(p.energy, (uint8_t)68);
  CHECK_EQ(p.fullness, (uint8_t)75);
  CHECK_EQ(p.weight, (uint8_t)30);
  p.energy = 3;  // el suelo protege de dejarlo a cero
  p.trainStrength(30);
  CHECK_EQ(p.energy, (uint8_t)3);
}

TEST(play, minijuego_entrena_velocidad_y_guarda_record) {
  Pet p;
  makePet(p, 4);
  p.joy = 10;
  p.weight = 50;
  p.playResult(20);
  CHECK_EQ(p.trSpe, (uint8_t)4);
  CHECK_EQ(p.joy, (uint8_t)45);   // +5 +30 por marcar mas de 15
  CHECK_EQ(p.weight, (uint8_t)10);  // 50 - 20*2
  CHECK_EQ(p.gameHi, (uint16_t)20);
  p.playResult(5);
  CHECK_MSG(p.gameHi == 20, "un resultado peor no baja el record");
}

TEST(play, record_pasa_de_255_y_la_recompensa_se_topa) {
  Pet p;
  makePet(p, 4);
  p.trSpe = 0;
  p.playResult(300);  // con uint8_t habria llegado como 44 (#48)
  CHECK_EQ(p.gameHi, (uint16_t)300);
  CHECK_EQ(p.trSpe, (uint8_t)51);  // 255/5: la recompensa se calcula con 255
}

TEST(play, jugar_sube_felicidad_y_cansa) {
  Pet p;
  makePet(p, 4);
  setStats(p, 50, 50, 50, 50);
  p.play();
  CHECK_EQ(p.joy, (uint8_t)75);
  CHECK_EQ(p.energy, (uint8_t)40);
  CHECK_EQ(p.fullness, (uint8_t)45);
  CHECK(p.showHeart());
}

TEST(care, limpiar_quita_cacas_y_deja_higiene_a_tope) {
  Pet p;
  makePet(p, 4);
  p.poops = 3;
  p.hygiene = 10;
  p.clean();
  CHECK_EQ(p.poops, (uint8_t)0);
  CHECK_EQ(p.hygiene, (uint8_t)100);
}

TEST(care, mimar_sube_felicidad_y_vinculo) {
  Pet p;
  makePet(p, 4);
  p.joy = 50;
  p.caress();
  CHECK_EQ(p.joy, (uint8_t)55);
  CHECK_EQ(p.bond, (uint8_t)1);
  CHECK(p.showHeart());
}

TEST(care, el_vinculo_tiene_tope_diario) {
  Pet p;
  makePet(p, 4);
  for (int i = 0; i < 50; i++) p.play();  // +2 de vinculo cada vez
  CHECK_MSG(p.bond <= 20, "tope de 20 puntos de vinculo al dia");
  CHECK_EQ(p.bond, (uint8_t)20);
}

TEST(mood, refleja_el_estado) {
  Pet p;
  makePet(p, 4);
  setStats(p, 80, 80, 80, 80);
  CHECK_EQ((int)p.mood(), (int)MOOD_HAPPY);
  p.joy = 20;
  CHECK_EQ((int)p.mood(), (int)MOOD_SAD);
  p.joy = 80;
  p.feedBerry(0);
  CHECK_EQ((int)p.mood(), (int)MOOD_EATING);
  mockAdvanceMillis(EAT_ANIM_MS + 1);
  p.toggleLight();
  CHECK_EQ((int)p.mood(), (int)MOOD_SLEEPING);
}

// ---------------------------------------------------------------- pokedex
TEST(dexreg, bitmap_cubre_1_a_151) {
  Pet p;
  makePet(p, 4);
  memset(p.dexReg, 0, sizeof(p.dexReg));
  CHECK_EQ(p.registeredCount(), (uint16_t)0);
  for (int16_t d = 1; d <= 151; d++) {
    p.dexReg[(d - 1) >> 3] |= (uint8_t)(1 << ((d - 1) & 7));
    CHECK(p.isRegistered(d));
  }
  CHECK_EQ(p.registeredCount(), (uint16_t)151);
}

TEST(dexreg, fuera_de_rango_no_esta_registrado) {
  Pet p;
  makePet(p, 4);
  memset(p.dexReg, 0xFF, sizeof(p.dexReg));
  CHECK(!p.isRegistered(0));
  CHECK(!p.isRegistered(-1));
  CHECK(!p.isRegistered(152));
  CHECK(!p.isRegistered(32767));
  CHECK_EQ(p.registeredCount(), (uint16_t)151);
}

TEST(dexreg, linea_incompleta_se_detecta) {
  Pet p;
  makePet(p, 1);  // BULBASAUR -> IVYSAUR -> VENUSAUR
  CHECK(p.lineHasUnregistered(1));
  p.dexReg[(2 - 1) >> 3] |= (uint8_t)(1 << ((2 - 1) & 7));
  p.dexReg[(3 - 1) >> 3] |= (uint8_t)(1 << ((3 - 1) & 7));
  CHECK_MSG(!p.lineHasUnregistered(1), "linea 1-2-3 completa");
}

TEST(dexreg, la_rama_de_eevee_cuenta_las_tres) {
  Pet p;
  makePet(p, DEX_EEVEE);
  CHECK(p.lineHasUnregistered(DEX_EEVEE));
  for (int16_t d = 134; d <= 136; d++)
    p.dexReg[(d - 1) >> 3] |= (uint8_t)(1 << ((d - 1) & 7));
  CHECK(!p.lineHasUnregistered(DEX_EEVEE));
}

TEST(egg, el_sorteo_siempre_da_una_especie_valida) {
  Pet p;
  makePet(p, 4);
  for (int i = 0; i < 400; i++) {
    randomSeed(i * 7919 + 1);
    int16_t d = p.pickEggSpecies();
    CHECK_RANGE(d, (int16_t)1, (int16_t)151);
    CHECK_MSG(DEX_TBL[d].rarity != R_EVO, "de un huevo nunca sale una forma evolucionada");
  }
}

TEST(egg, el_primer_huevo_es_un_inicial_clasico) {
  for (int seed = 1; seed <= 20; seed++) {
    randomSeed(seed);
    mockNvsReset();
    Pet p;
    p.begin();
    int16_t d = p.pickEggSpecies();
    bool classic = false;
    for (int i = 0; i < NUM_CLASSIC_DEX; i++)
      if (CLASSIC_DEX[i] == d) classic = true;
    CHECK_MSG(classic, "sin pokedex, solo salen iniciales clasicos");
  }
}

TEST(egg, una_escapada_castiga_la_rareza) {
  Pet p;
  makePet(p, 4);
  p.lastEnd = CER_RUNAWAY;
  for (int seed = 1; seed <= 60; seed++) {
    randomSeed(seed);
    int16_t d = p.pickEggSpecies();
    CHECK_MSG(DEX_TBL[d].rarity == R_COMUN, "tras una escapada solo salen comunes");
  }
}

// ---------------------------------------------------------------- racha
TEST(streak, el_primer_cuidado_del_dia_suma) {
  Pet p;
  makePet(p, 4);
  p.setClock(100u * 86400);
  p.caress();
  CHECK_EQ(p.streak, (uint16_t)1);
  CHECK_EQ(p.bestStreak, (uint16_t)1);
  p.caress();
  CHECK_MSG(p.streak == 1, "el segundo cuidado del mismo dia no suma");
  p.setClock(101u * 86400);
  p.caress();
  CHECK_EQ(p.streak, (uint16_t)2);
}

TEST(streak, corregir_la_fecha_a_mano_no_la_rompe) {
  Pet p;
  makePet(p, 4);
  p.setClock(100u * 86400);
  p.caress();
  CHECK_EQ(p.streak, (uint16_t)1);
  // the date was wrong by 340 days: putting it right moves the care calendar too
  p.shiftCalendar(340);
  p.setClock(440u * 86400);
  p.caress();
  CHECK_MSG(p.streak == 1, "the same day, already counted");
  p.setClock(441u * 86400);
  p.caress();
  CHECK_EQ(p.streak, (uint16_t)2);
}

TEST(streak, un_dia_perdido_reinicia) {
  Pet p;
  makePet(p, 4);
  p.setClock(100u * 86400);
  p.caress();
  p.setClock(101u * 86400);
  p.caress();
  p.setClock(105u * 86400);  // hueco de dias
  p.caress();
  CHECK_EQ(p.streak, (uint16_t)1);
  CHECK_MSG(p.bestStreak == 2, "el record de racha se conserva");
}

TEST(streak, la_hora_que_vuelve_atras_un_dia_no_reinicia) {
  Pet p;
  makePet(p, 4);
  p.setClock(100u * 86400);
  p.caress();
  p.setClock(101u * 86400 + 60);  // el reloj iba adelantado: ya era "mañana" a las 00:01
  p.caress();
  CHECK_EQ(p.streak, (uint16_t)2);
  p.setClock(101u * 86400 - 60);  // se pone en hora: vuelve a ser ayer, 23:59
  p.caress();
  CHECK_MSG(p.streak == 2, "un dia atras no cuenta como hueco: la racha sigue");
  p.setClock(102u * 86400);
  p.caress();
  CHECK_EQ(p.streak, (uint16_t)3);
}

TEST(streak, la_hora_muy_atras_si_reinicia) {
  Pet p;
  makePet(p, 4);
  p.setClock(100u * 86400);
  p.caress();
  p.setClock(90u * 86400);  // diez dias atras: el reloj estaba mal, se empieza de nuevo
  p.caress();
  CHECK_EQ(p.streak, (uint16_t)1);
}

TEST(streak, sin_reloj_no_hay_racha) {
  Pet p;
  makePet(p, 4);
  p.caress();
  CHECK_EQ(p.streak, (uint16_t)0);
}

TEST(streak, celebra_los_hitos) {
  Pet p;
  makePet(p, 4);
  for (uint32_t d = 100; d < 103; d++) {
    p.setClock(d * 86400);
    p.caress();
  }
  CHECK_EQ(p.streak, (uint16_t)3);
  CHECK_MSG(p.showMilestone(), "hito de 3 dias celebrado");
  CHECK_EQ(p.lastMilestone, (uint16_t)3);
}

TEST(bonus, racha_y_vinculo_mejoran_el_huevo) {
  Pet p;
  makePet(p, 4);
  CHECK_EQ(p.careBonus(), 0);
  p.streak = 30;
  p.bond = 100;
  CHECK_EQ(p.careBonus(), 14);
  p.streak = 300;  // la racha se capa a 30
  CHECK_EQ(p.careBonus(), 14);
}

// ---------------------------------------------------------------- medallas
TEST(medals, nivel_10_da_medalla) {
  Pet p;
  makePet(p, 4);
  CHECK(!p.hasMedal(MED_LV10));
  p.ageMinutes = 9 * 60 - 1;
  advance(p, 1);
  CHECK(p.hasMedal(MED_LV10));
  CHECK(p.showMedal());
}

// sin sobrepeso, nivel 5 y cero descuidos
TEST(medals, en_forma_llega_al_nivel_5) {
  Pet p;
  makePet(p, 4);
  p.weight = 0;
  p.ageMinutes = 4 * 60 - 1;
  advance(p, 1);
  CHECK(p.hasMedal(MED_FIT));
  CHECK_EQ(p.totalMedals, (uint16_t)1);

  Pet q;
  makePet(q, 4);
  q.careMistakes = 1;   // un descuido la deja fuera
  q.ageMinutes = 4 * 60 - 1;
  advance(q, 1);
  CHECK(!q.hasMedal(MED_FIT));
}

TEST(medals, cada_medalla_nueva_suma_al_total) {
  Pet p;
  makePet(p, 4);
  p.weight = 0;
  p.ageMinutes = 9 * 60 - 1;
  advance(p, 1);  // cruza nivel 10: MED_LV10 + MED_FIT de golpe
  CHECK(p.hasMedal(MED_LV10));
  CHECK(p.hasMedal(MED_FIT));
  CHECK_MSG(p.totalMedals == 2, "el total cuenta cada bit ganado, no cada evento");
}

TEST(medals, forma_final_al_nacer) {
  Pet p;
  makePet(p, 143);  // SNORLAX ya es forma final
  CHECK(p.hasMedal(MED_FINAL));
  CHECK_EQ(p.totalMedals, (uint16_t)1);
}

TEST(medals, la_baya_favorita_da_medalla) {
  Pet p;
  makePet(p, 4);
  p.feedBerry(1);  // su favorita
  CHECK(p.berryKnown);
  advance(p, 1);
  CHECK(p.hasMedal(MED_BERRY));
}

TEST(medals, el_total_acumula_entre_crianzas) {
  Pet p;
  makePet(p, 143);
  CHECK_EQ(p.totalMedals, (uint16_t)1);
  p.newEgg();
  p.chooseStarter(144);  // ARTICUNO, otra forma final
  p.eggTap(); p.eggTap(); p.eggTap();
  CHECK_MSG(p.medals == MED_FINAL, "las medallas del individuo se reinician");
  CHECK_MSG(p.totalMedals == 2, "el total del jugador se conserva");
}

// ---------------------------------------------------------------- ceremonias
TEST(ceremony, despedida_solo_en_forma_final_y_a_los_3_dias) {
  Pet p;
  makePet(p, 6);  // CHARIZARD, forma final
  p.ageMinutes = FAREWELL_AGE_MIN - 1;
  CHECK(!p.canFarewellNow());
  p.ageMinutes = FAREWELL_AGE_MIN;
  CHECK(p.canFarewellNow());

  Pet q;
  makePet(q, 4);  // CHARMANDER no es forma final
  q.ageMinutes = FAREWELL_AGE_MIN * 3;
  CHECK(!q.canFarewellNow());
}

TEST(ceremony, la_despedida_cuenta_desde_la_forma_final) {
  Pet p;
  makePet(p, 5);  // CHARMELEON
  p.ageMinutes = STAGE_MIN_MINUTES;
  p.evolve();     // CHARIZARD a los 3 dias de vida
  CHECK_EQ(p.speciesId, (int16_t)6);
  p.ageMinutes += FAREWELL_AGE_MIN - 1;
  CHECK_MSG(!p.canFarewellNow(), "3 dias en su forma final, no de vida");
  p.ageMinutes += 1;
  CHECK(p.canFarewellNow());
}

TEST(ceremony, la_despedida_deja_un_huevo_nuevo) {
  Pet p;
  makePet(p, 6);
  p.ageMinutes = FAREWELL_AGE_MIN;
  p.startFarewell();
  CHECK_EQ(p.ceremony, (uint8_t)CER_FAREWELL);
  CHECK_RANGE(p.ceremonyT(), 0.0f, 1.0f);
  mockAdvanceMillis(CEREMONY_MS + 1);
  p.update(millis());
  CHECK(p.isEgg());
  CHECK_EQ(p.ceremony, (uint8_t)CER_NONE);
  CHECK_EQ(p.lastEnd, (uint8_t)CER_FAREWELL);
  CHECK_EQ(p.ageMinutes, (uint32_t)0);
}

TEST(ceremony, escaparse_pide_una_hora_de_abandono_total) {
  Pet p;
  makePet(p, 4);
  setStats(p, 0, 0, 0, 0);
  CHECK(!p.canRunawayNow());
  advance(p, RUNAWAY_TICKS - 1);
  CHECK(!p.canRunawayNow());
  advance(p, 1);
  CHECK(p.canRunawayNow());
}

TEST(ceremony, un_solo_cuidado_salva_del_abandono) {
  Pet p;
  makePet(p, 4);
  p.dbgRunawayReady();
  CHECK(p.canRunawayNow());
  p.feedBerry(0);
  advance(p, 1);
  CHECK_MSG(!p.canRunawayNow(), "comer resetea el contador de abandono");
}

TEST(ceremony, durante_la_ceremonia_no_se_puede_interactuar) {
  Pet p;
  makePet(p, 4);
  setStats(p, 50, 50, 50, 50);
  p.poops = 2;
  p.startRunaway();
  p.feedBerry(0);
  p.feedCandy();
  p.play();
  p.clean();
  p.caress();
  p.toggleLight();
  CHECK_EQ(p.fullness, (uint8_t)50);
  CHECK_EQ(p.joy, (uint8_t)50);
  CHECK_EQ(p.poops, (uint8_t)2);
  CHECK(!p.sleeping);
}

TEST(ceremony, soltar_marca_el_final_como_liberacion) {
  Pet p;
  makePet(p, 4);
  p.release();
  CHECK_EQ(p.ceremony, (uint8_t)CER_RELEASE);
  CHECK_EQ(p.lastEnd, (uint8_t)CER_RELEASE);
  mockAdvanceMillis(CEREMONY_MS + 1);
  p.update(millis());
  CHECK(p.isEgg());
}

TEST(ceremony, un_huevo_no_se_despide_ni_se_suelta) {
  mockNvsReset();
  Pet p;
  p.begin();
  p.startFarewell();
  p.release();
  p.startRunaway();
  CHECK_EQ(p.ceremony, (uint8_t)CER_NONE);
}

// ---------------------------------------------------------------- adopt
static void hatchNow(Pet &p) {
  p.eggTap(); p.eggTap(); p.eggTap();
}

static void markRaised(Pet &p, int16_t dex) {
  p.dexReg[(dex - 1) >> 3] |= (uint8_t)(1 << ((dex - 1) & 7));
}

TEST(adopt, a_raised_species_comes_back_after_the_release) {
  Pet p;
  makePet(p, 4);
  markRaised(p, 1);
  CHECK(p.canAdopt(1));
  CHECK(p.adopt(1));
  CHECK_EQ(p.ceremony, (uint8_t)CER_RELEASE);
  CHECK_EQ(p.speciesId, (int16_t)4);  // it stays for the goodbye
  mockAdvanceMillis(CEREMONY_MS + 1);
  p.update(millis());
  CHECK(p.isEgg());
  CHECK(!p.awaitingStarter());
  hatchNow(p);
  CHECK_EQ(p.speciesId, (int16_t)1);
  CHECK_EQ(p.level(), (uint16_t)1);
  CHECK(!p.shiny);
}

TEST(adopt, a_species_met_in_the_wild_can_be_adopted) {
  Pet p;
  makePet(p, 4);
  p.markSeen(25);
  CHECK(p.adopt(25));
  mockAdvanceMillis(CEREMONY_MS + 1);
  p.update(millis());
  hatchNow(p);
  CHECK_EQ(p.speciesId, (int16_t)25);
}

TEST(adopt, one_raised_shiny_comes_back_shiny) {
  Pet p;
  makePet(p, 4);
  markRaised(p, 7);
  p.dexShinyReg[0] |= (uint8_t)(1 << 6);
  CHECK(p.adopt(7));
  mockAdvanceMillis(CEREMONY_MS + 1);
  p.update(millis());
  hatchNow(p);
  CHECK_EQ(p.speciesId, (int16_t)7);
  CHECK(p.shiny);
}

TEST(adopt, only_the_next_egg_is_chosen) {
  Pet p;
  makePet(p, 4);
  markRaised(p, 1);
  CHECK(p.adopt(1));
  mockAdvanceMillis(CEREMONY_MS + 1);
  p.update(millis());
  hatchNow(p);
  // the release after it draws the egg as usual: over many draws it is not always 1
  bool other = false;
  for (int i = 0; i < 40 && !other; i++) {
    p.release();
    mockAdvanceMillis(CEREMONY_MS + 1);
    p.update(millis());
    hatchNow(p);
    other = p.speciesId != 1;
  }
  CHECK(other);
}

TEST(adopt, an_egg_is_swapped_without_a_ceremony) {
  mockNvsReset();
  mockSetMillis(0);
  Pet p;
  p.begin();
  p.chooseStarter(4);
  markRaised(p, 1);
  CHECK(p.isEgg());
  CHECK(p.adopt(1));
  CHECK_EQ(p.ceremony, (uint8_t)CER_NONE);
  hatchNow(p);
  CHECK_EQ(p.speciesId, (int16_t)1);
}

TEST(adopt, refuses_what_it_cannot_do_and_changes_nothing) {
  Pet p;
  makePet(p, 4);
  CHECK_MSG(!p.adopt(150), "never raised nor met");
  CHECK_MSG(!p.adopt(4), "the species being raised");
  CHECK_MSG(!p.adopt(0), "out of range");
  CHECK_MSG(!p.adopt(152), "out of range");
  CHECK_EQ(p.ceremony, (uint8_t)CER_NONE);
  markRaised(p, 1);
  p.release();
  CHECK_MSG(!p.canAdopt(1), "during a ceremony");
  CHECK(!p.adopt(1));

  mockNvsReset();
  Pet q;
  q.begin();
  CHECK(q.awaitingStarter());
  markRaised(q, 1);
  CHECK_MSG(!q.adopt(1), "the first starter is picked on its own screen");
  CHECK(q.awaitingStarter());
}

// ---------------------------------------------------------------- offline
TEST(offline, aplica_el_tiempo_apagado_con_suelo_de_15) {
  Pet p;
  makePet(p, 4);
  setStats(p, 80, 80, 80, 100);
  p.setClock(1000u * 86400);
  p.syncClock(1000u * 86400 + 600 * 60);  // 600 minutos apagado
  CHECK_EQ(p.ageMinutes, (uint32_t)600);
  CHECK_MSG(p.fullness == 15, "suelo de comida offline = 15");
  CHECK_MSG(p.energy == 15, "suelo de energia offline = 15");
  CHECK_MSG(p.joy == 15, "suelo de felicidad offline = 15");
  CHECK_MSG(p.hygiene == 15, "suelo de higiene offline = 15");
  CHECK_MSG(p.careMistakes == 0, "en ausencia no se acumulan descuidos");
  CHECK_EQ(p.poops, (uint8_t)2);  // una caca cada 4 h
}

TEST(offline, tope_de_dos_semanas) {
  Pet p;
  makePet(p, 4);
  p.setClock(1000u * 86400);
  p.syncClock(1000u * 86400 + 90u * 86400);  // 90 dias
  CHECK_EQ(p.ageMinutes, (uint32_t)(14u * 24 * 60));
}

TEST(offline, menos_de_dos_minutos_no_hace_nada) {
  Pet p;
  makePet(p, 4);
  setStats(p, 80, 80, 80, 100);
  p.setClock(1000u * 86400);
  p.syncClock(1000u * 86400 + 90);
  CHECK_EQ(p.ageMinutes, (uint32_t)0);
  CHECK_EQ(p.fullness, (uint8_t)80);
}

TEST(offline, el_huevo_eclosiona_en_tu_ausencia) {
  Pet p;
  makePet(p, 4);
  p.newEgg();  // ya hay pokedex: no pide inicial
  CHECK(!p.awaitingStarter());
  p.setClock(1000u * 86400);
  p.syncClock(1000u * 86400 + 600);  // 10 minutos
  CHECK(!p.isEgg());
  CHECK_RANGE(p.speciesId, (int16_t)1, (int16_t)151);
}

TEST(offline, durmiendo_se_descansa_tambien_apagado) {
  Pet p;
  makePet(p, 4);
  setStats(p, 90, 90, 20, 90);
  p.toggleLight();
  p.setClock(1000u * 86400);
  p.syncClock(1000u * 86400 + 120 * 60);
  CHECK_EQ(p.energy, (uint8_t)100);
  CHECK_MSG(p.fullness >= 30, "suelos de sueno tambien offline");
  CHECK_MSG(p.poops == 0, "durmiendo no ensucia");
}

TEST(offline, sin_reloj_no_se_aplica_nada) {
  Pet p;
  makePet(p, 4);
  setStats(p, 80, 80, 80, 100);
  p.syncClock(0);
  CHECK_EQ(p.ageMinutes, (uint32_t)0);
  CHECK_EQ(p.fullness, (uint8_t)80);
}

// ---------------------------------------------------------------- guardado
TEST(save, el_estado_sobrevive_a_un_reinicio) {
  Pet a;
  makePet(a, 25);  // PIKACHU
  a.ageMinutes = 1234;
  a.streak = 9;
  a.bestStreak = 11;
  a.bond = 44;
  a.trAtk = 17;
  a.weight = 33;
  a.gameHi = 21;
  a.stageStartMin = 1000;
  a.stageMistakes = 3;
  a.careMistakes = 4;
  a.rename("SPARKY");  // rename persiste todo el estado

  Pet b;
  b.begin();  // mismo "NVS": simula un reinicio
  CHECK_EQ(b.speciesId, (int16_t)25);
  CHECK_EQ(b.ageMinutes, (uint32_t)1234);
  CHECK_EQ(b.streak, (uint16_t)9);
  CHECK_EQ(b.bestStreak, (uint16_t)11);
  CHECK_EQ(b.bond, (uint8_t)44);
  CHECK_EQ(b.trAtk, (uint8_t)17);
  CHECK_EQ(b.weight, (uint8_t)33);
  CHECK_EQ(b.gameHi, (uint16_t)21);
  CHECK_EQ(b.stageStartMin, (uint32_t)1000);
  CHECK_EQ(b.stageMistakes, (uint8_t)3);
  CHECK_STREQ(b.nick, "SPARKY");
  CHECK(b.isRegistered(25));
  CHECK(!b.awaitingStarter());
}

TEST(save, el_apodo_se_recorta_a_11_caracteres) {
  Pet p;
  makePet(p, 4);
  p.rename("NOMBRE-LARGUISIMO-QUE-NO-CABE");
  CHECK_EQ((int)strlen(p.nick), 11);
  CHECK_STREQ(p.nick, "NOMBRE-LARG");
}

TEST(save, borrado_de_fabrica_deja_todo_como_nuevo) {
  Pet a;
  makePet(a, 4);
  a.factoryReset();
  Pet b;
  b.begin();
  CHECK(b.isEgg());
  CHECK(b.awaitingStarter());
  CHECK_EQ(b.registeredCount(), (uint16_t)0);
}

TEST(save, el_autoguardado_se_marca_y_se_vuelca) {
  Pet p;
  makePet(p, 4);
  CHECK(!p.savePending());
  advance(p, 5);
  CHECK_MSG(p.savePending(), "cada 5 ticks queda un guardado pendiente");
  p.flushSave();
  CHECK(!p.savePending());
}

// ---------------------------------------------------------------- copy on the SD card
static char gCopy[2048];

TEST(copy, export_then_import_gives_back_the_same_pet) {
  Pet a;
  makePet(a, 25);
  setStats(a, 61, 33, 72, 44);
  a.trDef = 7;
  a.nature = NAT_PLAYFUL;
  a.rename("PIKA");
  a.battleEnd(true, 19);
  a.markSeen(129);
  const size_t n = a.exportSave(gCopy, sizeof(gCopy));
  CHECK(n > 0);

  mockNvsReset();  // the board was wiped
  Pet b;
  b.begin();
  CHECK(b.awaitingStarter());
  CHECK(b.importSave(gCopy));
  CHECK(!b.awaitingStarter());
  CHECK_EQ(b.speciesId, (int16_t)25);
  CHECK_EQ(b.joy, a.joy);
  CHECK_EQ(b.trDef, a.trDef);
  CHECK_EQ(b.nature, (uint8_t)NAT_PLAYFUL);
  CHECK_STREQ(b.nick, "PIKA");
  CHECK_EQ(b.wins, (uint16_t)1);
  CHECK(b.isSeen(19) && b.isSeen(129) && b.isRegistered(25));
  CHECK_EQ(b.diaryCount(), a.diaryCount());

  Pet c;  // and it was saved: a restart keeps it
  c.begin();
  CHECK_EQ(c.speciesId, (int16_t)25);
  CHECK_EQ(c.ageMinutes, a.ageMinutes);
  CHECK_STREQ(c.nick, "PIKA");
}

TEST(copy, a_copy_from_before_stages_starts_the_stage_then) {
  Pet p;
  makePet(p, 4);
  p.careMistakes = 7;
  p.stageStartMin = 5;
  CHECK(p.importSave("TamaPoke save 1\ndexn=4\nage=6000\nmist=2\n"));
  CHECK_EQ(p.ageMinutes, (uint32_t)6000);
  CHECK_EQ(p.stageStartMin, (uint32_t)6000);
  CHECK_EQ(p.stageMistakes, (uint8_t)2);
}

TEST(copy, names_every_key_the_save_writes) {
  Pet p;
  makePet(p, 4);
  p.rename("X");  // saves
  p.exportSave(gCopy, sizeof(gCopy));
  std::string keys = mockNvsKeys("tamapoke"), text = std::string("\n") + gCopy;
  size_t at = 0;
  while (at < keys.size()) {
    const size_t sp = keys.find(' ', at);
    const std::string k = keys.substr(at, sp - at);
    at = sp + 1;
    if (k == "init" || k == "seen") continue;  // not the pet's: the clock stays as it is
    CHECK_MSG(text.find("\n" + k + "=") != std::string::npos, ("missing from the copy: " + k).c_str());
  }
}

TEST(copy, a_bad_copy_changes_nothing) {
  Pet p;
  makePet(p, 4);
  p.joy = 50;
  CHECK(!p.importSave("hello"));
  CHECK(!p.importSave("TamaPoke save 1\njoy=10\n"));  // no species or age
  CHECK(!p.importSave("TamaPoke save 1\ndexn=7\nage=60\njoy=300\n"));
  CHECK(!p.importSave("TamaPoke save 1\ndexn=7\nage=60\ndexreg=00ff\n"));  // cut short
  CHECK(!p.importSave("TamaPoke save 1\ndexn=7\nage=x\n"));
  CHECK_EQ(p.joy, (uint8_t)50);
  CHECK_EQ(p.speciesId, (int16_t)4);
}

TEST(copy, restoring_does_not_age_the_pet) {
  Pet p;
  makePet(p, 4);
  p.setClock(100u * 86400);
  p.ageMinutes = 600;
  p.exportSave(gCopy, sizeof(gCopy));
  p.setClock(103u * 86400);  // three days later
  p.ageMinutes = 5000;
  CHECK(p.importSave(gCopy));
  CHECK_EQ(p.ageMinutes, (uint32_t)600);
  CHECK_EQ(p.lastSeenEpoch, 103u * 86400);
  p.syncClock(103u * 86400 + 60);  // a minute on: nothing piles up from the copy's date
  CHECK_RANGE(p.ageMinutes, (uint32_t)600, (uint32_t)602);
}

TEST(copy, a_peek_reads_who_is_in_it) {
  Pet p;
  makePet(p, 25);
  p.ageMinutes = 16 * 60 + 5;
  p.rename("PIKA");
  p.exportSave(gCopy, sizeof(gCopy));
  int16_t dex = 0;
  uint16_t lv = 0;
  char nick[12];
  CHECK(Pet::peekSave(gCopy, dex, lv, nick, sizeof(nick)));
  CHECK_EQ(dex, (int16_t)25);
  CHECK_EQ(lv, (uint16_t)17);
  CHECK_STREQ(nick, "PIKA");
  CHECK(!Pet::peekSave("nothing", dex, lv, nick, sizeof(nick)));
}

TEST(copy, too_small_a_buffer_gives_nothing) {
  Pet p;
  makePet(p, 4);
  char small[64];
  CHECK_EQ(p.exportSave(small, sizeof(small)), (size_t)0);
  CHECK_STREQ(small, "");
}

// ---------------------------------------------------------------- nature
static uint8_t needAfter(uint8_t nature, int which) {
  Pet p;
  makePet(p, 4);
  p.nature = nature;
  setStats(p, 90, 90, 90, 90);
  mockForceRandom(99);  // no droppings: they would cost joy at random
  advance(p, 30);
  mockClearForcedRandom();
  return which == 0 ? p.fullness : which == 1 ? p.joy : p.energy;
}

TEST(nature, each_one_runs_short_of_its_own_thing) {
  CHECK(needAfter(NAT_GLUTTON, 0) < needAfter(NAT_CALM, 0));
  CHECK(needAfter(NAT_PLAYFUL, 1) < needAfter(NAT_CALM, 1));
  CHECK(needAfter(NAT_SLEEPY, 2) < needAfter(NAT_CALM, 2));
  CHECK_EQ(needAfter(NAT_GLUTTON, 2), needAfter(NAT_CALM, 2));  // the rest as usual
}

TEST(nature, a_calm_one_forges_defence_in_nine_hours) {
  Pet p;
  makePet(p, 4);
  p.nature = NAT_CALM;
  mockForceRandom(99);
  for (int i = 0; i < 54; i++) {
    setStats(p, 90, 90, 90, 90);
    advance(p, 10);
  }
  mockClearForcedRandom();
  CHECK_EQ(p.trDef, (uint8_t)1);
}

TEST(nature, the_rewards_follow_it) {
  Pet p;
  makePet(p, 4);
  p.nature = NAT_PLAYFUL;
  p.playResult(20);
  CHECK_EQ(p.trSpe, (uint8_t)5);  // 20 / 4
  makePet(p, 4);
  p.nature = NAT_GLUTTON;
  CHECK_EQ(p.trainStrength(30), (uint8_t)10);  // 30 / 3
  makePet(p, 4);
  p.nature = NAT_VAIN;
  p.joy = 50;
  p.clean();
  CHECK_EQ(p.joy, (uint8_t)65);
}

TEST(nature, an_old_pet_gets_one_when_loaded) {
  Pet a;
  makePet(a, 4);
  Preferences pr;
  pr.begin("tamapoke");
  pr.remove("natr");
  Pet b;
  b.begin();
  CHECK(b.nature < NAT_COUNT);
}

// ---------------------------------------------------------------- weather
TEST(weather, liked_weather_cheers_disliked_weather_dampens) {
  Pet a, b;
  makePet(a, 4);
  a.nature = NAT_CALM;
  setStats(a, 90, 60, 90, 90);
  a.feelWeather(WF_LIKES, 2);
  advance(a, 30);
  const uint8_t liked = a.joy;
  makePet(b, 4);
  b.nature = NAT_CALM;
  setStats(b, 90, 60, 90, 90);
  b.feelWeather(WF_DISLIKES, 2);
  advance(b, 30);
  CHECK(liked > b.joy);
}

TEST(weather, the_first_rain_goes_in_the_diary_once) {
  Pet p;
  makePet(p, 7);
  const uint8_t n = p.diaryCount();
  p.feelWeather(WF_LIKES, 2);
  p.feelWeather(WF_LIKES, 2);
  p.feelWeather(WF_NONE, 0);  // clear skies are nothing new
  CHECK_EQ(p.diaryCount(), (uint8_t)(n + 1));
  CHECK_EQ(p.diaryAt(n)->kind, (uint8_t)DK_WEATHER);
  CHECK_EQ(p.diaryAt(n)->arg, (uint16_t)2);
}

// ---------------------------------------------------------------- diary
TEST(diary, hatching_and_evolving_are_written_down) {
  Pet p;
  makePet(p, 4);
  p.setClock(100u * 86400);
  CHECK_EQ(p.diaryAt(0)->kind, (uint8_t)DK_HATCH);
  CHECK_EQ(p.diaryAt(0)->arg, (uint16_t)4);
  p.ageMinutes = STAGE_MIN_MINUTES;
  p.evolve();
  const DiaryEntry *last = p.diaryAt(p.diaryCount() - 1);
  CHECK_EQ(last->kind, (uint8_t)DK_EVOLVE);
  CHECK_EQ(last->arg, (uint16_t)5);
  CHECK_EQ(last->when, 100u * 86400);
}

TEST(diary, keeps_the_last_twelve) {
  Pet p;
  makePet(p, 4);
  for (int i = 0; i < 20; i++) {
    setStats(p, 90, 90, 90, 90);
    p.battleEnd(true, (int16_t)(10 + i));
  }
  CHECK_EQ(p.diaryCount(), (uint8_t)DIARY_LEN);
  CHECK_EQ(p.diaryAt(DIARY_LEN - 1)->arg, (uint16_t)29);
  CHECK(p.diaryAt(DIARY_LEN) == nullptr);
}

TEST(diary, a_new_pet_starts_a_new_one) {
  Pet p;
  makePet(p, 4);
  p.battleEnd(true, 19);
  p.newEgg();
  p.eggTap();
  p.eggTap();
  p.eggTap();
  CHECK_EQ(p.diaryCount(), (uint8_t)1);
  CHECK_EQ(p.diaryAt(0)->kind, (uint8_t)DK_HATCH);
  CHECK_EQ(p.wins, (uint16_t)0);
}

// ---------------------------------------------------------------- battles and the shield
TEST(battle, a_win_trains_all_three_and_a_loss_only_tires) {
  Pet p;
  makePet(p, 25);
  setStats(p, 90, 50, 90, 90);
  CHECK(p.battleEnd(true, 19));
  CHECK_EQ(p.trAtk, (uint8_t)1);
  CHECK_EQ(p.trDef, (uint8_t)1);
  CHECK_EQ(p.trSpe, (uint8_t)1);
  CHECK_EQ(p.wins, (uint16_t)1);
  CHECK(p.joy > 50);
  CHECK(p.isSeen(19));
  CHECK(!p.isRegistered(19));  // seen, not raised
  const uint8_t joy = p.joy, energy = p.energy;
  CHECK(p.battleEnd(false, 16));
  CHECK_EQ(p.trAtk, (uint8_t)1);
  CHECK_EQ(p.joy, joy);
  CHECK(p.energy < energy);
  CHECK(p.isSeen(16));
}

TEST(battle, how_it_fought_trains_one_stat_more) {
  Pet p;
  makePet(p, 25);
  setStats(p, 90, 50, 90, 90);
  CHECK(p.battleEnd(true, 19, TF_DEF));
  CHECK_EQ(p.trAtk, (uint8_t)1);
  CHECK_EQ(p.trDef, (uint8_t)3);
  CHECK_EQ(p.trSpe, (uint8_t)1);
  p.trSpe = 99;
  setStats(p, 90, 50, 90, 90);
  CHECK(p.battleEnd(true, 16, TF_SPE));
  CHECK_EQ(p.trSpe, (uint8_t)100);  // capped
  setStats(p, 90, 50, 90, 90);
  CHECK(p.battleEnd(false, 21, TF_ATK));  // a loss trains nothing
  CHECK_EQ(p.trAtk, (uint8_t)2);
}

TEST(battle, only_the_first_win_over_a_species_goes_in_the_diary) {
  Pet p;
  makePet(p, 25);
  const uint8_t before = p.diaryCount();
  setStats(p, 90, 50, 90, 90);
  p.battleEnd(true, 19);
  setStats(p, 90, 50, 90, 90);
  p.battleEnd(true, 19);
  CHECK_EQ(p.diaryCount(), (uint8_t)(before + 1));
  CHECK_EQ(p.wins, (uint16_t)2);
}

TEST(minigames, a_round_trains_speed_and_keeps_its_own_record) {
  Pet p;
  makePet(p, 25);
  setStats(p, 50, 50, 90, 90);
  CHECK(p.miniResult(MG_MOLE, 30, 15, 0));
  CHECK(p.trSpe > 0);
  CHECK(p.joy > 50);
  CHECK_EQ(p.moleHi, (uint16_t)30);
  CHECK_EQ(p.gameHi, (uint16_t)0);  // the ball game's record is its own
  CHECK(!p.miniResult(MG_MOLE, 20, 10, 0));
  CHECK_EQ(p.moleHi, (uint16_t)30);
  const uint8_t full = p.fullness;
  CHECK(p.miniResult(MG_CATCH, 12, 6, 3));
  CHECK_EQ(p.catchHi, (uint16_t)12);
  CHECK(p.fullness >= full + 3 - 6);  // the berries eaten, less what the run burned
}

TEST(minigames, the_race_record_is_the_quickest_win) {
  Pet p;
  makePet(p, 25);
  CHECK(!p.miniResult(MG_RACE, 0, 8, 0));  // a loss sets nothing
  CHECK_EQ(p.raceBest, (uint16_t)0);
  CHECK(p.miniResult(MG_RACE, 95, 18, 0));
  CHECK(!p.miniResult(MG_RACE, 110, 18, 0));
  CHECK(p.miniResult(MG_RACE, 82, 18, 0));
  CHECK_EQ(p.raceBest, (uint16_t)82);
  CHECK(!p.miniResult(MG_COUNT, 50, 18, 0));
}

TEST(minigames, a_rescue_trains_strength_and_keeps_the_quickest) {
  Pet p;
  makePet(p, 25);
  const uint8_t spe = p.trSpe;
  CHECK(!p.miniResult(MG_RESCUE, 0, 8, 0));  // it got away: no record
  CHECK_EQ(p.rescueBest, (uint16_t)0);
  CHECK(p.trAtk > 0);
  CHECK_EQ(p.trSpe, spe);
  CHECK(p.miniResult(MG_RESCUE, 240, 18, 10));
  CHECK(!p.miniResult(MG_RESCUE, 300, 18, 10));
  CHECK(p.miniResult(MG_RESCUE, 190, 18, 10));
  CHECK_EQ(p.rescueBest, (uint16_t)190);
}

TEST(minigames, records_survive_a_restart) {
  Pet p;
  makePet(p, 25);
  p.miniResult(MG_RACE, 90, 18, 0);
  p.miniResult(MG_MOLE, 41, 18, 0);
  p.miniResult(MG_CATCH, 17, 8, 0);
  p.miniResult(MG_RESCUE, 215, 18, 10);
  Pet q;
  q.begin();
  CHECK_EQ(q.rescueBest, (uint16_t)215);
  CHECK_EQ(q.raceBest, (uint16_t)90);
  CHECK_EQ(q.moleHi, (uint16_t)41);
  CHECK_EQ(q.catchHi, (uint16_t)17);
}

TEST(battle, no_battle_asleep_or_as_an_egg) {
  Pet p;
  makePet(p, 25);
  p.toggleLight();
  CHECK(!p.battleEnd(true, 19));
  CHECK_EQ(p.wins, (uint16_t)0);
  Pet e;
  mockNvsReset();
  e.begin();
  CHECK(!e.battleEnd(true, 19));
}

TEST(battle, the_shield_trains_defence) {
  Pet p;
  makePet(p, 25);
  CHECK_EQ(p.trainDefense(40), (uint8_t)10);
  CHECK_EQ(p.trDef, (uint8_t)10);
  CHECK_EQ(p.shieldHi, (uint16_t)40);
  CHECK_EQ(p.diaryAt(p.diaryCount() - 1)->kind, (uint8_t)DK_SHIELD_HI);
  CHECK_EQ(p.trainDefense(200), (uint8_t)18);  // capped per round, like the bag
}

// ---------------------------------------------------------------- stones
TEST(stones, the_table_matches_the_dex) {
  for (int16_t d = 1; d <= 151; d++)
    for (uint8_t st = 0; st < ST_COUNT; st++) {
      const int16_t to = stoneEvolution(d, st);
      if (to && d != 133) CHECK_EQ(to, (int16_t)DEX_TBL[d].evolvesTo);
    }
  CHECK_EQ(stoneEvolution(4, ST_FIRE), (int16_t)0);  // Charmander levels up
  CHECK_EQ(stoneEvolution(25, ST_COUNT), (int16_t)0);
}

TEST(stones, a_stone_evolves_from_half_its_stage_when_well_cared_for) {
  Pet p;
  makePet(p, 25);  // Pikachu, thunder stone
  p.ageMinutes = 14 * 60;  // level 15
  CHECK(!p.canStoneEvolve(ST_THUNDER));  // no stone yet
  p.stones[ST_THUNDER] = 1;
  p.stones[ST_FIRE] = 1;
  CHECK(!p.canStoneEvolve(ST_THUNDER));  // too young
  p.ageMinutes = 15 * 60;  // level 16, but not half its stage yet
  CHECK(!p.canStoneEvolve(ST_THUNDER));
  p.ageMinutes = STONE_STAGE_MINUTES - 1;
  CHECK(!p.canStoneEvolve(ST_THUNDER));
  p.ageMinutes = STONE_STAGE_MINUTES;  // half the wait of its usual evolution
  CHECK(p.canStoneEvolve(ST_THUNDER));
  CHECK(!p.canEvolveNow());
  CHECK(!p.canStoneEvolve(ST_FIRE));  // the wrong stone
  CHECK_EQ(p.stoneToOffer(), (int8_t)ST_THUNDER);
  p.careMistakes = 1;  // a slip-up in the stage holds it back, as by level
  CHECK(!p.canStoneEvolve());
  p.careMistakes = 0;
  p.fullness = 39;
  CHECK(!p.canStoneEvolve());
  p.fullness = 80;
  CHECK(p.wantStoneButton());
  CHECK(!p.evolveWithStone(ST_FIRE));
  CHECK(p.evolveWithStone(ST_THUNDER));
  CHECK_EQ(p.speciesId, (int16_t)26);
  CHECK_EQ(p.prevSpeciesId, (int16_t)25);
  CHECK_EQ(p.stones[ST_THUNDER], (uint8_t)0);
  CHECK_EQ(p.stones[ST_FIRE], (uint8_t)1);
  CHECK(p.isRegistered(26));
  CHECK(p.evolving());
}

TEST(stones, eevee_takes_the_branch_of_its_stone) {
  static const uint8_t st[3] = { ST_WATER, ST_THUNDER, ST_FIRE };
  for (int i = 0; i < 3; i++) {
    Pet p;
    makePet(p, 133);
    p.ageMinutes = STONE_STAGE_MINUTES;
    p.stones[st[i]] = 1;
    CHECK(p.evolveWithStone(st[i]));
    CHECK_EQ(p.speciesId, (int16_t)(134 + i));
  }
}

TEST(stones, the_button_waits_for_the_level_only_with_eevee) {
  Pet p;
  makePet(p, 25);
  p.stones[ST_THUNDER] = 1;
  p.ageMinutes = STAGE_MIN_MINUTES;  // its whole stage: it evolves for free, the stone is kept
  CHECK(p.canEvolveNow());
  CHECK(!p.wantStoneButton());
  Pet e;
  makePet(e, 133);
  e.stones[ST_WATER] = 1;
  e.ageMinutes = STAGE_MIN_MINUTES;  // Eevee: the stone picks the branch, so it is offered anyway
  CHECK(e.wantStoneButton());
  e.declineEvolve();
  CHECK(!e.wantStoneButton());
}

TEST(stones, a_good_round_gives_one_a_day_per_game) {
  Pet p;
  makePet(p, 25);
  p.lastSeenEpoch = 1000u * 86400 + 3600;
  CHECK_EQ(p.miniStone(MG_MOLE, false), (int8_t)-1);
  const int8_t st = p.miniStone(MG_MOLE, true);
  CHECK_RANGE(st, (int8_t)0, (int8_t)(ST_COUNT - 1));
  CHECK_EQ(p.stones[st], (uint8_t)1);
  CHECK_EQ(p.miniStone(MG_MOLE, true), (int8_t)-1);  // that game, already today
  CHECK(p.miniStone(MG_RACE, true) >= 0);             // another game still can
  p.lastSeenEpoch += 86400;
  CHECK(p.miniStone(MG_MOLE, true) >= 0);  // a new day
  CHECK_EQ(p.miniStone(MG_COUNT, true), (int8_t)-1);
}

TEST(stones, a_full_bag_takes_no_more) {
  Pet p;
  makePet(p, 25);
  p.lastSeenEpoch = 1000u * 86400;
  for (uint8_t &s : p.stones) s = STONE_MAX;
  CHECK_EQ(p.miniStone(MG_CATCH, true), (int8_t)-1);
}

TEST(stones, the_bag_is_kept_across_pets_and_restarts) {
  Pet p;
  makePet(p, 25);
  p.stones[ST_MOON] = 2;
  p.lastSeenEpoch = 1000u * 86400;
  p.miniStone(MG_RACE, true);
  uint8_t total = 0;
  for (uint8_t s : p.stones) total += s;
  CHECK_EQ(total, (uint8_t)3);
  p.release();
  mockAdvanceMillis(CEREMONY_MS + 1);
  p.update(millis());
  Pet q;
  q.begin();
  uint8_t after = 0;
  for (uint8_t s : q.stones) after += s;
  CHECK_EQ(after, (uint8_t)3);
  CHECK_EQ(q.stones[ST_MOON] >= 2, true);
}

// ---------------------------------------------------------------- expeditions
static const uint32_t T0 = 1000u * 86400 + 12 * 3600;

TEST(trip, it_goes_only_fed_rested_awake_and_with_a_clock) {
  Pet p;
  makePet(p, 25);
  setStats(p, 80, 80, 80, 80);
  CHECK(!p.canTrip());  // no clock yet
  p.setClock(T0);
  CHECK(p.canTrip());
  p.energy = 49;
  CHECK(!p.canTrip());
  p.energy = 80;
  p.fullness = 39;
  CHECK(!p.canTrip());
  p.fullness = 80;
  p.toggleLight();
  CHECK(!p.canTrip());
  p.toggleLight();
  CHECK(!p.startTrip(6, 3));  // no such place
  CHECK(!p.startTrip(2, TRIP_MIN_HOURS - 1));  // never under an hour
  CHECK(!p.startTrip(2, TRIP_MAX_HOURS + 1));
  CHECK(p.startTrip(2, 3));
  CHECK(p.away());
  CHECK_EQ(p.tripBack, T0 + 3u * 3600);
  CHECK(!p.canTrip());  // already away
}

TEST(trip, any_length_from_one_hour_to_a_day) {
  Pet p;
  makePet(p, 25);
  setStats(p, 80, 80, 80, 80);
  p.setClock(T0);
  CHECK(p.startTrip(1, 5));
  CHECK_EQ(p.tripHours, (uint8_t)5);
  CHECK_EQ(p.tripBack, T0 + 5u * 3600);
  // what it may bring grows in steps
  CHECK_EQ(tripStonePct(1), (uint8_t)30);
  CHECK_EQ(tripStonePct(2), (uint8_t)30);
  CHECK_EQ(tripStonePct(3), (uint8_t)70);
  CHECK_EQ(tripStonePct(7), (uint8_t)70);
  CHECK_EQ(tripStonePct(8), (uint8_t)100);
  CHECK_EQ(tripStonePct(TRIP_MAX_HOURS), (uint8_t)100);
}

TEST(trip, away_its_needs_wait_and_nothing_reaches_it) {
  Pet p;
  makePet(p, 25);
  setStats(p, 80, 80, 80, 80);
  p.setClock(T0);
  p.startTrip(0, 1);
  const uint32_t age = p.ageMinutes;
  advance(p, 30);
  CHECK_EQ(p.ageMinutes, age + 30);  // it still grows
  CHECK_EQ(p.fullness, (uint8_t)80);
  CHECK_EQ(p.energy, (uint8_t)80);
  CHECK_EQ(p.poops, (uint8_t)0);
  p.feedCandy();
  p.play();
  p.clean();
  CHECK_EQ(p.joy, (uint8_t)80);
  CHECK(!p.battleEnd(true, 19));
  CHECK(!p.miniResult(MG_RACE, 90, 18, 0));
  p.release();
  CHECK_EQ(p.ceremony, (uint8_t)CER_NONE);
  CHECK(!p.canAdopt(1));
}

TEST(trip, it_comes_home_at_its_time_with_loot) {
  for (int seed = 1; seed <= 8; seed++) {
    randomSeed(seed);
    Pet p;
    makePet(p, 25);
    setStats(p, 80, 80, 80, 80);
    p.setClock(T0);
    p.startTrip(2, 8);  // the forest, 8 h: a stone for sure
    p.lastSeenEpoch = T0 + 8u * 3600 - 60;
    p.update(millis());
    CHECK(p.away());
    p.lastSeenEpoch = T0 + 8u * 3600;
    p.update(millis());
    CHECK(!p.away());
    CHECK(p.tripReport);
    CHECK_EQ(p.tripLoot.place, (uint8_t)2);
    CHECK_EQ(p.tripLoot.hours, (uint8_t)8);
    CHECK(p.tripLoot.stone >= 0);
    CHECK_EQ(p.stones[p.tripLoot.stone], (uint8_t)1);
    CHECK(p.tripLoot.seen[0] > 0);
    CHECK(p.isSeen(p.tripLoot.seen[0]));
    CHECK_EQ(DEX_TBL[p.tripLoot.seen[0]].biome, (uint8_t)2);
    CHECK_EQ(p.tripLoot.trained, (uint8_t)6);
    CHECK_EQ(p.energy, (uint8_t)40);  // tired
    CHECK(!p.canTrip());  // not before its report is seen
    CHECK_EQ(p.diaryAt(p.diaryCount() - 1)->kind, (uint8_t)DK_TRIP);
    p.tripSeen();
    CHECK(!p.tripReport);
  }
}

TEST(trip, called_home_early_it_brings_its_share) {
  Pet p;
  makePet(p, 25);
  setStats(p, 80, 80, 80, 80);
  p.setClock(T0);
  CHECK(!p.recallTrip());  // not away
  p.startTrip(2, 8);       // the forest, 8 h
  p.lastSeenEpoch = T0 + 4u * 3600;  // half of it
  CHECK(p.recallTrip());
  CHECK(!p.away());
  CHECK(p.tripReport);
  CHECK_EQ(p.tripLoot.hours, (uint8_t)8);
  CHECK_EQ(p.tripLoot.trained, (uint8_t)3);  // half of 6
  CHECK_EQ(p.energy, (uint8_t)60);           // half as tired
  CHECK_EQ(p.fullness, (uint8_t)63);         // and as hungry
  CHECK(p.tripLoot.seen[0] > 0);             // one of three species
  CHECK_EQ(p.tripLoot.seen[1], (int16_t)0);
  CHECK_EQ(p.tripLoot.seen[2], (int16_t)0);
  CHECK_EQ(p.diaryAt(p.diaryCount() - 1)->kind, (uint8_t)DK_TRIP);
  CHECK(!p.recallTrip());  // home already
}

TEST(trip, called_back_at_once_it_brings_nothing) {
  for (int seed = 1; seed <= 8; seed++) {
    randomSeed(seed);
    Pet p;
    makePet(p, 25);
    setStats(p, 80, 80, 80, 80);
    p.setClock(T0);
    p.startTrip(2, 8);
    CHECK(p.recallTrip());
    CHECK_EQ(p.tripLoot.stone, (int8_t)-1);
    CHECK_EQ(p.tripLoot.seen[0], (int16_t)0);
    CHECK_EQ(p.tripLoot.trained, (uint8_t)0);
    CHECK_EQ(p.energy, (uint8_t)80);
    CHECK_EQ(p.fullness, (uint8_t)80);
  }
}

TEST(trip, switched_off_the_trip_minutes_only_age_it) {
  Pet p;
  makePet(p, 25);
  setStats(p, 80, 80, 80, 80);
  p.setClock(T0);
  p.startTrip(0, 1);  // 1 h
  const uint32_t age = p.ageMinutes;
  p.syncClock(T0 + 3 * 3600);  // off for 3 h: 1 away, 2 at home
  CHECK(!p.away());
  CHECK(p.tripReport);
  CHECK_EQ(p.ageMinutes, age + 180);
  CHECK(p.fullness < 80 - 15);  // its trip's hunger, then two hours at home
}

TEST(trip, the_trip_survives_a_restart) {
  Pet p;
  makePet(p, 25);
  setStats(p, 80, 80, 80, 80);
  p.setClock(T0);
  p.startTrip(4, 3);
  Pet q;
  q.begin();
  CHECK(q.away());
  CHECK_EQ(q.tripBack, T0 + 3u * 3600);
  CHECK_EQ(q.tripPlace, (uint8_t)4);
}

// ---------------------------------------------------------------- birthdays, dances
TEST(birthday, one_a_day_of_life_blown_out_once) {
  Pet p;
  makePet(p, 25);
  CHECK(!p.birthdayDue());
  p.ageMinutes = 1440;
  CHECK(p.birthdayDue());
  const uint8_t joy = p.joy;
  CHECK(p.blowCandles());
  CHECK(p.joy > joy);
  CHECK(!p.birthdayDue());
  CHECK(!p.blowCandles());
  CHECK_EQ(p.diaryAt(p.diaryCount() - 1)->kind, (uint8_t)DK_BIRTHDAY);
  p.ageMinutes = 4 * 1440;  // days missed: one cake, for the age it is
  CHECK(p.blowCandles());
  CHECK_EQ(p.birthdays, (uint16_t)4);
  CHECK(!p.birthdayDue());
  p.ageMinutes = 5 * 1440;
  p.toggleLight();
  CHECK(!p.birthdayDue());  // not asleep
}

TEST(birthday, a_new_pet_starts_from_zero) {
  Pet p;
  makePet(p, 25);
  p.ageMinutes = 3 * 1440;
  p.blowCandles();
  p.release();
  mockAdvanceMillis(CEREMONY_MS + 1);
  p.update(millis());
  p.eggTap();
  p.eggTap();
  p.eggTap();
  CHECK_EQ(p.birthdays, (uint16_t)0);
}

TEST(dance, five_count_a_day) {
  Pet p;
  makePet(p, 25);
  p.lastSeenEpoch = T0;
  p.joy = 10;
  for (int i = 0; i < DANCE_PER_DAY; i++) CHECK(p.danceReward());
  CHECK_EQ(p.dancesToday(), (uint8_t)DANCE_PER_DAY);
  CHECK_EQ(p.joy, (uint8_t)(10 + 6 * DANCE_PER_DAY));
  CHECK(!p.danceReward());
  p.lastSeenEpoch += 86400;
  CHECK_EQ(p.dancesToday(), (uint8_t)0);
  CHECK(p.danceReward());
  p.toggleLight();
  CHECK(!p.danceReward());
}

TEST(minigames, the_balloon_trains_defence) {
  Pet p;
  makePet(p, 25);
  CHECK(p.miniResult(MG_BALLOON, 12, 40, 0));
  CHECK(p.trDef > 0);
  CHECK_EQ(p.trSpe, (uint8_t)0);
  CHECK_EQ(p.balloonHi, (uint16_t)12);
  CHECK(!p.miniResult(MG_BALLOON, 11, 40, 0));
}

// ---------------------------------------------------------------- heirs
// Ends the pet's life with `end` and hatches the egg it leaves.
static void endAndHatch(Pet &p, void (Pet::*end)()) {
  (p.*end)();
  mockAdvanceMillis(CEREMONY_MS + 1);
  p.update(millis());
  p.eggTap();
  p.eggTap();
  p.eggTap();
}

TEST(heir, a_farewell_passes_on_a_quarter_of_the_training_and_the_best_gene) {
  Pet p;
  makePet(p, 6);
  p.ageMinutes = FAREWELL_AGE_MIN;
  p.trAtk = 80;
  p.trDef = 40;
  p.trSpe = 9;
  p.geneAtk = 95;
  p.geneDef = 110;
  p.geneSpe = 100;
  const int16_t parent = p.speciesId;
  CHECK_EQ(p.generation, (uint16_t)1);
  endAndHatch(p, &Pet::startFarewell);
  CHECK(!p.isEgg());
  CHECK_EQ(p.trAtk, (uint8_t)20);
  CHECK_EQ(p.trDef, (uint8_t)10);
  CHECK_EQ(p.trSpe, (uint8_t)2);
  CHECK_EQ(p.geneDef, (uint8_t)110);  // never below the parent's best
  CHECK_EQ(p.generation, (uint16_t)2);
  const DiaryEntry *e = p.diaryAt(p.diaryCount() - 1);
  CHECK_EQ(e->kind, (uint8_t)DK_HEIR);
  CHECK_EQ(e->arg, (uint16_t)parent);
}

TEST(heir, the_line_goes_on_generation_after_generation) {
  Pet p;
  makePet(p, 6);
  for (int g = 2; g <= 4; g++) {
    p.ageMinutes = FAREWELL_AGE_MIN;
    endAndHatch(p, &Pet::startFarewell);
    CHECK_EQ(p.generation, (uint16_t)g);
  }
}

TEST(heir, the_nature_passes_on_about_half_the_time) {
  Pet p;
  makePet(p, 6);
  int same = 0;
  for (int i = 0; i < 60; i++) {
    p.nature = NAT_VAIN;
    p.ageMinutes = FAREWELL_AGE_MIN;
    endAndHatch(p, &Pet::startFarewell);
    same += p.nature == NAT_VAIN;
  }
  CHECK_RANGE(same, 24, 48);  // a half, plus a fifth of the other half by chance
}

TEST(heir, a_runaway_or_a_release_breaks_the_line) {
  Pet p;
  makePet(p, 6);
  p.ageMinutes = FAREWELL_AGE_MIN;
  endAndHatch(p, &Pet::startFarewell);
  CHECK_EQ(p.generation, (uint16_t)2);
  p.trAtk = 80;
  endAndHatch(p, &Pet::startRunaway);
  CHECK_EQ(p.generation, (uint16_t)1);
  CHECK_EQ(p.trAtk, (uint8_t)0);
  p.ageMinutes = FAREWELL_AGE_MIN;
  endAndHatch(p, &Pet::startFarewell);
  p.trAtk = 80;
  endAndHatch(p, &Pet::release);
  CHECK_EQ(p.generation, (uint16_t)1);
  CHECK_EQ(p.trAtk, (uint8_t)0);
}

TEST(heir, the_egg_keeps_its_inheritance_over_a_restart) {
  Pet p;
  makePet(p, 6);
  p.ageMinutes = FAREWELL_AGE_MIN;
  p.trSpe = 60;
  p.startFarewell();
  mockAdvanceMillis(CEREMONY_MS + 1);
  p.update(millis());
  CHECK(p.isEgg());
  Pet q;
  q.begin();
  q.eggTap();
  q.eggTap();
  q.eggTap();
  CHECK_EQ(q.trSpe, (uint8_t)15);
  CHECK_EQ(q.generation, (uint16_t)2);
}

// ---------------------------------------------------------------- hall of fame
TEST(fame, every_end_goes_into_the_hall) {
  Pet p;
  makePet(p, 6);
  CHECK_EQ(p.fameCount(), (uint8_t)0);
  p.ageMinutes = FAREWELL_AGE_MIN + 1440;
  strcpy(p.nick, "Chispa");
  p.medals = 0x0B;
  const int16_t first = p.speciesId;
  const uint16_t lv = p.level();
  endAndHatch(p, &Pet::startFarewell);
  CHECK_EQ(p.fameCount(), (uint8_t)1);
  const FameEntry *f = p.fameAt(0);
  CHECK_EQ(f->dex, first);
  CHECK_EQ(f->level, lv);
  CHECK_EQ(f->days, (uint16_t)4);
  CHECK_EQ(f->medals, (uint8_t)3);
  CHECK_EQ(f->end, (uint8_t)CER_FAREWELL);
  CHECK_EQ(f->gen, (uint16_t)1);
  CHECK_STREQ(f->nick, "Chispa");
  endAndHatch(p, &Pet::startRunaway);
  endAndHatch(p, &Pet::release);
  CHECK_EQ(p.fameCount(), (uint8_t)3);
  CHECK_EQ(p.fameAt(1)->end, (uint8_t)CER_RUNAWAY);
  CHECK_EQ(p.fameAt(1)->gen, (uint16_t)2);
  CHECK_EQ(p.fameAt(2)->end, (uint8_t)CER_RELEASE);
}

TEST(fame, the_hall_keeps_the_last_ones) {
  Pet p;
  makePet(p, 6);
  for (int i = 0; i < FAME_LEN + 2; i++) {
    snprintf(p.nick, sizeof(p.nick), "P%d", i);
    endAndHatch(p, &Pet::release);
  }
  CHECK_EQ(p.fameCount(), (uint8_t)FAME_LEN);
  CHECK_STREQ(p.fameAt(0)->nick, "P2");
  CHECK_STREQ(p.fameAt(FAME_LEN - 1)->nick, "P9");
  CHECK(p.fameAt(FAME_LEN) == nullptr);
}

TEST(fame, the_hall_survives_a_restart) {
  Pet p;
  makePet(p, 6);
  strcpy(p.nick, "Lumo");
  endAndHatch(p, &Pet::release);
  Pet q;
  q.begin();
  CHECK_EQ(q.fameCount(), (uint8_t)1);
  CHECK_STREQ(q.fameAt(0)->nick, "Lumo");
}

// ---------------------------------------------------------------- the league
TEST(league, a_leader_beaten_gives_its_badge_once_and_in_order) {
  Pet p;
  makePet(p, 25);
  CHECK(!p.leagueWin(1));  // the first one first
  CHECK(p.leagueWin(0));
  CHECK_EQ(p.badges, (uint8_t)0x01);
  const DiaryEntry *e = p.diaryAt(p.diaryCount() - 1);
  CHECK_EQ(e->kind, (uint8_t)DK_BADGE);
  CHECK_EQ(e->arg, (uint16_t)0);
  CHECK(!p.leagueWin(0));
  CHECK(p.leagueWin(1));
  CHECK_EQ(p.badges, (uint8_t)0x03);
  CHECK(!p.leagueWin(8));
}

TEST(league, the_badges_are_the_players_and_outlive_the_pet) {
  Pet p;
  makePet(p, 25);
  p.leagueWin(0);
  endAndHatch(p, &Pet::release);
  CHECK_EQ(p.badges, (uint8_t)0x01);
  Pet q;
  q.begin();
  CHECK_EQ(q.badges, (uint8_t)0x01);
}
