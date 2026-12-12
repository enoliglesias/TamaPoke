// TamaPoke - tamagotchi pixel art inspirado en la gen 1
// para Waveshare ESP32-S3-Touch-AMOLED-1.75 (por defecto)
// y, como soporte experimental, la ESP32-S3-Touch-AMOLED-1.75C (-DBOARD_AMOLED_175C=1)
//
// Librerias (Library Manager o repo de Waveshare):
//   - "GFX Library for Arduino" (moononournation), con soporte CO5300 QSPI
//   - "SensorLib" (Lewis He), driver tactil CST9217
//
// Original 1.75: ESP32S3 Dev Module | Flash 16MB | PSRAM OPI | CDC On Boot
//                Partition 16M Flash (3MB APP/9MB FATFS)
// 1.75C:         ESP32S3 Dev Module | Flash 32MB | PSRAM OPI | CDC On Boot
//                -DBOARD_AMOLED_175C=1 + boards/175c/partitions.csv
//                (tools/build_175c.sh). See PORTING.md and board.h.
// SpotPear 1.28 AI Ball: same as the original 1.75 + -DBOARD_SPOTPEAR_BALL128
//                (experimental; 480 canvas shrunk 2:1 to the 240 panel). See board.h.
// ESP32-P4 Knob Touch AMOLED 1.75: ESP32P4 Dev Module | Flash 32MB | PSRAM on |
//                -DBOARD_P4_KNOB_175 (tools/build_p4knob.sh; experimental, MIPI-DSI
//                panel in p4display.cpp, no Wi-Fi/BT). See PORTING.md.
//
// Los sprites y la tabla de especies se generan con tools/sprites.py (emit).

#include <Arduino.h>
#include <Wire.h>
#include "Arduino_GFX_Library.h"
#include "pin_config.h"  // pines + capacidades de placa (pin_config.h / board.h); antes que el driver de tactil
#if TOUCH_POLLING
#include "TouchDrvGT911.hpp"
#else
#include "TouchDrvCSTXXX.hpp"
#endif
// I2C bus and pins of the touch chip: the shared Wire bus unless the board
// gives the touch its own (SpotPear 1.28 AI Ball: Wire1 on 11/7)
#ifndef TOUCH_WIRE
#define TOUCH_WIRE Wire
#endif
#ifndef TP_SDA
#define TP_SDA IIC_SDA
#define TP_SCL IIC_SCL
#endif
#include <U8g2lib.h>  // fuentes CJK (japones); ver applyLangFont()
#include <esp_sleep.h>
#include <driver/gpio.h>
#include "species.h"
#include "dex.h"
#include "pet.h"
#include "sdmon.h"
#include "rtcbat.h"
#include "batcurve.h"
#include "nettime.h"
#include "bttime.h"
#include "clockzone.h"
#include "i18n.h"
#include "audio.h"
#include "blit.h"
#include "power.h"
#include "bootbutton.h"
#include "screenlock.h"
#include "trainingcapture.h"
#include "knob.h"
#include "haptic.h"
#include "fx.h"
#include "sky.h"
#include "daylife.h"
#include "battle.h"
#include "league.h"
#include "shield.h"
#include "minigames.h"
#include <Preferences.h>

// Types used in function signatures go here: the Arduino builder inserts its
// generated prototypes before the first function, ahead of later definitions.
// Where the knob acts: the screen on show, or nothing (locked, dialogs, keyboard...)
enum KnobCtx : uint8_t { KC_NONE, KC_STARTER, KC_FEED, KC_CARD, KC_GALLERY, KC_CLOCK, KC_GAME, KC_BATTLE, KC_SHIELD,
                         KC_GAMEMENU, KC_MINI, KC_TRIP, KC_STONE, KC_SETTINGS };
// One pill of the settings row (clock screen); w = 0 when the board has no such setting
#define PILL_H 40
enum SettingPill : uint8_t { PILL_SND, PILL_VIB, PILL_BRI, PILL_LANG, PILL_COUNT };
// The settings page (swipe down): the four settings as tiles (PILL_* order), the
// date and time and the backup as rows, and the close button.
#define SET_TILE_Y 84
#define SET_TILE_H 64
#define SET_ROW_Y 240
#define SET_ROW_H 48
#define SET_CLOSE_Y 392
#define SET_ITEMS 6
static bool settingsItemShown(int i) { return i == 1 ? HAS_HAPTIC : i == 5 ? HAS_SAVE_BACKUP : true; }

// Version del firmware. Subir este numero en cada release (y manifest.json para
// el instalador web). Se muestra en la pantalla de ajustes y por serie al arrancar.
#define FW_VERSION "1.24"

#if defined(BOARD_GUITION_4848S040)
// ST7701S: la secuencia de init viaja por SPI de 3 hilos y los pixels por el
// bus paralelo RGB (DMA). Cableado y porches copiados literalmente de la
// propia config de Arduino_GFX para este modulo (ESP32_4848S040_86BOX_GUITION
// en examples/PDQgraphicstest/Arduino_GFX_dev_device.h); init st7701_type9,
// la probada en el 4848S040.
Arduino_DataBus *bus = new Arduino_SWSPI(
    GFX_NOT_DEFINED /* DC */, LCD_CS, LCD_SCLK, LCD_MOSI, GFX_NOT_DEFINED /* MISO */);
Arduino_ESP32RGBPanel *rgbpanel = new Arduino_ESP32RGBPanel(
    RGB_DE, RGB_VSYNC, RGB_HSYNC, RGB_PCLK,
    RGB_R0, RGB_R1, RGB_R2, RGB_R3, RGB_R4,
    RGB_G0, RGB_G1, RGB_G2, RGB_G3, RGB_G4, RGB_G5,
    RGB_B0, RGB_B1, RGB_B2, RGB_B3, RGB_B4,
    1 /*hsync pol*/, 10 /*front*/, 8 /*pulso*/, 50 /*back*/,
    1 /*vsync pol*/, 10 /*front*/, 8 /*pulso*/, 20 /*back*/,
    0 /*pclk activo flanco pos*/, RGB_PCLK_HZ /*prefer_speed*/, false /*big endian*/);
// rotation 0 = orientacion nativa del modulo (cuadrada, tactil alineado); si
// el montaje fisico gira la pantalla, ajustar aqui y el swapXY del GT911
Arduino_RGB_Display *panel = new Arduino_RGB_Display(
    LCD_WIDTH, LCD_HEIGHT, rgbpanel, 0 /*rotation*/, true /*auto flush*/,
    bus, GFX_NOT_DEFINED /*RST*/, st7701_type9_init_operations, sizeof(st7701_type9_init_operations));
// retroiluminacion del IPS: pin 38, PWM (el CO5300 la lleva interna)
void displaySetBrightness(uint8_t v) {
  static bool attached = false;
  if (!attached) {
    ledcAttach(LCD_BL, 5000, 8);
    attached = true;
  }
  ledcWrite(LCD_BL, v);
}
#elif defined(BOARD_SPOTPEAR_BALL128)
// SpotPear 1.28 AI Ball: GC9A01A 240x240 over SPI. The UI still draws into the
// 480x480 canvas below; Arduino_Canvas_Half::flush() averages every 2x2 block
// into one panel pixel (halfscale.h) and streams the 240x240 frame.
#include "halfscale.h"
Arduino_DataBus *bus = new Arduino_ESP32SPI(LCD_DC, LCD_CS, LCD_SCLK, LCD_MOSI, GFX_NOT_DEFINED /* MISO */);
Arduino_GC9A01 *panel = new Arduino_GC9A01(bus, LCD_RESET, 0 /*rotation*/, true /*ips*/, PANEL_WIDTH, PANEL_HEIGHT);
// backlight is active LOW: duty 255 = off
void displaySetBrightness(uint8_t v) {
  static bool attached = false;
  if (!attached) {
    ledcAttach(LCD_BL, 5000, 8);
    attached = true;
  }
  ledcWrite(LCD_BL, 255 - v);
}
#define HALF_BAND 8  // panel rows per SPI burst (240 % 8 == 0); buffer stays in internal RAM
class Arduino_Canvas_Half : public Arduino_Canvas {
public:
  using Arduino_Canvas::Arduino_Canvas;
  void flush(bool force_flush = false) override {
    if (!_framebuffer) return;
    static uint16_t band[PANEL_WIDTH * HALF_BAND];
    static uint32_t frames = 0, totalUs = 0;
    uint32_t t0 = micros();
    const uint16_t *src = _framebuffer;
    panel->startWrite();  // one SPI transaction for the whole frame
    panel->writeAddrWindow(0, 0, PANEL_WIDTH, PANEL_HEIGHT);
    for (int y = 0; y < PANEL_HEIGHT; y += HALF_BAND) {
      for (int k = 0; k < HALF_BAND; k++, src += 2 * WIDTH)
        halfscaleRows565(src, src + WIDTH, band + k * PANEL_WIDTH, PANEL_WIDTH);
      bus->writePixels(band, PANEL_WIDTH * HALF_BAND);
    }
    panel->endWrite();
    // report the cost once, averaged over the first 30 frames (for the fps note)
    if (frames < 30) {
      totalUs += micros() - t0;
      if (++frames == 30)
        Serial.printf("flush 480->240: %lu us/frame avg over 30 frames (SPI %d MHz)\n",
                      (unsigned long)(totalUs / 30), DISPLAY_BEGIN_HZ / 1000000);
    }
  }
};
#define CANVAS_CLASS Arduino_Canvas_Half
#elif defined(BOARD_P4_KNOB_175)
// P4 Knob: the CO5300 is on MIPI-DSI. P4Co5300Dsi (p4display.h) is the canvas
// output and keeps the setBrightness/displayOn/displayOff calls of Arduino_CO5300.
#include "p4display.h"
P4Co5300Dsi *panel = new P4Co5300Dsi(LCD_WIDTH, LCD_HEIGHT);
void displaySetBrightness(uint8_t v) { panel->setBrightness(v); }
// Draws straight into the panel's buffers: no copy per frame (p4display.h)
#define CANVAS_CLASS P4Canvas
#else
Arduino_DataBus *bus = new Arduino_ESP32QSPI(
  LCD_CS, LCD_SCLK, LCD_SDIO0, LCD_SDIO1, LCD_SDIO2, LCD_SDIO3);
Arduino_CO5300 *panel = new Arduino_CO5300(
  bus, LCD_RESET, 0 /*rotation*/, LCD_WIDTH, LCD_HEIGHT, 6, 0, 0, 0);
void displaySetBrightness(uint8_t v) { panel->setBrightness(v); }
#endif
// Framebuffer completo en PSRAM: dibujamos todo y hacemos flush() (sin parpadeo)
#ifndef CANVAS_CLASS
#define CANVAS_CLASS Arduino_Canvas
#endif
Arduino_Canvas *gfx = new CANVAS_CLASS(LCD_WIDTH, LCD_HEIGHT, panel);

#if TOUCH_POLLING
TouchDrvGT911 touch;
#elif defined(BOARD_SPOTPEAR_BALL128)
TouchDrvCST816 touch;
#else
TouchDrvCST92xx touch;
#endif
// fuente CJK activa: de momento siempre false, la carga llegara con el
// soporte de japones/coreano/chino (ver PR #13)
bool gCjkFont = false;
Pet pet;

// sprite animado de la SD para la especie actual (si existe el archivo)
SdMon mon;          // sprite B/N (respaldo y minijuego si no hay PMD)
PmdMon pmd;         // sprite PMD multi-accion (pantalla principal)
PmdMon evoPmd;      // forma anterior, solo durante el parpadeo de evolucion
int16_t monFor = -2;
bool monShinyFor = false;

// comportamiento del bicho en pantalla
struct {
  uint8_t mode = 0;     // 0 idle, 1 paseo, 2 gesto one-shot
  uint8_t act = PMD_IDLE;
  uint32_t t0 = 0;      // inicio de la animacion en curso
  uint32_t until = 0;   // fin del estado actual
  float x = LCD_WIDTH / 2, targetX = LCD_WIDTH / 2;
} beh;
uint32_t walkLast = 0;  // instante del ultimo paso del paseo (0 = ninguno aun)
#define PET_GROUND 304  // linea de suelo de la mascota
PmdMon galleryPmd;  // sprite grande de la vista detalle de la galeria (PMD/TPK2, legal)

// galeria pokedex
bool galleryOpen = false;
bool galleryDirty = false;
int galleryPage = 0;        // 10 paginas de 16
int16_t galleryDetail = 0;  // dex en vista detalle, 0 = rejilla
bool galleryAsk = false;    // detail view: the "raise this one?" dialog is open
// Reads the numbers next to a gallery detail ahead, for the knob to show at once
static void prefetchAround(int dex) {
  if (dex < 151) spritePrefetch(dex + 1, pet.isShinyRegistered(dex + 1));
  if (dex > 1) spritePrefetch(dex - 1, pet.isShinyRegistered(dex - 1));
}

bool screenOff = false;       // original 1.75: single PWR; 1.75C: triple-press lock
uint8_t userDim = 0;          // nivel de brillo de ajustes (power.h): 0 alto, 1 medio, 2 bajo
bool cardOpen = false;        // ficha del bicho (deslizar vertical)
bool kbOpen = false;          // teclado para renombrar al bicho
char nameBuf[12] = "";
uint8_t nameLen = 0;
uint8_t cardPage = 0;         // 0 perfil, 1 stats+medallas
bool clockOpen = false;       // pantalla de ajuste de hora (deslizar abajo)
bool clockEdit = false;       // within the settings: the date and time screen
bool clockDirty = false;      // a field was changed: only then does OK set the clock
ClockFields clockF = { kClockFirstYear, 1, 1, 12, 0 };  // fecha y hora en edicion

// escena de bano: espuma sobre el bicho y limpieza al reventar
uint32_t bathUntil = 0;
bool bathPending = false;
uint32_t feedMenuUntil = 0;   // selector de comida abierto hasta este millis

// minijuego "toques": mantener la pokeball en el aire
bool gameOpen = false;
uint32_t gameOverUntil = 0;
float ballX, ballY, ballVX, ballVY, gamePetX;
uint32_t lastGameStep = 0;  // ultima llamada a stepGame(): fisica por tiempo real, no por frame
uint16_t gameScore;  // 16 bits: con uint8_t volvia a 0 al pasar de 255 (#48)
uint8_t gameMisses;
float hitX, hitY;             // ultimo golpe (anillo de impacto)
uint32_t hitTime = 0;
bool gameNewHi = false;

// saco de entrenamiento (entrena la fuerza)
bool sackOpen = false;
uint32_t sackUntil = 0, sackOverUntil = 0;
uint16_t sackHits = 0;
float sackShake = 0;
uint8_t sackGain = 0;
bool sackNewHi = false;

// Knob (P4 Knob). knobSel is the highlight a detent moves on the screen on show,
// -1 until the knob is first used there, so touch-only play looks as before:
// food 0-3, starter row 0-2, Pokedex number 1-151 (0 and up = shown).
int16_t knobSel = -1;
uint8_t clockField = CF_HOUR;  // clock screen: the field that the knob and the -/+ buttons change
bool gameKnob = false;   // minigame: the knob moved the pet, so it stops chasing the ball
int knobInjected = 0;    // detents from the KNOB serial command (tests without hands)
#if HAS_DESK_CLOCK
bool deskForced = false;  // DESK 1: the desk clock shown now (tests)
#endif

#if HAS_SKY_DETAIL
SkyFrame gSky;          // the scene's last sky, for how the pet takes the weather
bool gSkyValid = false;
#endif

#if HAS_SAVE_BACKUP
// Copies of the save on the SD card (sdmon.h): one a day when the screen dims,
// and on demand from the settings' backup panel, which restores one too. After a
// wipe the first-game screen offers the newest. The copy ends with "when=" and
// the epoch it was made, for the panel; importSave() skips what it does not know.
static char bkText[2048];
static uint32_t bkDay = 0;      // local day of the last copy made this session
bool bkPanel = false;           // settings: the backup panel is open
uint8_t bkNote = 0;             // 1 saved, 2 failed: shown until the panel closes
bool bkConfirm = false;         // RESTORE tapped once: the next tap restores
bool bkInfo = false;            // there is a copy, and these say whose
int16_t bkDex = 0;
uint16_t bkLv = 0;
char bkNick[12] = "";
uint32_t bkWhen = 0;
#endif

#if HAS_ENCOUNTERS
// A wild Pokemon passing by the scene (wildDex 0: nobody), and the battle a tap
// on it starts (battle.h has the rules).
int16_t wildDex = 0;
uint16_t wildLv = 0;
uint32_t wildSince = 0, wildUntil = 0;
uint32_t wildNext = 0;          // no new one before this millis
PmdMon wildPmd;
bool battleOpen = false;
enum BattlePhase : uint8_t { BP_INTRO, BP_CHOOSE, BP_ACT, BP_END };
enum BattleMove : uint8_t { BM_ATTACK, BM_GUARD, BM_RUN };
struct BattleAct {
  bool byPet;     // the pet acts (else the wild one)
  bool guard;     // a guard, not a blow
};
struct {
  battle::Fighter me, foe;
  uint8_t phase = BP_INTRO;
  uint32_t t0 = 0;              // the phase's (or the act's) start
  BattleAct acts[2];
  uint8_t nActs = 0, cur = 0;
  bool meGuard = false, foeGuard = false;           // this turn
  bool meCharged = false, foeCharged = false;       // guarded last turn: the next blow is stronger
  uint16_t meFrom = 0, foeFrom = 0;                 // hp before the last blow, for the bar to slide
  uint32_t meHitAt = 0, foeHitAt = 0;               // and when it landed
  uint16_t lastDmg = 0;
  uint8_t lastQuarters = 4;
  int8_t result = 0;            // 1 won, -1 lost, 2 got away
  bool hitDone = false;         // the act on show has had its effect
  bool spar = false;            // a sparring match from the card, not a visitor
  int8_t leader = -1;           // a league leader's match (league.h): which, -1 none
  bool lastCrit = false;
  uint8_t hits = 0, guards = 0, firsts = 0;  // how the pet fought (battle::styleOf)
  uint8_t focus = battle::STYLE_NONE;        // the stat a win trained most, and by how much
  uint8_t gain = 0;
} bt;
static char wildMsg[80];
uint8_t sparStreak = 0;  // sparring wins in a row (not kept over a restart)
#endif

#if HAS_GAME_MENU
// The play button opens a menu of five minigames (minigames.h) instead of the
// ball game, and the expedition: a straight race run with the knob, Diglett to
// tap, berries to catch, a balloon to blow up and a Pokemon to pull out of a
// river. The balloon trains DEFENCE, the rescue STRENGTH, the others SPEED
// (Pet::miniResult).
uint32_t gameMenuUntil = 0;     // the menu is open until this millis
#define GM_Y 172                // two columns of three rows: race and mole, catcher and balloon,
#define GM_ROW 60               // rescue and expedition
#define GM_H 54
#define GM_TW 172               // a tile: the game's icon, its name and its record
#define GM_X0 (CX - GM_TW - 3)
#define GM_SPAN (2 * GM_TW + 6)  // the menu's width
#define GM_ITEMS 6
int8_t miniGame = -1;           // the MG_* on show, -1 none
uint32_t miniT0 = 0, miniLast = 0, miniOverUntil = 0;
uint16_t miniScore = 0;
bool miniNewHi = false;
uint8_t miniGain = 0;           // the SPEED training the round gave
bool miniTrial = false;         // started with MINI over serial: no rewards and no records (tests)
PmdMon miniPmd[3];              // race: the rival; mole: Diglett, a golden one, Voltorb
int16_t miniRivalDex = 0;
// race
race::Runner rcMe, rcFoe;       // the rival's runner keeps only its distance and next obstacle
float rcTop = 240, rcPace = 170;
race::Obstacle rcObs[race::kMaxObstacles], rcFoeObs[race::kMaxObstacles];  // the pet's lane, the rival's
uint8_t rcObsN = 0, rcFoeObsN = 0;
uint32_t rcFoeRnd = 0;          // which of its rocks the rival trips over
uint32_t rcFoeAirUntil = 0, rcFoeStumbleUntil = 0, rcAnimMe = 0, rcAnimFoe = 0;
bool rcWon = false;
// rescue (the Pokemon in the river is miniPmd[0], miniRivalDex)
rescue::Rope rsRope;
uint32_t rsSurgeAt = 0, rsSurgeEnd = 0;  // the current's next surge
uint32_t rsEndAt = 0;           // decided: the last moment stays on show until this millis
uint32_t rsPullAt = 0;          // the last detent reeled in: the pet leans back
uint16_t rsTenths = 0;          // how long the rescue took
bool rsWasSurge = false;
static bool rsSurging(uint32_t now) { return now >= rsSurgeAt && now < rsSurgeEnd; }
// mole
struct MolePop {
  int8_t hole;                  // -1: none
  uint8_t kind;
  uint32_t at, until, hitAt;    // hitAt 0: not hit
  int8_t pts;                   // what the tap on it scored
};
MolePop mlPops[mole::kMaxUp];
uint32_t mlNext = 0, mlFlashUntil = 0, mlPetUntil = 0;
uint8_t mlCombo = 0, mlPetAct = PMD_IDLE;
// catcher
struct CatchDrop {
  int16_t x;                    // from the centre
  uint8_t kind;
  uint32_t at;
  float speed;
  bool live;
};
CatchDrop ctDrops[6];
uint32_t ctNext = 0, ctHurtUntil = 0, ctYumUntil = 0;
uint16_t ctN = 0, ctBerries = 0;
uint8_t ctLives = catcher::kLives;
float ctPetX = 0;
int ctLastX = 0;
int8_t ctFacing = 1;
// balloon
struct BalloonThing {
  float x, y;
  uint8_t kind;
  bool live;
};
BalloonThing blThings[6];
float blY = 0, blV = 0;
uint32_t blNext = 0, blHurtUntil = 0, blStarUntil = 0;
uint8_t blLives = balloon::kLives;
int8_t miniStoneGot = -1;       // the stone the round earned, -1 none
static const uint8_t EEVEE_STONES[3] = { ST_WATER, ST_THUNDER, ST_FIRE };  // Vaporeon, Jolteon, Flareon

// The expedition's setup screen (from the play menu): where and for how long.
bool tripOpen = false;
uint8_t tripPlace = 0, tripLen = TRIP_DEFAULT_HOURS;  // where and how many hours
bool tripKnobHours = true;  // the knob sets the hours; false: the place
// Evolving with a stone: Eevee's picker (the others ask in the choice dialog).
bool stonePick = false;
#define TRIP_WIN_Y 80           // the window on the place
#define TRIP_WIN_H 116
#define TRIP_DUR_Y 250          // - hours +
#define TRIP_GO_Y 336           // the button
#define TRIP_GO_H 52
#define TRIP_CLOSE_Y 420        // and the close button under it
#define RECALL_W 240            // away: the button that calls it home, and its question
#define RECALL_Y 368
#define RECALL_H 48
#define RECALL_DLG_Y 150
#define RECALL_DLG_BTN_Y 258
#endif

#if HAS_MIC
// The microphones' reactions on the main screen: a double clap makes the pet jump to
// it, music makes it dance, and a blow puts its birthday candles out.
micdet::Detector micDet;
uint32_t touchAt = 0;  // a finger on the panel: its taps reach the microphones
uint32_t clapUntil = 0, lastClapJoy = 0;
bool dancing = false, danceCounted = false;
uint32_t danceSince = 0, danceTagUntil = 0, bdayDoneUntil = 0;
#endif

#if HAS_SHIELD_GAME
// The shield game (shield.h): the knob or a finger turns a shield round the pet
// against rocks thrown at it; each block trains the defence.
bool shieldOpen = false;
int shDeg = 0;                  // where the shield faces
shield::Rock shRock;
uint32_t shRockT0 = 0;          // when the rock's warning mark appeared
uint16_t shRockN = 0, shBlocks = 0;
uint8_t shMisses = 0;
uint8_t shRockState = 0;        // 0 warning, 1 flying, 2 blocked, 3 got through
uint32_t shResolvedAt = 0, shOverUntil = 0, shHurtUntil = 0;
uint8_t shGain = 0;
bool shNewHi = false;
#endif

#if HAS_SAVE_BACKUP
// Reads whose the newest copy is, for the panel and the first-game screen.
static void backupRefresh() {
  bkInfo = false;
  if (!backupRead(0, bkText, sizeof(bkText))) return;
  bkInfo = Pet::peekSave(bkText, bkDex, bkLv, bkNick, sizeof(bkNick)) && bkDex >= 1 && bkDex <= DEX_COUNT;
  const char *w = strstr(bkText, "\nwhen=");
  bkWhen = w ? (uint32_t)strtoul(w + 6, nullptr, 10) : 0;
}

// Writes a copy of the save now; true if it reached the card.
static bool backupNow() {
  size_t n = pet.exportSave(bkText, sizeof(bkText) - 24);
  if (!n) return false;
  n += snprintf(bkText + n, sizeof(bkText) - n, "when=%lu\n", (unsigned long)pet.lastSeenEpoch);
  const bool ok = backupWrite(bkText, n);
  Serial.printf("BACKUP %s (%u bytes)\n", ok ? "ok" : "failed", (unsigned)n);
  if (ok) bkDay = clockLocalDay(pet.lastSeenEpoch);
  backupRefresh();
  return ok;
}

// Puts the newest copy (or the one before, gen 1) back; the sprites follow by
// themselves (ensureMon).
static bool backupRestore(uint8_t gen) {
  if (!backupRead(gen, bkText, sizeof(bkText))) return false;
  const bool ok = pet.importSave(bkText);
  Serial.printf("RESTORE %s\n", ok ? "ok" : "failed");
  backupRefresh();
  return ok;
}

// Once a day, while the screen is dark: a copy of a pet that is up and about
// (never an egg or the first-game choice, so a wiped board does not overwrite
// the copy it could be restored from).
static void backupDaily() {
  if (!sdReady || pet.isEgg() || pet.awaitingStarter() || pet.ceremony) return;
  const uint32_t day = clockLocalDay(pet.lastSeenEpoch);
  if (!day || day == bkDay) return;
  bkDay = day;  // once a day even if the card is out: no retrying every pass
  backupNow();
}
#endif

// las 9 especies con sprite propio en flash (respaldo sin SD): dex -> indice
int flashIdxForDex(int16_t dex) {
  static const int8_t IDX[10] = { -1, 3, 4, 5, 0, 1, 2, 6, 7, 8 };
  return (dex >= 1 && dex <= 9) ? IDX[dex] : -1;
}

#define CX (LCD_WIDTH / 2)  // centro de la pantalla redonda
#define CY (LCD_HEIGHT / 2)
// desplazamiento horizontal de la UI respecto al diseno original de 466 px (centro 233):
// 0 en Waveshare, 7 en 480x480. Se suma a toda x literal de cajas, botones y zonas tactiles
#define UI_DX (CX - 233)
#define PET_CY 202  // centro vertical del sprite

static const uint16_t INK_K = 0x18C4;  // spriteColor('k')

// botones de icono siguiendo el arco inferior de la pantalla redonda
// (los exteriores van mas altos para no salirse del circulo)
struct Btn {
  int16_t cx, cy;
  const char *const *icon;
};
Btn buttons[4] = {
  { 140 + UI_DX, 390, SPR_ICON_FOOD },   // comer
#if HAS_GAME_MENU
  { 202 + UI_DX, 404, SPR_ICON_GAMES },  // play: the minigame menu
#else
  { 202 + UI_DX, 404, SPR_ICON_PLAY },   // jugar
#endif
  { 264 + UI_DX, 404, SPR_ICON_SLEEP },  // luz: cama despierto, sol dormido
  { 326 + UI_DX, 390, SPR_ICON_CLEAN },  // bano
};
#define BTN_HALF 26  // boton de 52x52
#define BTN_HIT 36   // radio tactil (un poco mas generoso)

// grietas del huevo (pixeles 'k' sobre el sprite)
static const uint8_t CRACK1[][2] = { {15,8},{16,9},{15,10} };
static const uint8_t CRACK2[][2] = { {11,13},{12,14},{11,15},{20,12},{19,13},{20,14} };
// estrellas del modo noche
static const uint16_t STARS[][2] = { {120,140},{330,120},{370,210},{95,230},{280,90},{160,95} };

bool wasPressed = false;
// eleccion de inicial (primera partida): Bulbasaur / Charmander / Squirtle, 3 filas
static const int16_t STARTER_DEX[3] = { 1, 4, 7 };
#define STARTER_ROW_Y 110
#define STARTER_ROW_H 70
#define STARTER_ROW_GAP 8
#define STARTER_RESTORE_Y 346  // the copy on the card, under the three (HAS_SAVE_BACKUP)
#define STARTER_RESTORE_H 46
// boton-CTA de evolucion (centrado, mitad de pantalla)
#define EVO_BTN_W 256
#define EVO_BTN_H 64
#define EVO_BTN_X (CX - EVO_BTN_W / 2)
#define EVO_BTN_Y 172
// boton-CTA de despedida (mas ancho: lleva el nombre + frase)
#define FAR_BTN_W 408
#define FAR_BTN_H 58
#define FAR_BTN_X (CX - FAR_BTN_W / 2)
#define FAR_BTN_Y 176
// el CST9217 avisa por el pin INT cuando hay datos tactiles; lo usamos para no
// leer el bus I2C mientras el chip esta dormido (esa lectura se colgaba ~1s)
volatile bool gTouchIrq = false;
#if HAS_LOCK_CONTROLS
static portMUX_TYPE touchIrqMux = portMUX_INITIALIZER_UNLOCKED;
void IRAM_ATTR touchIsr() {
  portENTER_CRITICAL_ISR(&touchIrqMux);
  gTouchIrq = true;
  portEXIT_CRITICAL_ISR(&touchIrqMux);
}
static bool takeTouchIrq() {
  portENTER_CRITICAL(&touchIrqMux);
  bool pending = gTouchIrq;
  gTouchIrq = false;
  portEXIT_CRITICAL(&touchIrqMux);
  return pending;
}
static TrainingCapture trainingCapture;
static bool trainingCaptureReady = false;
static bool trainingNeedsRelease = false;
#else
void IRAM_ATTR touchIsr() { gTouchIrq = true; }
#endif
uint32_t lastRender = 0;
uint32_t sdEpoch = 0;  // +1 cada vez que se recarga la SD (las miniaturas cambian)
// proteccion del AMOLED: atenuado por inactividad
uint32_t lastInteract = 0;
uint8_t dimStage = 0;        // 0 despierto, 1 atenuado (90s), 2 casi apagado (5min)
bool swallowGesture = false; // el toque que despierta no acciona nada
uint32_t holdStart = 0;     // pulsacion larga sobre el bicho
uint32_t confirmUntil = 0;  // dialogo "soltar?" activo hasta este millis
uint32_t recallAskUntil = 0;  // "call it home?" shown until this millis
uint8_t choiceKind = 0;     // dialogo de decision: 0 ninguno, 1 evolucion, 2 despedida
uint32_t choiceUntil = 0;   // se cierra solo a este millis
int16_t tX0, tY0, tXl, tYl; // gesto en curso (inicio y ultima posicion)
uint32_t tStart = 0;
bool holdFired = false;

// BOOT controls and small overlay; all UI/pet changes stay on the loop task.
#if HAS_LOCK_CONTROLS
BootButton bootButton;
PwrButton pwrButton;
ScreenLock screenLock;
static bool panelSleeping = false;
#if AUTO_SCREEN_OFF
static bool panelAutoOff = false;  // asleep because the screen went dark on battery (power.h)
#endif
static bool touchNeedsRelease = false;
#endif
static uint8_t panelBrightness = 255;  // ultimo brillo enviado al panel (255 = forzar el primero)

#if HAS_LOCK_CONTROLS
// Panel sleep for the pocket lock and the dark screen. On the P4 the DSI stream stops too
// (p4display.h), so the chip can light-sleep; on waking the canvas takes one of the new buffers.
static void panelSleep() {
  panelBrightness = 0;
#if defined(BOARD_P4_KNOB_175)
  panel->suspend();
  static_cast<P4Canvas *>(gfx)->rebind();
#else
  panel->setBrightness(0);
  panel->displayOff();  // CO5300 DISPOFF (0x28), SLPIN (0x10); NOT shared DCDC1
#endif
}

static void panelWake() {
#if defined(BOARD_P4_KNOB_175)
  if (!panel->resume()) {  // no buffers to draw in: start over rather than draw into nothing
    Serial.println("DSI: resume failed, restarting");
    pet.flushSave();
    ESP.restart();
  }
  static_cast<P4Canvas *>(gfx)->rebind();
#else
  panel->displayOn();  // CO5300 DISPON + SLPOUT, library's 120 ms delays
#endif
}
#endif

// Nothing streams to the panel (P4 with the screen dark or locked): no frame can be drawn,
// and only then may the chip light-sleep
static bool panelStreamOff() {
#if defined(BOARD_P4_KNOB_175)
  return panel->suspended();
#else
  return false;
#endif
}
#if HAS_LOCK_CONTROLS
static char controlToast[48] = "";
static uint32_t controlToastUntil = 0;
static bool controlToastVisible = false;
#endif

bool screenIsLocked() {
#if HAS_LOCK_CONTROLS
  return screenLock.locked();
#else
  return false;
#endif
}

#if HAS_LOCK_CONTROLS
void showControlToast(const char *text, uint32_t duration = 1200) {
  if (screenIsLocked()) return;  // sync/pet/serial feedback cannot wake a pocketed device
  snprintf(controlToast, sizeof(controlToast), "%s", text);
  controlToastUntil = millis() + duration;
  controlToastVisible = true;
  galleryDirty = true;
  screenOff = false;
  wakeUI();
}

// Every renderer flushes through this so hints work on settings/gallery too.
void flushUI() {
#if HAS_LOCK_CONTROLS
  if (screenLock.blank(millis())) return;  // no QSPI frames after the lock hint
#endif
  bool lockHint = screenIsLocked();
  const char *hint = lockHint ? "Locked" : controlToast;
  if (lockHint || (controlToastVisible && (int32_t)(controlToastUntil - millis()) > 0)) {
    gfx->fillRoundRect(43, 272, 380, 56, 10, RGB565_BLACK);
    gfx->drawRoundRect(43, 272, 380, 56, 10, RGB565_WHITE);
    gfx->setTextColor(RGB565_WHITE);
    setSize(2);
    setCur(centerX(hint, 2), 284);
    printT(hint);
  }
  gfx->flush();
#if HAS_LOCK_CONTROLS
  screenLock.frameShown(millis());
#endif
}
#else
// Original board: no overlays, the flush is exactly the old one.
inline void flushUI() { gfx->flush(); }
#endif

void startTimePairing();  // 1.75C BOOT long press uses this; defined with the time-sync helpers

#if HAS_LOCK_CONTROLS
// BOOT double / long press. Double is still free (a resync hook can go here later).
// Long press is the physical equivalent of serial BTPAIR.
void bootDoublePress() { Serial.println("BOOT double: no action in this build"); }
void bootLongPress() { startTimePairing(); }
#endif

void pollBootButton() {
#if HAS_LOCK_CONTROLS
  if (screenLock.locked()) return;
  BootButton::Action action = bootButton.update(digitalRead(BOOT_BUTTON_PIN) == LOW, millis());
  if (bootButton.active()) { screenOff = false; wakeUI(); }
  if (action == BootButton::SINGLE) {
    audioSetEnabled(!audioEnabled());  // existing NVS tamapoke/snd setting
    Serial.printf("BOOT single: sound %s (saved)\n", audioEnabled() ? "on" : "muted");
    showControlToast(audioEnabled() ? "Sound on" : "Muted");
    if (audioEnabled()) sfxPlay(SFX_TAP);
  } else if (action == BootButton::DOUBLE) {
    bootDoublePress();
  } else if (action == BootButton::LONG) {
    bootLongPress();
  }
#endif
}

// Poll every loop (not the old 250 ms PMU poll, which misses quick presses).
void pollPwrButton() {
#if HAS_LOCK_CONTROLS
  if (!pwrButton.update(digitalRead(PWR_SENSE_PIN) == PWR_SENSE_PRESSED, millis())) return;
  bool locked = screenLock.toggle();
  // Discard both a partly-entered BOOT gesture and a finger already on the glass.
  bootButton.begin(digitalRead(BOOT_BUTTON_PIN) == LOW, millis());
  wasPressed = false;
  trainingCapture.reset(true);  // discard hits/exit holds across a lock transition
  trainingNeedsRelease = false;
  holdStart = 0;
  holdFired = false;
  swallowGesture = true;
  gTouchIrq = false;
  controlToastVisible = false;
  if (locked) {
    detachInterrupt(digitalPinToInterrupt(TP_INT));
    screenOff = false;  // render only the 600 ms hint, then blank via powerCtx()
    galleryDirty = true;
    lastInteract = millis();
    Serial.println("PWR triple: Locked");
  } else {
    if (panelSleeping) {
      panelWake();
      panelSleeping = false;
    }
    screenOff = false;
    pinMode(TP_INT, INPUT_PULLUP);
    attachInterrupt(digitalPinToInterrupt(TP_INT), touchIsr, FALLING);
    touchNeedsRelease = true;
    gTouchIrq = true;  // one initial sample: swallow any finger held through unlock
    showControlToast("Unlocked");
    Serial.println("PWR triple: Unlocked");
  }
#else
  // Keep the original board's PEK short-press behaviour unchanged.
  static uint32_t lastPwr = 0;
  uint32_t now = millis();
  if (now - lastPwr > 250) {
    lastPwr = now;
    if (pwrShortPressed()) {
      screenOff = !screenOff;
      if (!screenOff) wakeUI();
    }
  }
#endif
}

void updateScreenLock(uint32_t now) {
#if HAS_LOCK_CONTROLS
  // Leave time for the preceding canvas QSPI DMA to finish before sending commands.
  if (screenLock.blank(now) && !panelSleeping && now - lastRender >= 100) {
    panelSleep();
    panelSleeping = true;
    Serial.println("Screen lock: CO5300 off/asleep; touch and BOOT ignored");
  }
#endif
}

// ---------- hora por red: Wi-Fi NTP y Bluetooth (nettime.h, bttime.h) ----------
// Todo es opcional: sin credenciales Wi-Fi ni movil emparejado no se enciende
// ninguna radio y el reloj funciona como siempre.
enum ManualSyncState { SYNC_IDLE, SYNC_WAIT_BT_STOP, SYNC_NTP, SYNC_BLE };
static ManualSyncState manualSyncState = SYNC_IDLE;
static uint32_t manualSyncStarted = 0, manualSyncBleCount = 0;
// After a failed Wi-Fi attempt: a manual sync always falls back to BLE, boot only
// when a phone is already paired.
static bool syncBleFallback = true;
static bool pairingFeedback = false;
static uint32_t pairingBleCount = 0;

// Progress of a manual sync (WIFISYNC / BTPAIR / 1.75C BOOT long press): a
// short status plus detail. On the 1.75C the status is also shown as a toast
// for `ms` milliseconds.
void timeSyncNotice(const char *status, const char *detail, uint32_t ms) {
  Serial.printf("Time sync: %s (%s)\n", status, detail);
#if HAS_LOCK_CONTROLS
  showControlToast(status, ms);  // "Pairing: phone Bluetooth", busy, Time OK, ...
#endif
}

void requestTimeResync() {
  if (manualSyncState != SYNC_IDLE) {
    timeSyncNotice("Already syncing time", "already running", 1200);
    return;
  }
  pairingFeedback = false;
  syncBleFallback = true;
  manualSyncBleCount = btTimeAppliedCount();
  manualSyncStarted = millis();
  manualSyncState = SYNC_WAIT_BT_STOP;
  btTimeStop();  // never run Wi-Fi concurrently with an existing BLE session
  timeSyncNotice("Syncing time...", "queued Wi-Fi NTP, then BLE CTS if needed", 30000);
}

// BTPAIR: 120 s pairing window, existing bonds kept.
void startTimePairing() {
  if (netTimeBusy()) {  // Wi-Fi and BLE never run together
    timeSyncNotice("Busy", "Wi-Fi time sync running, try again in a moment", 1500);
    return;
  }
  manualSyncState = SYNC_IDLE;
  pairingFeedback = true;
  pairingBleCount = btTimeAppliedCount();
  timeSyncNotice("Pairing: phone Bluetooth", "open Settings > Bluetooth on the phone", 5000);
  btSerialCommand("BTPAIR");  // exactly the serial pairing path; preserves bonds
}

// Wi-Fi did not give a time (or there are no credentials): optionally try BLE.
static void startSyncBleFallback() {
  if (syncBleFallback || btTimeHasBond()) {
    manualSyncBleCount = btTimeAppliedCount();
    btTimeStart(45000, false);
    manualSyncState = SYNC_BLE;
    if (syncBleFallback) {
      timeSyncNotice("Syncing time: Bluetooth", "Wi-Fi unavailable; BLE CTS fallback 45s", 60000);
    } else {
      Serial.println("BLE time: advertising 45s for the paired phone (BTSYNC to retry)");
    }
  } else {
    manualSyncState = SYNC_IDLE;
  }
}

// Boot: never waits for the network. The pet starts from the stored clock; a
// Wi-Fi time (if credentials exist) or a paired phone corrects it a moment later,
// and Pet::syncClock() counts only the real gap, never the same minutes twice.
static void startBootTimeSync() {
  syncBleFallback = false;
  manualSyncStarted = millis();
  manualSyncBleCount = btTimeAppliedCount();
  if (netTimeStartAsync()) {
    manualSyncState = SYNC_NTP;
  } else {
    startSyncBleFallback();
  }
}

void pollManualTimeSync() {
  if (manualSyncState == SYNC_WAIT_BT_STOP) {
    // Let at least one UI frame (including DMA) complete before bounded NTP.
    if (millis() - manualSyncStarted < 200) return;
    if (btTimeBusy()) {
      if (millis() - manualSyncStarted > 15000) {
        manualSyncState = SYNC_IDLE;
        timeSyncNotice("Sync failed", "BLE did not stop", 1500);
      }
      return;
    }
    bool started = netTimeStartAsync();  // returns at once; the attempt runs on its own task
    if (started) {
      manualSyncState = SYNC_NTP;
    } else {
      startSyncBleFallback();
    }
  } else if (manualSyncState == SYNC_NTP) {
    uint32_t e = 0;
    NetTimeAsync r = netTimeAsyncTake(&e);
    if (r == NT_OK) {
      rtcSetEpoch(e);  // on this task: the RTC shares the I2C bus with touch and the PMU
      pet.syncClock(rtcEpoch());
      manualSyncState = SYNC_IDLE;
      timeSyncNotice("Time OK", "Wi-Fi NTP", 1500);
    } else if (r == NT_FAIL || r == NT_IDLE) {
      startSyncBleFallback();
    }
  } else if (manualSyncState == SYNC_BLE) {
    if (btTimeAppliedCount() != manualSyncBleCount) {
      manualSyncState = SYNC_IDLE;
      timeSyncNotice("Time OK", "BLE", 1500);
    } else if (!btTimeBusy()) {
      manualSyncState = SYNC_IDLE;
      timeSyncNotice("Sync failed", "Wi-Fi and BLE", 1500);
    }
  }
  if (pairingFeedback) {
    if (btTimeAppliedCount() != pairingBleCount) {
      pairingFeedback = false;
      timeSyncNotice("Bluetooth time OK", "paired phone", 1500);
    } else if (!btTimeBusy()) {
      pairingFeedback = false;
      timeSyncNotice("Pairing window ended", "no time received", 1500);
    }
  }
}

void setup() {
#if defined(BOARD_SPOTPEAR_BALL128)
  // Hold the power latch first: on battery the board switches off without it.
  pinMode(POWER_LATCH_PIN, OUTPUT);
  digitalWrite(POWER_LATCH_PIN, HIGH);
  // Backlight off (active LOW) until the first frame and displaySetBrightness()
  pinMode(LCD_BL, OUTPUT);
  digitalWrite(LCD_BL, HIGH);
#endif
  clockZoneBegin();  // before RTC, NTP, BLE, pet dates, or any civil-time use
  Serial.setRxBufferSize(8192);  // la transferencia a SD llega en bloques de 2 KB
  Serial.begin(115200);
  // CRITICO: sin esto, Serial.print BLOQUEA el juego cuando no hay un
  // monitor serie abierto en el host (el bufer TX del USB CDC se llena
  // y nadie lo vacia) -> con timeout 0 los mensajes se descartan
  // (P4 Knob: Serial is UART0 through a CH343 bridge, which always drains.)
#if ARDUINO_USB_CDC_ON_BOOT
  Serial.setTxTimeoutMs(0);
#endif
  Serial.printf("TamaPoke fw v%s (%s)\n", FW_VERSION, BOARD_NAME);
  Serial.printf("Timezone %s, selftest=%s\n",
                clockZoneName()[0] ? clockZoneName() : "(none, UTC pass-through)",
                clockZoneSelfTest() ? "PASS" : "FAIL");
  loadLang();  // idioma guardado (ES por defecto)
  Wire.begin(IIC_SDA, IIC_SCL);
  // CST9217 (tactil), AXP2101 (PMU) y PCF85063 (RTC) comparten este bus I2C.
  // Red de seguridad para PMU/RTC (SensorLib NO respeta este timeout en el
  // tactil; el cuelgue del tactil dormido se resuelve gateando por INT, ver
  // handleTouch).
  Wire.setTimeOut(50);
  // Ese es el timeout del bus. SensorLib lee con requestFrom() + readBytes(), y
  // readBytes() usa el de Stream (setTimeout, con "o" minuscula), 1000 ms por
  // defecto: si el chip dormido devuelve menos bytes, el bucle se congelaba 1 s
  // (#46). requestFrom() es sincrono, asi que los bytes ya estan o no llegaran.
  Wire.setTimeout(20);
  TOUCH_WIRE.setTimeout(20);  // la SpotPear lleva el tactil en Wire1

#if HAS_PMU
  // CRITICO: encender la alimentacion del panel (BLDO1=OLED VDD 3.3V) ANTES de
  // inicializar el display. Si el PMU se reseteo (drenaje total), este rail
  // queda OFF y la pantalla se ve negra aunque el resto de la placa funcione.
  pmuEnablePanel();
#endif

  // QSPI a 80MHz en la Waveshare (por defecto 40): el flush del framebuffer es
  // el cuello de botella del fps (~56ms a 40MHz). El panel RGB usa el
  // prefer_speed del rgbpanel (RGB_PCLK_HZ). Si mostrara basura, bajarlo.
  if (!gfx->begin(DISPLAY_BEGIN_HZ)) Serial.println("gfx->begin() fallo");
  {  // nivel de brillo guardado (ajustes)
    Preferences p;
    p.begin("tamapoke", true);
    userDim = p.getUChar("bri", 0) % BRIGHT_LEVELS;
    p.end();
  }
  displaySetBrightness(180);
  applyLangFont();  // fuente del idioma guardado (clasica salvo CJK)

#if TOUCH_POLLING
  // GT911: el modulo no saca INT ni RESET (piernas a nivel fijo), se sondea por
  // I2C desde handleTouch. begin() solo comprueba presencia y lee la resolucion.
  bool touchOk = false;
  for (int i = 0; i < 3 && !touchOk; i++) {  // a veces falla al primer intento
    touchOk = touch.begin(TOUCH_WIRE, TOUCH_ADDR, TP_SDA, TP_SCL);
    if (!touchOk) delay(150);
  }
  if (!touchOk) Serial.println("GT911 no detectado");
  touch.setMaxCoordinates(LCD_WIDTH, LCD_HEIGHT);
  // orientacion nativa del modulo; si el montaje gira el tactil, ajustar
  // (setMirrorXY / setSwapXY) tras probar en la placa
  touch.setMirrorXY(false, false);
#else
  touch.setPins(TP_RESET, TP_INT);
  bool touchOk = false;
  for (int i = 0; i < 3 && !touchOk; i++) {  // a veces falla al primer intento
    touchOk = touch.begin(TOUCH_WIRE, TOUCH_ADDR, TP_SDA, TP_SCL);
    if (!touchOk) delay(150);
  }
#if defined(BOARD_SPOTPEAR_BALL128)
  if (!touchOk) Serial.println("CST816 no detectado");
  // CST816 reports panel pixels (0..239); handleTouch() scales them to the 480 canvas
  touch.setMaxCoordinates(PANEL_WIDTH, PANEL_HEIGHT);
  touch.setMirrorXY(false, false);
  touch.setSwapXY(false);
#else
  if (!touchOk) Serial.println("CST9217 no detectado");
  // begin() deja el chip en modo comando (lee la identidad y no sale);
  // hace falta un reset por hardware para que vuelva a reportar toques
  touch.reset();
  touch.setMaxCoordinates(LCD_WIDTH, LCD_HEIGHT);
  touch.setMirrorXY(true, true);  // panel montado 180 deg; same on official 1.75C widgets demo
#endif
  // INT activo-bajo: salta cuando hay datos. Gatea las lecturas I2C (ver loop)
  pinMode(TP_INT, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(TP_INT), touchIsr, FALLING);
#endif

  pet.begin();
  sdBegin();  // debe ir despues de gfx->begin(): en Guition el SD comparte SCK/MOSI con la pantalla
  thumbs.load();

  // reloj real: aplica el tiempo que estuvo apagado
  rtcBegin();
  batBegin();
  pwrSetup();
  uint32_t e = rtcEpoch();
  if (e == 0) {
    // Sin pila de respaldo, el PCF85063 pierde la hora al cortar la
    // alimentacion. Sembrar siempre la fecha fija haria RETROCEDER el tiempo de
    // juego respecto a lo ya guardado, y eso rompe la racha, la edad y la hora
    // de la escena. Se siembra con la ultima hora vista, si es posterior, para
    // que el tiempo no vaya nunca hacia atras. Los minutos apagado se pierden
    // igual (sin RTC no hay forma de saberlos), pero nada se descuadra.
    uint32_t seed = 1767225600UL;             // RTC virgen de verdad
    uint32_t seen = pet.savedEpoch();         // usa la NVS que pet ya tiene abierta
    if (seen > seed) seed = seen;
    rtcSetEpoch(seed);
    e = rtcEpoch();
    Serial.printf("RTC sin hora: sembrado en %u%s\n", seed,
                  seen > 1767225600UL ? " (desde la ultima hora guardada)" : "");
  }
  // Hora por red, solo si se ha configurado: el arranque ya no espera. La mascota
  // arranca con el reloj guardado; con credenciales Wi-Fi en NVS se intenta NTP en
  // segundo plano, y si falla y ya hay un movil emparejado por Bluetooth (BTPAIR)
  // se anuncia 45 s para que ponga la hora. Sin nada de eso no se enciende ninguna radio.
  pet.syncClock(e);
  startBootTimeSync();  // background: Wi-Fi NTP, else the paired phone over BLE

  audioBegin();  // ES8311 + I2S + amplificador (suena un jingle de arranque)
#if HAS_MIC
  micBegin();
#endif
  hapticBegin();
  knobBegin();

#if HAS_LOCK_CONTROLS
  pinMode(BOOT_BUTTON_PIN, INPUT_PULLUP);
  bootButton.begin(digitalRead(BOOT_BUTTON_PIN) == LOW, millis());
  pwrButton.begin(digitalRead(PWR_SENSE_PIN) == PWR_SENSE_PRESSED, millis());
  Serial.printf("PWR GPIO%d active high: triple=lock/unlock gap=350ms tap<600ms debounce=25ms; hold 4s=hardware off\n", PWR_SENSE_PIN);
  Serial.printf("BOOT GPIO%d ready: debounce=25ms single=mute\n", BOOT_BUTTON_PIN);
  trainingCaptureReady = touchOk && trainingCapture.begin(readTrainingTouch);
  if (!trainingCaptureReady) Serial.println("Strength training: touch capture unavailable");
#endif
  lastInteract = millis();
}

// carga/descarga el sprite de SD cuando cambia la especie
void ensureMon() {
  if (pet.speciesId == monFor && monShinyFor == pet.shiny && !sdDirty) return;
  // los ficheros recien recibidos pueden incluir un thumbs.bin nuevo, que se
  // cargaba solo en setup(): sin esto no se veia en la galeria hasta reiniciar
  if (sdDirty) { thumbs.unload(); thumbs.load(); sdEpoch++; }
  sdDirty = false;
  monFor = pet.speciesId;
  monShinyFor = pet.shiny;
  mon.unload();
  pmd.unload();
  beh.x = beh.targetX = LCD_WIDTH / 2;
  beh.mode = 0;
  beh.until = 0;
  if (pet.speciesId >= 1 && pet.speciesId <= DEX_COUNT) {
    pmd.load(pet.speciesId, pet.shiny);          // principal: PMD
    if (!pmd.loaded) mon.load(pet.speciesId, pet.shiny);  // respaldo: B/N
  }
}

void loop() {
  uint32_t now = millis();
  pet.update(now);

  // el amplificador sigue al estado de sueno (la llamada sale sola si no cambia).
  // Aqui cubre todas las vias: el boton de luz, el sueno nocturno y el que llega
  // aplicado desde la progresion offline.
  audioSetSleeping(pet.sleeping);
  static uint32_t lastCodecCheck = 0;
  if (now - lastCodecCheck >= 3000) {
    lastCodecCheck = now;
    audioCheckCodec();
  }

  // avisa con un sonido cuando el bicho pasa a estar listo para evolucionar
  // (incluye el caso de cumplir al despertar). canEvolveNow es false durmiendo.
  static bool wasEvoReady = false;
  bool evoReady = pet.wantEvolveButton() || pet.wantStoneButton();
  if (evoReady && !wasEvoReady) {
    sfxPlay(SFX_MEDAL);
    hapticPlay(HFX_ALERT_EVOLVE);
    spritePrefetch(DEX_TBL[pet.speciesId].evolvesTo, pet.shiny);  // ready when it evolves
  }
  wasEvoReady = evoReady;
  // aviso sombrio cuando el bicho esta a punto de escaparse por abandono
  static bool wasRunReady = false;
  bool runReady = pet.canRunawayNow();
  if (runReady && !wasRunReady) {
    sfxPlay(SFX_DENY);
    hapticPlay(HFX_ALERT_RUNAWAY);
  }
  wasRunReady = runReady;
  hapticEvents(now);
#if HAS_MIC
  micTick(now);
#endif
  fxEvents(now);
#if HAS_SKY_DETAIL
  petRoutine(now);
#if HAS_ENCOUNTERS
  encounterTick(now);
#endif
#endif

#if HAS_LOCK_CONTROLS
  pollPwrButton();  // lock input before handling touch/BOOT in this pass
#endif
  handleTouch();
  handleKnob();
  handleSerial();
#if HAS_LOCK_CONTROLS
  pollBootButton();
#endif
  btTimePoll();
  pollManualTimeSync();
  now = millis();  // un NTP manual puede haber esperado (con timeouts acotados)
  ensureMon();
#if HAS_LOCK_CONTROLS
  updateScreenLock(now);
  now = millis();  // panel sleep/wake commands include controller settling delays
#else
  pollPwrButton();  // original board: same PEK short press as before
#endif

  updateBrightness(now);

  // bateria al limite seguro (sin USB): se guarda la partida y se apaga el PMU antes de que la
  // celda baje mas; el RTC conserva la hora
  if (batShouldShutdown() && !usbPresent()) {
    pet.flushSave();
    displaySetBrightness(0);
    batPowerOff();
  }

  // vuelca el autoguardado periodico SOLO con la pantalla atenuada/apagada o
  // durmiendo: la escritura a NVS congela ~1s ambos cores (caché de flash off),
  // y aqui no hay animacion que se corte ni dedo esperando respuesta. Con 90s
  // de inactividad la pantalla ya atenua, asi que se vuelca enseguida; el uso
  // activo persiste igual por los guardados de cada accion (comer/jugar/...).
  bool lockBlank = false;
#if HAS_LOCK_CONTROLS
  lockBlank = screenLock.blank(millis());
#endif
  if (pet.savePending() && (screenOff || lockBlank || dimStage >= 1 || pet.sleeping)) {
    pet.flushSave();
  }
#if HAS_SAVE_BACKUP
  if (screenOff || lockBlank || dimStage >= 1) backupDaily();
#endif

  // anota la hora real cada 30 s (se persiste en cada save del juego)
  static uint32_t lastClock = 0;
  if (now - lastClock > 30000) {
    lastClock = now;
    uint32_t e = rtcEpoch();
    if (e) pet.lastSeenEpoch = e;
  }

  // latido de salud cada 5 min (para el soak test; se descarta si no hay monitor)
  static uint32_t lastHealth = 0;
  if (now - lastHealth > 300000) {
    lastHealth = now;
#if HAS_LOCK_CONTROLS
    Serial.printf("HEALTH up=%lus heap=%u min=%u bat=%d%% mv=%d chg=%d usb=%d dim=%u off=%d locked=%d\n",
                  (unsigned long)(now / 1000), ESP.getFreeHeap(), ESP.getMinFreeHeap(),
                  batPercent(), batMillivolts(), batCharging() ? 1 : 0,
                  usbPresent() ? 1 : 0, dimStage, screenOff ? 1 : 0, screenIsLocked() ? 1 : 0);
#else
    Serial.printf("HEALTH up=%lus heap=%u min=%u bat=%d%% mv=%d chg=%d usb=%d dim=%u off=%d\n",
                  (unsigned long)(now / 1000), ESP.getFreeHeap(), ESP.getMinFreeHeap(),
                  batPercent(), batMillivolts(), batCharging() ? 1 : 0,
                  usbPresent() ? 1 : 0, dimStage, screenOff ? 1 : 0);
#endif
  }

#if HAS_BATTERY_LOG
  // A line a minute on the card: on battery there is no serial to watch it on.
  // epoch, seconds up, battery mV, the PMU's gauge, the shown percentage,
  // charging, USB, screen off, dim stage
  static uint32_t lastBatLog = 0;
  if (!lastBatLog || now - lastBatLog >= 60000) {
    if (!lastBatLog) batLogAppend("# boot: epoch,up_s,mv,gauge,shown,chg,usb,off,dim");
    lastBatLog = now ? now : 1;
    char bl[80];
    snprintf(bl, sizeof(bl), "%lu,%lu,%d,%d,%d,%d,%d,%d,%u", (unsigned long)rtcEpoch(), (unsigned long)(now / 1000),
             batMillivolts(), batGaugePercent(), batPercent(), batCharging() ? 1 : 0, usbPresent() ? 1 : 0,
             screenDark(powerCtx(now)) ? 1 : 0, dimStage);
    batLogAppend(bl);
  }
#endif

  // Ritmo de dibujo (power.h): 10 fps con el bicho en uso, menos cuanto mas rato sin tocar,
  // 85 ms en juego/saco (margen seguro para que el redibujado no pise el envio DMA del frame
  // anterior: a 40-65 ms solapaba y causaba flashes negros).
  // Con la pantalla apagada no se dibuja: a brillo 0 no se ve nada, pero el redibujado y el
  // flush DMA del framebuffer del lienzo seguian corriendo a 10 fps, y medido son 70 ms de
  // trabajo por cada 100 (46 de ellos solo el volcado). Cada render repinta la escena
  // entera, asi que no queda nada a medias; y al quedarse lastRender congelado, el primer
  // frame tras despertar sale en el acto.
  PowerCtx pc = powerCtx(millis());
  audioSetIdle(!amplifierWanted(pc));  // el amplificador consume en reposo
  batSetPollMs(powerCacheMs(pc));
  uint32_t interval = frameIntervalMs(pc);
  bool drewFrame = false;
  if (interval && now - lastRender >= interval && !panelStreamOff()) {
    lastRender = now;
    drewFrame = render();
#if HAS_LOCK_CONTROLS
    // renderSack's capture worker has joined: only the loop changes hits/UI.
    if (sackOpen && !screenIsLocked()) drainTrainingTouch();
#endif
  }
  // cede la CPU en los pases que no dibujan: sin esto el loop gira a pleno rendimiento
  // entre frames; 1 ms no se nota en el tactil (se lee cada 20 ms) y el frame no se retrasa
  if (!drewFrame) idleWait(pc);
}

// estado de consumo actual (ver power.h)
PowerCtx powerCtx(uint32_t now) {
  PowerCtx c;
  c.idleMs = idleSince(now, lastInteract);
  c.screenOff = screenOff;
#if HAS_LOCK_CONTROLS
  c.screenOff = c.screenOff || screenLock.blank(now);
#endif
  c.sleeping = pet.sleeping;
  c.gameOpen = gameOpen || sackOpen;
#if HAS_ENCOUNTERS
  c.gameOpen = c.gameOpen || battleOpen;
#endif
#if HAS_SHIELD_GAME
  c.gameOpen = c.gameOpen || shieldOpen;
#endif
#if HAS_GAME_MENU
  c.gameOpen = c.gameOpen || miniGame >= 0;
#endif
  c.usb = usbPresent();
  c.charging = batCharging();
  c.batPct = batPercent();
  c.userDim = userDim;
  c.autoOff = AUTO_SCREEN_OFF;
  return c;
}

// el usuario ha interactuado: vuelve el ritmo normal de dibujo (sin esperar al proximo
// frame de un ritmo lento) y el amplificador se enciende antes de que suene nada
void wakeUI() {
  if (screenIsLocked()) return;
  uint32_t now = millis();
  uint32_t iv = frameIntervalMs(powerCtx(now));
  bool slow = !iv || iv > 100;  // pantalla apagada o ritmo lento: se dibuja ya, sin esperar al frame
  lastInteract = now;
  // el frame forzado respeta los 85 ms entre redibujados (si no, solapa el DMA del anterior)
  if (slow) lastRender = (now - lastRender >= 85) ? 0 : lastRender - 15;
  audioSetIdle(false);
}

// brillo segun sueno + inactividad (proteccion del AMOLED) y bateria
void updateBrightness(uint32_t now) {
#if HAS_LOCK_CONTROLS
  if (panelSleeping) return;  // brightness/auto-dim must never wake a sleeping panel
#endif
  // los eventos visibles despiertan la pantalla solos
  if (!screenOff && (pet.evolving() || pet.ceremony || pet.eating() || pet.showHeart())) {
    if (dimStageFor(idleSince(now, lastInteract)) != DIM_AWAKE) wakeUI();
    else lastInteract = now;
  }
  PowerCtx c = powerCtx(now);
  dimStage = dimStageFor(c.idleMs);
  uint8_t target = brightnessFor(c);
#if AUTO_SCREEN_OFF
  // Dark on battery: the panel sleeps as under the lock, once the last frame's DMA is done.
  // Any wake (touch, knob, button, a visible event) goes through wakeUI() and brings it back.
  bool dark = screenDark(c) && !c.screenOff;
  if (dark && !panelAutoOff && now - lastRender >= 100) {
    panelSleep();
    panelAutoOff = true;
  } else if (!dark && panelAutoOff) {
    panelWake();
    panelAutoOff = false;
  }
  if (panelAutoOff) return;
#endif
  if (target != panelBrightness) {
    panelBrightness = target;
    displaySetBrightness(target);
  }
}

// Pausa de un pase del bucle que no ha dibujado. Con la pantalla apagada, o encendida pero casi
// apagada (5 min sin tocar), y sin USB se duerme la CPU (light sleep) hasta el proximo frame o
// 200 ms: despierta por el temporizador o por un toque (el INT del tactil baja). Con USB no, para
// no perder el puerto serie de la tarjeta SD: se mira sin cache, por si se acaba de enchufar.
void idleWait(PowerCtx c) {
#if !TOUCH_POLLING && HAS_LIGHT_SLEEP
  // no sleep during a gesture/radio operation or while QSPI DMA is in flight
  bool locked = screenIsLocked();
  // con la pantalla apagada por PWR el tactil no despierta la CPU (#43)
  bool touchWake = !locked && !screenOff;
  bool controlsBusy = false;
#if HAS_LOCK_CONTROLS
  // PWR must wake at its FIRST edge, then stay awake through
  // debounce/releases/the next-click window.
  controlsBusy = pwrButton.active() || (!locked && bootButton.active());
#endif
  bool syncBusy = manualSyncState != SYNC_IDLE || btTimeBusy();
#if defined(BOARD_P4_KNOB_175)
  bool panelIdle = panelStreamOff();  // sleeping with the DSI stream running resets the chip
#else
  bool panelIdle = true;
#endif
  if (!controlsBusy && !syncBusy && panelIdle && lightSleepAllowed(c) && millis() - lastRender >= 100 &&
      !audioBusy() && !hapticBusy()) {
    c.usb = usbPresentNow();
    if (!lightSleepAllowed(c)) { delay(idleDelayMs(c)); return; }
    if (touchWake && digitalRead(TP_INT) == LOW) { gTouchIrq = true; delay(1); return; }
#if HAS_LOCK_CONTROLS
    if (digitalRead(PWR_SENSE_PIN) == PWR_SENSE_PRESSED ||
        (!locked && digitalRead(BOOT_BUTTON_PIN) == LOW)) { delay(1); return; }
#endif
    uint32_t ms = POWER_SLEEP_MS;
    uint32_t iv = frameIntervalMs(c);
    if (iv) {
      uint32_t due = lastRender + iv - millis();
      if ((int32_t)due < (int32_t)ms) ms = (int32_t)due > 1 ? due : 1;
    }
    esp_sleep_enable_timer_wakeup((uint64_t)ms * 1000);
    if (touchWake) gpio_wakeup_enable((gpio_num_t)TP_INT, GPIO_INTR_LOW_LEVEL);
#if HAS_LOCK_CONTROLS
    gpio_wakeup_enable((gpio_num_t)PWR_SENSE_PIN, GPIO_INTR_HIGH_LEVEL);
    if (!locked) gpio_wakeup_enable((gpio_num_t)BOOT_BUTTON_PIN, GPIO_INTR_LOW_LEVEL);
#endif
#if HAS_KNOB
    // a detent pulls its switch low; its edge interrupt is off meanwhile, or the low level
    // would fire it over and over on waking
    const gpio_num_t knobPins[] = {(gpio_num_t)KNOB_CW_PIN, (gpio_num_t)KNOB_CCW_PIN};
    if (!locked) {
      for (gpio_num_t p : knobPins) {
        gpio_intr_disable(p);
        gpio_wakeup_enable(p, GPIO_INTR_LOW_LEVEL);
      }
    }
#endif
    esp_sleep_enable_gpio_wakeup();
    audioPause();
    esp_light_sleep_start();
    audioResume();
#if HAS_LOCK_CONTROLS
    gpio_wakeup_disable((gpio_num_t)PWR_SENSE_PIN);
    if (!locked) gpio_wakeup_disable((gpio_num_t)BOOT_BUTTON_PIN);
#endif
#if HAS_KNOB
    if (!locked) {
      for (gpio_num_t p : knobPins) {
        gpio_wakeup_disable(p);
        gpio_set_intr_type(p, GPIO_INTR_ANYEDGE);
        gpio_intr_enable(p);
      }
    }
#endif
#if AUTO_SCREEN_OFF
    // a touch, a detent or a button woke it: wake the screen even if the pulse already ended
    // (a detent lasts ~5 ms); as from the dim, that first touch or turn does nothing else
    if (!locked && esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_GPIO) wakeUI();
#endif
    if (touchWake) {
      gpio_wakeup_disable((gpio_num_t)TP_INT);
      gpio_set_intr_type((gpio_num_t)TP_INT, GPIO_INTR_NEGEDGE);
      if (digitalRead(TP_INT) == LOW) gTouchIrq = true;
    }
    return;
  }
#endif
  delay(idleDelayMs(c));
}

// Vibration that follows the pet: the hunger alert, the hatch, and a tremor that
// grows through the evolution animation. Alerts fire once, when the state starts,
// with the screen on or off; the evolve and runaway alerts sit with their sounds.
void hapticEvents(uint32_t now) {
  static bool hungry = false;
  if (pet.isEgg() || pet.ceremony) {
    hungry = false;
  } else if (!hungry && pet.fullness < 30) {
    hungry = true;
    hapticPlay(HFX_ALERT_HUNGRY);
  } else if (hungry && pet.fullness >= 40) {
    hungry = false;  // re-armed once it has eaten, so a stat hovering at 30 buzzes once
  }

  static int8_t wasEgg = -1;
  bool egg = pet.isEgg();
  if (wasEgg == 1 && !egg) hapticPlay(HFX_HATCH);
  wasEgg = egg;

  static uint32_t nextPulse = 0;
  static bool flashed = false;
  if (pet.evolving()) {
    float t = pet.evolveT();
    if (t > 0.9f) {
      if (!flashed) hapticPulse(320);  // with the flash that reveals the new form
      flashed = true;
    } else if ((int32_t)(now - nextPulse) >= 0) {
      uint16_t on = 25 + (uint16_t)(60 * t);           // longer kicks...
      nextPulse = now + on + 300 - (uint32_t)(240 * t);  // ...ever closer together
      hapticPulse(on);
    }
  } else {
    flashed = false;
    nextPulse = now;
  }
}

// Particles at the pet's key moments (fx.h): the shell flying apart at the hatch,
// a stream of hearts while it likes something, and sparkles that gather in through
// an evolution and burst out with the new form. Streams only run on the main screen.
void fxEvents(uint32_t now) {
#if HAS_PARTICLES
  static int8_t wasEgg = -1;
  const bool egg = pet.isEgg();
  if (wasEgg == 1 && !egg) fxBurst(FX_HATCH, CX, PET_CY, now);
  wasEgg = egg;

  const bool onScene = !screenOff && !pet.awaitingStarter() && !pet.ceremony && !galleryOpen &&
                       !gameOpen && !sackOpen && !kbOpen && !clockOpen && !cardOpen;
  static uint32_t nextEmit = 0;
  static bool burst = false;
  if (pet.evolving()) {
    const float t = pet.evolveT();
    if (t > 0.9f) {
      if (!burst) fxBurst(FX_EVOLVE_BURST, CX, PET_GROUND - 96, now);
      burst = true;
    } else if (onScene && (int32_t)(now - nextEmit) >= 0) {
      fxBurst(FX_EVOLVE_GATHER, CX, PET_GROUND - 96, now);
      nextEmit = now + 140 - (uint32_t)(80 * t);  // thicker towards the reveal
    }
  } else {
    burst = false;
    if (onScene && !egg && pet.showHeart() && (int32_t)(now - nextEmit) >= 0) {
      fxBurst(FX_HEART, (int)beh.x, PET_GROUND - 170, now);
      nextEmit = now + 320;
    }
  }
  static uint32_t nextZ = 0;
  if (onScene && !egg && pet.sleeping && (int32_t)(now - nextZ) >= 0) {
    fxBurst(FX_SLEEP_Z, (int)beh.x + 30, PET_GROUND - 92, now);
    nextZ = now + 1200;
  }
#else
  (void)now;
#endif
}

#if HAS_SKY_DETAIL
// Local hour of the real clock, never the one SKY fixes for screenshots: a test
// sky must not put the pet to bed or get it up. -1 with no clock.
static int clockHour() {
  struct tm local = {};
  return clockLocalTime(pet.lastSeenEpoch, local) ? local.tm_hour : -1;
}

// The pet's own day (daylife.h). From 20:00 a pet still up nods off now and
// then; one put to bed at night gets up by itself in the morning, stretching,
// when someone looks at it. The light button still rules: it can go back to
// bed, and a nap in the daytime is left alone.
uint32_t goodMorningUntil = 0;
uint8_t weatherTalk = daylife::WT_NONE;  // what the status line says about the weather

// How the pet takes the scene's weather (daylife::weatherFeel): a line for the
// status, a little joy up or down (Pet::feelWeather), and a start at each flash
// of lightning, or a pose for an electric one who loves it. A sky fixed with SKY
// for a test changes what it says but never its joy or its diary.
static void petWeather(uint32_t now, bool looking) {
  static uint32_t lastFeel = 0, lastStartle = 0;
  if (!gSkyValid || pet.isEgg() || pet.sleeping) {
    weatherTalk = daylife::WT_NONE;
    return;
  }
  const bool falling = gSky.weather.kind == skymath::W_CLEAR || gSky.weather.amount > 0.5f;
  const daylife::WeatherFeel f =
      daylife::weatherFeel(DEX_TBL[pet.speciesId].type, falling ? gSky.weather.kind : skymath::W_CLOUDY,
                           gSky.light.daylight > 0.3f);
  weatherTalk = f.talk;
  if (now - lastFeel > 20000) {
    lastFeel = now;
    if (!skyForced()) pet.feelWeather(f.feel, gSky.weather.kind);
  }
  if (looking && gSky.flash > 0.6f && now - lastStartle > 6000 && pet.mood() == MOOD_HAPPY && beh.mode != 2) {
    lastStartle = now;
    const uint8_t act = f.feel > 0 ? PMD_POSE : PMD_HURT;
    if (pmd.has(act)) {
      beh.mode = 2;
      beh.act = act;
      beh.t0 = now;
      beh.until = now + pmdActTotalMs(pmd.acts[act]);
    }
    hapticPlay(HFX_TAP);
  }
}

void petRoutine(uint32_t now) {
  static bool sleptAtNight = false;
  static uint32_t nextNod = 0;
  const int h = clockHour();
  if (pet.isEgg() || pet.ceremony || pet.evolving() || pet.away() || h < 0) return;
  const bool sleepyhead = pet.nature == NAT_SLEEPY;
  if (!pet.sleeping) sleptAtNight = false;
  else if (daylife::drowsyHour(h, sleepyhead)) sleptAtNight = true;
  const bool looking = !screenOff && dimStage == DIM_AWAKE && !pet.awaitingStarter() && !galleryOpen &&
                       !gameOpen && !sackOpen && !kbOpen && !clockOpen && !cardOpen;
  // its last day before it can evolve: a sparkle now and then, to enjoy the
  // small form while it lasts
  static uint32_t nextGlow = 0;
  bool glowFree = looking;
#if HAS_ENCOUNTERS
  glowFree = glowFree && !battleOpen;
#endif
  if (glowFree && pet.evolvingSoon() && (int32_t)(now - nextGlow) >= 0) {
    nextGlow = now + 20000 + (uint32_t)random(10000);
    fxBurst(FX_WAKE, (int)beh.x, PET_GROUND - 110, now);
  }
  if (pet.sleeping) {
    if (looking && daylife::wakesUp(h, sleptAtNight, pet.energy, sleepyhead)) {
      sleptAtNight = false;
      pet.toggleLight();
      goodMorningUntil = now + 5000;
      fxBurst(FX_WAKE, (int)beh.x, PET_GROUND - 110, now);
      if (pmd.has(PMD_POSE)) {  // a stretch
        beh.mode = 2;
        beh.act = PMD_POSE;
        beh.t0 = now;
        beh.until = now + pmdActTotalMs(pmd.acts[PMD_POSE]) * 2;
      }
    }
    return;
  }
  petWeather(now, looking);
  if (!looking || !daylife::drowsyHour(h, sleepyhead) || pet.mood() != MOOD_HAPPY || beh.mode == 2) {
    nextNod = 0;
    return;
  }
  if (!nextNod) nextNod = now + 8000 + random(12000);
  if ((int32_t)(now - nextNod) < 0) return;
  nextNod = now + 25000 + random(20000);
  if (pmd.has(PMD_NOD)) {
    beh.mode = 2;
    beh.act = PMD_NOD;
    beh.t0 = now;
    beh.until = now + pmdActTotalMs(pmd.acts[PMD_NOD]);
  }
  fxBurst(FX_SLEEP_Z, (int)beh.x + 30, PET_GROUND - 92, now);
}
#endif

void onTap(int16_t x, int16_t y);
void onSwipe(int dir);
void onSwipeV(int dir);

// Test commands for the knob, touch and screen without hands on the board:
// KNOB <n> turns n detents, TAP <x> <y> taps, SWIPE L|R|U|D swipes, SHOT sends the
// frame (tools/shot.py), VIB <0-3> sets the vibration, BUZZ <n> plays effect n.
static bool uiSerialCommand(const String &line) {
  if (line.startsWith("KNOB ")) {
    knobInjected += line.substring(5).toInt();
  } else if (line.startsWith("TAP ")) {
    int sp = line.indexOf(' ', 4);
    if (sp < 0) { Serial.println("ERR"); return true; }
    wakeUI();
    onTap(line.substring(4, sp).toInt(), line.substring(sp + 1).toInt());
  } else if (line.startsWith("SWIPE ")) {
    char d = line.charAt(6);
    wakeUI();
    if (d == 'L') onSwipe(-1);
    else if (d == 'R') onSwipe(1);
    else if (d == 'U') onSwipeV(-1);
    else if (d == 'D') onSwipeV(1);
    else { Serial.println("ERR"); return true; }
  } else if (line == "SHOT") {
    // raw RGB565 of the canvas as last drawn; at 115200 it takes ~40 s, so
    // tools/shot.py raises the rate with BAUD first
#if defined(BOARD_P4_KNOB_175)
    uint16_t *fb = panel->shownBuffer();  // the canvas is already drawing the next frame
#else
    uint16_t *fb = gfx->getFramebuffer();
#endif
    if (!fb) { Serial.println("ERR"); return true; }
    Serial.printf("SHOT %d %d\n", LCD_WIDTH, LCD_HEIGHT);
    Serial.write((const uint8_t *)fb, (size_t)LCD_WIDTH * LCD_HEIGHT * sizeof(uint16_t));
    Serial.println();
  } else if (line.startsWith("VIB ")) {
    hapticSetLevel(line.substring(4).toInt());
    Serial.printf("vib=%u\n", hapticLevel());
#if HAS_DESK_CLOCK
  } else if (line.startsWith("DESK ")) {
    deskForced = line.substring(5).toInt() != 0;
    wakeUI();
#endif
  } else if (line.startsWith("BUZZ ")) {
    hapticPlay((HapticFx)line.substring(5).toInt());
  } else if (line.startsWith("FX ")) {
    // plays a particle effect over the scene, without touching the pet:
    // 0 hearts, 1 egg crack, 2 hatch, 3 evolution, 4 good morning
    uint32_t now = millis();
    int fx = line.substring(3).toInt();
    wakeUI();
    if (fx == 0) {
      for (int i = 0; i < 8; i++) fxBurst(FX_HEART, CX, PET_GROUND - 150, now + i * 250);
    } else if (fx == 1) {
      fxBurst(FX_EGG_CRACK, CX, PET_CY, now);
    } else if (fx == 2) {
      fxBurst(FX_HATCH, CX, PET_CY, now);
    } else if (fx == 3) {
      for (int i = 0; i < 16; i++) fxBurst(FX_EVOLVE_GATHER, CX, PET_GROUND - 96, now + i * 100);
      fxBurst(FX_EVOLVE_BURST, CX, PET_GROUND - 96, now + 1700);
    } else if (fx == 4) {
      fxBurst(FX_WAKE, CX, PET_GROUND - 110, now);
    } else {
      Serial.println("ERR");
      return true;
    }
  } else {
    return false;
  }
  Serial.println("DONE");
  return true;
}

// ---------- consola serie (provision de SD + depuracion) ----------

void handleSerial() {
  if (!Serial.available()) return;
  String line = Serial.readStringUntil('\n');
  line.trim();
  if (line.length() == 0) return;
#if HAS_LOCK_CONTROLS
  if (line == "LOCK?") {
    Serial.printf("LOCK locked=%d panel_sleep=%d pwr=%d\n", screenLock.locked() ? 1 : 0,
                  panelSleeping ? 1 : 0,
                  digitalRead(PWR_SENSE_PIN) == PWR_SENSE_PRESSED ? 1 : 0);
    return;
  }
#endif
  if (sdSerialCommand(line)) return;
  if (clockZoneSerialCommand(line)) return;
  if (netSerialCommand(line)) return;
  if ((line == "BTPAIR" || line == "BTSYNC" || line == "BTCLR" || line.startsWith("BTHEAP")) &&
      manualSyncState == SYNC_NTP) {
    Serial.println("ERR Wi-Fi time sync running, try again in a moment");  // Wi-Fi and BLE never overlap
    return;
  }
  if (line == "BTPAIR") { startTimePairing(); return; }
  if (line == "BTSYNC" || line == "BTCLR") {
    manualSyncState = SYNC_IDLE;
    pairingFeedback = false;
  }
  if (btSerialCommand(line)) return;
  if (uiSerialCommand(line)) return;
#if HAS_SKY_DETAIL
  if (skySerialCommand(line)) {
    wakeUI();
    return;
  }
#endif

  if (line == "HATCH") {
    pet.eggTap(); pet.eggTap(); pet.eggTap();
    Serial.println("DONE");
  } else if (line.startsWith("SPEC ")) {
    int n = line.substring(5).toInt();
    if (n >= 1 && n <= DEX_COUNT) {
      pet.prevSpeciesId = pet.speciesId;
      pet.speciesId = n;
      Serial.printf("especie #%d %s\n", n, DEX_TBL[n].name);
    }
    Serial.println("DONE");
  } else if (line.startsWith("LVL ")) {
    pet.ageMinutes = (uint32_t)line.substring(4).toInt() * MINUTES_PER_LEVEL;
    Serial.println("DONE");
  } else if (line.startsWith("TIME ")) {
    uint32_t e = (uint32_t)line.substring(5).toInt();
    rtcSetEpoch(e);
    pet.setClock(e);
    Serial.printf("rtc=%u\n", rtcEpoch());
    Serial.println("DONE");
  } else if (line.startsWith("RTCSET ")) {  // solo RTC (simular apagados en pruebas)
    rtcSetEpoch((uint32_t)line.substring(7).toInt());
    Serial.printf("rtc=%u\n", rtcEpoch());
    Serial.println("DONE");
  } else if (line == "TIME") {
    uint32_t epoch = rtcEpoch();
    struct tm local = {};
    char stamp[32] = "invalid";
    if (clockLocalTime(epoch, local)) strftime(stamp, sizeof(stamp), "%Y-%m-%d %H:%M:%S", &local);
    Serial.printf("rtc=%lu local=%s tz=%s scene_hour=%d age_min=%lu clock_selftest=%s fw=%s\n",
                  (unsigned long)epoch, stamp, clockZoneName()[0] ? clockZoneName() : "none", sceneHour(),
                  (unsigned long)pet.ageMinutes, clockZoneSelfTest() ? "PASS" : "FAIL", FW_VERSION);
    Serial.println("DONE");
  } else if (line == "GAL") {
    galleryOpen = !galleryOpen;
    galleryDetail = 0;
    galleryDirty = true;
    if (!galleryOpen) galleryPmd.unload();
    Serial.println("DONE");
  } else if (line == "EGGS") {
    // simula 20 tiradas de huevo (no cambia el estado del juego)
    for (int i = 0; i < 20; i++) {
      int16_t d = pet.pickEggSpecies();
      Serial.printf("%d:%s(r%u) ", d, DEX_TBL[d].name, DEX_TBL[d].rarity);
    }
    Serial.println();
    Serial.println("DONE");
  } else if (line == "SHINY") {  // alterna shiny del actual (pruebas)
    pet.shiny = !pet.shiny;
    Serial.printf("shiny=%d\n", pet.shiny);
    Serial.println("DONE");
  } else if (line.startsWith("NICK ")) {
    pet.rename(line.substring(5).c_str());
    Serial.printf("nick=%s\n", pet.nick);
    Serial.println("DONE");
  } else if (line == "CAREDAY") {  // simula un dia nuevo cuidado (pruebas)
    pet.setClock(pet.lastSeenEpoch + 86400);
    pet.caress();
    Serial.printf("streak=%u bond=%u medals=0x%X\n", pet.streak, pet.bond, pet.medals);
    Serial.println("DONE");
  } else if (line == "BYE") {
    pet.startFarewell();
    Serial.println("DONE");
  } else if (line == "RUN") {
    pet.startRunaway();
    Serial.println("DONE");
  } else if (line == "BEEP") {
    sfxPlay(SFX_HATCH);  // prueba de audio
    Serial.println("DONE");
  } else if (line == "ABANDON") {
    pet.dbgRunawayReady();  // fuerza el estado "lista para escaparse" (test del boton)
    Serial.println("DONE");
  } else if (line == "WIPE") {
    pet.factoryReset();     // borra NVS y reinicia -> partida nueva (eleccion de inicial)
    Serial.println("DONE");
    delay(100);
    ESP.restart();
  } else if (line == "REG") {
    Serial.printf("pokedex %u/151:", pet.registeredCount());
    for (int i = 1; i <= 151; i++)
      if (pet.isRegistered(i)) Serial.printf(" %d", i);
    Serial.println();
    Serial.println("DONE");
#if HAS_LOCK_CONTROLS
  } else if (line == "TRAINTRACE ON" || line == "TRAINTRACE OFF" || line == "TRAINTRACE?") {
    if (line != "TRAINTRACE?") trainingCapture.setTracing(line == "TRAINTRACE ON");
    Serial.printf("TRAINTRACE %s poll=20ms trace_drops=%lu kind=0:error,1:contact,2:release,3:empty,4:cover\n",
                  trainingCapture.tracing() ? "ON" : "OFF", (unsigned long)trainingCapture.traceDropped());
    Serial.println("DONE");
#endif
  } else if (line == "HEALTH") {
    Serial.printf("up=%lus heap=%u min=%u sd=%d mon=%d\n",
                  (unsigned long)(millis() / 1000), ESP.getFreeHeap(),
                  ESP.getMinFreeHeap(), sdReady, pmd.loaded || mon.loaded);
    Serial.println("DONE");
#if HAS_SAVE_BACKUP
  } else if (line == "BACKUP") {
    backupNow();
    Serial.println("DONE");
  } else if (line == "RESTORE" || line == "RESTORE 0" || line == "RESTORE 1") {
    backupRestore(line.endsWith("1") ? 1 : 0);
    Serial.println("DONE");
#endif
#if HAS_ENCOUNTERS
  } else if (line == "WILD" || line.startsWith("WILD ")) {
    // WILD: one of the biome's comes by; WILD n: that one; WILD -1: away, no battle
    const int d = line.length() > 5 ? line.substring(5).toInt() : 0;
    battleOpen = false;
    if (wildDex) wildLeave(millis());
    if (d >= 0) wildArrive((int16_t)d, millis());
    Serial.printf("WILD %d lv=%u\n", wildDex, wildLv);
    Serial.println("DONE");
  } else if (line == "BATTLE") {
    if (wildDex && !battleOpen) battleStart(millis());
    Serial.println("DONE");
#if HAS_GAME_MENU
  } else if (line.startsWith("MINI ")) {
    // MINI 0|1|2|3|4: race, mole, catcher, balloon, rescue, as a trial (also
    // asleep, and it gives nothing); MINI -1: away
    const int g = line.substring(5).toInt();
    if (g < 0) miniClose();
    else if (g < MG_COUNT) startMini((uint8_t)g, true);
    Serial.printf("MINI %d\n", miniGame);
    Serial.println("DONE");
  } else if (line == "LEAGUE?") {
    Serial.printf("LEAGUE badges=0x%02X next=%u rank=%u gen=%u fame=%u heir=%u\n", pet.badges,
                  league::next(pet.badges), league::rank(pet.badges), pet.generation, pet.fameCount(),
                  pet.heir.set);
    Serial.println("DONE");
  } else if (line == "MINI?") {
    Serial.printf("MINI game=%d score=%u t=%lu race=%.0f/%.0f v=%.0f gear=%d heat=%.2f lives=%u\n", miniGame,
                  miniScore, (unsigned long)(millis() - miniT0), rcMe.pos, rcFoe.pos, rcMe.v, rcMe.gear, rcMe.heat,
                  ctLives);
    Serial.printf("RESCUE dex=%d dist=%.1f tension=%.2f snapped=%d surge=%d\n", miniRivalDex, rsRope.dist,
                  rsRope.tension, rsRope.snapped, rsSurging(millis()));
    Serial.println("DONE");
#endif
  } else if (line == "SPAR") {
    sparStart();
    Serial.printf("SPAR %d lv=%u streak=%u\n", battleOpen ? wildDex : 0, wildLv, sparStreak);
    Serial.println("DONE");
#endif
#if HAS_SHIELD_GAME
  } else if (line == "SHIELD") {
    cardOpen = false;
    startShield();
    Serial.printf("SHIELD rock=%d\n", shieldOpen ? shRock.deg : 0);
    Serial.println("DONE");
  } else if (line == "SHIELD?") {
    Serial.printf("SHIELD open=%d blocks=%u misses=%u rock=%d shield=%d\n", shieldOpen, shBlocks, shMisses,
                  shRock.deg, shDeg);
    Serial.println("DONE");
#endif
  } else if (line == "DIARY") {
    for (uint8_t i = 0; i < pet.diaryCount(); i++) {
      const DiaryEntry *e = pet.diaryAt(i);
      if (e) Serial.printf("%lu kind=%u arg=%u\n", (unsigned long)e->when, e->kind, e->arg);
    }
    Serial.println("DONE");
  } else if (line == "PMU?") {
    char d[160];
    batDescribe(d, sizeof(d));
    Serial.println(d);
    Serial.println("DONE");
#if HAS_BATTERY_LOG
  } else if (line == "BATLOG") {
    batLogPrint();
    Serial.println("DONE");
  } else if (line == "BATLOG CLEAR") {
    batLogClear();
    Serial.println("DONE");
#endif
  } else if (line == "STATS") {
    Serial.printf("spec=%d nv=%u com=%u fel=%u ene=%u lim=%u desc=%u sd=%d mon=%d bat=%d usb=%d rtc=%u\n",
                  pet.speciesId, pet.level(), pet.fullness, pet.joy, pet.energy,
                  pet.hygiene, pet.careMistakes, sdReady, mon.loaded,
                  batPercent(), usbPresent(), rtcEpoch());
    Serial.printf("peso=%u fue=%u def=%u vel=%u genes=%u/%u/%u tr=%u/%u/%u baya=%d\n",
                  pet.weight, pet.atkStat(), pet.defStat(), pet.speStat(),
                  pet.geneAtk, pet.geneDef, pet.geneSpe,
                  pet.trAtk, pet.trDef, pet.trSpe, pet.berryKnown);
    Serial.printf("shiny=%d streak=%u/%u bond=%u medals=0x%X(%u) nick=%s\n",
                  pet.shiny, pet.streak, pet.bestStreak, pet.bond, pet.medals,
                  pet.totalMedals, pet.nick);
    Serial.printf("nature=%u wins=%u shieldHi=%u diary=%u race=%u mole=%u catch=%u rescue=%u\n", pet.nature,
                  pet.wins, pet.shieldHi, pet.diaryCount(), pet.raceBest, pet.moleHi, pet.catchHi, pet.rescueBest);
    Serial.println("DONE");
  }
}

// ---------- entrada tactil ----------

bool inPetZone(int16_t x, int16_t y) {
  return x > 110 + UI_DX && x < 356 + UI_DX && y > 95 && y < 310;
}

#if HAS_LOCK_CONTROLS
// Retain the legacy getPoint() EMPTY -> no-contact behaviour and 20 ms
// cadence. The 5 ms/strict-release experiment merged taps on real hardware.
// Wire errors are still errors; no I2C or serial printing inside the ISR.
TrainingReport readTrainingTouch() {
  bool irq = takeTouchIrq();
  if (!irq && !trainingCapture.down() && digitalRead(TP_INT) != LOW) return {};
  TrainingReport failed;
  failed.attempted = true; failed.irq = irq;
  Wire.beginTransmission(TOUCH_ADDR);
  if (Wire.endTransmission() != 0) return failed;
  Wire.beginTransmission(TOUCH_ADDR);
  Wire.write(0xD0); Wire.write(0x00);
  if (Wire.endTransmission() != 0) return failed;
  uint8_t b[15] = {};
  size_t n = Wire.requestFrom((uint8_t)TOUCH_ADDR, (size_t)sizeof(b));
  size_t got = Wire.readBytes(b, n > sizeof(b) ? sizeof(b) : n);
  Wire.beginTransmission(TOUCH_ADDR);
  Wire.write(0xD0); Wire.write(0x00); Wire.write(0xAB);
  bool ackOk = Wire.endTransmission() == 0;
  TrainingReport report = decodeTrainingReport(b, got);
  report.irq = irq;
  if (!ackOk || got != sizeof(b)) { report.valid = false; report.kind = TrainingReport::ERROR; }
  return report;
}

// Optional bounded raw trace. Default OFF. Only the loop prints, after the
// worker has joined. Serial TX already has timeout zero; logging cannot block.
void drainTrainingTrace() {
  TrainingTrace trace;
  while (trainingCapture.nextTrace(trace)) {
    const auto &r = trace.report;
    Serial.printf("TRAINRAW ms=%lu irq=%u len=%u kind=%u press=%u xy=%d,%d action=%u raw=",
                  (unsigned long)trace.at, r.irq, r.bytes, (unsigned)r.kind,
                  r.pressed, r.x, r.y, (unsigned)trace.action);
    for (uint8_t byte : r.raw) Serial.printf("%02X", byte);
    Serial.println();
  }
}

void leaveSack() {
  bool held = trainingCapture.down();
  sackOpen = false;
  trainingCapture.reset(held);
  wasPressed = false;
  trainingNeedsRelease = held;
  touchNeedsRelease = held;  // never leak an exit hold into the pet/menus
  gTouchIrq = true;
}

void drainTrainingTouch() {
  drainTrainingTrace();
  TrainingEvent event;
  while (trainingCapture.next(event)) {
    wakeUI();
    if (event.action == TrainingTouch::EXIT && !sackOverUntil &&
        trainingBeforeDeadline(sackUntil, event.at)) { leaveSack(); return; }
    // Use capture time, not render/drain time: don't lose a last-moment tap,
    // or credit a tap that happened after the ten-second deadline.
    if (event.action == TrainingTouch::HIT && !sackOverUntil &&
        trainingBeforeDeadline(sackUntil, event.at)) {
      ++sackHits;
      sackShake = 16;
    }
  }
  wasPressed = trainingCapture.down();
}
#endif

// el toque se resuelve al LEVANTAR el dedo para distinguir tap de deslizar
static KnobCtx knobCtx() {
  if (screenIsLocked() || screenOff) return KC_NONE;
  if (pet.awaitingStarter()) return KC_STARTER;
  if (galleryOpen) return KC_GALLERY;
  if (gameOpen) return gameOverUntil ? KC_NONE : KC_GAME;
#if HAS_SHIELD_GAME
  if (shieldOpen) return shOverUntil ? KC_NONE : KC_SHIELD;
#endif
#if HAS_GAME_MENU
  if (miniGame >= 0) return miniOverUntil ? KC_NONE : KC_MINI;
  if (tripOpen) return KC_TRIP;
#endif
#if HAS_ENCOUNTERS
  if (battleOpen) return KC_BATTLE;
#endif
  if (sackOpen || kbOpen) return KC_NONE;
#if HAS_SAVE_BACKUP
  if (clockOpen && bkPanel) return KC_NONE;
#endif
  if (clockOpen) return clockEdit ? KC_CLOCK : KC_SETTINGS;
  if (cardOpen) return KC_CARD;
  if (pet.ceremony || choiceKind || confirmUntil) return KC_NONE;
#if HAS_GAME_MENU
  if (stonePick) return KC_STONE;
  if (gameMenuUntil) return KC_GAMEMENU;
#endif
  return feedMenuUntil ? KC_FEED : KC_NONE;
}

// Moves a highlight over n items and stops at both ends. The first detent only
// shows it: on the first item turning clockwise, on the last one the other way;
// the detents after it, if they came together, move it.
static int16_t knobMove(int16_t sel, int steps, int16_t n) {
  if (sel < 0) {
    sel = steps > 0 ? 0 : n - 1;
    steps -= steps > 0 ? 1 : -1;
  }
  int v = sel + steps;
  return v < 0 ? 0 : (v >= n ? n - 1 : v);
}

void handleKnob() {
  int steps = knobTakeSteps() + knobInjected;
  knobInjected = 0;
  KnobCtx ctx = knobCtx();
  static KnobCtx lastCtx = KC_NONE;
  if (ctx != lastCtx) {  // a new screen starts with no highlight
    lastCtx = ctx;
    knobSel = -1;
    clockField = CF_HOUR;
    gameKnob = false;
  }
  // the knob task clicks each detent at once, on the screens where it moves something
  knobSetTicks(ctx != KC_NONE && ctx != KC_GAME && ctx != KC_SHIELD && ctx != KC_MINI && dimStage == 0);
  if (!steps || ctx == KC_NONE) return;
  if (dimStage > 0) {  // like a touch, the first turn on a dimmed screen only wakes it
    wakeUI();
    return;
  }
  wakeUI();
  switch (ctx) {
    case KC_STARTER:
#if HAS_SAVE_BACKUP
      knobSel = knobMove(knobSel, steps, bkInfo ? 4 : 3);
#else
      knobSel = knobMove(knobSel, steps, 3);
#endif
      break;
    case KC_FEED:
      knobSel = knobMove(knobSel, steps, 4);
      feedMenuUntil = millis() + 6000;  // turning keeps the menu open
      break;
    case KC_CARD: {
      int p = (int)cardPage + steps;
      cardPage = p < 0 ? 0 : (p >= cardPages() ? cardPages() - 1 : p);
      break;
    }
    case KC_GALLERY:
      if (galleryDetail) {  // detail: previous / next Pokedex number
        int d = galleryDetail + steps;
        d = d < 1 ? 1 : (d > 151 ? 151 : d);
        if (d != galleryDetail) {
          galleryDetail = d;
          galleryAsk = false;
          galleryPmd.load(d, pet.isShinyRegistered(d));
          prefetchAround(d);
        }
        knobSel = galleryDetail;
      } else {  // grid: the highlight walks the numbers and turns the pages
        if (knobSel < 1) {  // first detent: shown on this page's first or last number
          int first = galleryPage * 16 + 1;
          knobSel = steps > 0 ? first : min(first + 15, 151);
          steps -= steps > 0 ? 1 : -1;
        }
        int d = knobSel + steps;
        knobSel = d < 1 ? 1 : (d > 151 ? 151 : d);
        galleryPage = (knobSel - 1) / 16;
        galleryDirty = true;
        spritePrefetch(knobSel, pet.isShinyRegistered(knobSel));  // a tap opens it
      }
      break;
    case KC_CLOCK:
      clockStepField(clockF, clockField, steps);
      clockDirty = true;
      break;
    case KC_SETTINGS:  // past the setting a board lacks
      knobSel = knobMove(knobSel, steps, SET_ITEMS);
      if (!settingsItemShown(knobSel)) knobSel = knobMove(knobSel, steps > 0 ? 1 : -1, SET_ITEMS);
      if (!settingsItemShown(knobSel)) knobSel = knobMove(knobSel, steps > 0 ? -1 : 1, SET_ITEMS);
      break;
    case KC_GAME:
      gameKnob = true;
      gamePetX += steps * 22;
      if (gamePetX < CX - 150) gamePetX = CX - 150;
      if (gamePetX > CX + 150) gamePetX = CX + 150;
      break;
    case KC_BATTLE:
      knobSel = knobMove(knobSel, steps, 3);
      break;
    case KC_GAMEMENU:
#if HAS_GAME_MENU
      knobSel = knobMove(knobSel, steps, GM_ITEMS);
      gameMenuUntil = millis() + 6000;  // turning keeps the menu open
#endif
      break;
    case KC_TRIP:
#if HAS_GAME_MENU
      if (tripKnobHours) {
        const int h = (int)tripLen + steps;
        tripLen = (uint8_t)(h < TRIP_MIN_HOURS ? TRIP_MIN_HOURS : h > TRIP_MAX_HOURS ? TRIP_MAX_HOURS : h);
      } else {
        const int p = (int)tripPlace + steps;
        tripPlace = (uint8_t)(p < 0 ? 0 : p > 5 ? 5 : p);
      }
#endif
      break;
    case KC_STONE:
#if HAS_GAME_MENU
      knobSel = knobMove(knobSel, steps, 3);
#endif
      break;
    case KC_MINI:
#if HAS_GAME_MENU
      miniKnobTurn(steps);
#endif
      break;
    case KC_SHIELD:
#if HAS_SHIELD_GAME
      shDeg = shield::shieldFromKnob(shDeg, steps);
#endif
      break;
    case KC_NONE:
      break;
  }
}

void handleTouch() {
  if (screenIsLocked()) return;  // no touch I2C transactions or actions while locked
#if HAS_LOCK_CONTROLS
  if (trainingNeedsRelease && trainingCaptureReady) {
    // Swallow the exit contact until the legacy reader reports no point.
    trainingCapture.poll();
    wasPressed = trainingCapture.down();
    if (!trainingCapture.waitingRelease()) {
      trainingNeedsRelease = false; touchNeedsRelease = false; wasPressed = false;
    }
    return;
  }
  if (sackOpen) {
    trainingCapture.poll();  // legacy 20 ms; also serviced during QSPI rendering
    if (!trainingCapture.waitingRelease()) touchNeedsRelease = false;
    drainTrainingTouch();
    return;
  }
#endif
  static uint32_t lastPoll = 0;
  if (millis() - lastPoll < 20) return;  // 50 Hz le sobra a un dedo
  lastPoll = millis();
  // Pantalla apagada con PWR (1.75 original): solo PWR la enciende. Un roce en
  // el bolsillo la encendia y gastaba la bateria (#43). El atenuado normal por
  // inactividad (dimStage) si se despierta tocando.
  if (screenOff) {
    gTouchIrq = false;
    wasPressed = false;
    return;
  }
  // solo tocamos el bus si el chip aviso por INT o si el dedo sigue abajo (hay
  // que detectar el levantamiento). Leer el CST9217 dormido se colgaba ~1s y
  // congelaba el loop entero; SensorLib no respeta el timeout de Wire.
#if TOUCH_POLLING
  // GT911: sin linea INT no hay aviso; se sondea cada pase (arriba ya esta
  // estrangulado a 50 Hz y sin toque la lectura es 1 byte por I2C)
  gTouchIrq = true;
#endif
#if HAS_LOCK_CONTROLS
  if (!takeTouchIrq() && !wasPressed) return;
#else
  if (!gTouchIrq && !wasPressed) return;
  gTouchIrq = false;
#endif
  // Un ciclo de solo direccion antes de leer. Sin esto, getPoint() se colgaba
  // exactamente 1000 ms (el timeout por defecto del driver I2C, que SensorLib no
  // acota) y congelaba el loop entero: es lo que se percibia como "el minijuego
  // se congela 2-3 segundos al tocar la bola" (issue #16), porque ahi los toques
  // son rapidos y seguidos.
  //
  // Medido en placa, jugando lo mismo (~470 lecturas, marcador ~50):
  //   sin esta linea: 5 parones de 1000 ms en 60 s
  //   con ella:       0
  // El contador de rechazos salio 0 en ambos casos, asi que NO funciona
  // saltandose lecturas cuando el chip no contesta: lo que hace es despertarlo,
  // para que la lectura siguiente no se encuentre el CST9217 dormido.
  TOUCH_WIRE.beginTransmission(TOUCH_ADDR);
  if (TOUCH_WIRE.endTransmission() != 0) return;  // no responde: se reintenta en 20 ms
  int16_t x, y;
  bool pressed = touch.getPoint(&x, &y, 1) > 0;
#if HAS_MIC
  if (pressed) touchAt = millis();
#endif
#if defined(BOARD_SPOTPEAR_BALL128)
  // panel pixel (0..239, edge reads clamped) -> 480 canvas the UI is laid out in
  x = constrain(x, 0, PANEL_WIDTH - 1) * 2;
  y = constrain(y, 0, PANEL_HEIGHT - 1) * 2;
#endif
#if HAS_LOCK_CONTROLS
  if (touchNeedsRelease) {
    wasPressed = pressed;
    if (!pressed) touchNeedsRelease = false;
    return;
  }
#endif

#if !HAS_LOCK_CONTROLS
  // Original board: retain its existing touch/exit policy.
  if (sackOpen) {
    if (pressed && !wasPressed) {
      wakeUI();
      if (y < 72) sackOpen = false;  // tocar arriba = abandonar
      else sackTap();
    }
    wasPressed = pressed;
    return;
  }
#endif

  if (pressed && !wasPressed) {  // empieza el gesto
    tX0 = tXl = x;
    tY0 = tYl = y;
    tStart = millis();
    holdFired = false;
    swallowGesture = (dimStage > 0) || screenOff;  // si estaba a oscuras, solo despierta
    screenOff = false;
    wakeUI();
#if HAS_SHIELD_GAME
    if (shieldOpen && !swallowGesture) shieldTouch(x, y);
#endif
#if HAS_GAME_MENU
    if (miniGame >= 0 && !swallowGesture) miniPress(x, y, true);
#endif
  } else if (pressed) {  // sigue apoyado
    tXl = x;
    tYl = y;
#if HAS_SHIELD_GAME
    if (shieldOpen && !swallowGesture) shieldTouch(x, y);
#endif
#if HAS_GAME_MENU
    if (miniGame >= 0 && !swallowGesture) miniPress(x, y, false);
#endif
    // pulsacion larga sin moverse sobre el bicho -> dialogo de soltar
    if (!holdFired && !swallowGesture && !galleryOpen && !cardOpen && !kbOpen && !clockOpen && millis() - tStart > 3000 &&
        abs(tXl - tX0) < 30 && abs(tYl - tY0) < 30 && inPetZone(tX0, tY0) &&
        !pet.isEgg() && !confirmUntil && !pet.ceremony) {
      confirmUntil = millis() + 10000;
      holdFired = true;
    }
  } else if (wasPressed) {  // levanta el dedo: resolver gesto
    wakeUI();
    int dx = tXl - tX0, dy = tYl - tY0;
    uint32_t dt = millis() - tStart;
    if (!holdFired && !swallowGesture) {
      if (abs(dx) > 80 && abs(dy) < 70 && dt < 800) onSwipe(dx > 0 ? 1 : -1);
      else if (abs(dy) > 80 && abs(dx) < 70 && dt < 800) onSwipeV(dy > 0 ? 1 : -1);
      // a finger rolls a few pixels while it presses; swipes start at 80
      else if (dt < 1500 && abs(dx) < 56 && abs(dy) < 56) onTap(tX0, tY0);
    }
  }
  wasPressed = pressed;
}

// deslizar vertical: abre/cierra la ficha del bicho
void openClock();  // prototipo

#define DIARY_PER_PAGE 6
#define CARD_TRAIN_Y 222   // the battle page (HAS_ENCOUNTERS): ATK and DEF training,
#define CARD_FIGHT_Y 298   // and the sparring match under them, the wins over it
// The card's pages: profile, battle, medals, progress and the diary (a second
// diary page once it has more lines than one holds).
// the diary's pages show up with its first line (a pet from before it has none)
// the profile, stats, medals and progress, the bag (with the game menu's stones), the league
// and the hall of fame once someone is in it (with the battles), then the diary
#define CARD_LEAGUE (4 + HAS_GAME_MENU)
#define CARD_FAME0 (CARD_LEAGUE + HAS_ENCOUNTERS)
#define FAME_PER_PAGE 4
static int famePages() { return HAS_ENCOUNTERS ? (pet.fameCount() + FAME_PER_PAGE - 1) / FAME_PER_PAGE : 0; }
static int cardDiary0() { return CARD_FAME0 + famePages(); }
static int cardPages() {
  return cardDiary0() + (!pet.diaryCount() ? 0 : pet.diaryCount() > DIARY_PER_PAGE ? 2 : 1);
}

void onSwipeV(int dir) {
  if (pet.awaitingStarter()) return;  // bloqueado durante la eleccion de inicial
  if (gameOpen || galleryOpen || kbOpen || sackOpen || pet.ceremony) return;
#if HAS_ENCOUNTERS
  if (battleOpen) return;
#endif
#if HAS_SHIELD_GAME
  if (shieldOpen) return;
#endif
#if HAS_GAME_MENU
  if (miniGame >= 0) return;
#endif
  if (clockOpen) { clockOpen = false; return; }
  if (cardOpen) {
    if (dir < 0) cardOpen = false;  // arriba cierra la ficha
    return;
  }
  if (dir > 0) {                    // deslizar abajo: ajustar hora
    if (!confirmUntil && !feedMenuUntil) openClock();
  } else if (!pet.isEgg() && !confirmUntil && !feedMenuUntil) {
    cardOpen = true;                // deslizar arriba: ficha
    cardPage = 0;
  }
}

// deslizar: dir +1 = hacia la derecha
void onSwipe(int dir) {
  if (pet.awaitingStarter()) return;  // bloqueado durante la eleccion de inicial
  if (gameOpen || kbOpen || clockOpen) return;
#if HAS_ENCOUNTERS
  if (battleOpen) return;
#endif
#if HAS_SHIELD_GAME
  if (shieldOpen) return;
#endif
#if HAS_GAME_MENU
  if (miniGame >= 0) return;
#endif
  if (cardOpen) {  // dentro de la ficha: cambiar de pagina
    int p = (int)cardPage + (dir > 0 ? -1 : 1);  // izquierda avanza
    cardPage = p < 0 ? 0 : (p >= cardPages() ? cardPages() - 1 : p);
    return;
  }
  if (!galleryOpen) {
    if (!pet.ceremony && !confirmUntil) {
      galleryOpen = true;
      galleryPage = 0;
      galleryDetail = 0;
      galleryDirty = true;
    }
    return;
  }
  if (galleryDetail) {  // en detalle: volver a la rejilla
    galleryDetail = 0;
    galleryPmd.unload();
    galleryDirty = true;
    return;
  }
  int np = galleryPage - dir;  // deslizar a la izquierda avanza pagina
  if (np < 0) {                // retroceder desde la primera = salir
    galleryOpen = false;
    galleryPmd.unload();
    return;
  }
  if (np > 9) np = 9;
  if (np != galleryPage) {
    galleryPage = np;
    galleryDirty = true;
  }
}

// The card. Its targets are small for a finger on the round panel, so the hit
// areas reach past what is drawn: the name (or the hint under it) renames, the
// training button opens the bag, a tap on either side turns the page, and one
// in the middle, on "tap: back" or past the first or last page closes the card.
void cardTap(int16_t x, int16_t y) {
  if (cardPage == 0 && (y < 100 || (y >= 318 && y <= 352))) {
    hapticPlay(HFX_TICK);
    openKeyboard();
    return;
  }
#if HAS_SHIELD_GAME
#if HAS_ENCOUNTERS
  if (cardPage == 1 && y >= CARD_FIGHT_Y - 4 && y <= CARD_FIGHT_Y + 54 && abs(x - CX) <= 160) {
    sparStart();  // closes the card if the match starts
    return;
  }
  if (cardPage == 1 && y >= CARD_TRAIN_Y - 10 && y < CARD_FIGHT_Y - 26 && abs(x - CX) <= 160) {  // strength | defence
    const int b = x < CX ? 0 : 1;
#else
  if (cardPage == 1 && y >= 284 && y <= 350 && abs(x - CX) <= 160) {  // train: strength | defence
#endif
#if !HAS_ENCOUNTERS
    const int b = x < CX ? 0 : 1;
#endif
    cardOpen = false;
    if (b == 0) startSack();
    else startShield();
    return;
  }
#else
  if (cardPage == 1 && y >= 286 && y <= 354 && x >= 80 + UI_DX && x <= 386 + UI_DX) {
    cardOpen = false;
    startSack();
    return;
  }
#endif
#if HAS_ENCOUNTERS
  if (cardPage == CARD_LEAGUE && y >= 280 && y <= 352 && abs(x - CX) <= 110) {
    leagueStart();  // closes the card if the match starts
    return;
  }
#endif
  if (y < 388) {
    const int p = x < CX - 80 ? cardPage - 1 : x > CX + 80 ? cardPage + 1 : -1;
    if (p >= 0 && p < cardPages()) {
      cardPage = p;
      hapticPlay(HFX_TICK);
      return;
    }
  }
  cardOpen = false;
}

void onTap(int16_t x, int16_t y) {
  // Serial.printf("TOUCH %d %d\n", x, y);  // diagnostico (silenciado: satura el log)
  if (pet.awaitingStarter()) {  // primera partida: elegir inicial
    int pick = -1;
    for (int i = 0; i < 3; i++) {
      int ry = STARTER_ROW_Y + i * (STARTER_ROW_H + STARTER_ROW_GAP);
      if (x >= 70 + UI_DX && x <= 396 + UI_DX && y >= ry && y <= ry + STARTER_ROW_H) pick = i;
    }
#if HAS_SAVE_BACKUP
    if (bkInfo && x >= 70 + UI_DX && x <= 396 + UI_DX && y >= STARTER_RESTORE_Y - 4 &&
        y <= STARTER_RESTORE_Y + STARTER_RESTORE_H + 8)
      pick = 3;
#endif
    if (pick < 0) pick = knobSel;  // a tap off the rows confirms the knob's highlight
#if HAS_SAVE_BACKUP
    if (pick == 3) {
      if (backupRestore(0)) sfxPlay(SFX_HATCH);
      return;
    }
#endif
    if (pick >= 0) {
      pet.chooseStarter(STARTER_DEX[pick]);
      sfxPlay(SFX_TAP);
    }
    return;
  }
  if (galleryOpen) {
    galleryTap(x, y);
    return;
  }
  if (kbOpen) {
    keyboardTap(x, y);
    return;
  }
  if (clockOpen) {
    clockTap(x, y);
    return;
  }
  if (pet.ceremony) return;  // durante la despedida no hay botones
  if (cardOpen) {
    cardTap(x, y);
    return;
  }
  if (gameOpen) {
    gameTap(x, y);
    return;
  }
#if HAS_GAME_MENU
  if (tripOpen) {
    tripTap(x, y);
    return;
  }
#endif
#if HAS_ENCOUNTERS
  if (battleOpen) {
    battleTap(x, y);
    return;
  }
#endif
#if HAS_SHIELD_GAME
  if (shieldOpen) {  // the finger aims the shield; a tap at the top gives up
    if (y < 40 && !shOverUntil) shieldOpen = false;
    return;
  }
#endif
#if HAS_GAME_MENU
  if (miniGame >= 0) {  // the games take the press (miniPress); a tap at the top gives up
    if (y < 40 && !miniOverUntil) miniClose();
    return;
  }
#endif
  if (choiceKind) {          // dialogo de decision: boton accion (arriba) / mantener (abajo)
    bool b1 = (x >= 93 + UI_DX && x <= 373 + UI_DX && y >= 206 && y <= 258);  // accion
    bool b2 = (x >= 93 + UI_DX && x <= 373 + UI_DX && y >= 268 && y <= 320);  // mantener / quedaros
    if (choiceKind == 1) {                 // evolucion
      if (b1) { int16_t old = pet.speciesId; pet.evolve(); evoPmd.load(old, pet.shiny); }
      else if (b2) pet.declineEvolve();
#if HAS_GAME_MENU
    } else if (choiceKind == 3) {          // with a stone
      const int8_t st = pet.stoneToOffer();
      if (b1 && st >= 0) {
        const int16_t old = pet.speciesId;
        if (pet.evolveWithStone((uint8_t)st)) evoPmd.load(old, pet.shiny);
      } else if (b2) {
        pet.declineEvolve();
      }
#endif
    } else if (choiceKind == 2) {          // despedida
      if (b1) pet.startFarewell();
      else if (b2) pet.declineFarewell();
    }
    choiceKind = 0;
    return;
  }
  if (confirmUntil) {        // dialogo "soltar?": SI / NO
    if (timeLeft(confirmUntil) && x >= 118 + UI_DX && x <= 218 + UI_DX && y >= 252 && y <= 304) {
      pet.release();
    }
    confirmUntil = 0;
    return;
  }
#if HAS_GAME_MENU
  if (stonePick) {  // Eevee's stones: a tap on one, or off them for the knob's
    int item = stonePickAt(x, y);
    if (item == -1) item = knobSel;  // -2: a stone it does not have
    stonePick = false;
    for (PmdMon &m : miniPmd) m.unload();
    if (item >= 0) {
      const int16_t old = pet.speciesId;
      if (pet.evolveWithStone(EEVEE_STONES[item])) evoPmd.load(old, pet.shiny);
    }
    return;
  }
  if (gameMenuUntil) {  // the game menu: race | mole | catcher, balloon | rescue, then the expedition
    int item = -1;
    if (timeLeft(gameMenuUntil)) {
      item = gameMenuAt(x, y);
      if (item < 0) item = knobSel;  // a tap off the menu confirms the knob's highlight (none: closes it)
    }
    gameMenuUntil = 0;
    if (item >= 0) {
      sfxPlay(SFX_TAP);
      if (item == GM_ITEMS - 1) openTrip();
      else startMini((uint8_t)item, false);
    }
    return;
  }
#endif
  if (feedMenuUntil) {       // selector de comida
    int item = -1;
    if (timeLeft(feedMenuUntil)) {
      if (y >= 288 && y <= 352 && x >= 101 + UI_DX && x < 365 + UI_DX) item = (x - 101 - UI_DX) / 66;
      else item = knobSel;  // a tap off the menu confirms the knob's highlight (none: closes it)
    }
    if (item >= 0) {
      if (item == 3) pet.feedCandy();
      else pet.feedBerry(item);
      sfxPlay(SFX_EAT);
    }
    feedMenuUntil = 0;
    return;
  }
  if (pet.isEgg()) {
    pet.eggTap();
    sfxPlay(SFX_TAP);
    hapticPlay(HFX_EGG_CRACK);  // the hatch, if this tap opened it, follows from the loop
    fxBurst(FX_EGG_CRACK, CX, PET_CY, millis());
    return;
  }
#if HAS_ENCOUNTERS
  if (wildHit(x, y)) {  // the wild one passing by: a battle
    hapticPlay(HFX_TICK);
    battleStart(millis());
    return;
  }
#endif
#if HAS_GAME_MENU
  if (pet.tripReport && !pet.away()) {  // the return's loot: any tap puts it away
    pet.tripSeen();
    sfxPlay(SFX_TAP);
    return;
  }
  if (pet.away()) {  // nobody home: only the button that calls it back
    if (recallAskUntil && timeLeft(recallAskUntil)) {  // "call it home?": yes / no
      recallAskUntil = 0;
      if (y >= RECALL_DLG_BTN_Y - 6 && y <= RECALL_DLG_BTN_Y + 56 && x >= CX - 136 && x < CX) {
        pet.recallTrip();
        sfxPlay(SFX_PLAY);
        hapticPlay(HFX_HEART);
      }
      return;
    }
    recallAskUntil = 0;
    if (y >= RECALL_Y - 8 && y <= RECALL_Y + RECALL_H + 8 && abs(x - CX) <= RECALL_W / 2 + 10) {
      recallAskUntil = millis() + 10000;
      hapticPlay(HFX_TICK);
    } else if (y > 312) {
      sfxPlay(SFX_DENY);
    }
    return;
  }
  // the stone button: Eevee picks one, the others are asked
  if (pet.wantStoneButton() && x >= EVO_BTN_X && x <= EVO_BTN_X + EVO_BTN_W &&
      y >= EVO_BTN_Y && y <= EVO_BTN_Y + EVO_BTN_H) {
    if (pet.speciesId == DEX_EEVEE) {
      stonePick = true;
      knobSel = -1;
      for (int i = 0; i < 3; i++) miniPmd[i].load((uint8_t)stoneEvolution(DEX_EEVEE, EEVEE_STONES[i]), pet.shiny);
    } else {
      choiceKind = 3;
      choiceUntil = millis() + 12000;
    }
    return;
  }
#endif
  // boton de evolucion: abre el dialogo evolucionar/mantener
  if (pet.wantEvolveButton() && x >= EVO_BTN_X && x <= EVO_BTN_X + EVO_BTN_W &&
      y >= EVO_BTN_Y && y <= EVO_BTN_Y + EVO_BTN_H) {
    choiceKind = 1; choiceUntil = millis() + 12000;
    return;
  }
  // botones de final (mismo recuadro): escapada directa; despedida abre dialogo
  if (x >= FAR_BTN_X && x <= FAR_BTN_X + FAR_BTN_W &&
      y >= FAR_BTN_Y && y <= FAR_BTN_Y + FAR_BTN_H) {
    if (pet.canRunawayNow()) { pet.startRunaway(); return; }
    if (pet.wantFarewellButton()) { choiceKind = 2; choiceUntil = millis() + 12000; return; }
  }
  for (int i = 0; i < 4; i++) {
    int dx = x - buttons[i].cx, dy = y - buttons[i].cy;
    if (dx * dx + dy * dy <= BTN_HIT * BTN_HIT) {
      Serial.printf("BTN %d\n", i);
      sfxPlay(SFX_TAP);
      if (i == 0) {
        if (!pet.sleeping) feedMenuUntil = millis() + 6000;
      } else if (i == 1) {
#if HAS_GAME_MENU
        if (!pet.sleeping) {
          gameMenuUntil = millis() + 6000;
          knobSel = -1;
        }
#else
        startGame();
#endif
      } else if (i == 2) {
        pet.toggleLight();
      } else {
        startBath();
      }
      return;
    }
  }
  // tocar al bicho = caricia
  if (inPetZone(x, y)) {
    Serial.println("PET");
    pet.caress();
    if (!pet.sleeping) {
      sfxPlay(SFX_HEART);
      hapticPlay(HFX_HEART);
    }
  }
}

// ---------- render ----------

bool gNight = false;  // noche real (por hora) o durmiendo: lo fija render()
uint16_t inkColor() { return gNight ? UI_INK_NIGHT : UI_INK; }

// ---------- escena de fondo: bioma del tipo + hora real del RTC ----------

#define C565(r, g, b) ((uint16_t)((((r) >> 3) << 11) | (((g) >> 2) << 5) | ((b) >> 3)))

// WCAG relative luminance of an RGB565 colour.
static float lum565(uint16_t c) {
  auto ch = [](float v) { return v <= 0.03928f ? v / 12.92f : powf((v + 0.055f) / 1.055f, 2.4f); };
  return 0.2126f * ch(((c >> 11) & 31) / 31.0f) + 0.7152f * ch(((c >> 5) & 63) / 63.0f) + 0.0722f * ch((c & 31) / 31.0f);
}

// `c` darkened, same hue, until it stands out from the lighter `bg` by `ratio` (4.5 for
// text, 3 for shapes). The species and leader colours were picked as fills: too light for
// text on the cream background, or under white text. The last few answers are kept, since
// titles ask every frame.
uint16_t deepen(uint16_t c, uint16_t bg, float ratio) {
  static uint16_t in[6], on[6], out[6];
  static float at[6];
  static uint8_t next = 0;
  for (int i = 0; i < 6; i++)
    if (in[i] == c && on[i] == bg && at[i] == ratio && out[i]) return out[i];
  const float lb = lum565(bg) + 0.05f;
  uint16_t d = c;
  for (int k = 20; k > 0; k--) {
    d = (uint16_t)(((((c >> 11) & 31) * k / 20) << 11) | ((((c >> 5) & 63) * k / 20) << 5) | ((c & 31) * k / 20));
    if (lb / (lum565(d) + 0.05f) >= ratio) break;
  }
  in[next] = c;
  on[next] = bg;
  at[next] = ratio;
  out[next] = d ? d : 1;
  next = (next + 1) % 6;
  return d;
}
#define HORIZON (LCD_HEIGHT / 2 - 1)  // linea donde el cielo se encuentra con el suelo

uint16_t lerp565(uint16_t a, uint16_t b, int i, int n) {
  if (n <= 0) return a;
  int ar = (a >> 11) & 31, ag = (a >> 5) & 63, ab = a & 31;
  int br = (b >> 11) & 31, bg = (b >> 5) & 63, bb = b & 31;
  return (uint16_t)((((ar + (br - ar) * i / n) << 11)) |
                    (((ag + (bg - ag) * i / n) << 5)) | (ab + (bb - ab) * i / n));
}

// hora del dia 0-23 (de la hora real cacheada cada 30s; 13 si no hay reloj)
int sceneHour() {
#if HAS_SKY_DETAIL
  if (skyForcedMinute() >= 0) return skyForcedMinute() / 60;  // SKY over serial
#endif
  uint32_t e = pet.lastSeenEpoch;
  struct tm local = {};
  return clockLocalTime(e, local) ? local.tm_hour : 13;  // hora local (sin zona: la de siempre)
}

// suelo de cada bioma de dia (de noche se mezcla hacia el azul nocturno)
static const uint16_t BIOME_SOIL[6] = {
  C565(0x7e, 0xc0, 0x7f),  // 0 pradera
  C565(0xdc, 0xca, 0x94),  // 1 playa (arena)
  C565(0x4f, 0x8a, 0x55),  // 2 bosque
  C565(0x8a, 0x55, 0x44),  // 3 volcan
  C565(0xa8, 0x90, 0x6a),  // 4 montana
  C565(0xe6, 0xee, 0xf5),  // 5 nieve
};

void drawClouds(uint32_t now, uint16_t col) {
  for (int k = 0; k < 2; k++) {
    int cx = (int)((now / 50 + k * 250) % 560) - 40;
    int cy = 70 + k * 34;
    gfx->fillCircle(cx, cy, 16, col);
    gfx->fillCircle(cx + 18, cy + 3, 13, col);
    gfx->fillCircle(cx - 15, cy + 4, 12, col);
  }
}

void drawScene(uint8_t biome, uint32_t now, bool night) {
#if HAS_SKY_DETAIL
  const SkyFrame sky = skyDrawBack(biome, now, night, pet.lastSeenEpoch, HORIZON);
  gSky = sky;
  gSkyValid = true;
#else
  int h = sceneHour();
  uint16_t top, bot;
  if (night)            { top = C565(0x0c, 0x12, 0x24); bot = C565(0x1e, 0x26, 0x46); }
  else if (h < 8)       { top = C565(0xd1, 0x6a, 0x86); bot = C565(0xf3, 0xb8, 0x7c); }  // amanecer
  else if (h < 18)      { top = C565(0x8f, 0xc8, 0xea); bot = C565(0xdc, 0xee, 0xe6); }  // dia
  else                  { top = C565(0xc7, 0x5a, 0x4a); bot = C565(0xf0, 0xae, 0x64); }  // atardecer

  // cielo en bandas
  for (int y = 0; y < HORIZON; y += 8)
    gfx->fillRect(0, y, LCD_WIDTH, 8, lerp565(top, bot, y, HORIZON));

  // sol o luna
  if (night) {
    gfx->fillCircle(360, 78, 24, C565(0xe8, 0xee, 0xf5));
    gfx->fillCircle(370, 72, 22, lerp565(top, bot, 78, HORIZON));  // creciente
    for (auto &st : STARS) gfx->fillRect(st[0], st[1], 4, 4, UI_WHITE);
  } else if (h < 18) {
    gfx->fillCircle(360, 84, 26, h < 8 ? C565(0xff, 0xd9, 0x8a) : C565(0xff, 0xe7, 0x9f));
    drawClouds(now, C565(0xff, 0xff, 0xff));
  } else {
    gfx->fillCircle(CX, HORIZON - 6, 34, C565(0xff, 0xf1, 0xc8));  // sol poniente
  }
#endif

  // mar de la playa: una franja de agua sobre la arena
  uint16_t soil = BIOME_SOIL[biome < 6 ? biome : 0];
#if HAS_SKY_DETAIL
  soil = skyGround(sky, soil);
#else
  if (night) soil = lerp565(soil, C565(0x16, 0x1c, 0x30), 9, 16);
#endif
  if (biome == 1) {
#if HAS_SKY_DETAIL
    const uint16_t sea = skyTint(sky, C565(0x4f, 0x96, 0xc4)), fc = skyTint(sky, C565(0xbf, 0xe6, 0xf5));
    gfx->fillRect(0, HORIZON - 26, LCD_WIDTH, 26, sea);
    skyDrawGlint(sky, now, HORIZON - 26, HORIZON);
#else
    uint16_t sea = night ? C565(0x1c, 0x34, 0x52) : C565(0x4f, 0x96, 0xc4);
    gfx->fillRect(0, HORIZON - 26, LCD_WIDTH, 26, sea);
#endif
    for (int i = 0; i < 3; i++) {
      int wy = HORIZON - 22 + i * 7;
#if !HAS_SKY_DETAIL
      uint16_t fc = night ? C565(0x3a, 0x58, 0x78) : C565(0xbf, 0xe6, 0xf5);
#endif
      gfx->fillRect(60 + ((now / 60 + i * 30) % 60), wy, 26, 2, fc);
      gfx->fillRect(300 - ((now / 60 + i * 20) % 60), wy, 26, 2, fc);
    }
  }

  // suelo
  gfx->fillRect(0, HORIZON, LCD_WIDTH, LCD_HEIGHT - HORIZON, soil);
  uint16_t hill = lerp565(soil, night ? C565(0x0c, 0x12, 0x24) : C565(0xff, 0xff, 0xff), 3, 16);
  gfx->fillRoundRect(-60, HORIZON - 14, 586, 60, 30, hill);

  // detalles del bioma
  uint16_t dk = lerp565(soil, C565(0x10, 0x18, 0x20), night ? 11 : 7, 16);
  if (biome == 2) {  // bosque: coniferas en silueta
    for (int tx : { 60, 150, 360, 416 }) {
      gfx->fillTriangle(tx, HORIZON - 46, tx - 16, HORIZON, tx + 16, HORIZON, dk);
      gfx->fillTriangle(tx, HORIZON - 60, tx - 12, HORIZON - 28, tx + 12, HORIZON - 28, dk);
    }
  } else if (biome == 3) {  // volcan: rocas y brasas
    gfx->fillTriangle(70, HORIZON, 40, HORIZON + 30, 100, HORIZON + 30, dk);
    gfx->fillTriangle(400, HORIZON + 4, 372, HORIZON + 30, 430, HORIZON + 30, dk);
#if HAS_SKY_DETAIL
    // embers that glow brighter in the dark and flicker
    for (int e = 0; e < 4; e++) {
      const int k = 9 + (int)(4 * sinf(now * 0.004f + e * 2.1f)) + (night ? 3 : 0);
      gfx->fillRect(120 + e * 70, HORIZON + 8 + (e % 2) * 6, 4, 4, lerp565(soil, C565(0xff, 0x9b, 0x3a), k, 16));
    }
#else
    if (!night)
      for (int e = 0; e < 4; e++)
        gfx->fillRect(120 + e * 70, HORIZON + 8 + (e % 2) * 6, 4, 4, C565(0xff, 0x9b, 0x3a));
#endif
  } else if (biome == 4) {  // montana: cumbres al fondo
    gfx->fillTriangle(140, HORIZON - 50, 60, HORIZON, 220, HORIZON, dk);
    gfx->fillTriangle(330, HORIZON - 38, 250, HORIZON, 410, HORIZON, dk);
#if !HAS_SKY_DETAIL  // with the sky's weather, the snowfield gets its snow from there
  } else if (biome == 5 && !night) {  // nieve: copos cayendo
    for (int f = 0; f < 10; f++) {
      int fx = (f * 53 + now / 40) % LCD_WIDTH;
      int fy = (f * 90 + now / 18) % HORIZON;
      gfx->fillRect(fx, fy, 3, 3, UI_WHITE);
    }
#endif
  } else if (biome == 0) {  // pradera: matas de hierba
    for (int gx : { 80, 175, 300, 395 })
      for (int b = -1; b <= 1; b++)
        gfx->fillRect(gx + b * 5, HORIZON + 6, 2, 8 + (b == 0 ? 4 : 0), dk);
  }
#if HAS_SKY_DETAIL
  lifeDraw(sky, biome, now, HORIZON, soil);
  skyDrawWeather(sky, now, HORIZON, PET_GROUND);
#endif
}

// primera partida: elige inicial entre Bulbasaur / Charmander / Squirtle
// fondo de los menus a pantalla completa: disco en el AMOLED redondo, rectangulo en panel cuadrado
static inline void fillBackdrop(uint16_t colour) {
#if PANEL_ROUND
  gfx->fillCircle(CX, CY, 231, colour);
#else
  gfx->fillRect(0, 0, LCD_WIDTH, LCD_HEIGHT, colour);
#endif
}

// The knob's highlight: a pale orange backing with a gold edge. Called twice,
// with `under` before the box's content is drawn and again after it, so the
// backing sits behind the content and the edge on top.
static void drawKnobFocus(int x, int y, int w, int h, int r, bool under) {
  if (under) {
    gfx->fillRoundRect(x, y, w, h, r, lerp565(UI_BAR_WARN, UI_WHITE, 5, 8));
  } else {
    for (int k = 0; k < 2; k++) gfx->drawRoundRect(x + k, y + k, w - 2 * k, h - 2 * k, r, UI_BAR_WARN);
  }
}

void renderStarterSelect() {
  gfx->fillScreen(RGB565_BLACK);
  fillBackdrop(UI_BG_DAY);
  const char *t = T(S_CHOOSE_STARTER);
  gfx->setTextColor(UI_INK);
  setSize(2);
  setCur(centerX(t, 2), 68);
  printT(t);
  for (int i = 0; i < 3; i++) {
    int16_t d = STARTER_DEX[i];
    const DexEntry &de = DEX_TBL[d];
    int ry = STARTER_ROW_Y + i * (STARTER_ROW_H + STARTER_ROW_GAP);
    gfx->fillRoundRect(70 + UI_DX, ry, 326, STARTER_ROW_H, 14, lerp565(de.accent, UI_WHITE, 6, 8));
    if (knobSel == i) drawKnobFocus(70 + UI_DX, ry, 326, STARTER_ROW_H, 14, true);
    gfx->drawRoundRect(70 + UI_DX, ry, 326, STARTER_ROW_H, 14, de.accent);
    const uint8_t *th = thumbs.get(d);     // miniatura del inicial (si la SD esta lista)
    if (th) drawThumb(th, 76 + UI_DX, ry - 5, 3, false);
    gfx->setTextColor(UI_INK);
    setSize(3);
    setCur(178 + UI_DX, ry + 24);
    printT(dexName(d));
    if (knobSel == i) drawKnobFocus(70 + UI_DX, ry, 326, STARTER_ROW_H, 14, false);
  }
#if HAS_SAVE_BACKUP
  // a wiped board: the copy on the card can come back instead
  static bool looked = false;
  if (!looked) {
    looked = true;
    backupRefresh();
  }
  if (bkInfo) {
    const int ry = STARTER_RESTORE_Y;
    char r[48];
    snprintf(r, sizeof(r), T(S_RESTORE_FMT), bkNick[0] ? bkNick : dexName(bkDex), bkLv);
    gfx->fillRoundRect(70 + UI_DX, ry, 326, STARTER_RESTORE_H, 14, UI_WHITE);
    if (knobSel == 3) drawKnobFocus(70 + UI_DX, ry, 326, STARTER_RESTORE_H, 14, true);
    gfx->drawRoundRect(70 + UI_DX, ry, 326, STARTER_RESTORE_H, 14, UI_BAR_OK);
    gfx->setTextColor(UI_INK);
    setSize(2);
    setCur(centerX(r, 2), ry + 15);
    printT(r);
    if (knobSel == 3) drawKnobFocus(70 + UI_DX, ry, 326, STARTER_RESTORE_H, 14, false);
  }
#endif
  flushUI();
}

// ---------- texto: tamano y cursor (preparado para fuentes CJK) ----------
// La fuente clasica ancla el cursor en la ESQUINA SUPERIOR del texto, y las 74
// coordenadas Y del codigo estan escritas asi. Las fuentes U8g2 lo anclan en la
// LINEA BASE (drawChar hace curY = y - baseline*size), asi que al cambiar de
// fuente todo el texto subiria. setCur() compensa esa diferencia en un solo
// sitio, para que la Y siga significando "arriba" con cualquier fuente.
//
// setSize() existe solo porque la libreria tiene textsize_x protegido y setCur()
// necesita saber la escala activa para multiplicar el ascenso.
//
// Con la fuente clasica gFontAscent es 0, asi que setCur(x,y) es exactamente
// setCur(x,y): esto no mueve un pixel en los seis idiomas actuales.
uint8_t gTextSize = 1;
int gFontAscent = 0;  // px del borde superior a la linea base, 0 = fuente clasica

// --- ajuste de la fuente CJK (los dos valores van juntos) ---
// La fuente clasica mide 8 px de alto a escala 1. Si la CJK mide mas, hay que
// dividir la escala para que los tamanos cuadren... pero dividir ADELGAZA el
// trazo: a escala 1 la unifont pinta lineas de 1 px mientras el latino a escala
// 2 las pinta de 2, y el japones se ve tenue aunque mida igual.
//
// Por eso conviene una fuente base pequena Y EN NEGRITA (_b_), que permita usar
// la MISMA escala que el latino: asi el grosor coincide y no hay que dividir.
//
// Se probo una fuente realmente negrita (b10_b) y NO sirve a este tamano: los
// trazos se juntan y los kana pierden detalle, ilegibles incluso para un lector
// nativo. Se vuelve a la unifont, que es la mas legible, y el trazo fino se
// compensa en printT() repintando 1 px desplazado (pseudo-negrita).
// japanese3 y no japanese1: los subconjuntos 1 y 2 traen kana y kanji pero
// NINGUNA puntuacion CJK, y Arduino_GFX no dibuja nada cuando le falta el
// glifo (ni avanza el cursor), asi que los 25 signos ！ y ？ de las cadenas
// desaparecian. Es la misma familia unifont: cabecera de metricas identica y
// superconjunto estricto, comprobado glifo a glifo sobre los 226 codepoints
// que usa el firmware. Cuesta 102 KB mas de flash y no mueve un pixel.
// El coreano necesita una fuente con hangul, y CJK_FONT era un solo #define.
// En vez de dar por hecho que un subconjunto sirve para las dos escrituras, la
// fuente se elige por idioma. korean2 y no korean1: el coreano de aqui usa 296
// silabas distintas y todas estan en KS X 1001, el conjunto de 2350 que es el
// tamano medido para korean2; korean1 trae 478. La comprobacion mira la
// pertenencia a KS X 1001, no recorre la tabla de la fuente, asi que se apoya
// en que el conjunto de korean2 sea ese; el ASCII se da por presente.
// Sin comprobar en placa: si CJK_SIZE_DIV 2 le sienta a korean2 igual que a la
// japonesa. El ascenso si se mide en tiempo de ejecucion en applyLangFont().
#define CJK_FONT_JA u8g2_font_unifont_t_japanese3
#define CJK_FONT_KO u8g2_font_unifont_t_korean2
#define CJK_SIZE_DIV 2

void setSize(uint8_t n) {
  // gTextSize guarda la escala REALMENTE aplicada, no la pedida: setCur()
  // multiplica el ascenso por ella y tiene que cuadrar con lo que se pinta.
  gTextSize = gCjkFont ? (n >= CJK_SIZE_DIV ? n / CJK_SIZE_DIV : 1) : n;
  gfx->setTextSize(gTextSize);
}

void setCur(int x, int y) {
  gfx->setCursor(x, y + gFontAscent * gTextSize);
}

// Fija la fuente del idioma activo. Es el UNICO sitio que la toca: el resto del
// codigo dibuja igual para todos los idiomas gracias a textW()/setCur().
//
// El ascenso se mide en vez de codificarlo: getTextBounds() devuelve y1 como
// desplazamiento del borde superior respecto al cursor, negativo con las fuentes
// U8g2 (que anclan en la linea base). Asi setCur() puede seguir tratando la Y
// como "arriba" sea cual sea la fuente, sin constantes magicas por fuente.
void applyLangFont() {
  gCjkFont = LANG_IS_CJK(gLang);
  if (!gCjkFont) {
    gfx->setFont();            // 5x7 clasica, CP437: la Y ya es el borde superior
    gfx->setUTF8Print(false);
    gFontAscent = 0;
    return;
  }
  gfx->setFont((gLang == LANG_KO) ? CJK_FONT_KO : CJK_FONT_JA);
  gfx->setUTF8Print(true);     // las cadenas CJK son UTF-8 multibyte
  int16_t x1, y1;
  uint16_t w, h;
  uint8_t antes = gTextSize;
  gfx->setTextSize(1);
  gfx->getTextBounds("A", 0, 0, &x1, &y1, &w, &h);
  gFontAscent = -y1;           // y1 negativo: subir desde la linea base
  gfx->setTextSize(antes);
}

// ---------- medida de texto (preparado para fuentes CJK) ----------
// La fuente clasica de Arduino_GFX avanza 6 px por caracter a tamano 1, y la UI
// centraba con strlen(s)*6*n a pelo. Eso solo vale para un byte por caracter y
// ancho fijo: con una fuente U8g2 para japones/coreano/chino, ni strlen() cuenta
// caracteres (UTF-8 es multibyte) ni todos miden lo mismo. Centralizarlo aqui es
// lo que permitira anadir esos idiomas sin tocar cada punto de dibujado.
//
// Para la fuente clasica devuelve EXACTAMENTE la misma cuenta que habia antes,
// asi que este cambio no mueve un pixel en los seis idiomas actuales.
uint16_t textW(const char *s, uint8_t size) {
  if (!gCjkFont) return (uint16_t)strlen(s) * 6 * size;
  int16_t x1, y1;
  uint16_t w, h;
  gfx->getTextBounds(s, 0, 0, &x1, &y1, &w, &h);
  return w;
}

// x del cursor para dejar el texto centrado en CX
int centerX(const char *s, uint8_t size) { return CX - textW(s, size) / 2; }

// Imprime respetando la fuente activa. Con la CJK repinta el texto desplazado
// 1 px: la unifont a escala reducida deja trazos de 1 px y se ve tenue, y una
// fuente de verdad negrita a este tamano junta los trazos y estropea los kana.
// Repintar engorda el trazo sin deformar el glifo. Probado en placa por
// usakomint, que comparo las dos opciones en japones.
// El teclado de apodos es solo alfabeto (se deja asi a proposito), de modo que
// aqui nunca hay CJK y no hace falta engordar nada.
void printT(char c) { gfx->print(c); }

void printT(const char *s) {
  if (gCjkFont) {
    int16_t x = gfx->getCursorX(), y = gfx->getCursorY();
    gfx->print(s);
    gfx->setCursor(x + 1, y);
  }
  gfx->print(s);
}

// Pantallas que solo cambian con un toque (o con un dato que cambia muy de vez en cuando):
// mientras su "clave" no cambie no se repintan ni se vuelcan por QSPI.
static bool staticScreen() {
  if (pet.awaitingStarter()) return true;
  if (galleryOpen || gameOpen || sackOpen) return false;  // la galeria gestiona su propio repintado
#if HAS_ENCOUNTERS
  if (battleOpen) return false;
#endif
#if HAS_SHIELD_GAME
  if (shieldOpen) return false;
#endif
#if HAS_GAME_MENU
  if (miniGame >= 0) return false;
#endif
  if (kbOpen || clockOpen) return true;
  return cardOpen && cardPage != 0;  // la pagina 0 tiene el retrato animado
}
static uint32_t mixKey(uint32_t h, uint32_t v) { return (h ^ v) * 16777619u; }
static uint32_t screenKey() {
  uint32_t h = 2166136261u;
  h = mixKey(h, pet.awaitingStarter() ? 1 : kbOpen ? 2 : clockOpen ? 3 : 4 + cardPage);
#if HAS_SAVE_BACKUP
  if (pet.awaitingStarter()) h = mixKey(h, bkInfo);
#endif
  h = mixKey(h, sdEpoch);
  h = mixKey(h, (uint32_t)(knobSel + 1));
#if HAS_GAME_MENU
  for (uint8_t s : pet.stones) h = mixKey(h, s);  // the bag page
#endif
  if (kbOpen) {
    h = mixKey(h, nameLen);
    for (int i = 0; i < nameLen; i++) h = mixKey(h, (uint8_t)nameBuf[i]);
  } else if (clockOpen) {
    h = mixKey(h, clockEdit);
    h = mixKey(h, clockEditEpoch(clockF));
    h = mixKey(h, clockField);
    h = mixKey(h, hapticLevel());
    h = mixKey(h, audioEnabled());
    h = mixKey(h, audioVolume());
    h = mixKey(h, userDim);
    h = mixKey(h, gLang);
    h = mixKey(h, batGaugeKey(batPercent(), batCharging()));  // repaint when the gauge changes
#if HAS_SAVE_BACKUP
    h = mixKey(h, bkPanel | bkConfirm << 1 | bkInfo << 2 | bkNote << 3);
    h = mixKey(h, bkWhen);
#endif
  } else if (cardOpen) {
    for (uint32_t v : { (uint32_t)pet.speciesId, (uint32_t)pet.shiny, (uint32_t)pet.ageMinutes, (uint32_t)pet.streak,
                        (uint32_t)pet.bestStreak, (uint32_t)pet.bond, (uint32_t)pet.medals, (uint32_t)pet.weight,
                        (uint32_t)pet.trAtk, (uint32_t)pet.trDef, (uint32_t)pet.trSpe, (uint32_t)pet.geneAtk,
                        (uint32_t)pet.geneDef, (uint32_t)pet.geneSpe, (uint32_t)pet.careMistakes,
                        (uint32_t)pet.fullness, (uint32_t)pet.joy, (uint32_t)pet.energy, (uint32_t)pet.hygiene,
                        (uint32_t)pet.berryKnown, (uint32_t)pet.strHi, (uint32_t)gLang,
                        (uint32_t)pet.nature, (uint32_t)pet.wins, (uint32_t)pet.diaryCount(),
                        pet.diaryCount() ? pet.diaryAt(pet.diaryCount() - 1)->when : 0u })
      h = mixKey(h, v);
    for (const char *c = pet.nick; *c; c++) h = mixKey(h, (uint8_t)*c);
  }
  return h;
}
bool screenKeyValid = false;  // (el renderer del host lo invalida entre escenas)
uint32_t lastScreenKey = 0;

#if HAS_DESK_CLOCK
// Desk clock: once the scene dims, the screen turns black (on an AMOLED that is
// light off) with the time large, the date, and the pet small, asleep or idle.
// The whole face moves a few pixels each minute so no pixel stays lit in place
// for hours. DESK 1 shows it now (tests), DESK 0 goes back.
static bool deskClockShown() {
  if (deskForced) return true;
  return dimStage != DIM_AWAKE && !pet.ceremony && !pet.evolving() && !feedMenuUntil && !confirmUntil &&
         !choiceKind;
}

static const uint16_t DESK_INK = C565(0xE0, 0xDC, 0xD0), DESK_DIM = C565(0x86, 0x84, 0x90);

// The pet, small, standing on the face at (cx, groundY): asleep, with a quiet Z,
// or idle.
static void deskPet(int cx, int groundY, uint32_t now) {
  if (pet.isEgg()) {
    drawMap(SPR_EGG, SPRITE_H, cx - 32, groundY - 64, 2, false);
    return;
  }
  if (!pmd.loaded) return;
  uint8_t act = pet.sleeping && pmd.has(PMD_SLEEP) ? PMD_SLEEP : PMD_IDLE;
  drawPmdAct(act, cx, groundY, now, true, false, 2);
  if (pet.sleeping) {
    gfx->setTextColor(DESK_DIM);
    setSize(2);
    setCur(cx + 40, groundY - 70 - (int)((now / 1000) % 3) * 6);
    printT("z");
  }
}

void renderDeskClock() {
  const uint32_t now = millis();
  gfx->fillScreen(RGB565_BLACK);
  struct tm t = {};
  if (!clockLocalTime(rtcEpoch(), t)) t.tm_hour = 12;
  const int m = t.tm_hour * 60 + t.tm_min;
  const int dx = (m * 7) % 13 - 6, dy = (m * 5) % 9 - 4;  // the minute's small shift
  char s[48];
  snprintf(s, sizeof(s), "%02d:%02d", t.tm_hour, t.tm_min);
  gfx->setTextColor(DESK_INK);
  setSize(12);
  setCur(CX - 177 + dx, 112 + dy);
  printT(s);
  dateLabel(s, sizeof(s), t.tm_wday, t.tm_mon + 1, t.tm_mday);
  gfx->setTextColor(DESK_DIM);
  setSize(3);
  setCur(centerX(s, 3) + dx, 226 + dy);
  printT(s);
  gfx->drawFastHLine(CX - 90 + dx, 381 + dy, 180, C565(0x26, 0x26, 0x2C));
  deskPet(CX + dx, 380 + dy, now);
  flushUI();
}
#endif

// Dibuja un frame y devuelve true si lo ha volcado al panel.
bool render() {
#if HAS_LOCK_CONTROLS
  if (controlToastVisible || screenIsLocked()) {
    screenKeyValid = false;
    galleryDirty = true;
    // Also invalidate on the first frame after expiry to erase the overlay.
    if ((int32_t)(controlToastUntil - millis()) <= 0) controlToastVisible = false;
  }
#endif
  if (staticScreen()) {
    uint32_t k = screenKey();
    if (screenKeyValid && k == lastScreenKey) return false;
    lastScreenKey = k;
    screenKeyValid = true;
  } else {
    screenKeyValid = false;
  }
  if (pet.awaitingStarter()) {  // primera partida: elegir inicial (prioridad total)
    renderStarterSelect();
    return true;
  }
  if (galleryOpen) {
    renderGallery();
    return true;
  }
  if (gameOpen) {
    renderGame();
    return true;
  }
  if (sackOpen) {
    renderSack();
    return true;
  }
#if HAS_SHIELD_GAME
  if (shieldOpen) {
    renderShield();
    return true;
  }
#endif
#if HAS_GAME_MENU
  if (miniGame >= 0) {
    renderMini();
    return true;
  }
  if (tripOpen) {
    renderTripSetup();
    return true;
  }
#endif
#if HAS_ENCOUNTERS
  if (battleOpen) {
    renderBattle();
    return true;
  }
#endif
  if (kbOpen) {
    renderKeyboard();
    return true;
  }
  if (clockOpen) {
    renderClock();
    return true;
  }
  if (cardOpen) {
    renderCard();
    return true;
  }
#if HAS_DESK_CLOCK
  if (deskClockShown()) {
    renderDeskClock();
    return true;
  }
#endif
  int h = sceneHour();
  gNight = pet.sleeping || h < 6 || h >= 20;
  // drawScene cubre la pantalla completa (LCD_WIDTH x LCD_HEIGHT): sin fillScreen(NEGRO) previo para
  // que un flush DMA solapado nunca capture negro a medias (anti-parpadeo)
  uint8_t biome = pet.isEgg() ? 0 : DEX_TBL[pet.speciesId].biome;
#if HAS_SKY_DETAIL
  if (skyForcedBiome() >= 0) biome = (uint8_t)skyForcedBiome();  // SKYBIOME over serial
#endif
  drawScene(biome, millis(), gNight);

  if (pet.ceremony) {
    const DexEntry &d = DEX_TBL[pet.speciesId];
    const char *msg = (pet.ceremony == CER_FAREWELL) ? T(S_FAREWELL)
                      : (pet.ceremony == CER_RUNAWAY) ? T(S_RUNAWAY)
                                                      : T(S_GOODBYE);
    drawHeader(dexName(pet.speciesId), d.accent, msg, 0);
    drawCeremony();
    flushUI();
    return true;
  }

  if (pet.isEgg()) {
    drawHeader(T(S_EGG_HDR), inkColor(), eggMsg(), 0);
    int s = 5, x = CX - 16 * s, y = PET_CY - 16 * s;
    drawMap(SPR_EGG, SPRITE_H, x, y, s, false);
    if (pet.eggCracks() >= 1)
      for (auto &c : CRACK1) gfx->fillRect(x + c[0] * s, y + c[1] * s, s, s, INK_K);
    if (pet.eggCracks() >= 2)
      for (auto &c : CRACK2) gfx->fillRect(x + c[0] * s, y + c[1] * s, s, s, INK_K);
    fxDraw(millis(), PET_GROUND);
    if (pet.eggRarity() >= R_RARO) {
      const char *rar = (pet.eggRarity() == R_LEGENDARIO) ? T(S_EGG_LEGEND) : T(S_EGG_RARE);
      gfx->setTextColor(pet.eggRarity() == R_LEGENDARIO ? UI_BAR_WARN : 0x4C98);
      setSize(2);
      setCur(centerX(rar, 2), 316);
      printT(rar);
    }
    char reg[24];
    snprintf(reg, sizeof(reg), T(S_POKEDEX_FMT), pet.registeredCount());
    gfx->fillRect(0, 312, LCD_WIDTH, LCD_HEIGHT - 312, gNight ? UI_BG_NIGHT : UI_BG_DAY);
    gfx->setTextColor(inkColor());
    setSize(2);
    setCur(centerX(reg, 2), 348);
    printT(reg);
  } else {
    const DexEntry &d = DEX_TBL[pet.speciesId];
    char name[28];
    const char *base = pet.nick[0] ? pet.nick : dexName(pet.speciesId);
    snprintf(name, sizeof(name), T(S_NAME_FMT), pet.shiny ? "*" : "", base, pet.level());
#if PANEL_ROUND
    drawHeader(name, gNight ? UI_INK_NIGHT : d.accent, statusMsg(), pet.streak);
#else
    drawHeader(name, gNight ? UI_INK_NIGHT : d.accent, statusMsg(), 0);
    drawStreakBadge();
#endif
#if HAS_GAME_MENU
    const bool away = pet.away();  // on an expedition: its place is empty, with a sign
#else
    const bool away = false;
#endif
    if (away) {
#if HAS_GAME_MENU
      drawAwaySign(millis());
#endif
    } else {
#if HAS_ENCOUNTERS
      drawWild(millis());
#endif
#if HAS_MIC
      drawMicBehind(millis());
#endif
      drawPet();
      drawBath();
      drawPoops();
#if HAS_MIC
      drawMicFront(millis());
#endif
      fxDraw(millis(), PET_GROUND);
    }
    // panel inferior: base limpia para barras y botones sobre el paisaje
    gfx->fillRect(0, 312, LCD_WIDTH, LCD_HEIGHT - 312, gNight ? UI_BG_NIGHT : UI_BG_DAY);
    drawBars();
    drawButtons();
    drawCelebration();
#if HAS_GAME_MENU
    if (away) drawTripArc();
    else if (pet.wantStoneButton()) drawStoneButton();     // CTA: evolve with a stone
    else
#endif
    if (pet.wantEvolveButton()) drawEvolveButton();        // CTA rojo: evolucionar
    else if (pet.canRunawayNow()) drawRunawayButton();     // CTA sombrio: escapada (abandono)
    else if (pet.wantFarewellButton()) drawFarewellButton();  // CTA dorado: despedida
#if HAS_GAME_MENU
    if (pet.tripReport && !away) drawTripReport();
    if (away && recallAskUntil && timeLeft(recallAskUntil)) drawRecallAsk();
#endif
  }

#if !HAS_PARTICLES  // with particles, fxEvents() floats Zs up from the pet instead
  if (pet.sleeping) {
    gfx->setTextColor(UI_INK_NIGHT);
    setSize(3);
    setCur(320 + UI_DX, 130);
    printT("Zz");
  }
#endif

#if HAS_GAME_MENU
  if (gameMenuUntil) drawGameMenu();
  if (stonePick) drawStonePicker();
#endif
  // selector de comida
  if (feedMenuUntil) {
    if (!timeLeft(feedMenuUntil)) {
      feedMenuUntil = 0;
    } else {
      gfx->fillRoundRect(101 + UI_DX, 288, 264, 64, 14, UI_WHITE);
      gfx->drawRoundRect(101 + UI_DX, 288, 264, 64, 14, inkColor());
      int fx = 104 + UI_DX + knobSel * 66;  // the knob's highlight, one 66 px cell per item
      if (knobSel >= 0) drawKnobFocus(fx, 291, 60, 58, 10, true);
      drawMap(SPR_ICON_FOOD, 16, 110 + UI_DX, 296, 3, false);
      drawMap(SPR_ICON_BANANA, 16, 176 + UI_DX, 296, 3, false);
      drawMap(SPR_ICON_MELON, 16, 242 + UI_DX, 296, 3, false);
      drawMap(SPR_ICON_CANDY, 16, 308 + UI_DX, 296, 3, false);
      if (knobSel >= 0) drawKnobFocus(fx, 291, 60, 58, 10, false);
    }
  }

  // dialogo "soltar?" (pulsacion larga sobre el bicho)
  if (confirmUntil) {
    if (!timeLeft(confirmUntil)) {
      confirmUntil = 0;
    } else {
      gfx->fillRoundRect(94 + UI_DX, 168, 278, 152, 16, UI_WHITE);
      gfx->drawRoundRect(94 + UI_DX, 168, 278, 152, 16, UI_INK);
      // 48 y no 28: el buffer se dimensiono cuando toda cadena era de un byte
      // por caracter. Con una fila UTF-8, "%s 놓아줄까요?" mas el nombre pasa
      // de 28 y snprintf corta a mitad de una secuencia de 3 bytes, que la
      // fuente ya no sabe dibujar.
      char q[48];
      snprintf(q, sizeof(q), T(S_RELEASE_FMT), dexName(pet.speciesId));
      gfx->setTextColor(UI_INK);
      setSize(2);
      setCur(centerX(q, 2), 196);
      printT(q);
      gfx->fillRoundRect(118 + UI_DX, 252, 100, 52, 12, UI_BTN_OK);
      gfx->setTextColor(UI_WHITE);
      setCur(118 + UI_DX + (100 - textW(T(S_YES), 2)) / 2, 270);
      printT(T(S_YES));
      gfx->fillRoundRect(248 + UI_DX, 252, 100, 52, 12, UI_BTN_BAD);
      setCur(248 + UI_DX + (100 - textW(T(S_NO), 2)) / 2, 270);
      printT(T(S_NO));
    }
  }

  // dialogo de decision (evolucionar/mantener, despedirse/quedaros)
  if (choiceKind) {
    if (!timeLeft(choiceUntil)) choiceKind = 0;
    else drawChoiceDialog();
  }

  flushUI();
  return true;
}

// ---------- minijuego: toques con la pokeball ----------

void gameHit(float dx);

void startGame() {
  if (pet.isEgg() || pet.sleeping || pet.ceremony) return;
  gameOpen = true;
  gameOverUntil = 0;
  gameScore = 0;
  gameMisses = 0;
  gameNewHi = false;
  hitTime = 0;
  gamePetX = CX;
  gameKnob = false;
  lastGameStep = millis();
  respawnBall();
}

void respawnBall() {
  ballX = 150 + UI_DX + random(166);
  ballY = 96;
  float sp = 1.6f + gameScore * 0.05f;  // mas viva segun avanzas
  if (sp > 4.0f) sp = 4.0f;
  ballVX = random(2) ? sp : -sp;
  ballVY = 0;
}

#define GAME_EXIT_Y 40  // franja de arriba que sale del minijuego (el marcador empieza en y = 30)

void gameTap(int16_t x, int16_t y) {
  if (gameOverUntil) return;
  float dx = ballX - x, dy = ballY - y;
  bool hitBall = dx * dx + dy * dy < 74 * 74;
  // tocar el borde de arriba = abandonar sin premio. Solo si el toque no va a la bola y por
  // encima del marcador: con y < 72 la franja llegaba al texto del record y a la bola, que
  // sale a y = 96, y al ir a darle arriba se salia del juego (#39)
  if (!hitBall && y < GAME_EXIT_Y) {
    gameOpen = false;
    return;
  }
  if (hitBall) gameHit(dx);  // toque a la bola!
}

// a hit from a tap or from the pet's head; dx is how far off-centre it struck
void gameHit(float dx) {
  gameScore++;
  sfxPlay(SFX_PLAY);
  hapticPlay(HFX_TAP);
  // golpe mas suave: impulso moderado que crece poco a poco con la puntuacion
  float lift = 6.6f + (gameScore > 16 ? 3.5f : gameScore * 0.22f);
  ballVY = -lift;
  ballVX += dx * 0.12f;
  if (ballVX > 6.5f) ballVX = 6.5f;
  if (ballVX < -6.5f) ballVX = -6.5f;
  hitX = ballX;
  hitY = ballY;
  hitTime = millis();
}

#define GAME_GROUND 394  // los pies del bicho en el minijuego
#define BALL_R 24        // la pokeball se dibuja de 48x48

// Top and half width of the pet's head in the minigame, from the idle frame and
// the same scale drawPmdActM() picks (at most 3 here).
static void gameHead(int &top, int &half) {
  top = GAME_GROUND - 100;
  half = 40;
  if (pmd.loaded) {
    const PmdAct &a = pmd.acts[PMD_IDLE];
    if (!a.frames || !a.h) return;
    int s = 170 / a.h;
    s = s < 2 ? 2 : (s > 3 ? 3 : s);
    top = GAME_GROUND - (a.base ? a.base : a.h) * s;
    half = a.w * s * 3 / 8;  // the sprite canvas has air on both sides
  } else if (mon.loaded) {
    int s = (mon.h * 2 > 130) ? 1 : 2;
    top = GAME_GROUND - mon.h * s;
    half = mon.w * s * 3 / 8;
  }
}

void stepGame() {
  uint32_t now = millis();
  // paso relativo a 85 ms, el periodo de frame con el que se afinaron estas
  // constantes (ver el planificador de render en loop()): sin esto la fisica
  // avanzaba "un paso por frame" y el juego iba mas rapido o mas lento segun
  // lo que tardara en dibujarse el frame anterior, que depende del tamano del
  // sprite cargado. Con un Charizard la bola caia mas despacio que con un
  // Diglett, asi que el record no era comparable entre especies.
  float k = lastGameStep ? (now - lastGameStep) / 85.0f : 1.0f;
  if (k > 3.0f) k = 3.0f;  // frame anormalmente tardio: no dar un salto enorme
  lastGameStep = now;

  float grav = 0.40f + gameScore * 0.013f;  // cae un poco mas rapido cada vez
  if (grav > 0.80f) grav = 0.80f;
  ballVY += grav * k;
  ballX += ballVX * k;
  ballY += ballVY * k;
  // rebote en la pared circular
  float dx = ballX - CX, dy = ballY - CY;
  float d = sqrtf(dx * dx + dy * dy);
  if (d > 205) {
    float nx = dx / d, ny = dy / d;
    float dot = ballVX * nx + ballVY * ny;
    if (dot > 0) {
      ballVX = (ballVX - 2 * dot * nx) * 0.85f;
      ballVY = (ballVY - 2 * dot * ny) * 0.85f;
    }
    ballX = CX + nx * 205;
    ballY = CY + ny * 205;
  }
  // knob mode: the ball bounces off the pet's head instead of needing a tap
  if (gameKnob && ballVY > 0) {
    int top, half;
    gameHead(top, half);
    float off = ballX - gamePetX;
    if (ballY + BALL_R >= top && ballY < top + 30 && fabsf(off) < half + BALL_R / 2) {
      ballY = top - BALL_R;
      gameHit(off);
    }
  }
  if (ballY > 384) {  // al suelo
    if (++gameMisses >= 3) {
      gameNewHi = (gameScore > pet.gameHi);
      pet.playResult(gameScore);  // actualiza el record y da felicidad
      sfxPlay(gameNewHi && gameScore > 0 ? SFX_MEDAL : SFX_LEVEL);
      gameOverUntil = millis() + 4000;
    } else {
      respawnBall();
    }
  }
  // el bicho la sigue por abajo, salvo que lo lleve la rueda
  if (!gameKnob) {
    float chase = (ballX - gamePetX) * 0.12f;
    if (chase > 7) chase = 7;
    if (chase < -7) chase = -7;
    gamePetX += chase * k;
  }
}

// ---------- saco de entrenamiento (entrena la fuerza) ----------

void startSack() {
  if (pet.isEgg() || pet.sleeping || pet.ceremony) return;
#if HAS_LOCK_CONTROLS
  if (!trainingCaptureReady) { showControlToast("Touch capture unavailable"); return; }
  trainingCapture.reset();
#endif
  sackOpen = true;
  sackUntil = millis() + 10000;
  sackOverUntil = 0;
  sackHits = 0;
  sackShake = 0;
  sackNewHi = false;
}

void sackTap() {
  if (!timeLeft(sackUntil)) return;  // ya termino el tiempo
  sackHits++;
  sackShake = 16;  // sacude el saco
}

void drawGameScene();  // prototipo (definida mas abajo)

void renderSack() {
  uint32_t now = millis();
  drawGameScene();  // fondo del habitat
  bool night = sceneHour() < 6 || sceneHour() >= 20;
  uint16_t ink = night ? UI_INK_NIGHT : UI_INK;

  // pantalla de resultado
  if (sackOverUntil) {
    if (!timeLeft(sackOverUntil)) {
#if HAS_LOCK_CONTROLS
      leaveSack();
#else
      sackOpen = false;
#endif
      return;
    }
    char b[20];
    snprintf(b, sizeof(b), T(S_HITS_FMT), sackHits);
    gfx->setTextColor(ink);
    setSize(4);
    setCur(centerX(b, 4), 150);
    printT(b);
    char g[18];
    snprintf(g, sizeof(g), T(S_STR_GAIN_FMT), sackGain);
    gfx->setTextColor(UI_TXT_BAD);
    setSize(3);
    setCur(centerX(g, 3), 210);
    printT(g);
    setSize(2);
    if (sackNewHi && sackHits > 0) {
      gfx->setTextColor(UI_TXT_WARN);
      setCur(centerX(T(S_NEW_RECORD), 2), 256);
      printT(T(S_NEW_RECORD));
    } else {
      char r[18];
      snprintf(r, sizeof(r), T(S_RECORD_FMT), pet.strHi);
      gfx->setTextColor(ink);
      setCur(centerX(r, 2), 256);
      printT(r);
    }
    flushUI();
    return;
  }

  // se acabaron los 10 s: aplicar entrenamiento
  if (!timeLeft(sackUntil)) {
    sackNewHi = (sackHits > pet.strHi);
    sackGain = pet.trainStrength(sackHits);
#if HAS_LOCK_CONTROLS
    Serial.printf("Strength training: hits=%u input_drops=%lu poll=20ms exit_hold=1000ms\n",
                  sackHits, (unsigned long)trainingCapture.dropped());
#endif
    sfxPlay(sackNewHi ? SFX_MEDAL : SFX_PLAY);
    sackOverUntil = now + 3500;
    flushUI();
    return;
  }

#if HAS_LOCK_CONTROLS
  // Everything below is I2C-free. Snapshot policy state before starting the
  // worker; RAII joins it on return, including the blocking QSPI flush.
  uint32_t exitHeld = trainingCapture.exitHeldMs(now);
  TrainingCapture::Frame captureFrame(trainingCapture, !screenIsLocked());
#endif
  // aporreo activo
  sackShake *= 0.84f;
  int off = (int)(sackShake * sinf(now * 0.05f));
  int sx = CX + off, top = 86, sy = 150;
  gfx->fillRect(CX - 3, 56, 6, top - 56, ink);          // gancho/cuerda
  gfx->fillRect(sx - 4, top - 30, 8, 34, ink);          // cadena
  gfx->fillRoundRect(sx - 42, top, 84, 150, 26, C565(0xb5, 0x3a, 0x3a));  // saco
  gfx->fillRoundRect(sx - 42, top, 84, 22, 18, C565(0x7e, 0x28, 0x28));   // tapa
  gfx->drawRoundRect(sx - 42, top, 84, 150, 26, ink);
  gfx->fillRect(sx - 42, top + 70, 84, 4, C565(0x7e, 0x28, 0x28));        // costura

  // contador de golpes
  char buf[8];
  snprintf(buf, sizeof(buf), "%u", sackHits);
  gfx->setTextColor(ink);
  setSize(6);
  setCur(centerX(buf, 6), 268);
  printT(buf);

  setSize(2);
  setCur(centerX(T(S_HIT_FAST), 2), 322);
  printT(T(S_HIT_FAST));

  // barra de tiempo
  uint32_t left = sackUntil - now;
  int bw = 280, fw = (int)((uint32_t)bw * left / 10000);
  gfx->fillRoundRect(CX - bw / 2, 350, bw, 16, 5, UI_TRACK);
  if (fw > 2) gfx->fillRoundRect(CX - bw / 2, 350, fw, 16, 5, UI_BAR_OK);
#if HAS_LOCK_CONTROLS
  // Visible, separated from the bag/count/time bar, fully inside the circle.
  const int ex = TrainingTouch::EXIT_X, ey = TrainingTouch::EXIT_Y;
  const int ew = TrainingTouch::EXIT_W, eh = TrainingTouch::EXIT_H;
  // White with dark ink by day and night, as the other secondary buttons: the
  // night ink on grey could hardly be read, and grey reads as a greyed-out button.
  gfx->fillRoundRect(ex, ey, ew, eh, 14, UI_WHITE);
  int progress = (int)(ew * (exitHeld > 1000 ? 1000 : exitHeld) / 1000);
  if (progress > 2) gfx->fillRoundRect(ex, ey, progress, eh, 14, UI_BAR_WARN);
  gfx->drawRoundRect(ex, ey, ew, eh, 14, UI_INK);
  gfx->drawRoundRect(ex + 1, ey + 1, ew - 2, eh - 2, 13, UI_INK);
  gfx->setTextColor(UI_INK);
  setSize(2);
  setCur(centerX(T(S_HOLD_EXIT), 2), ey + 16);
  printT(T(S_HOLD_EXIT));
#endif

  flushUI();
}

// fondo del minijuego: hatibat del bicho (cielo por hora + suelo del bioma)
void drawGameScene() {
  int hh = sceneHour();
  bool night = hh < 6 || hh >= 20;
  uint16_t top, bot;
  if (night)       { top = C565(0x0c, 0x12, 0x24); bot = C565(0x1e, 0x26, 0x46); }
  else if (hh < 8) { top = C565(0xd1, 0x6a, 0x86); bot = C565(0xf3, 0xb8, 0x7c); }
  else if (hh < 18){ top = C565(0x8f, 0xc8, 0xea); bot = C565(0xdc, 0xee, 0xe6); }
  else             { top = C565(0xc7, 0x5a, 0x4a); bot = C565(0xf0, 0xae, 0x64); }
  int hor = 376;
  for (int y = 0; y < hor; y += 8)
    gfx->fillRect(0, y, LCD_WIDTH, 8, lerp565(top, bot, y, hor));
  if (night)
    for (auto &st : STARS) gfx->fillRect(st[0], st[1], 4, 4, UI_WHITE);
  uint8_t bio = pet.isEgg() ? 0 : DEX_TBL[pet.speciesId].biome;
  uint16_t soil = BIOME_SOIL[bio < 6 ? bio : 0];
  if (night) soil = lerp565(soil, C565(0x16, 0x1c, 0x30), 9, 16);
  gfx->fillRect(0, hor, LCD_WIDTH, LCD_HEIGHT - hor, soil);
}

void renderGame() {
  // sin fillScreen(NEGRO): drawGameScene cubre la pantalla completa (LCD_WIDTH x LCD_HEIGHT). Si el
  // DMA del flush anterior aun lee el buffer, vera contenido valido (no negro
  // a medio pintar), que era el parpadeo a 25 fps.
  bool night = sceneHour() < 6 || sceneHour() >= 20;
  uint16_t ink = night ? UI_INK_NIGHT : UI_INK;

  if (gameOverUntil) {
    drawGameScene();
    if (!timeLeft(gameOverUntil)) {
      gameOpen = false;
      return;
    }
    char buf[22];
    snprintf(buf, sizeof(buf), T(S_SCORE_FMT), gameScore);
    gfx->setTextColor(ink);
    setSize(4);
    setCur(centerX(buf, 4), 160);
    printT(buf);
    setSize(2);
    if (gameNewHi && gameScore > 0) {
      gfx->setTextColor(UI_TXT_WARN);
      setCur(centerX(T(S_NEW_RECORD), 2), 214);
      printT(T(S_NEW_RECORD));
    } else {
      char rec[20];
      snprintf(rec, sizeof(rec), T(S_RECORD_FMT), pet.gameHi);
      gfx->setTextColor(ink);
      setCur(centerX(rec, 2), 214);
      printT(rec);
    }
    const char *msg = gameScore >= 10 ? T(S_GREAT_JOY) : T(S_PLUS_JOY);
    gfx->setTextColor(ink);
    setCur(centerX(msg, 2), 250);
    printT(msg);
    flushUI();
    return;
  }

  drawGameScene();
  stepGame();

  // marcador, record y vidas
  char buf[8];
  snprintf(buf, sizeof(buf), "%u", gameScore);
  gfx->setTextColor(ink);
  setSize(4);
  setCur(centerX(buf, 4), 30);
  printT(buf);
  // 24 y no 12: en japones "きろく %u" son 10 bytes antes de la cifra y el
  // record se quedaba en su primer digito ("きろく 2" con 219). Las tallas de
  // los buffers de texto las vigila TestBuffersDeTexto en test/test_tools.py.
  char rec[24];
  snprintf(rec, sizeof(rec), T(S_REC_FMT), pet.gameHi);
  setSize(2);
  setCur(centerX(rec, 2), 76);
  printT(rec);
  for (int i = 0; i < 3; i++) {
    if (i < 3 - gameMisses) gfx->fillCircle(180 + UI_DX + i * 28, 104, 6, UI_BAR_BAD);
    else gfx->drawCircle(180 + UI_DX + i * 28, 104, 6, UI_TRACK);
  }

  if (pmd.loaded) {
    uint8_t act = (ballX > gamePetX + 4) ? PMD_WALKR : (ballX < gamePetX - 4) ? PMD_WALKL : PMD_IDLE;
    if (!pmd.has(act)) act = PMD_IDLE;
    drawPmdAct(act, (int)gamePetX, 394, millis(), true, false, 3);
  } else if (mon.loaded) {
    int s = (mon.h * 2 > 130) ? 1 : 2;
    int w = mon.w * s, h = mon.h * s;
    uint16_t fm = mon.frameMs ? mon.frameMs : 100;
    uint16_t fi = (millis() / fm) % mon.frames;
    const uint8_t *fr = mon.data + (uint32_t)fi * mon.w * mon.h;
    int px = (int)gamePetX - w / 2, py = 394 - h;
    for (int r = 0; r < mon.h; r++) {
      const uint8_t *row = fr + r * mon.w;
      forRuns(mon.w, [&](int c) { return indexedKey(row[c], false); },
              [&](int c0, int len, int k) { gfx->fillRect(px + c0 * s, py + r * s, len * s, s, mon.pal[k]); });
    }
  }

  // anillo de impacto que se expande y desvanece (feedback suave del golpe)
  uint32_t ht = millis() - hitTime;
  if (hitTime && ht < 260) {
    int rad = 22 + (int)(ht / 6);
    gfx->drawCircle((int)hitX, (int)hitY, rad, C565(0xff, 0xe7, 0x9f));
    gfx->drawCircle((int)hitX, (int)hitY, rad - 2, C565(0xff, 0xd9, 0x8a));
  }

  // la pokeball
  drawMap(SPR_ICON_PLAY, 16, (int)ballX - 24, (int)ballY - 24, 3, false);

  flushUI();
}

#if HAS_SHIELD_GAME
// ---------- the shield game (trains the defence) ----------
// The pet stands in the middle and rocks fly at it from the rim; the knob (or a
// finger) turns a shield round it. A mark on the rim shows where the next rock
// comes from. Three rocks through and the round is over.

#define SH_CY 262       // the pet's middle, the centre of the shield's circle
#define SH_GROUND 330
#define SH_R 92         // the shield's radius
#define SH_START 196    // where the rocks set off from
#define SH_ROCK_R 11

void startShield() {
  if (pet.isEgg() || pet.sleeping || pet.ceremony) return;
  shieldOpen = true;
  shDeg = 0;
  shRockN = shBlocks = 0;
  shMisses = 0;
  shOverUntil = shHurtUntil = 0;
  shNewHi = false;
  shRock = shield::next(0, (uint32_t)random(0x7FFFFFFF), 999);
  shRockT0 = millis();
  shRockState = 0;
}

// a finger on the screen turns the shield towards it
void shieldTouch(int16_t x, int16_t y) {
  if (!shOverUntil) shDeg = shield::shieldFromTouch(x - CX, y - SH_CY);
}

// how far the rock is from the centre now
static float shRockDist(uint32_t now) {
  const int32_t fly = (int32_t)(now - shRockT0) - shRock.warnMs;
  return fly <= 0 ? SH_START : SH_START - shRock.speed * fly / 1000.0f;
}

static void stepShield(uint32_t now) {
  if (shRockState == 0 && (int32_t)(now - shRockT0) >= (int32_t)shRock.warnMs) shRockState = 1;
  if (shRockState == 1) {
    const float d = shRockDist(now);
    if (d <= SH_R + SH_ROCK_R && d > SH_R - 18 && shield::blocks(shDeg, shRock.deg, shield::halfArc(shRockN))) {
      shRockState = 2;
      shResolvedAt = now;
      shBlocks++;
      sfxPlay(SFX_PLAY);
      hapticPlay(HFX_TAP);
    } else if (d <= 34) {  // it got through to the pet
      shRockState = 3;
      shResolvedAt = now;
      shMisses++;
      shHurtUntil = now + 700;
      sfxPlay(SFX_DENY);
      hapticPlay(HFX_HATCH);
    }
  }
  if (shRockState >= 2 && now - shResolvedAt > 380) {
    if (shMisses >= shield::kLives) {
      shNewHi = shBlocks > pet.shieldHi;
      shGain = pet.trainDefense(shBlocks);
      sfxPlay(shNewHi && shBlocks ? SFX_MEDAL : SFX_LEVEL);
      shOverUntil = now + 4000;
    } else {
      shRockN++;
      shRock = shield::next(shRockN, (uint32_t)random(0x7FFFFFFF), shRock.deg);
      shRockT0 = now;
      shRockState = 0;
    }
  }
}

// a point at `deg` (0 up, clockwise) and distance `r` from the shield's centre
static void shPoint(int deg, float r, int &x, int &y) {
  const float a = deg * 0.0174533f;
  x = CX + (int)(sinf(a) * r);
  y = SH_CY - (int)(cosf(a) * r);
}

void renderShield() {
  const uint32_t now = millis();
  drawGameScene();
  const bool night = sceneHour() < 6 || sceneHour() >= 20;
  const uint16_t ink = night ? UI_INK_NIGHT : UI_INK;

  if (shOverUntil) {  // the result, as the bag shows it
    if (!timeLeft(shOverUntil)) {
      shieldOpen = false;
      return;
    }
    char b[24];
    snprintf(b, sizeof(b), T(S_BLOCKS_FMT), shBlocks);
    gfx->setTextColor(ink);
    setSize(4);
    setCur(centerX(b, 4), 150);
    printT(b);
    char g[24];
    snprintf(g, sizeof(g), T(S_DEF_GAIN_FMT), shGain);
    gfx->setTextColor(UI_TXT_BLUE);
    setSize(3);
    setCur(centerX(g, 3), 210);
    printT(g);
    setSize(2);
    if (shNewHi && shBlocks > 0) {
      gfx->setTextColor(UI_TXT_WARN);
      setCur(centerX(T(S_NEW_RECORD), 2), 256);
      printT(T(S_NEW_RECORD));
    } else {
      char r[24];
      snprintf(r, sizeof(r), T(S_RECORD_FMT), pet.shieldHi);
      gfx->setTextColor(ink);
      setCur(centerX(r, 2), 256);
      printT(r);
    }
    flushUI();
    return;
  }

  stepShield(now);

  // the score at the top, the lives at the bottom
  char s[8];
  snprintf(s, sizeof(s), "%u", shBlocks);
  gfx->setTextColor(ink);
  setSize(3);
  setCur(centerX(s, 3), 22);
  printT(s);
  for (int i = 0; i < shield::kLives; i++) {
    drawLife(CX - 30 + i * 30, 402, i < shield::kLives - shMisses);
  }
  if (shRockN < 3) {  // the first rocks: how to play
    gfx->setTextColor(ink);
    setSize(2);
    setCur(centerX(T(S_TURN_SHIELD), 2), 372);
    printT(T(S_TURN_SHIELD));
  }

  // the pet: a start when a rock gets through
  gfx->fillEllipse(CX, SH_GROUND, 62, 12, lerp565(BIOME_SOIL[0], UI_INK, 4, 16));  // the ground it stands on
  if (pmd.loaded) {
    uint8_t act = timeLeft(shHurtUntil) && pmd.has(PMD_HURT) ? PMD_HURT : PMD_IDLE;
    drawPmdAct(act, CX, SH_GROUND, now, true, false, 3);
  }

  int x, y;
  if (shRockState == 0) {  // the mark where the next one comes from, pulsing
    const int k = 6 + (int)(3 * sinf(now * 0.02f));
    shPoint(shRock.deg, SH_START + 10, x, y);
    gfx->fillCircle(x, y, k, UI_BAR_WARN);
    gfx->drawCircle(x, y, k + 3, UI_BAR_BAD);
  } else if (shRockState == 1 || now - shResolvedAt < 160) {  // the rock
    shPoint(shRock.deg, shRockState == 2 ? SH_R + SH_ROCK_R : shRockDist(now), x, y);
    gfx->fillCircle(x, y, SH_ROCK_R, C565(0x8a, 0x6a, 0x4a));
    gfx->fillCircle(x - 3, y - 3, 4, C565(0xb0, 0x92, 0x70));
    gfx->drawCircle(x, y, SH_ROCK_R, C565(0x3a, 0x2a, 0x1c));
  }
  if (shRockState == 2 && now - shResolvedAt < 320) {  // sparks off the shield
    shPoint(shRock.deg, SH_R + 4, x, y);
    const int r = 8 + (int)((now - shResolvedAt) / 20);
    for (int a = 0; a < 360; a += 60) {
      const float ra = (shRock.deg + a) * 0.0174533f;
      gfx->drawLine(x + (int)(sinf(ra) * (r - 6)), y - (int)(cosf(ra) * (r - 6)), x + (int)(sinf(ra) * r),
                    y - (int)(cosf(ra) * r), C565(0xff, 0xe7, 0x9f));
    }
  }

  // the shield: an arc that narrows as the round goes on
  const int half = shield::halfArc(shRockN);
  for (int a = -half; a <= half; a += 2) {
    shPoint(shDeg + a, SH_R, x, y);
    gfx->fillCircle(x, y, 6, 0x4C98);
  }
  for (int a = -half + 3; a <= half - 3; a += 2) {
    shPoint(shDeg + a, SH_R - 2, x, y);
    gfx->fillCircle(x, y, 2, C565(0xbf, 0xe6, 0xf5));
  }
  flushUI();
}
#endif

#if HAS_ENCOUNTERS
// ---------- wild encounters and their battles ----------
// Now and then, while someone is looking at a happy pet, a Pokemon of the biome
// walks in on the right and stays about 45 s. A tap on it starts a battle:
// each turn the player picks attack, guard or run; battle.h has the numbers.

#define WILD_X (CX + 128)     // where it stands in the scene
#define BT_FOE_X (CX + 86)    // the battle: the wild one at the back on the right
#define BT_FOE_GROUND 240
#define BT_PET_X (CX - 84)    // and the pet in front on the left
#define BT_PET_GROUND 318
#define BT_BTN_Y 352
#define BT_BTN_H 44
#define BT_ACT_MS 1300    // an act: the lunge, the blow halfway (450 ms), the bar sliding, a pause
#define BT_SLIDE_MS 500   // a health bar sliding down after a blow

static bool sceneLooked() {
  return !screenOff && dimStage == DIM_AWAKE && !pet.awaitingStarter() && !galleryOpen && !gameOpen && !sackOpen &&
         !kbOpen && !clockOpen && !cardOpen && !battleOpen && !feedMenuUntil && !confirmUntil && !choiceKind &&
         !pet.ceremony && !pet.evolving() && !bathUntil
#if HAS_SHIELD_GAME
         && !shieldOpen
#endif
#if HAS_GAME_MENU
         && miniGame < 0 && !gameMenuUntil
#endif
      ;
}

void wildLeave(uint32_t now) {
  wildDex = 0;
  wildPmd.unload();
  wildNext = now + 8UL * 60000;  // a while before the next one
}

// A wild one comes by: `dex` 0 picks one of the biome's.
void wildArrive(int16_t dex, uint32_t now) {
  if (pet.isEgg() || !pmd.loaded) return;
  uint8_t biome = DEX_TBL[pet.speciesId].biome;
#if HAS_SKY_DETAIL
  if (skyForcedBiome() >= 0) biome = (uint8_t)skyForcedBiome();
#endif
  if (!dex) dex = battle::wildPick(biome, pet.level(), (uint32_t)random(0x7FFFFFFF));
  if (dex < 1 || dex > DEX_COUNT) return;
  wildPmd.load((uint8_t)dex, false);
  if (!wildPmd.loaded) return;  // no sprite on the card: nobody comes
  wildDex = dex;
  wildLv = battle::wildLevel(pet.level(), (uint32_t)random(0x7FFFFFFF));
  wildSince = now;
  wildUntil = now + 45000;
  snprintf(wildMsg, sizeof(wildMsg), T(S_WILD_FMT), dexName(dex));
  sfxPlay(SFX_TAP);
  hapticPlay(HFX_TAP);
}

// A chance a minute, while someone looks at a happy pet with energy to spare.
void encounterTick(uint32_t now) {
  if (battleOpen) return;
  if (wildDex) {
    if ((int32_t)(now - wildUntil) >= 0 || pet.sleeping || pet.isEgg() || pet.ceremony || pet.away() ||
        dimStage != DIM_AWAKE)
      wildLeave(now);
    return;
  }
  if ((int32_t)(now - wildNext) < 0) return;
  wildNext = now + 60000;
  if (!sceneLooked() || pet.isEgg() || pet.sleeping || pet.away() || pet.mood() != MOOD_HAPPY || pet.energy < 20) return;
  if (random(8)) return;
  wildArrive(0, now);
}

// Where the wild one is in the scene: it walks in, stands, and walks off.
static int wildSceneX(uint32_t now, uint8_t &act) {
  const uint32_t in = now - wildSince;
  int32_t left = (int32_t)(wildUntil - now);
  if (left < 0) left = 0;
  act = PMD_IDLE;
  if (in < 2500) {
    act = PMD_WALKL;
    return WILD_X + (int)(150 * (2500 - in) / 2500);
  }
  if (left < 2500) {
    act = PMD_WALKR;
    return WILD_X + (int)(150 * (2500 - left) / 2500);
  }
  return WILD_X;
}

void drawWild(uint32_t now) {
  if (!wildDex || !wildPmd.loaded) return;
  uint8_t act;
  const int x = wildSceneX(now, act);
  if (!wildPmd.has(act)) act = PMD_IDLE;
  drawPmdActM(wildPmd, act, x, PET_GROUND - 4, now - wildSince, true, false, 3);
}

bool wildHit(int16_t x, int16_t y) {
  if (!wildDex) return false;
  uint8_t act;
  const int wx = wildSceneX(millis(), act);
  return abs(x - wx) < 76 && y > PET_GROUND - 170 && y < PET_GROUND + 12;
}

static char btLine[80];  // the line under the fighters

static const char *fighterName(bool isPet) {
  if (isPet) return pet.nick[0] ? pet.nick : dexName(pet.speciesId);
  return dexName(bt.foe.dex);
}

void battleStart(uint32_t now) {
  if (pet.energy < 20) {  // too tired to fight: it says so, and the visitor leaves
    snprintf(wildMsg, sizeof(wildMsg), "%s", T(S_BT_TIRED));
    wildUntil = now + 3000;
    sfxPlay(SFX_DENY);
    return;
  }
  const DexEntry &e = DEX_TBL[pet.speciesId];
  battle::Fighter me;
  me.dex = pet.speciesId;
  me.lv = pet.level();
  me.atk = pet.atkStat();
  me.def = pet.defStat();
  me.spe = pet.speStat();
  me.hp = me.maxHp = battle::maxHpOf(e.bHp, me.lv);
  me.type = e.type;
  bt.me = me;
  bt.foe = battle::make(wildDex, wildLv, 100, battle::wildTraining(wildLv, (uint32_t)random(0x7FFFFFFF)),
                        battle::wildTraining(wildLv, (uint32_t)random(0x7FFFFFFF)),
                        battle::wildTraining(wildLv, (uint32_t)random(0x7FFFFFFF)));
  bt.phase = BP_INTRO;
  bt.t0 = now;
  bt.nActs = bt.cur = 0;
  bt.meGuard = bt.foeGuard = bt.meCharged = bt.foeCharged = false;
  bt.meFrom = bt.me.hp;
  bt.foeFrom = bt.foe.hp;
  bt.meHitAt = bt.foeHitAt = 0;
  bt.result = 0;
  bt.spar = bt.lastCrit = false;
  bt.leader = -1;
  bt.hits = bt.guards = bt.firsts = bt.gain = 0;
  bt.focus = battle::STYLE_NONE;
  snprintf(btLine, sizeof(btLine), "%s", wildMsg);
  battleOpen = true;
  knobSel = -1;
  feedMenuUntil = 0;
  sfxPlay(SFX_PLAY);
}

static void battleFinish(int8_t result, uint32_t now) {
  bt.result = result;
  bt.phase = BP_END;
  bt.t0 = now;
  if (bt.spar && bt.leader < 0) sparStreak = result == 1 ? sparStreak + (sparStreak < 255) : 0;
  if (result == 2) {
    snprintf(btLine, sizeof(btLine), "%s", T(S_BT_FLED));
    pet.markSeen(wildDex);
    sfxPlay(SFX_TAP);
    return;
  }
  if (result > 0)
    bt.focus = battle::styleOf(bt.hits, bt.guards, bt.firsts, pet.trAtk, pet.trDef, pet.trSpe);
  uint8_t *tr = bt.focus == battle::STYLE_ATK ? &pet.trAtk
              : bt.focus == battle::STYLE_DEF ? &pet.trDef
              : bt.focus == battle::STYLE_SPE ? &pet.trSpe : nullptr;
  const uint8_t before = tr ? *tr : 0;
  pet.battleEnd(result > 0, wildDex, bt.focus);  // battle::Style and TrainFocus share their order
  bt.gain = tr ? (uint8_t)(*tr - before) : 0;
  snprintf(btLine, sizeof(btLine), "%s", T(result > 0 ? S_BT_WON : S_BT_LOST));
  if (result > 0 && bt.leader >= 0 && pet.leagueWin((uint8_t)bt.leader))
    snprintf(btLine, sizeof(btLine), T(S_BADGE_WON_FMT), T((StrId)(S_LG_TYPE_0 + bt.leader)));
  sfxPlay(result > 0 ? SFX_MEDAL : SFX_BYE);
  hapticPlay(result > 0 ? HFX_HEART : HFX_TAP);
}

// The line under the fighters as an act starts: who strikes, or who guards.
static void btActLine() {
  const BattleAct &a = bt.acts[bt.cur];
  snprintf(btLine, sizeof(btLine), T(a.guard ? S_BT_GUARDS_FMT : S_BT_ATTACKS_FMT), fighterName(a.byPet));
}

// The player picks a move: the guards go first, then the blows, the quicker
// fighter before the other.
static void battleChoose(uint8_t move, uint32_t now) {
  if (bt.phase != BP_CHOOSE) return;
  hapticPlay(HFX_TICK);
  if (move == BM_RUN) {
    battleFinish(2, now);
    return;
  }
  bt.meGuard = move == BM_GUARD;
  bt.foeGuard = battle::wildGuards(bt.foeCharged, (uint32_t)random(0x7FFFFFFF));
  bt.nActs = 0;
  const bool petFirst = battle::petFirst(bt.me, bt.foe, (uint32_t)random(2));
  const BattleAct mine = { true, bt.meGuard }, theirs = { false, bt.foeGuard };
  const bool mineFirst = mine.guard != theirs.guard ? mine.guard : petFirst;
  bt.acts[bt.nActs++] = mineFirst ? mine : theirs;
  bt.acts[bt.nActs++] = mineFirst ? theirs : mine;
  bt.cur = 0;
  bt.phase = BP_ACT;
  bt.t0 = now;
  bt.hitDone = false;
  bt.lastDmg = 0;
  btActLine();
}

// Runs the act on show: a guard is a shimmer; a blow lands halfway, and a
// critical or type-effective one says so.
static void stepBattle(uint32_t now) {
  if (bt.phase == BP_INTRO && now - bt.t0 > 1400) {
    bt.phase = BP_CHOOSE;
    btLine[0] = 0;
  }
  if (bt.phase == BP_END && now - bt.t0 > (bt.spar ? 3800u : 3000u)) {
    battleOpen = false;
    wildLeave(now);
    if (bt.spar) {  // back to the card: the battle page, to see the stats it trained, or the league's
      cardOpen = true;
      cardPage = bt.leader >= 0 ? CARD_LEAGUE : 1;
    }
    return;
  }
  if (bt.phase != BP_ACT) return;
  const BattleAct &a = bt.acts[bt.cur];
  const uint32_t t = now - bt.t0;
  if (t >= 450 && !bt.hitDone) {
    bt.hitDone = true;
    if (!a.guard) {
      battle::Fighter &att = a.byPet ? bt.me : bt.foe, &def = a.byPet ? bt.foe : bt.me;
      const bool guarded = a.byPet ? bt.foeGuard : bt.meGuard, charged = a.byPet ? bt.meCharged : bt.foeCharged;
      bt.lastCrit = battle::critical((uint32_t)random(0x7FFFFFFF));
      const uint16_t dmg = battle::damage(att, def, guarded, charged, (uint8_t)random(16), bt.lastCrit);
      (a.byPet ? bt.foeFrom : bt.meFrom) = def.hp;
      (a.byPet ? bt.foeHitAt : bt.meHitAt) = now;
      def.hp = dmg >= def.hp ? 0 : def.hp - dmg;
      bt.lastDmg = dmg;
      bt.lastQuarters = battle::typeQuarters(att.type, def.type);
      if (a.byPet && !guarded && bt.hits < 255) bt.hits++;
      if (a.byPet && bt.cur == 0 && !bt.acts[1].guard && bt.firsts < 255) bt.firsts++;  // struck first
      if (!a.byPet && guarded && bt.guards < 255) bt.guards++;
      if (bt.lastCrit) snprintf(btLine, sizeof(btLine), "%s", T(S_BT_CRIT));
      else if (bt.lastQuarters > 4) snprintf(btLine, sizeof(btLine), "%s", T(S_BT_SUPER));
      else if (bt.lastQuarters < 4) snprintf(btLine, sizeof(btLine), "%s", T(S_BT_WEAK));
      sfxPlay(SFX_PLAY);
      hapticPlay(guarded ? HFX_TICK : bt.lastCrit ? HFX_HATCH : HFX_TAP);
    }
  }
  if (t < BT_ACT_MS) return;
  if (bt.foe.hp == 0 || bt.me.hp == 0) {
    battleFinish(bt.foe.hp == 0 ? 1 : -1, now);
    return;
  }
  if (++bt.cur < bt.nActs) {
    bt.t0 = now;
    bt.hitDone = false;
    bt.lastDmg = 0;
    btActLine();
    return;
  }
  bt.meCharged = bt.meGuard;  // a guard makes the next blow stronger
  bt.foeCharged = bt.foeGuard;
  bt.meGuard = bt.foeGuard = false;
  bt.phase = BP_CHOOSE;
  btLine[0] = 0;
}

// a fighter's name, level and health, sliding down after a blow to it (timed
// from that blow, so the other fighter's act never moves it)
static void drawFighterBox(int x, int y, bool isPet, uint32_t now) {
  const battle::Fighter &f = isPet ? bt.me : bt.foe;
  gfx->fillRoundRect(x, y, 172, 48, 10, UI_WHITE);
  gfx->drawRoundRect(x, y, 172, 48, 10, UI_INK);
  char n[40];
  snprintf(n, sizeof(n), T(S_NAME_FMT), "", fighterName(isPet), f.lv);
  setSize(textW(n, 2) <= 156 ? 2 : 1);
  gfx->setTextColor(UI_INK);
  setCur(x + 8, y + 7);
  printT(n);
  uint32_t hp = f.hp;
  const uint16_t from = isPet ? bt.meFrom : bt.foeFrom;
  const uint32_t since = now - (isPet ? bt.meHitAt : bt.foeHitAt);
  if (from > f.hp && since < BT_SLIDE_MS) hp = from - (from - f.hp) * since / BT_SLIDE_MS;
  const int bw = 156, fw = (int)(bw * hp / (f.maxHp ? f.maxHp : 1));
  const uint16_t col = hp * 2 > f.maxHp ? UI_BAR_OK : hp * 5 > f.maxHp ? UI_BAR_WARN : UI_BAR_BAD;
  gfx->fillRoundRect(x + 8, y + 30, bw, 10, 4, UI_TRACK);
  if (fw > 2) gfx->fillRoundRect(x + 8, y + 30, fw, 10, 4, col);
}

// one fighter: lunging at its turn to strike, blinking when struck, a shimmer
// round it while it guards, falling back when it is beaten
static void drawFighter(bool isPet, uint32_t now) {
  PmdMon &m = isPet ? pmd : wildPmd;
  if (!m.loaded) return;
  int x = isPet ? BT_PET_X : BT_FOE_X, g = isPet ? BT_PET_GROUND : BT_FOE_GROUND;
  const uint8_t maxS = isPet ? 3 : 2;
  uint8_t act = PMD_IDLE;
  uint32_t t = now;
  if (bt.phase == BP_INTRO && !isPet) x += (int)(200 * (1400 - (now - bt.t0 > 1400 ? 1400 : now - bt.t0)) / 1400);
  if (bt.phase == BP_ACT) {
    const BattleAct &a = bt.acts[bt.cur];
    const uint32_t at = now - bt.t0;
    if (a.byPet == isPet && !a.guard && at < 700) {  // strikes: towards the other one and back
      const int k = (int)(34 * sinf(3.14159f * (at > 450 ? 450 : at) / 450.0f));
      x += isPet ? k : -k;
      g += isPet ? -k / 2 : k / 2;
      if (m.has(PMD_ATTACK)) { act = PMD_ATTACK; t = at; }
    } else if (a.byPet != isPet && !a.guard && at >= 450 && at < 900) {  // struck
      if (m.has(PMD_HURT)) { act = PMD_HURT; t = at - 450; }
      if ((at / 80) % 2) return;
    }
  }
  if (bt.phase == BP_END && bt.result != 2) {
    const bool won = (bt.result > 0) == isPet;
    const uint32_t at = now - bt.t0;
    if (won && m.has(PMD_POSE)) { act = PMD_POSE; t = at; }
    if (!won) {
      if (m.has(PMD_HURT)) act = PMD_HURT;
      g += (int)(at / 12 > 60 ? 60 : at / 12);  // sinks out of sight
      if (at > 900) return;
    }
  }
  if (!m.has(act)) act = PMD_IDLE;
  // the ground it stands on
  gfx->fillEllipse(x, g, isPet ? 70 : 52, isPet ? 14 : 10, lerp565(BIOME_SOIL[0], UI_INK, 4, 16));
  drawPmdActM(m, act, x, g, t, act == PMD_IDLE, false, maxS);
  const bool guarding = (bt.phase == BP_ACT || bt.phase == BP_CHOOSE) && (isPet ? bt.meGuard : bt.foeGuard);
  if (guarding && bt.phase == BP_ACT) {
    const int cy = g - (isPet ? 60 : 40), r = isPet ? 74 : 54;
    for (int k = 0; k < 3; k++) gfx->drawCircle(x, cy, r - k, C565(0x9f, 0xd4, 0xf5));
  }
}

void renderBattle() {
  const uint32_t now = millis();
  stepBattle(now);
  if (!battleOpen) return;
  uint8_t biome = DEX_TBL[bt.spar ? bt.foe.dex : pet.speciesId].biome;
#if HAS_SKY_DETAIL
  if (skyForcedBiome() >= 0) biome = (uint8_t)skyForcedBiome();
#endif
  drawScene(biome, now, gNight);
  drawFighter(false, now);
  drawFighter(true, now);
  drawFighterBox(CX - 172, 84, false, now);
  drawFighterBox(CX + 4, 252, true, now);
  if (bt.phase == BP_ACT && bt.lastDmg && !bt.acts[bt.cur].guard && now - bt.t0 >= 450 && now - bt.t0 < 950) {
    char d[8];  // the blow's damage floating up from the one struck
    snprintf(d, sizeof(d), "-%u", bt.lastDmg);
    const bool onFoe = bt.acts[bt.cur].byPet;
    const int rise = (int)((now - bt.t0 - 450) / 20);
    gfx->setTextColor(UI_TXT_BAD);
    setSize(3);
    setCur((onFoe ? BT_FOE_X : BT_PET_X) - textW(d, 3) / 2, (onFoe ? BT_FOE_GROUND - 110 : BT_PET_GROUND - 160) - rise);
    printT(d);
  }
  if (btLine[0]) {
    gfx->setTextColor(gNight ? UI_INK_NIGHT : UI_INK);
    setSize(2);
    setCur(centerX(btLine, 2), 326);
    printT(btLine);
  }
  if (bt.phase == BP_END) {
    const uint16_t ink = gNight ? UI_INK_NIGHT : UI_INK;
    if (bt.result > 0 && bt.focus < battle::STYLE_NONE && bt.gain) {
      static const StrId STAT[3] = { S_STAT_ATK, S_STAT_DEF, S_STAT_SPE };
      static const uint16_t COL[3] = { UI_TXT_BAD, UI_TXT_BLUE, UI_TXT_WARN };
      char g[32];
      snprintf(g, sizeof(g), "%s +%u", T(STAT[bt.focus]), bt.gain);
      gfx->setTextColor(COL[bt.focus]);
      setSize(3);
      setCur(centerX(g, 3), 356);
      printT(g);
    }
    if (bt.spar && bt.leader < 0 && sparStreak >= 2) {
      char s[32];
      snprintf(s, sizeof(s), T(S_BT_STREAK_FMT), sparStreak);
      gfx->setTextColor(ink);
      setSize(2);
      setCur(centerX(s, 2), 396);
      printT(s);
    }
    flushUI();
    return;
  }
  // the three moves; greyed while the turn plays out
  static const StrId MOVE[3] = { S_ATTACK, S_GUARD, S_RUN };
  static const uint16_t FILL[3] = { UI_BTN_BAD, UI_BTN_BLUE, UI_MUTED };
  const bool choosing = bt.phase == BP_CHOOSE;
  for (int i = 0; i < 3; i++) {
    const int bx = CX - 158 + i * 108;
    if (choosing && knobSel == i) drawKnobFocus(bx - 4, BT_BTN_Y - 4, 108, BT_BTN_H + 8, 14, true);
    gfx->fillRoundRect(bx, BT_BTN_Y, 100, BT_BTN_H, 12, choosing ? FILL[i] : UI_TRACK);
    gfx->setTextColor(choosing ? UI_WHITE : UI_MUTED);
    setSize(textW(T(MOVE[i]), 2) <= 96 ? 2 : 1);
    setCur(bx + 50 - textW(T(MOVE[i]), textW(T(MOVE[i]), 2) <= 96 ? 2 : 1) / 2, BT_BTN_Y + 15);
    printT(T(MOVE[i]));
    if (choosing && knobSel == i) drawKnobFocus(bx - 4, BT_BTN_Y - 4, 108, BT_BTN_H + 8, 14, false);
  }
  flushUI();
}

// A sparring match from the card: a rival of any biome, a little stronger for
// each win in a row. Too tired (energy under 20) and it only says no.
void sparStart() {
  if (pet.isEgg() || pet.sleeping || pet.ceremony || battleOpen || !pmd.loaded) return;
  if (pet.energy < 20) {
    sfxPlay(SFX_DENY);
    hapticPlay(HFX_TICK);
    return;
  }
  const int16_t dex = battle::sparPick(pet.level(), (uint32_t)random(0x7FFFFFFF));
  if (!dex) return;
  wildPmd.load((uint8_t)dex, false);
  if (!wildPmd.loaded) {  // no sprite on the card for it
    wildDex = 0;
    sfxPlay(SFX_DENY);
    return;
  }
  const uint32_t now = millis();
  wildDex = dex;
  wildLv = battle::sparLevel(pet.level(), sparStreak, (uint32_t)random(0x7FFFFFFF));
  wildSince = now;
  wildUntil = now + 45000;
  snprintf(wildMsg, sizeof(wildMsg), T(S_SPAR_FMT), dexName(dex));
  cardOpen = false;
  battleStart(now);
  bt.spar = true;
}

// The next league leader, from its page on the card: its Pokemon, at the level
// it asks of the pet and trained more for each leader. Not before that level, nor
// asleep or too tired (energy under 20).
void leagueStart() {
  if (pet.isEgg() || pet.sleeping || pet.ceremony || pet.away() || battleOpen || !pmd.loaded) return;
  const uint8_t i = league::next(pet.badges);
  if (!league::canChallenge(pet.badges, i, pet.level()) || pet.energy < 20) {
    sfxPlay(SFX_DENY);
    hapticPlay(HFX_TICK);
    return;
  }
  const league::Leader &l = league::leader(i);
  wildPmd.load((uint8_t)l.ace, false);
  if (!wildPmd.loaded) {  // no sprite on the card for it
    wildDex = 0;
    sfxPlay(SFX_DENY);
    return;
  }
  const uint32_t now = millis();
  wildDex = l.ace;
  wildLv = league::foeLevel(i);
  wildSince = now;
  wildUntil = now + 45000;
  char who[40];
  snprintf(who, sizeof(who), T(S_LEADER_FMT), T((StrId)(S_LG_TYPE_0 + i)));
  snprintf(wildMsg, sizeof(wildMsg), T(S_LEADER_SENDS_FMT), who, dexName(l.ace));
  cardOpen = false;
  battleStart(now);
  const uint8_t tr = league::training(i);
  bt.foe = battle::make(l.ace, wildLv, 100, tr, tr, tr);
  bt.foeFrom = bt.foe.hp;
  bt.spar = true;
  bt.leader = (int8_t)i;
}

void battleTap(int16_t x, int16_t y) {
  if (bt.phase != BP_CHOOSE) return;
  int move = -1;
  if (y >= BT_BTN_Y - 10 && y <= BT_BTN_Y + BT_BTN_H + 14 && abs(x - CX) <= 166) move = (x - (CX - 162)) / 108;
  if (move < 0 || move > 2) move = knobSel;  // a tap off the moves confirms the knob's highlight
  if (move >= 0 && move <= 2) battleChoose((uint8_t)move, millis());
}
#endif

#if HAS_GAME_MENU
// ---------- the game menu and its three minigames ----------

// The menu over the scene, where the food one opens: three buttons, the knob's
// highlight on one of them.
void drawGameMenu() {
  if (!timeLeft(gameMenuUntil)) {
    gameMenuUntil = 0;
    return;
  }
  const char *label[GM_ITEMS] = { T(S_GM_RACE),    dexName(50),      T(S_GM_BERRY),
                                  T(S_GM_BALLOON), T(S_GM_RESCUE), T(S_GM_TRIP) };
  static const char *const *const ICON[GM_ITEMS] = { SPR_GM_RACE, SPR_GM_MOLE, SPR_ICON_MELON, SPR_GM_BALLOON, SPR_GM_RESCUE, SPR_GM_TRIP };
  const uint16_t best[GM_ITEMS] = { pet.raceBest, pet.moleHi, pet.catchHi, pet.balloonHi, pet.rescueBest, 0 };
  static const bool TIMED[GM_ITEMS] = { true, false, false, false, true, false };
  gfx->fillRoundRect(GM_X0 - 8, GM_Y - 8, GM_SPAN + 16, 2 * GM_ROW + GM_H + 16, 16, UI_WHITE);
  gfx->drawRoundRect(GM_X0 - 8, GM_Y - 8, GM_SPAN + 16, 2 * GM_ROW + GM_H + 16, 16, inkColor());
  for (int i = 0; i < GM_ITEMS; i++) {
    int bx, by, bw;
    gameMenuRect(i, bx, by, bw);
    if (knobSel == i) drawKnobFocus(bx - 3, by - 3, bw + 6, GM_H + 6, 14, true);
    gfx->fillRoundRect(bx, by, bw, GM_H, 12, UI_BG_DAY);
    gfx->drawRoundRect(bx, by, bw, GM_H, 12, UI_TRACK);
    gfx->fillRoundRect(bx + 6, by + 9, 36, 36, 8, UI_WHITE);
    drawMap(ICON[i], 16, bx + 8, by + 11, 2, false);
    const int tx = bx + 47, tw = bw - 51;
    const uint8_t sz = textW(label[i], 2) <= tw ? 2 : 1;
    char r[16] = "";
    if (best[i] && TIMED[i]) snprintf(r, sizeof(r), "%u.%u s", best[i] / 10u, best[i] % 10u);
    else if (best[i]) snprintf(r, sizeof(r), "%u", best[i]);
    gfx->setTextColor(UI_INK);
    setSize(sz);
    setCur(tx, r[0] ? by + 9 : by + GM_H / 2 - (sz == 2 ? 8 : 4));
    printT(label[i]);
    if (r[0]) {  // the record, after a little cup
      static const char *const CUP[8] = { "........", ".######.", "########", "#.####.#", ".######.", "..####..", "...##...", "..####.." };
      drawGlyph(CUP, 8, tx, by + 32, 2, UI_MUTED);
      gfx->setTextColor(UI_MUTED);
      setSize(2);
      setCur(tx + 20, by + 32);
      printT(r);
    }
    if (knobSel == i) drawKnobFocus(bx - 3, by - 3, bw + 6, GM_H + 6, 14, false);
  }
}

// A one-colour pixel glyph: every mark that is not '.' in `col`.
void drawGlyph(const char *const *map, int n, int x, int y, int s, uint16_t col) {
  for (int r = 0; r < n; r++)
    for (int c = 0; c < n; c++)
      if (map[r][c] != '.') gfx->fillRect(x + c * s, y + r * s, s, s, col);
}

// Where item i of the game menu sits: three in the first row, the balloon and
// the rescue (half the menu each) in the second, the expedition across the third.
static void gameMenuRect(int i, int &x, int &y, int &w) {
  x = GM_X0 + (i % 2) * (GM_TW + 6);
  y = GM_Y + (i / 2) * GM_ROW;
  w = GM_TW;
}

static int gameMenuAt(int x, int y) {
  for (int i = 0; i < GM_ITEMS; i++) {
    int bx, by, bw;
    gameMenuRect(i, bx, by, bw);
    if (x >= bx - 3 && x <= bx + bw + 3 && y >= by - 4 && y <= by + GM_H + 4) return i;
  }
  return -1;
}

void miniClose() {
  miniGame = -1;
  miniStoneGot = -1;
  miniOverUntil = 0;
  for (PmdMon &m : miniPmd) m.unload();
}

void startMini(uint8_t game, bool trial) {
  if (pet.isEgg() || (pet.sleeping && !trial) || pet.ceremony || game >= MG_COUNT) return;
  miniTrial = trial;
#if HAS_ENCOUNTERS
  if (wildDex && !battleOpen) wildLeave(millis());  // a visitor in the scene goes on its way
#endif
  for (PmdMon &m : miniPmd) m.unload();
  const uint32_t now = millis();
  miniGame = (int8_t)game;
  miniT0 = miniLast = now;
  miniOverUntil = 0;
  miniScore = 0;
  miniNewHi = false;
  miniGain = 0;
  if (game == MG_RACE) {
    miniRivalDex = battle::sparPick(pet.level(), (uint32_t)random(0x7FFFFFFF));
    if (miniRivalDex) miniPmd[0].load((uint8_t)miniRivalDex, false);
    const battle::Fighter f = battle::make(miniRivalDex ? miniRivalDex : 19, pet.level(), 100,
                                           0, 0, battle::wildTraining(pet.level(), (uint32_t)random(0x7FFFFFFF)));
    rcPace = race::rivalPace(f.spe, pet.speStat());
    rcTop = race::topSpeed(pet.speStat());
    rcMe = race::Runner();
    rcFoe = race::Runner();
    rcObsN = race::layout((uint32_t)random(0x7FFFFFFF), rcObs, race::kMaxObstacles, true);
    rcFoeObsN = race::layout((uint32_t)random(0x7FFFFFFF), rcFoeObs, race::kMaxObstacles, false);
    rcFoeRnd = (uint32_t)random(0x7FFFFFFF);
    rcFoeAirUntil = rcFoeStumbleUntil = 0;
    rcAnimMe = rcAnimFoe = 0;
    rcWon = false;
  } else if (game == MG_MOLE) {
    miniPmd[0].load(50, false);
    miniPmd[1].load(50, true);
    miniPmd[2].load(100, false);
    for (MolePop &p : mlPops) p.hole = -1;
    mlNext = now + 900;
    mlFlashUntil = mlPetUntil = 0;
    mlCombo = 0;
  } else if (game == MG_BALLOON) {
    for (BalloonThing &b : blThings) b.live = false;
    blY = (balloon::kTop + balloon::kBottom) / 2;
    blV = 0;
    blNext = now + 2500;  // a moment to start blowing
    blHurtUntil = blStarUntil = 0;
    blLives = balloon::kLives;
  } else if (game == MG_RESCUE) {
    miniRivalDex = 0;
    for (int k = 0; k < 5 && !miniPmd[0].loaded; k++) {  // one with a sprite on the card
      miniRivalDex = battle::sparPick(pet.level(), (uint32_t)random(0x7FFFFFFF));
      if (miniRivalDex) miniPmd[0].load((uint8_t)miniRivalDex, false);
    }
    rsRope = rescue::Rope();
    rsSurgeAt = now + rescue::kCalmMs + rescue::surgeGapMs((uint32_t)random(0x7FFFFFFF));
    rsSurgeEnd = rsSurgeAt + rescue::surgeLenMs((uint32_t)random(0x7FFFFFFF));
    rsEndAt = rsPullAt = 0;
    rsTenths = 0;
    rsWasSurge = false;
  } else {
    for (CatchDrop &d : ctDrops) d.live = false;
    ctNext = now + 800;
    ctHurtUntil = ctYumUntil = 0;
    ctN = ctBerries = 0;
    ctLives = catcher::kLives;
    ctPetX = CX;
    ctLastX = 0;
    ctFacing = 1;
  }
}

// The end of a round: the pet's rewards, and the result on show for 4.5 s.
static void miniFinish(uint16_t score, uint8_t effort, uint8_t food, uint32_t now) {
  uint8_t &trained = miniGame == MG_BALLOON ? pet.trDef : miniGame == MG_RESCUE ? pet.trAtk : pet.trSpe;
  const uint8_t before = trained;
  miniNewHi = !miniTrial && pet.miniResult((uint8_t)miniGame, score, effort, food);
  miniGain = trained - before;
  miniScore = score;
  // a good round: a won race or rescue, or the game's own mark
  const bool worthy = miniGame == MG_RACE || miniGame == MG_RESCUE ? score > 0
                      : miniGame == MG_MOLE    ? score >= mole::kStoneScore
                      : miniGame == MG_CATCH   ? score >= catcher::kStoneScore
                                               : score >= balloon::kStoneScore;
  miniStoneGot = miniTrial ? -1 : pet.miniStone((uint8_t)miniGame, worthy);
  miniOverUntil = now + (miniStoneGot >= 0 ? 6000 : 4500);
  sfxPlay(miniNewHi || miniStoneGot >= 0 ? SFX_MEDAL : SFX_LEVEL);
}

void miniKnobTurn(int steps) {
  if (miniGame == MG_RACE) {
    const int8_t was = rcMe.gear;
    race::shift(rcMe, steps);
    if (rcMe.gear != was) hapticPlay(HFX_TICK);
  }
  else if (miniGame == MG_CATCH) {
    ctPetX += steps * 22;
    ctFacing = steps > 0 ? 1 : -1;
  }
  else if (miniGame == MG_RESCUE && !rsEndAt) {
    const uint32_t now = millis();
    const bool tight = rsRope.tension >= rescue::kTight;
    rescue::reel(rsRope, steps, rsSurging(now));
    if (steps > 0) rsPullAt = now;
    if (!tight && rsRope.tension >= rescue::kTight) hapticPlay(HFX_TICK);  // into the red
  }
}

// ---- race

#define RC_COUNT_MS 3000  // 3, 2, 1 before the start
#define RC_PET_X 150      // where the pet runs on the screen: the track scrolls under it
#define RC_LANE_FOE 262   // the ground line of each lane: the rival's behind, the pet's in front
#define RC_LANE_ME 372
#define RC_HOP 36         // a jump's height
#define RC_BARS_X (CX - 111)  // the speed bars in the sky: six, each taller than the last
#define RC_BARS_BASE 82
#define RC_BAR_W 30
#define RC_BAR_STEP 38

static void stepRace(uint32_t now, uint32_t dt) {
  if (now - miniT0 < RC_COUNT_MS) return;  // the gear can be picked before the start
  const bool wasTired = rcMe.tired;
  if (race::step(rcMe, dt, rcTop, rcObs, rcObsN)) {
    sfxPlay(SFX_DENY);
    hapticPlay(HFX_HATCH);
  }
  if (rcMe.tired && !wasTired) {
    sfxPlay(SFX_DENY);
    hapticPlay(HFX_HATCH);
  }
  // the rival: a steady pace, a hop over each of its rocks, and now and then a trip
  if (!timeLeft(rcFoeStumbleUntil)) rcFoe.pos += race::rivalSpeed(rcPace, rcFoe.pos, now) * dt / 1000.0f;
  if (rcFoe.next < rcFoeObsN) {
    const race::Obstacle &o = rcFoeObs[rcFoe.next];
    if (race::rivalTrips(rcFoeRnd, rcFoe.next)) {
      if (rcFoe.pos + race::kFoot >= o.at) {
        rcFoeStumbleUntil = now + race::kStumbleMs;
        rcFoe.pos = o.at + race::widthOf(o.kind) + race::kFoot;  // it scrambles over
        rcFoe.next++;
      }
    } else if (o.at + race::widthOf(o.kind) / 2 - rcFoe.pos <= rcPace * race::kAirMs / 2000.0f) {
      rcFoeAirUntil = now + race::kAirMs;
      rcFoe.next++;
    }
  }
  rcAnimMe += (uint32_t)(dt * (0.3f + rcMe.v / 110.0f));
  if (!timeLeft(rcFoeStumbleUntil)) rcAnimFoe += (uint32_t)(dt * (0.3f + rcPace / 110.0f));
  if (rcMe.pos >= race::kLength || rcFoe.pos >= race::kLength) {
    rcWon = rcMe.pos >= race::kLength;
    const uint32_t tenths = (now - miniT0 - RC_COUNT_MS) / 100;
    miniFinish(rcWon ? (uint16_t)(tenths > 65535 ? 65535 : tenths) : 0, race::effort(rcWon, rcMe.pos), 0, now);
    if (rcWon) hapticPlay(HFX_HEART);
  }
}

// A runner on its lane, `x` on the screen: walking right, hopping or tripped.
static void drawRunner(PmdMon &m, int x, int ground, uint32_t anim, bool tripped, float hop) {
  if (!m.loaded || x < -60 || x > LCD_WIDTH + 60) return;
  uint8_t act = tripped && m.has(PMD_HURT) ? PMD_HURT : PMD_WALKR;
  if (!m.has(act)) act = PMD_IDLE;
  gfx->fillEllipse(x, ground, 24, 6, C565(0xb8, 0x90, 0x60));
  drawPmdActM(m, act, x, ground - (int)(RC_HOP * hop), anim, true, false, 3);
}

// how far through a jump that ends at `until` and lasts `ms` (0..1 as a hop)
static float hopOf(uint32_t until, uint32_t ms) {
  const uint32_t left = timeLeft(until);
  return left ? sinf(3.14159f * (ms - left) / ms) : 0.0f;
}

static void renderRace(uint32_t now) {
  const uint16_t sky = C565(0xa8, 0xd8, 0xf0), hill = C565(0x9c, 0xcc, 0x88), grass = C565(0x7c, 0xc0, 0x6a),
                 track = C565(0xd8, 0xb0, 0x7c), edge = C565(0xb8, 0x90, 0x60), rock = C565(0x7a, 0x70, 0x68),
                 rockHi = C565(0xa8, 0xa0, 0x98), water = C565(0x58, 0x9c, 0xe0);
  const float cam = rcMe.pos;  // world x under the pet
  auto sx = [&](float at) { return RC_PET_X + (int)(at - cam); };
  gfx->fillScreen(sky);
  const int hillOff = (int)(cam * 0.15f) % 260;  // far away: they scroll slowly
  for (int k = -1; k < 3; k++) gfx->fillCircle(k * 260 + 110 - hillOff, 290, 140, hill);
  gfx->fillRect(0, 214, LCD_WIDTH, LCD_HEIGHT - 214, grass);
  gfx->fillRect(0, RC_LANE_FOE - 22, LCD_WIDTH, 30, track);
  gfx->fillRect(0, RC_LANE_ME - 28, LCD_WIDTH, 40, track);
  gfx->drawFastHLine(0, RC_LANE_FOE + 8, LCD_WIDTH, edge);
  gfx->drawFastHLine(0, RC_LANE_ME + 12, LCD_WIDTH, edge);
  const int dash = (int)cam % 60;
  for (int x = -dash; x < LCD_WIDTH; x += 60) {
    gfx->drawFastHLine(x, RC_LANE_ME - 6, 22, edge);
    gfx->drawFastHLine(x + 30, RC_LANE_FOE - 8, 14, edge);
  }
  const int fx = sx(race::kLength);  // the finish line, chequered across both lanes
  if (fx > -12 && fx < LCD_WIDTH + 12)
    for (int y = RC_LANE_FOE - 22, k = 0; y < RC_LANE_ME + 12; y += 8, k++)
      for (int c = 0; c < 2; c++) gfx->fillRect(fx + c * 6, y, 6, 8, (k + c) % 2 ? UI_INK : UI_WHITE);
  for (uint8_t i = 0; i < rcObsN; i++) {
    const race::Obstacle &o = rcObs[i];
    const int x = sx(o.at), w = (int)race::widthOf(o.kind);
    if (x + w < -20 || x > LCD_WIDTH + 20) continue;
    if (o.kind == race::PUDDLE) {
      gfx->fillEllipse(x + w / 2, RC_LANE_ME - 4, w / 2, 9, water);
    } else {
      gfx->fillCircle(x + w / 2, RC_LANE_ME - 10, 12, rock);
      gfx->fillCircle(x + w / 2 - 4, RC_LANE_ME - 14, 5, rockHi);
    }
  }
  for (uint8_t i = 0; i < rcFoeObsN; i++) {
    const int x = sx(rcFoeObs[i].at) + 12;
    if (x > -20 && x < LCD_WIDTH + 20) gfx->fillCircle(x, RC_LANE_FOE - 6, 10, rock);
  }
  const int foeX = sx(rcFoe.pos);
  drawRunner(miniPmd[0], foeX, RC_LANE_FOE, rcAnimFoe, timeLeft(rcFoeStumbleUntil),
             hopOf(rcFoeAirUntil, race::kAirMs));
  if (foeX > LCD_WIDTH + 60)  // far ahead: an arrow at the edge of its lane
    gfx->fillTriangle(LCD_WIDTH - 52, RC_LANE_FOE - 30, LCD_WIDTH - 52, RC_LANE_FOE - 6, LCD_WIDTH - 34,
                      RC_LANE_FOE - 18, UI_BAR_BAD);
  const float hop = rcMe.airMs ? sinf(3.14159f * (race::kAirMs - rcMe.airMs) / race::kAirMs) : 0.0f;
  drawRunner(pmd, RC_PET_X, RC_LANE_ME, rcAnimMe, rcMe.stumbleMs > 0, hop);

  // the sky: the speed bars, the heat under the red ones, the run to the finish and the time
  const bool blink = rcMe.tired && (now / 250) % 2;
  for (int g = 0; g < race::kGears; g++) {
    const bool red = g >= race::kRedFrom - 1, lit = g < rcMe.gear && !blink;
    const uint16_t col = lit ? (red ? UI_BAR_BAD : UI_BAR_OK) : (red ? C565(0xf4, 0xc4, 0xbc) : UI_WHITE);
    const int h = 10 + g * 7, x = RC_BARS_X + g * RC_BAR_STEP, y = RC_BARS_BASE - h;
    gfx->fillRoundRect(x - 2, y - 2, RC_BAR_W + 4, h + 4, 7, UI_INK);
    gfx->fillRoundRect(x, y, RC_BAR_W, h, 5, col);
  }
  const int hx = RC_BARS_X + (race::kRedFrom - 1) * RC_BAR_STEP, hw = RC_BAR_STEP + RC_BAR_W;
  gfx->fillRoundRect(hx - 1, RC_BARS_BASE + 6, hw + 2, 7, 3, UI_INK);
  if (rcMe.heat > 0.02f)
    gfx->fillRoundRect(hx, RC_BARS_BASE + 7, (int)(hw * rcMe.heat), 5, 2, rcMe.tired ? UI_BAR_BAD : UI_BAR_WARN);
  const int px0 = 130, px1 = 336, py = 110;
  gfx->fillRoundRect(px0, py - 3, px1 - px0, 6, 3, UI_WHITE);
  for (int k = 0; k < 4; k++)
    for (int c = 0; c < 2; c++) gfx->fillRect(px1 + 2 + c * 5, py - 10 + k * 5, 5, 5, (k + c) % 2 ? UI_INK : UI_WHITE);
  auto mark = [&](float pos, uint16_t col) {
    const float f = pos > race::kLength ? 1.0f : pos / race::kLength;
    const int x = px0 + (int)((px1 - px0) * f);
    gfx->fillCircle(x, py, 8, col);
    gfx->drawCircle(x, py, 8, UI_WHITE);
  };
  mark(rcFoe.pos, UI_BAR_BAD);
  mark(rcMe.pos, UI_BAR_OK);

  gfx->setTextColor(UI_INK);
  const uint32_t since = now - miniT0;
  char b[32];
  if (since < RC_COUNT_MS) {
    snprintf(b, sizeof(b), "%lu", (unsigned long)(3 - since / 1000));
    setSize(8);
    setCur(centerX(b, 8), CY - 60);
    printT(b);
  } else if (since < RC_COUNT_MS + 700) {
    setSize(5);
    setCur(centerX(T(S_RACE_GO), 5), CY - 40);
    printT(T(S_RACE_GO));
  } else {
    const uint32_t tenths = (since - RC_COUNT_MS) / 100;
    snprintf(b, sizeof(b), T(S_TIME_FMT), (unsigned)(tenths / 10), (unsigned)(tenths % 10));
    setSize(2);
    setCur(centerX(b, 2), 128);
    printT(b);
  }
  // under the track: how to play at the start, and the warning when out of breath
  const char *hint = rcMe.tired                          ? T(S_RACE_TIRED)
                     : since < RC_COUNT_MS               ? T(S_RACE_SPIN)
                     : since < RC_COUNT_MS + 6000        ? T(S_RACE_JUMP)
                                                         : nullptr;
  if (hint) {
    gfx->setTextColor(rcMe.tired ? UI_BAR_BAD : UI_INK);
    setSize(2);
    setCur(centerX(hint, 2), 404);
    printT(hint);
  }
}

// ---- mole

#define ML_CY 246   // the ring of holes
#define ML_R 128

static void mlHole(int h, int &x, int &y) {
  const float a = h * 45 * 0.0174533f;
  x = CX + (int)(sinf(a) * ML_R);
  y = ML_CY - (int)(cosf(a) * ML_R);
}

static void stepMole(uint32_t now) {
  const uint32_t elapsed = now - miniT0;
  if (elapsed >= mole::kRoundMs) {
    miniFinish(miniScore, mole::effort(miniScore), 0, now);
    return;
  }
  uint8_t busy = 0, up = 0;
  for (MolePop &p : mlPops) {
    if (p.hole < 0) continue;
    const bool gone = p.hitAt ? now - p.hitAt > 320 : (int32_t)(now - p.until) >= 0;
    if (gone) {
      if (!p.hitAt && p.kind != mole::VOLTORB) mlCombo = 0;  // one got away
      p.hole = -1;
      continue;
    }
    busy |= 1 << p.hole;
    up++;
  }
  if ((int32_t)(now - mlNext) >= 0 && up < mole::kMaxUp) {
    const int8_t h = mole::freeHole(busy, (uint32_t)random(0x7FFFFFFF));
    for (MolePop &p : mlPops)
      if (h >= 0 && p.hole < 0) {
        p.hole = h;
        p.kind = mole::kindOf((uint32_t)random(0x7FFFFFFF));
        p.at = now;
        p.until = now + mole::upMs(elapsed);
        p.hitAt = 0;
        break;
      }
    mlNext = now + mole::gapMs(elapsed);
  }
}

static void moleTap(int16_t x, int16_t y, uint32_t now) {
  for (MolePop &p : mlPops) {
    if (p.hole < 0 || p.hitAt || now - p.at < 60) continue;
    int hx, hy;
    mlHole(p.hole, hx, hy);
    if (abs(x - hx) > 50 || y < hy - 80 || y > hy + 30) continue;
    p.hitAt = now;
    const int pts = mole::points(p.kind, mlCombo);
    p.pts = (int8_t)pts;
    miniScore = pts < 0 ? (miniScore > 3 ? miniScore - 3 : 0) : miniScore + pts;
    if (p.kind == mole::VOLTORB) {
      mlCombo = 0;
      mlFlashUntil = now + 220;
      mlPetUntil = now + 600;
      mlPetAct = PMD_HURT;
      sfxPlay(SFX_DENY);
      hapticPlay(HFX_HATCH);
    } else {
      if (mlCombo < 255) mlCombo++;
      if (p.kind == mole::GOLDEN) {
        mlPetUntil = now + 800;
        mlPetAct = PMD_POSE;
      }
      sfxPlay(p.kind == mole::GOLDEN ? SFX_MEDAL : SFX_PLAY);
      hapticPlay(HFX_TAP);
    }
    return;
  }
}

static void renderMole(uint32_t now) {
  const uint8_t bio = DEX_TBL[pet.speciesId].biome;
  const uint16_t soil = lerp565(BIOME_SOIL[bio < 6 ? bio : 0], UI_WHITE, 3, 16);
  const uint16_t hole = lerp565(BIOME_SOIL[bio < 6 ? bio : 0], UI_INK, 10, 16);
  gfx->fillScreen(soil);
  // the pet in the middle, cheering on (or startled by a Voltorb)
  if (pmd.loaded) {
    const uint8_t act = timeLeft(mlPetUntil) && pmd.has(mlPetAct) ? mlPetAct : (uint8_t)PMD_IDLE;
    drawPmdAct(act, CX, ML_CY + 40, now, true, false, 2);
  }
  // the holes from the top down, so a lower one is drawn over the one above
  static const uint8_t ORDER[mole::kHoles] = { 0, 1, 7, 2, 6, 3, 5, 4 };
  for (uint8_t h : ORDER) {
    int hx, hy;
    mlHole(h, hx, hy);
    gfx->fillEllipse(hx, hy, 32, 11, hole);
    for (const MolePop &p : mlPops) {
      if (p.hole != h) continue;
      // up in 150 ms, down in the last 150 (or after being hit)
      const uint32_t in = now - p.at;
      int32_t left = p.hitAt ? 320 - (int32_t)(now - p.hitAt) : (int32_t)(p.until - now);
      float rise = in < 150 ? in / 150.0f : 1.0f;
      if (left < 150) rise = left > 0 ? left / 150.0f : 0;
      const int sink = (int)(48 * (1 - rise));
      PmdMon &m = miniPmd[p.kind == mole::GOLDEN ? 1 : p.kind == mole::VOLTORB ? 2 : 0];
      if (m.loaded) {
        const uint8_t act = p.hitAt && m.has(PMD_HURT) ? PMD_HURT : PMD_IDLE;
        drawPmdActM(m, act, hx, hy + 6 + sink, now - p.at, true, false, 2);
      } else {  // no sprite on the card: a coloured head
        const uint16_t c = p.kind == mole::GOLDEN ? UI_BAR_WARN : p.kind == mole::VOLTORB ? UI_BAR_BAD : C565(0x9a, 0x6a, 0x3c);
        gfx->fillCircle(hx, hy - 16 + sink, 18, c);
      }
      gfx->fillRect(hx - 40, hy + 7, 80, 56, soil);  // what is still in the hole stays hidden
      if (p.hitAt && now - p.hitAt < 320) {  // the points, floating up
        char s[6];
        snprintf(s, sizeof(s), "%+d", p.pts);
        gfx->setTextColor(p.pts < 0 ? UI_BAR_BAD : UI_INK);
        setSize(2);
        setCur(hx - textW(s, 2) / 2, hy - 74 - (int)((now - p.hitAt) / 16));
        printT(s);
      }
    }
  }
  if (timeLeft(mlFlashUntil)) gfx->fillRect(0, 0, LCD_WIDTH, LCD_HEIGHT, C565(0xff, 0xf4, 0xc0));  // Voltorb's spark
  char s[8];
  snprintf(s, sizeof(s), "%u", miniScore);
  gfx->setTextColor(UI_INK);
  setSize(3);
  setCur(centerX(s, 3), 22);
  printT(s);
  const uint32_t elapsed = now - miniT0;
  if (elapsed < 4000) {
    char h[48];
    snprintf(h, sizeof(h), T(S_MOLE_HINT_FMT), dexName(100));
    setSize(textW(h, 2) <= 280 ? 2 : 1);
    setCur(centerX(h, textW(h, 2) <= 280 ? 2 : 1), 416);
    printT(h);
  }
  const int bw = 120, fw = (int)(bw * (mole::kRoundMs - (elapsed > mole::kRoundMs ? mole::kRoundMs : elapsed)) / mole::kRoundMs);
  gfx->fillRoundRect(CX - bw / 2, 444, bw, 8, 4, UI_TRACK);
  if (fw > 2) gfx->fillRoundRect(CX - bw / 2, 444, fw, 8, 4, elapsed > mole::kRoundMs - 5000 ? UI_BAR_BAD : UI_BAR_OK);
}

// ---- catcher

#define CT_GROUND 394   // the pet's feet
#define CT_CATCH 336    // where its hands are
#define CT_TOP 60       // where drops appear

static void stepCatch(uint32_t now, uint32_t dt) {
  (void)dt;
  if (ctPetX < CX - catcher::kReach) ctPetX = CX - catcher::kReach;
  if (ctPetX > CX + catcher::kReach) ctPetX = CX + catcher::kReach;
  if ((int32_t)(now - ctNext) >= 0) {
    for (CatchDrop &d : ctDrops)
      if (!d.live) {
        d.kind = catcher::kindOf((uint32_t)random(0x7FFFFFFF), ctN);
        d.x = (int16_t)catcher::dropX((uint32_t)random(0x7FFFFFFF), ctLastX);
        d.at = now;
        d.speed = catcher::speed(ctN);
        d.live = true;
        ctLastX = d.x;
        ctN++;
        break;
      }
    ctNext = now + catcher::gapMs(ctN);
  }
  const int petX = (int)ctPetX - CX;
  for (CatchDrop &d : ctDrops) {
    if (!d.live) continue;
    const float y = CT_TOP + d.speed * (now - d.at) / 1000.0f;
    if (y >= CT_CATCH && y < CT_CATCH + 24 && catcher::caught(d.x, petX)) {
      d.live = false;
      if (d.kind == catcher::ROCK) {
        if (ctLives) ctLives--;
        ctHurtUntil = now + 600;
        sfxPlay(SFX_DENY);
        hapticPlay(HFX_HATCH);
      } else {
        miniScore += catcher::points(d.kind);
        ctBerries += d.kind == catcher::CANDY ? 3 : 1;
        ctYumUntil = now + 350;
        sfxPlay(d.kind == catcher::CANDY ? SFX_MEDAL : SFX_EAT);
        hapticPlay(HFX_TICK);
      }
    } else if (y >= CT_GROUND) {  // on the ground: a berry lost costs a life, a rock just lands
      d.live = false;
      if (d.kind != catcher::ROCK) {
        if (ctLives) ctLives--;
        sfxPlay(SFX_DENY);
        hapticPlay(HFX_TAP);
      }
    }
  }
  if (!ctLives) miniFinish(miniScore, catcher::effort(miniScore), catcher::food(ctBerries), now);
}

static void renderCatch(uint32_t now) {
  drawGameScene();
  const bool night = sceneHour() < 6 || sceneHour() >= 20;
  const uint16_t ink = night ? UI_INK_NIGHT : UI_INK;
  for (const CatchDrop &d : ctDrops) {
    if (!d.live) continue;
    const int y = CT_TOP + (int)(d.speed * (now - d.at) / 1000.0f);
    const int x = CX + d.x;
    switch (d.kind) {
      case catcher::RED: drawMap(SPR_ICON_FOOD, 16, x - 16, y - 16, 2, false); break;
      case catcher::BLUE: drawMap(SPR_ICON_BANANA, 16, x - 16, y - 16, 2, false); break;
      case catcher::GREEN: drawMap(SPR_ICON_MELON, 16, x - 16, y - 16, 2, false); break;
      case catcher::CANDY: drawMap(SPR_ICON_CANDY, 16, x - 16, y - 16, 2, false); break;
      default:
        gfx->fillCircle(x, y, 13, C565(0x7a, 0x70, 0x68));
        gfx->fillCircle(x - 4, y - 4, 5, C565(0xa8, 0xa0, 0x98));
        gfx->drawCircle(x, y, 13, C565(0x3a, 0x34, 0x30));
    }
  }
  if (pmd.loaded) {
    uint8_t act = ctFacing > 0 ? PMD_WALKR : PMD_WALKL;
    if (timeLeft(ctHurtUntil) && pmd.has(PMD_HURT)) act = PMD_HURT;
    else if (timeLeft(ctYumUntil) && pmd.has(PMD_EAT)) act = PMD_EAT;
    if (!pmd.has(act)) act = PMD_IDLE;
    drawPmdAct(act, (int)ctPetX, CT_GROUND, now, true, false, 3);
  }
  char s[8];
  snprintf(s, sizeof(s), "%u", miniScore);
  gfx->setTextColor(ink);
  setSize(3);
  setCur(centerX(s, 3), 22);
  printT(s);
  for (int i = 0; i < catcher::kLives; i++) {
    drawLife(CX - 30 + i * 30, 62, i < ctLives);
  }
  if (now - miniT0 < 4000) {
    gfx->setTextColor(ink);
    setSize(2);
    setCur(centerX(T(S_CATCH_HINT), 2), 96);
    printT(T(S_CATCH_HINT));
  }
}

// The games act on the press: a jump, a Diglett, or (while it presses) where
// the pet goes to catch.
void miniPress(int16_t x, int16_t y, bool first) {
  if (miniOverUntil || y < 40) return;
  const uint32_t now = millis();
  if (miniGame == MG_RACE && first && now - miniT0 >= RC_COUNT_MS && race::jump(rcMe)) {
    hapticPlay(HFX_TICK);
  } else if (miniGame == MG_MOLE && first) {
    moleTap(x, y, now);
  } else if (miniGame == MG_CATCH) {
    if (abs(x - (int)ctPetX) > 2) ctFacing = x > ctPetX ? 1 : -1;
    ctPetX = x;
  }
}

// ---- rescue

#define RS_PET_X 150       // the pet on the near bank, pulling
#define RS_PET_GROUND 410
#define RS_FAR_Y 194       // the river, from the far bank...
#define RS_BANK_Y 340      // ...to the near one
#define RS_END_MS 1500     // the last moment on show before the result
#define RS_GIFT_FOOD 10    // fullness from the fruit a rescued Pokemon gives

static void stepRescue(uint32_t now, uint32_t dt) {
  if (rsEndAt) {
    if (now >= rsEndAt) {
      const bool won = rescue::safe(rsRope);
      if (won && !miniTrial) pet.markSeen(miniRivalDex);
      miniFinish(won ? rsTenths : 0, rescue::effort(won, rsRope.dist), won ? RS_GIFT_FOOD : 0, now);
    }
    return;
  }
  if (now >= rsSurgeEnd) {
    rsSurgeAt = now + rescue::surgeGapMs((uint32_t)random(0x7FFFFFFF));
    rsSurgeEnd = rsSurgeAt + rescue::surgeLenMs((uint32_t)random(0x7FFFFFFF));
  }
  const bool surge = rsSurging(now);
  if (surge && !rsWasSurge) hapticPlay(HFX_HATCH);  // the current tugs: felt before it is seen
  rsWasSurge = surge;
  rescue::step(rsRope, dt, surge);
  if (rescue::safe(rsRope) || rescue::gone(rsRope)) {
    const uint32_t tenths = (now - miniT0) / 100;
    rsTenths = (uint16_t)(tenths > 65535 ? 65535 : tenths);
    rsEndAt = now + RS_END_MS;
    if (rsRope.snapped) {
      sfxPlay(SFX_DENY);
      hapticPlay(HFX_HATCH);
    } else if (rescue::safe(rsRope)) {
      hapticPlay(HFX_HEART);
    }
  }
}

// A rope from (x0, y0) to (x1, y1), sagging `sag` px in the middle.
static void drawRescueRope(int x0, int y0, int x1, int y1, int sag, uint16_t col) {
  const float mx = (x0 + x1) / 2.0f, my = (y0 + y1) / 2.0f + sag;
  for (int i = 0; i <= 60; i++) {
    const float t = i / 60.0f, u = 1 - t;
    gfx->fillCircle((int)(u * u * x0 + 2 * u * t * mx + t * t * x1), (int)(u * u * y0 + 2 * u * t * my + t * t * y1),
                    2, col);
  }
}

static uint16_t tensionColor(float t) { return t < 0.5f ? UI_BAR_OK : t < rescue::kTight ? UI_BAR_WARN : UI_BAR_BAD; }

// The tension in the sky: green, amber and red zones, filled up to it, and a knob.
static void drawTensionGauge(float t) {
  const int x0 = CX - 100, w = 200, y = 76, h = 14;
  gfx->fillRoundRect(x0 - 3, y - h / 2 - 3, w + 6, h + 6, (h + 6) / 2, UI_INK);
  gfx->fillRect(x0, y - h / 2, w / 2, h, C565(0xb4, 0xe0, 0xb8));
  gfx->fillRect(x0 + w / 2, y - h / 2, (int)(w * (rescue::kTight - 0.5f)), h, C565(0xf4, 0xd8, 0xa8));
  gfx->fillRect(x0 + (int)(w * rescue::kTight), y - h / 2, w - (int)(w * rescue::kTight), h, C565(0xf4, 0xb8, 0xb0));
  gfx->fillRect(x0, y - h / 2, (int)(w * t), h, tensionColor(t));
  const int mx = x0 + (int)(w * t);
  gfx->fillCircle(mx, y, 10, UI_WHITE);
  gfx->drawCircle(mx, y, 10, UI_INK);
  gfx->drawCircle(mx, y, 9, UI_INK);
}

static void renderRescue(uint32_t now) {
  const bool night = sceneHour() < 6 || sceneHour() >= 20;
  const uint16_t ink = night ? UI_INK_NIGHT : UI_INK;
  const uint16_t sky = night ? C565(0x2a, 0x34, 0x5c) : C565(0xa8, 0xd8, 0xf0),
                 grass = night ? C565(0x3c, 0x6a, 0x44) : C565(0x7c, 0xc0, 0x6a),
                 bush = night ? C565(0x2c, 0x56, 0x38) : C565(0x5c, 0xa8, 0x58),
                 sand = night ? C565(0x8a, 0x80, 0x64) : C565(0xdc, 0xca, 0x94),
                 water = night ? C565(0x2c, 0x50, 0x84) : C565(0x58, 0x9c, 0xe0),
                 light = night ? C565(0x48, 0x70, 0xa8) : C565(0x8c, 0xc4, 0xf0),
                 foam = night ? C565(0xa0, 0xb8, 0xd8) : C565(0xe8, 0xf4, 0xff);
  const bool surge = !rsEndAt && rsSurging(now);
  const bool won = rsEndAt && rescue::safe(rsRope), lost = rsEndAt && !won;
  const uint32_t beat = rsEndAt ? RS_END_MS - (uint32_t)timeLeft(rsEndAt) : 0;  // ms since it was decided
  gfx->fillScreen(sky);
  gfx->fillRect(0, 150, LCD_WIDTH, RS_FAR_Y - 150, grass);
  for (int x = 40; x < LCD_WIDTH; x += 70) gfx->fillCircle(x, 162, 16, bush);
  gfx->fillRect(0, RS_FAR_Y, LCD_WIDTH, RS_BANK_Y - RS_FAR_Y, water);
  const int gap = 46, sh = (int)((now / (surge ? 1 : 3)) % gap);  // the current, quicker in a surge
  for (int y = RS_FAR_Y + 12; y < RS_BANK_Y - 8; y += 28)
    for (int x = -gap; x < LCD_WIDTH; x += gap) gfx->drawFastHLine(x + (sh + y * 7) % gap, y, surge ? 30 : 18, light);
  gfx->fillRect(0, RS_BANK_Y, LCD_WIDTH, 10, sand);
  gfx->fillRect(0, RS_BANK_Y + 10, LCD_WIDTH, LCD_HEIGHT - RS_BANK_Y - 10, grass);

  // the Pokemon: in the current, out on the bank once safe, off the far bank or downstream once lost
  int wx = 318 + (int)((surge ? 12 : 6) * sinf(now / (surge ? 120.0f : 300.0f))) + (surge ? 14 : 0);
  const int wy = RS_BANK_Y - 10 - (int)(rsRope.dist * 6);  // its water line: 6 px a metre
  PmdMon &w = miniPmd[0];
  const bool inWater = !won && !(lost && !rsRope.snapped);
  if (w.loaded && won) {
    drawPmdActM(w, w.has(PMD_HOP) ? PMD_HOP : PMD_IDLE, 262, RS_PET_GROUND, now, true, false, 3);
  } else if (w.loaded && !inWater) {
    drawPmdActM(w, w.has(PMD_WALKR) ? PMD_WALKR : PMD_IDLE, 318 + (int)(beat / 8), RS_FAR_Y, now, true, false, 3);
  } else if (w.loaded) {
    if (rsRope.snapped) wx += (int)(beat / 6);
    drawPmdActM(w, w.has(PMD_HURT) ? PMD_HURT : PMD_IDLE, wx, wy + 14, now, true, false, 3);
    const int under = RS_BANK_Y - wy < 26 ? RS_BANK_Y - wy : 26;  // under the water line, not the bank
    gfx->fillRect(wx - 46, wy, 92, under, water);
    const int r = (int)((now / 60) % 8);
    gfx->drawEllipse(wx, wy + 2, 46 + r, 6 + r / 3, foam);
    gfx->drawEllipse(wx, wy + 2, 36, 4, foam);
  }
  if (!rsEndAt)
    drawRescueRope(RS_PET_X + 18, RS_PET_GROUND - 42, wx - 18, wy - 30, (int)(30 * (1 - rsRope.tension)),
                   tensionColor(rsRope.tension));
  uint8_t act = PMD_IDLE;
  if (rsRope.snapped && pmd.has(PMD_HURT)) act = PMD_HURT;
  else if (won && pmd.has(PMD_HOP)) act = PMD_HOP;
  else if (!rsEndAt && timeLeft(rsPullAt + 250) && pmd.has(PMD_WALKL)) act = PMD_WALKL;  // leaning back on the rope
  if (pmd.loaded) drawPmdAct(act, RS_PET_X, RS_PET_GROUND, now, true, false, 3);

  drawTensionGauge(rsRope.tension);
  char b[48];
  snprintf(b, sizeof(b), "%.1f m", rsRope.dist);
  gfx->setTextColor(ink);
  setSize(2);
  setCur(centerX(b, 2), 98);
  printT(b);
  const char *say = nullptr;
  if (surge) {
    if ((now / 250) % 2) say = T(S_EASE_OFF);
  } else if (!rsEndAt && now - miniT0 < 4000) {
    say = T(S_RESCUE_HINT);
  }
  if (say) {
    const uint8_t sz = textW(say, 2) <= 360 ? 2 : 1;
    gfx->setTextColor(surge ? UI_TXT_BAD : ink);
    setSize(sz);
    setCur(centerX(say, sz), 122);
    printT(say);
  }
}

// the result, as the other games show theirs
static void renderMiniResult(uint32_t now) {
  if (!timeLeft(miniOverUntil)) {
    miniClose();
    return;
  }
  (void)now;
  drawGameScene();
  const bool night = sceneHour() < 6 || sceneHour() >= 20;
  const uint16_t ink = night ? UI_INK_NIGHT : UI_INK;
  char b[48];
  const bool timed = miniGame == MG_RACE || miniGame == MG_RESCUE;  // a time when won, and the quickest kept
  if (timed) {
    const bool won = miniGame == MG_RACE ? rcWon : miniScore > 0;
    const char *who = dexName(miniRivalDex ? miniRivalDex : miniGame == MG_RACE ? 19 : 54);
    if (miniGame == MG_RACE && won) snprintf(b, sizeof(b), "%s", T(S_BT_WON));
    else if (miniGame == MG_RACE) snprintf(b, sizeof(b), T(S_RACE_LOST_FMT), who);
    else if (won) snprintf(b, sizeof(b), T(S_RESCUE_WON_FMT), who);
    else if (rsRope.snapped) snprintf(b, sizeof(b), "%s", T(S_ROPE_SNAPPED));
    else snprintf(b, sizeof(b), T(S_RESCUE_LOST_FMT), who);
    gfx->setTextColor(ink);
    setSize(textW(b, 3) <= 380 ? 3 : 2);
    setCur(centerX(b, textW(b, 3) <= 380 ? 3 : 2), 130);
    printT(b);
    if (won) {
      snprintf(b, sizeof(b), T(S_TIME_FMT), miniScore / 10u, miniScore % 10u);
      setSize(4);
      setCur(centerX(b, 4), 172);
      printT(b);
    }
  } else {
    snprintf(b, sizeof(b), T(S_SCORE_FMT), miniScore);
    gfx->setTextColor(ink);
    setSize(4);
    setCur(centerX(b, 4), 150);
    printT(b);
  }
  setSize(2);
  if (miniNewHi) {
    gfx->setTextColor(UI_TXT_WARN);
    setCur(centerX(T(S_NEW_RECORD), 2), 222);
    printT(T(S_NEW_RECORD));
  } else {
    const uint16_t quickest = miniGame == MG_RACE ? pet.raceBest : pet.rescueBest;
    if (timed && quickest) snprintf(b, sizeof(b), T(S_BEST_TIME_FMT), quickest / 10u, quickest % 10u);
    else if (timed) b[0] = 0;
    else snprintf(b, sizeof(b), T(S_RECORD_FMT),
                  miniGame == MG_MOLE ? pet.moleHi : miniGame == MG_CATCH ? pet.catchHi : pet.balloonHi);
    gfx->setTextColor(ink);
    setCur(centerX(b, 2), 222);
    printT(b);
  }
  if (miniGain)
    snprintf(b, sizeof(b),
             T(miniGame == MG_BALLOON ? S_DEF_GAIN_FMT : miniGame == MG_RESCUE ? S_STR_GAIN_FMT : S_SPE_GAIN_FMT),
             miniGain);
  else snprintf(b, sizeof(b), "%s", T(S_PLUS_JOY));
  gfx->setTextColor(miniGain ? UI_TXT_WARN : ink);
  setCur(centerX(b, 2), 256);
  printT(b);
  if (miniStoneGot >= 0) {  // the stone it earned, in a white pill so it reads on any sky
    snprintf(b, sizeof(b), T(S_NEW_STONE_FMT), T((StrId)(S_STONE_FIRE + miniStoneGot)));
    const int w = 48 + 12 + textW(b, 2), x = CX - w / 2;
    gfx->fillRoundRect(x - 14, 282, w + 28, 64, 18, UI_WHITE);
    drawMap(SPR_STONES[miniStoneGot], 16, x, 290, 3, false);
    gfx->setTextColor(UI_TXT_OK);
    setCur(x + 60, 306);
    printT(b);
  }
  if (miniGame == MG_RESCUE && miniScore) {  // the thanks, eaten already
    gfx->setTextColor(ink);
    setCur(centerX(T(S_RESCUE_GIFT), 2), miniStoneGot >= 0 ? 360 : 300);
    printT(T(S_RESCUE_GIFT));
  }
}

void renderMini() {
  const uint32_t now = millis();
  uint32_t dt = now - miniLast;
  miniLast = now;
  if (dt > 100) dt = 100;  // a long frame (a sprite from the card) is not a long step
  if (miniOverUntil) {
    renderMiniResult(now);
    if (miniGame >= 0) flushUI();
    return;
  }
  if (miniGame == MG_RACE) {
    stepRace(now, dt);
    if (!miniOverUntil) renderRace(now);
  } else if (miniGame == MG_MOLE) {
    stepMole(now);
    if (!miniOverUntil) renderMole(now);
  } else if (miniGame == MG_BALLOON) {
    stepBalloon(now, dt);
    if (!miniOverUntil) renderBalloon(now);
  } else if (miniGame == MG_RESCUE) {
    stepRescue(now, dt);
    if (!miniOverUntil) renderRescue(now);
  } else {
    stepCatch(now, dt);
    if (!miniOverUntil) renderCatch(now);
  }
  if (miniOverUntil) renderMiniResult(now);
  flushUI();
}
#endif

#if HAS_GAME_MENU
// ---------- evolution stones, the expedition and the balloon ----------

// A window on a biome for the expedition's setup: its sky, its ground and what
// stands out there.
static void drawBiomeWindow(uint8_t b, int x, int y, int w, int h) {
  const uint16_t sky = C565(0xa8, 0xd8, 0xf0), soil = BIOME_SOIL[b < 6 ? b : 0];
  const int skyH = h * 11 / 20, hor = y + skyH;
  gfx->fillRoundRect(x, y, w, h, 18, soil);
  gfx->fillRoundRect(x, y, w, skyH, 18, sky);
  gfx->fillRect(x, hor - 18, w, 18, sky);
  if (b == 0) {  // meadow: tufts and flowers
    for (int k = 0; k < 7; k++) {
      const int tx = x + 24 + k * (w - 48) / 6, ty = hor + 14 + (k % 3) * 14;
      gfx->drawLine(tx, ty, tx - 5, ty - 9, C565(0x3c, 0x8a, 0x4c));
      gfx->drawLine(tx, ty, tx + 5, ty - 9, C565(0x3c, 0x8a, 0x4c));
      if (k % 2) gfx->fillCircle(tx + 10, ty - 4, 3, k % 4 == 1 ? UI_WHITE : C565(0xff, 0xd9, 0x5e));
    }
  } else if (b == 1) {  // beach: the sea before the sand
    gfx->fillRect(x, hor - 16, w, 18, C565(0x4f, 0x93, 0xc4));
    for (int k = 0; k < 6; k++) gfx->drawFastHLine(x + 16 + k * (w - 32) / 6, hor - 8 + (k % 2) * 5, 18, UI_WHITE);
  } else if (b == 2) {  // forest
    for (int k = 0; k < 5; k++) {
      const int tx = x + 30 + k * (w - 60) / 4;
      gfx->fillTriangle(tx, y + 14 + (k % 2) * 10, tx - 22, hor + 10, tx + 22, hor + 10, C565(0x2e, 0x6b, 0x3c));
    }
  } else if (b == 3) {  // volcano: a cone with fire on top and smoke
    const int vx = x + w / 2;
    gfx->fillTriangle(vx - 26, y + 26, vx + 26, y + 26, vx - 90, hor + 6, C565(0x6a, 0x46, 0x36));
    gfx->fillTriangle(vx + 26, y + 26, vx + 90, hor + 6, vx - 90, hor + 6, C565(0x6a, 0x46, 0x36));
    gfx->fillRect(vx - 26, y + 22, 52, 8, C565(0xe8, 0x50, 0x3a));
    for (int k = 0; k < 3; k++) gfx->fillCircle(vx - 8 + k * 12, y + 14 - k * 4, 7 - k, UI_TRACK);
  } else if (b == 4) {  // mountains with snowy tops
    for (int k = 0; k < 3; k++) {
      const int px = x + w / 4 + k * w / 4, top = y + 14 + (k % 2) * 16;
      gfx->fillTriangle(px, top, px - 60, hor + 8, px + 60, hor + 8, C565(0x78, 0x7e, 0x8c));
      gfx->fillTriangle(px, top, px - 14, top + 16, px + 14, top + 16, UI_WHITE);
    }
  } else {  // snow: white hills and snowy pines
    for (int k = 0; k < 4; k++) {
      const int tx = x + 40 + k * (w - 80) / 3;
      gfx->fillTriangle(tx, y + 24 + (k % 2) * 8, tx - 16, hor + 6, tx + 16, hor + 6, C565(0x2e, 0x6b, 0x3c));
      gfx->fillTriangle(tx, y + 24 + (k % 2) * 8, tx - 7, y + 38 + (k % 2) * 8, tx + 7, y + 38 + (k % 2) * 8, UI_WHITE);
    }
  }
}

// The expedition's setup: the place (the arrows), the hours (- and +) and off it
// goes. The knob turns whichever was touched last, the hours to begin with.
void openTrip() {
  tripOpen = true;
  tripPlace = pet.isEgg() ? 0 : DEX_TBL[pet.speciesId].biome;
  tripLen = TRIP_DEFAULT_HOURS;
  tripKnobHours = true;
}

// A - or + beside the hours, greyed at its end
static void tripStepBtn(int x, const char *l, bool can) {
  gfx->fillRoundRect(x, TRIP_DUR_Y - 6, 84, 54, 14, UI_WHITE);
  gfx->drawRoundRect(x, TRIP_DUR_Y - 6, 84, 54, 14, can ? UI_INK : UI_TRACK);
  gfx->setTextColor(can ? UI_INK : UI_TRACK);
  setSize(4);
  setCur(x + 30, TRIP_DUR_Y + 7);
  printT(l);
}

void renderTripSetup() {
  gfx->fillScreen(RGB565_BLACK);
  fillBackdrop(UI_BG_DAY);
  gfx->setTextColor(UI_INK);
  setSize(3);
  setCur(centerX(T(S_GM_TRIP), 3), 34);
  printT(T(S_GM_TRIP));
  if (!tripKnobHours) drawKnobFocus(CX - 156, TRIP_WIN_Y - 6, 312, TRIP_WIN_H + 12, 22, true);
  drawBiomeWindow(tripPlace, CX - 150, TRIP_WIN_Y, 300, TRIP_WIN_H);
  gfx->drawRoundRect(CX - 150, TRIP_WIN_Y, 300, TRIP_WIN_H, 18, UI_INK);
  if (!tripKnobHours) drawKnobFocus(CX - 156, TRIP_WIN_Y - 6, 312, TRIP_WIN_H + 12, 22, false);
  setSize(3);
  gfx->setTextColor(tripPlace > 0 ? UI_INK : UI_TRACK);
  setCur(CX - 194, TRIP_WIN_Y + TRIP_WIN_H / 2 - 11);
  printT("<");
  gfx->setTextColor(tripPlace < 5 ? UI_INK : UI_TRACK);
  setCur(CX + 178, TRIP_WIN_Y + TRIP_WIN_H / 2 - 11);
  printT(">");
  const char *place = T((StrId)(S_BIOME_0 + tripPlace));
  gfx->setTextColor(UI_INK);
  setCur(centerX(place, 3), TRIP_WIN_Y + TRIP_WIN_H + 14);
  printT(place);
  tripStepBtn(CX - 150, "-", tripLen > TRIP_MIN_HOURS);
  tripStepBtn(CX + 66, "+", tripLen < TRIP_MAX_HOURS);
  char d[8];
  snprintf(d, sizeof(d), "%u h", tripLen);
  if (tripKnobHours) drawKnobFocus(CX - 58, TRIP_DUR_Y - 8, 116, 58, 12, true);
  gfx->setTextColor(UI_INK);
  setSize(4);
  setCur(CX - textW(d, 4) / 2, TRIP_DUR_Y + 6);
  printT(d);
  if (tripKnobHours) drawKnobFocus(CX - 58, TRIP_DUR_Y - 8, 116, 58, 12, false);
  // when it comes back, and its chance of a stone
  struct tm back = {};
  char b[72] = "", st[24];
  if (pet.lastSeenEpoch && clockLocalTime(pet.lastSeenEpoch + tripLen * 3600UL, back))
    snprintf(b, sizeof(b), T(S_TRIP_BACK_FMT), (unsigned)back.tm_hour, (unsigned)back.tm_min);
  const uint8_t pct = tripStonePct(tripLen);
  if (pct >= 100) snprintf(st, sizeof(st), "%s", T(S_TRIP_STONE_SURE));
  else snprintf(st, sizeof(st), T(S_TRIP_STONE_FMT), pct);
  if (b[0]) strncat(b, "  ", sizeof(b) - strlen(b) - 1);
  strncat(b, st, sizeof(b) - strlen(b) - 1);
  const uint8_t bs = textW(b, 2) <= 400 ? 2 : 1;
  gfx->setTextColor(UI_INK);
  setSize(bs);
  setCur(centerX(b, bs), TRIP_DUR_Y + 60);
  printT(b);
  setSize(2);
  if (pet.canTrip()) {
    gfx->fillRoundRect(CX - 110, TRIP_GO_Y, 220, TRIP_GO_H, 16, UI_BTN_OK);
    gfx->setTextColor(UI_WHITE);
    setCur(centerX(T(S_TRIP_GO), 2), TRIP_GO_Y + 18);
    printT(T(S_TRIP_GO));
  } else {
    gfx->setTextColor(UI_TXT_BAD);
    setCur(centerX(T(S_TRIP_NOT_NOW), 2), TRIP_GO_Y + 18);
    printT(T(S_TRIP_NOT_NOW));
  }
  drawCloseButton(CX, TRIP_CLOSE_Y);
  flushUI();
}

void tripTap(int16_t x, int16_t y) {
  if (y < TRIP_WIN_Y - 8) {  // the title: back
    tripOpen = false;
    return;
  }
  if (y <= TRIP_WIN_Y + TRIP_WIN_H + 40) {  // the window, its arrows and its name: the knob turns the place
    if (x < CX - 60 && tripPlace > 0) tripPlace--;
    else if (x > CX + 60 && tripPlace < 5) tripPlace++;
    tripKnobHours = false;
    hapticPlay(HFX_TICK);
    return;
  }
  if (y >= TRIP_DUR_Y - 10 && y <= TRIP_DUR_Y + 54) {  // - hours +: the knob turns the hours
    if (x < CX - 60 && tripLen > TRIP_MIN_HOURS) tripLen--;
    else if (x > CX + 60 && tripLen < TRIP_MAX_HOURS) tripLen++;
    tripKnobHours = true;
    hapticPlay(HFX_TICK);
    return;
  }
  if (y > TRIP_GO_Y + TRIP_GO_H + 4) {  // the close button, and anywhere under GO
    tripOpen = false;
    hapticPlay(HFX_TICK);
    return;
  }
  if (y >= TRIP_GO_Y - 6 && abs(x - CX) <= 116) {
    if (pet.startTrip(tripPlace, tripLen)) {
      tripOpen = false;
      sfxPlay(SFX_PLAY);
      hapticPlay(HFX_HEART);
    } else {
      sfxPlay(SFX_DENY);
    }
  }
}

// While it is away: a signpost where it stood with where it went and when it
// comes back, and its tracks going off.
void drawAwaySign(uint32_t now) {
  (void)now;
  const int px = CX, gy = PET_GROUND;
  const uint16_t wood = C565(0x9a, 0x6a, 0x3c), dark = C565(0x6a, 0x46, 0x26);
  const char *place = T((StrId)(S_BIOME_0 + (pet.tripPlace % 6)));
  char back[40] = "";
  struct tm t = {};
  if (clockLocalTime(pet.tripBack, t)) snprintf(back, sizeof(back), T(S_TRIP_BACK_FMT), (unsigned)t.tm_hour, (unsigned)t.tm_min);
  setSize(2);
  int w = max(textW(place, 2), textW(back, 2)) + 28;
  if (w < 150) w = 150;
  gfx->fillRect(px - 5, gy - 110, 10, 112, dark);
  gfx->fillRoundRect(px - w / 2, gy - 150, w, 64, 8, wood);
  gfx->drawRoundRect(px - w / 2, gy - 150, w, 64, 8, dark);
  gfx->setTextColor(UI_WHITE);
  setCur(px - textW(place, 2) / 2, gy - 140);
  printT(place);
  setCur(px - textW(back, 2) / 2, gy - 114);
  printT(back);
  for (int k = 0; k < 4; k++) gfx->fillEllipse(px + 60 + k * 34, gy - 6 - (k % 2) * 8, 6, 3, dark);
}

// The trip's progress on the screen's rim, under the buttons, filling from left to right.
void drawTripArc() {
  const uint32_t len = pet.tripHours * 3600UL, start = pet.tripBack - len;
  float done = len && pet.lastSeenEpoch > start ? (float)(pet.lastSeenEpoch - start) / len : 0.0f;
  if (done > 1.0f) done = 1.0f;
  for (int k = 0; k <= 60; k++) {
    const float t = k / 60.0f, rad = (235.0f - 110.0f * t) * 0.0174533f;  // degrees from the top, clockwise
    const uint16_t c = t <= done ? C565(0x3a, 0x6f, 0xa0) : UI_TRACK;
    gfx->fillCircle(CX + (int)(sinf(rad) * 222), CY - (int)(cosf(rad) * 222), 3, c);
  }
}

// Home again: what it brought, until a tap.
void drawTripReport() {
  const TripLoot &l = pet.tripLoot;
  gfx->fillRoundRect(CX - 190, 104, 380, 252, 20, UI_WHITE);
  gfx->drawRoundRect(CX - 190, 104, 380, 252, 20, UI_INK);
  char b[64];
  snprintf(b, sizeof(b), T(S_TRIP_HOME_FMT), T((StrId)(S_BIOME_0 + (l.place % 6))));
  gfx->setTextColor(UI_INK);
  setSize(2);
  setCur(centerX(b, 2), 118);
  printT(b);
  if (l.stone >= 0 && l.stone < ST_COUNT) {
    drawMap(SPR_STONES[l.stone], 16, CX - 160, 148, 3, false);
    snprintf(b, sizeof(b), T(S_NEW_STONE_FMT), T((StrId)(S_STONE_FIRE + l.stone)));
    gfx->setTextColor(UI_TXT_OK);
    setCur(CX - 100, 164);
  } else {
    snprintf(b, sizeof(b), "%s", T(S_TRIP_NO_STONE));
    gfx->setTextColor(UI_MUTED);
    setCur(centerX(b, 2), 164);
  }
  printT(b);
  // who it met: the first in the line, the rest under it
  char rest[48] = "";
  for (int i = 1; i < 3; i++)
    if (l.seen[i] > 0) {
      if (rest[0]) strncat(rest, ", ", sizeof(rest) - strlen(rest) - 1);
      strncat(rest, dexName(l.seen[i]), sizeof(rest) - strlen(rest) - 1);
    }
  if (l.seen[0] > 0) {
    snprintf(b, sizeof(b), T(S_TRIP_SEEN_FMT), dexName(l.seen[0]));
    gfx->setTextColor(UI_INK);
    setCur(centerX(b, 2), 218);
    printT(b);
    setCur(centerX(rest, 2), 244);
    printT(rest);
  }
  if (l.trained) {
    snprintf(b, sizeof(b), T(S_SPE_GAIN_FMT), l.trained);
    gfx->setTextColor(UI_TXT_WARN);
    setCur(centerX(b, 2), 280);
    printT(b);
  }
  gfx->setTextColor(UI_MUTED);
  setCur(centerX(T(S_TAP_ON), 2), 318);
  printT(T(S_TAP_ON));
}

// The evolve button, with the stone it would use.
void drawStoneButton() {
  const int8_t st = pet.stoneToOffer();
  if (st < 0) return;
  const uint32_t now = millis();
  const int p = (int)(5 * sinf(now * 0.006f));
  const int x = EVO_BTN_X - p, y = EVO_BTN_Y - p, w = EVO_BTN_W + 2 * p, h = EVO_BTN_H + 2 * p;
  // white with a ring in the stone's colour: red read as a warning
  static const uint16_t RING[5] = { C565(0xf5, 0x86, 0x3d), 0x4C98, C565(0xe8, 0xb8, 0x20), UI_BAR_OK, C565(0x9a, 0xa0, 0xb0) };
  gfx->fillRoundRect(x, y, w, h, 18, UI_WHITE);
  for (int k = 0; k < 4; k++) gfx->drawRoundRect(x + k, y + k, w - 2 * k, h - 2 * k, 18 - k, RING[st]);
  drawMap(SPR_STONES[st], 16, x + 14, y + h / 2 - 24, 3, false);
  gfx->setTextColor(UI_INK);
  setSize(2);
  setCur(x + 72, y + h / 2 - 18);
  printT(T(S_USE_STONE));
  setCur(x + 72, y + h / 2 + 4);
  printT(pet.speciesId == DEX_EEVEE ? "?" : T((StrId)(S_STONE_FIRE + st)));
}

// Eevee's stones, in the order of its branches (Vaporeon, Jolteon, Flareon).
#define STONE_PICK_Y 254
static int stonePickAt(int16_t x, int16_t y) {
  if (y < STONE_PICK_Y - 6 || y > STONE_PICK_Y + 64) return -1;
  for (int i = 0; i < 3; i++)
    if (abs(x - (CX - 120 + i * 120)) <= 42) return pet.stones[EEVEE_STONES[i]] ? i : -2;
  return -1;
}

void drawStonePicker() {
  const uint32_t now = millis();
  gfx->fillRoundRect(CX - 196, 118, 392, 236, 20, UI_WHITE);
  gfx->drawRoundRect(CX - 196, 118, 392, 236, 20, UI_INK);
  gfx->setTextColor(UI_INK);
  setSize(2);
  setCur(centerX(T(S_WHICH_STONE), 2), 134);
  printT(T(S_WHICH_STONE));
  for (int i = 0; i < 3; i++) {
    const int x = CX - 120 + i * 120;
    const bool have = pet.stones[EEVEE_STONES[i]] > 0, sel = knobSel == i;
    if (miniPmd[i].loaded) drawPmdActM(miniPmd[i], PMD_IDLE, x, 240, now, true, !have, 2);
    if (sel) drawKnobFocus(x - 40, STONE_PICK_Y - 4, 80, 66, 12, true);
    gfx->fillRoundRect(x - 36, STONE_PICK_Y, 72, 58, 10, sel ? UI_BAR_OK : have ? UI_BG_DAY : UI_TRACK);
    drawMap(SPR_STONES[EEVEE_STONES[i]], 16, x - 24, STONE_PICK_Y + 5, 3, !have);
    if (sel) drawKnobFocus(x - 40, STONE_PICK_Y - 4, 80, 66, 12, false);
  }
  if (knobSel >= 0) {
    const char *n = dexName(stoneEvolution(DEX_EEVEE, EEVEE_STONES[knobSel]));
    gfx->setTextColor(UI_TXT_OK);
    setSize(2);
    setCur(centerX(n, 2), 322);
    printT(n);
  }
}

// The card's bag: each stone and how many, the ones its species takes in green.
// A wait in play minutes, short and the same in every language: "2d 5h",
// "5h 20m" or "40m".
static void fmtLeft(uint32_t m, char *out, size_t cap) {
  if (m >= 1440) snprintf(out, cap, "%ud %uh", (unsigned)(m / 1440), (unsigned)(m % 1440 / 60));
  else if (m >= 60) snprintf(out, cap, "%uh %um", (unsigned)(m / 60), (unsigned)(m % 60));
  else snprintf(out, cap, "%um", (unsigned)m);
}

void renderCardBag() {
  gfx->setTextColor(UI_INK);
  setSize(3);
  setCur(centerX(T(S_BAG), 3), 48);
  printT(T(S_BAG));
  int8_t fits = -1;
  for (int i = 0; i < ST_COUNT; i++) {
    const int x = CX - 2 * 76 + i * 76, y = 118;
    const bool have = pet.stones[i] > 0, fit = !pet.isEgg() && stoneEvolution(pet.speciesId, i);
    if (fit && fits < 0) fits = (int8_t)i;
    gfx->fillRoundRect(x - 34, y - 6, 68, 104, 12, fit ? UI_BTN_OK : (have ? UI_WHITE : UI_TRACK));
    drawMap(SPR_STONES[i], 16, x - 24, y, 3, !have);
    char n[6];
    snprintf(n, sizeof(n), "x%u", pet.stones[i]);
    gfx->setTextColor(fit ? UI_WHITE : (have ? UI_INK : UI_MUTED));
    setSize(2);
    setCur(x - textW(n, 2) / 2, y + 62);
    printT(n);
  }
  char b[48];
  setSize(2);
  if (fits >= 0) {
    gfx->setTextColor(UI_INK);
    setCur(centerX(T((StrId)(S_STONE_FIRE + fits)), 2), 238);
    printT(T((StrId)(S_STONE_FIRE + fits)));
    snprintf(b, sizeof(b), T(S_STONE_FITS_FMT), pet.nick[0] ? pet.nick : dexName(pet.speciesId));
    gfx->setTextColor(UI_TXT_OK);
    setCur(centerX(b, 2), 266);
    printT(b);
  }
  // when its own stone works: the level it asks for, or the time its stage still
  // needs; or that it takes none
  if (fits >= 0 && !pet.isEgg()) {
    const uint32_t lvAt = (uint32_t)(STONE_MIN_LEVEL - 1) * MINUTES_PER_LEVEL;
    const uint32_t byLevel = pet.ageMinutes >= lvAt ? 0 : lvAt - pet.ageMinutes,
                   byStage = pet.stageLeftMinutes(STONE_STAGE_MINUTES);
    const uint32_t left = byLevel > byStage ? byLevel : byStage;
    if (left) {
      char t[16];
      fmtLeft(left, t, sizeof(t));
      snprintf(b, sizeof(b), T(S_STONE_WAIT_FMT), t);
    } else {
      snprintf(b, sizeof(b), T(S_STONE_HINT_FMT), STONE_MIN_LEVEL);
    }
  } else if (pet.isEgg()) {
    snprintf(b, sizeof(b), T(S_STONE_HINT_FMT), STONE_MIN_LEVEL);
  } else {
    snprintf(b, sizeof(b), T(S_STONE_NONE_FMT), pet.nick[0] ? pet.nick : dexName(pet.speciesId));
  }
  const uint8_t sz = textW(b, 2) <= 400 ? 2 : 1;
  gfx->setTextColor(UI_MUTED);
  setSize(sz);
  setCur(centerX(b, sz), 296);
  printT(b);
}

// ---- balloon

#define BL_X (CX - 60)  // where the balloon flies: things come from the right

static void stepBalloon(uint32_t now, uint32_t dt) {
  const uint32_t el = now - miniT0;
#if HAS_MIC
  const float blow = micDet.blow();
#else
  const float blow = 0.0f;
#endif
  balloon::step(blY, blV, blow, dt > 100 ? 100 : dt);
  if ((int32_t)(now - blNext) >= 0) {
    for (BalloonThing &b : blThings)
      if (!b.live) {
        b.kind = balloon::kindOf((uint32_t)random(0x7FFFFFFF), el);
        b.y = balloon::rowY((uint32_t)random(0x7FFFFFFF));
        b.x = LCD_WIDTH + 30;
        b.live = true;
        break;
      }
    blNext = now + balloon::gapMs(el);
  }
  const float sp = balloon::speed(el) * dt / 1000.0f;
  for (BalloonThing &b : blThings) {
    if (!b.live) continue;
    b.x -= sp;
    if (b.x < -30) {
      b.live = false;
    } else if (balloon::touches(BL_X, blY, b.x, b.y)) {
      b.live = false;
      // no sounds here: the microphones would take them for a blow
      if (b.kind == balloon::STAR) {
        miniScore++;
        blStarUntil = now + 300;
        hapticPlay(HFX_TICK);
      } else {
        if (blLives) blLives--;
        blHurtUntil = now + 700;
        hapticPlay(HFX_HATCH);
      }
    }
  }
  if (!blLives || el >= balloon::kRoundMs) miniFinish(miniScore, balloon::effort(miniScore), 0, now);
}

static void renderBalloon(uint32_t now) {
  const bool night = sceneHour() < 6 || sceneHour() >= 20;
  const uint16_t ink = night ? UI_INK_NIGHT : UI_INK;
  gfx->fillScreen(night ? C565(0x2a, 0x34, 0x5c) : C565(0xa8, 0xd8, 0xf0));
  drawClouds(now, night ? C565(0x4a, 0x54, 0x7c) : UI_WHITE);
  const int bx = BL_X, by = (int)blY;
#if HAS_MIC
  if (micDet.blow() > 0.1f)  // the air from below
    for (int k = 0; k < 4; k++) {
      const int wx = bx - 45 + k * 30, wy = by + balloon::kHangBottom + 6 + (int)((now / 40 + k * 9) % 24);
      gfx->drawFastVLine(wx, wy, 26, UI_WHITE);
      gfx->drawFastVLine(wx + 1, wy, 26, UI_WHITE);
    }
#endif
  gfx->drawLine(bx, by + 46, bx, by + 100, ink);
  const bool hurt = timeLeft(blHurtUntil);
  gfx->fillCircle(bx, by, 46, hurt && (now / 100) % 2 ? UI_WHITE : C565(0xf0, 0x8a, 0xa4));
  gfx->fillCircle(bx - 16, by - 18, 10, C565(0xff, 0xc8, 0xd8));
  gfx->fillTriangle(bx - 6, by + 52, bx + 6, by + 52, bx, by + 44, C565(0xc7, 0x5f, 0x80));
  if (pmd.loaded) {
    uint8_t act = hurt && pmd.has(PMD_HURT) ? PMD_HURT : timeLeft(blStarUntil) && pmd.has(PMD_EAT) ? PMD_EAT : PMD_IDLE;
    drawPmdAct(act, bx, by + (int)balloon::kHangBottom, now, true, false, 3);
  }
  for (const BalloonThing &b : blThings) {
    if (!b.live) continue;
    const int x = (int)b.x, y = (int)b.y;
    if (b.kind == balloon::STAR) {
      gfx->fillCircle(x, y, 6, UI_BAR_WARN);
      gfx->drawFastHLine(x - 12, y, 25, UI_BAR_WARN);
      gfx->drawFastVLine(x, y - 12, 25, UI_BAR_WARN);
    } else {
      const bool up = (now / 160) % 2;
      gfx->fillEllipse(x, y, 16, 8, ink);
      gfx->fillTriangle(x - 10, y, x + 6, y, x - 2, up ? y - 18 : y + 16, ink);
      gfx->fillTriangle(x - 16, y - 2, x - 26, y - 6, x - 26, y + 2, ink);  // the beak, to the left
    }
  }
  char s[8];
  snprintf(s, sizeof(s), "%u", miniScore);
  gfx->setTextColor(ink);
  setSize(3);
  setCur(centerX(s, 3), 22);
  printT(s);
  for (int i = 0; i < balloon::kLives; i++) {
    drawLife(CX - 30 + i * 30, 62, i < blLives);
  }
  // how hard the player blows, on the right
  const int mx = LCD_WIDTH - 66, my0 = 150, mh = 170;
#if HAS_MIC
  const int fill = (int)((mh - 8) * micDet.blow());
#else
  const int fill = 0;
#endif
  gfx->fillRoundRect(mx, my0, 22, mh, 11, UI_WHITE);
  gfx->drawRoundRect(mx, my0, 22, mh, 11, ink);
  if (fill > 4) gfx->fillRoundRect(mx + 4, my0 + mh - 4 - fill, 14, fill, 7, UI_BAR_OK);
  gfx->setTextColor(ink);
  setSize(1);
  setCur(mx + 11 - textW(T(S_BLOW), 1) / 2, my0 + mh + 8);
  printT(T(S_BLOW));
  if (now - miniT0 < 4000) {
    setSize(2);
    setCur(centerX(T(S_BALLOON_HINT), 2), 96);
    printT(T(S_BALLOON_HINT));
  }
}
#endif

#if HAS_MIC
// ---------- the microphones' reactions ----------

// Nothing else on top of the scene: the main screen as it is.
static bool mainScreenShown() {
  if (pet.awaitingStarter() || galleryOpen || gameOpen || sackOpen || kbOpen || clockOpen || cardOpen) return false;
#if HAS_SHIELD_GAME
  if (shieldOpen) return false;
#endif
#if HAS_GAME_MENU
  if (miniGame >= 0 || tripOpen || stonePick || gameMenuUntil || pet.tripReport) return false;
#endif
#if HAS_ENCOUNTERS
  if (battleOpen) return false;
#endif
#if HAS_DESK_CLOCK
  if (deskClockShown()) return false;
#endif
  return !choiceKind && !confirmUntil && !feedMenuUntil;
}

// Listens while the pet can react (awake on the main screen, or the balloon
// game) and turns the sound into what it does: a double clap, a dance, the candles.
void micTick(uint32_t now) {
  const bool looking = !screenOff && dimStage == DIM_AWAKE && !screenIsLocked();
  const bool game = miniGame == MG_BALLOON && !miniOverUntil;
  const bool scene = mainScreenShown() && !pet.isEgg() && !pet.sleeping && !pet.away() && !pet.ceremony &&
                     !pet.evolving();
  micSetActive(looking && (game || scene));
  if (!micActive()) {
    micDet = micdet::Detector();
    dancing = false;
    return;
  }
  // a detent or a tap clicks as loud as a clap
  const auto recent = [now](uint32_t t) { return (int32_t)(now - t) < (int32_t)micdet::kInputMuteMs; };
  const bool handled = recent(knobLastMoveMs()) || recent(touchAt);
  micdet::Window w;
  while (micTake(w)) {
    if (audioPlaying() || hapticBusy() || handled) {  // its own sounds are not the room's
      micDet.hold();
      continue;
    }
    const micdet::Event ev = micDet.feed(w);
    if (game) continue;  // the balloon reads the level itself
    if (ev == micdet::EV_BLOW && pet.birthdayDue()) {
      if (pet.blowCandles()) {
        bdayDoneUntil = now + 5000;
        sfxPlay(SFX_MEDAL);
        hapticPlay(HFX_HEART);
      }
    } else if (ev == micdet::EV_CLAP) {
      clapUntil = now + 2500;
      if (!lastClapJoy || now - lastClapJoy > 10000) {  // joy now and then, not per clap
        lastClapJoy = now;
        pet.caress();
      }
      hapticPlay(HFX_HEART);
    } else if (ev == micdet::EV_MUSIC_ON) {
      dancing = true;
      danceCounted = false;
      danceSince = now;
    } else if (ev == micdet::EV_MUSIC_OFF) {
      dancing = false;
    }
  }
  if (dancing && !danceCounted && now - danceSince > 4000) {
    danceCounted = true;
    if (pet.danceReward()) danceTagUntil = now + 4000;
  }
}

static void drawCake(int cx, int top, bool lit, uint16_t candles) {
  const uint16_t cream = C565(0xff, 0xf4, 0xe0), pink = C565(0xf0, 0x8a, 0xa4), base = C565(0xb0, 0x7a, 0x45);
  gfx->fillRoundRect(cx - 56, top + 28, 112, 36, 6, base);
  gfx->fillRoundRect(cx - 56, top + 22, 112, 16, 6, cream);
  for (int k = 0; k < 6; k++) gfx->fillCircle(cx - 46 + k * 18, top + 38, 5, cream);
  gfx->fillRoundRect(cx - 40, top, 80, 26, 6, pink);
  gfx->fillRoundRect(cx - 40, top - 4, 80, 10, 5, cream);
  const int n = candles < 1 ? 1 : candles > 5 ? 5 : candles, step = 16;
  for (int k = 0; k < n; k++) {
    const int x = cx - (n - 1) * step / 2 + k * step;
    gfx->fillRect(x - 3, top - 28, 6, 24, k % 2 ? UI_BAR_OK : C565(0x7c, 0xc4, 0xea));
    if (lit) {
      const int f = (int)((millis() / 120 + k) % 3);  // the flame flickers
      gfx->fillTriangle(x - 5, top - 30, x + 5, top - 30, x, top - 46 - f, UI_BAR_WARN);
      gfx->fillCircle(x, top - 33, 4, C565(0xff, 0xd9, 0x5e));
    } else {
      for (int s = 0; s < 3; s++) gfx->fillCircle(x + (s % 2 ? 3 : -3), top - 36 - s * 10, 3, UI_TRACK);
    }
  }
}

static void drawPill(const char *t, int y, uint16_t col) {
  setSize(2);
  const int w = textW(t, 2) + 32;
  gfx->fillRoundRect(CX - w / 2, y, w, 40, 14, UI_WHITE);
  gfx->drawRoundRect(CX - w / 2, y, w, 40, 14, UI_INK);
  gfx->setTextColor(col);
  setCur(CX - textW(t, 2) / 2, y + 12);
  printT(t);
}

// Behind the pet: the dance's lights and the birthday cake.
void drawMicBehind(uint32_t now) {
  if (dancing) {
    static const uint16_t LIGHTS[3] = { C565(0xf0, 0x8a, 0xa4), C565(0x7c, 0xc4, 0xea), C565(0xff, 0xd9, 0x5e) };
    for (int k = 0; k < 3; k++) {
      const int bx = CX - 140 + k * 140, sway = (int)(40 * sinf(now * 0.002f + k * 2.1f));
      const uint16_t c = LIGHTS[(k + now / 700) % 3];
      gfx->drawLine(bx, 110, (int)beh.x - 60 + k * 60 + sway, PET_GROUND, c);
      gfx->drawLine(bx + 1, 110, (int)beh.x - 59 + k * 60 + sway, PET_GROUND, c);
    }
  }
  const bool done = timeLeft(bdayDoneUntil);
  if (done || (micActive() && pet.birthdayDue()))
    drawCake(beh.x < CX ? CX + 100 : CX - 100, PET_GROUND - 62, !done, pet.ageDays());
}

// In front of it: the "!" and the rings of a clap, the notes, and the banners.
void drawMicFront(uint32_t now) {
  const int x = (int)beh.x;
  if (timeLeft(clapUntil)) {  // a "!" by its head, clear of the header
    const int bx = x + 62, by = PET_GROUND - 196;
    gfx->fillRoundRect(bx - 22, by, 44, 54, 12, UI_WHITE);
    gfx->drawRoundRect(bx - 22, by, 44, 54, 12, UI_INK);
    gfx->fillTriangle(bx - 16, by + 46, bx - 2, by + 53, bx - 30, by + 70, UI_WHITE);
    gfx->setTextColor(UI_TXT_BAD);
    setSize(4);
    setCur(bx - 11, by + 10);
    printT("!");
    const int grow = (int)((2500 - timeLeft(clapUntil)) / 40);
    for (int k = 0; k < 3; k++) {
      const int r = 20 + k * 22 + grow % 22;
      for (int a = -50; a <= 50; a += 3) {
        const float rad = a * 0.0174533f;
        gfx->fillCircle(LCD_WIDTH - 40 - (int)(cosf(rad) * r), 200 + (int)(sinf(rad) * r), 2, UI_WHITE);
      }
    }
    drawHeart(x - 70, PET_GROUND - 120, 12, UI_BAR_BAD);
    drawHeart(x + 74, PET_GROUND - 150, 9, UI_BAR_BAD);
  }
  if (dancing) {
    static const uint16_t NOTES[3] = { C565(0xf0, 0x8a, 0xa4), C565(0x7c, 0xc4, 0xea), C565(0xff, 0xd9, 0x5e) };
    for (int k = 0; k < 4; k++) {
      const int rise = (int)((now / 18 + k * 55) % 220);
      const int nx = x + (k % 2 ? 70 : -80) + (int)(10 * sinf(now * 0.004f + k)), ny = PET_GROUND - 60 - rise;
      const uint16_t c = NOTES[k % 3];
      gfx->fillEllipse(nx, ny, 7, 5, c);
      gfx->fillRect(nx + 5, ny - 26, 3, 26, c);
      gfx->fillTriangle(nx + 7, ny - 26, nx + 7, ny - 16, nx + 17, ny - 14, c);
    }
  }
  if (timeLeft(danceTagUntil)) {
    char b[24];
    snprintf(b, sizeof(b), T(S_DANCE_FMT), pet.dancesToday(), DANCE_PER_DAY);
    drawPill(b, 268, UI_BAR_OK);
  }
  if (timeLeft(bdayDoneUntil)) {
    static const uint16_t CONF[4] = { C565(0xf0, 0x8a, 0xa4), C565(0x7c, 0xc4, 0xea), C565(0xff, 0xd9, 0x5e),
                                      C565(0x58, 0xb8, 0x68) };
    const int fall = (int)((5000 - timeLeft(bdayDoneUntil)) / 25);
    for (int k = 0; k < 40; k++) {
      const int cx = 60 + (k * 97) % 346, cy = 110 + ((k * 53) % 170 + fall) % 190;
      gfx->fillRect(cx, cy, 6, 4 + (k % 3) * 2, CONF[k % 4]);
    }
    drawPill(T(S_BDAY_GIFT), 120, UI_BAR_OK);
  } else if (micActive() && pet.birthdayDue()) {
    drawPill(T(S_BLOW_CANDLES), 120, UI_BAR_BAD);
  }
}
#endif

// ---------- ficha del bicho (deslizar vertical) ----------

// x donde arrancan las barras de la ficha. Estaba fijo en 150, que daba de sobra
// para etiquetas latinas de 3 caracteres pero no para las japonesas, mas anchas:
// こうげき se metia dentro de la barra. Se calcula a partir de la etiqueta mas
// larga para que las cuatro barras sigan alineadas en cualquier idioma, con el
// valor original como suelo (asi en los idiomas latinos no cambia nada).
// Requiere tener ya puesto el tamano de texto 2, porque textW() lo necesita.
static int statBarX() {
  const StrId ids[] = { S_STAT_ATK, S_STAT_DEF, S_STAT_SPE, S_STAT_WGT, S_VIN };
  int ancho = 0;
  for (StrId id : ids) {
    int w = textW(T(id), 2);
    if (w > ancho) ancho = w;
  }
  int x = 96 + UI_DX + ancho + 12;   // 12 px de aire entre etiqueta y barra
  return x < 150 + UI_DX ? 150 + UI_DX : x;
}

void drawCardStat(int y, const char *label, uint16_t val, uint16_t maxBar, uint16_t color) {
  gfx->setTextColor(UI_INK);
  setSize(2);
  setCur(96 + UI_DX, y);
  printT(label);
  char num[8];
  snprintf(num, sizeof(num), "%u", val);
  setCur(330 + UI_DX, y);
  printT(num);
  int bx = statBarX();
  int bw = 310 + UI_DX - bx;   // la barra siempre acaba en 310, dejando aire hasta el numero
  int fw = (int)val * bw / maxBar;
  if (fw > bw) fw = bw;
  gfx->fillRoundRect(bx, y + 2, bw, 11, 3, UI_TRACK);
  if (fw > 2) gfx->fillRoundRect(bx, y + 2, fw, 11, 3, color);
}

// ---------- ajuste de fecha y hora en pantalla (deslizar abajo) ----------
// El usuario pone su fecha y hora LOCALES. Sin zona horaria (lo normal) se usan
// tal cual, como siempre; con una zona puesta (TZ) se convierten a UTC con mktime.
// No aplica envejecimiento, y si cambia el dia el calendario de cuidados se mueve
// con el, para que corregir una fecha equivocada no rompa la racha.

void openClock() {
  uint32_t e = pet.lastSeenEpoch ? pet.lastSeenEpoch : rtcEpoch();
  clockEditFields(e, clockF);
  clockOpen = true;
  clockEdit = false;
  clockDirty = false;
#if HAS_SAVE_BACKUP
  bkPanel = false;
#endif
}

void applyClock() {
  uint32_t base = pet.lastSeenEpoch ? pet.lastSeenEpoch : rtcEpoch();
  uint32_t e = clockEditEpoch(clockF);
  uint32_t was = clockLocalDay(base), now = clockLocalDay(e);
  if (was && now) pet.shiftCalendar((int32_t)(now - was));
  rtcSetEpoch(e);
  pet.setClock(e);
}

// The clock screen's layout. The selected field has a highlight behind it, and
// the two big buttons under the date change it; the knob turns it too.
#define CLOCK_TIME_Y 100   // HH:MM, size 7
#define CLOCK_DATE_Y 178   // DD/MM/YYYY, size 4
#define CLOCK_BTN_Y 220    // - and +
#define CLOCK_BTN_W 96
#define CLOCK_BTN_H 58
#define CLOCK_OK_Y 300     // cancel | OK
#define CLOCK_OK_H 48

// Where each field's digits are: x, y, w, h of its highlight.
static void clockFieldBox(uint8_t f, int &x, int &y, int &w, int &h) {
  switch (f) {
    case CF_HOUR: x = CX - 113; y = CLOCK_TIME_Y - 8; w = 100; h = 72; break;
    case CF_MIN: x = CX + 13; y = CLOCK_TIME_Y - 8; w = 100; h = 72; break;
    case CF_DAY: x = CX - 128; y = CLOCK_DATE_Y - 8; w = 64; h = 44; break;
    case CF_MON: x = CX - 56; y = CLOCK_DATE_Y - 8; w = 64; h = 44; break;
    default: x = CX + 16; y = CLOCK_DATE_Y - 8; w = 112; h = 44; break;
  }
}

static const StrId CLOCK_FIELD_NAME[CF_COUNT] = { S_HOUR, S_MIN, S_DAY, S_MONTH, S_YEAR };

void drawClockBtn(int x, int y, const char *l) {
  gfx->fillRoundRect(x, y, CLOCK_BTN_W, CLOCK_BTN_H, 14, UI_WHITE);
  gfx->drawRoundRect(x, y, CLOCK_BTN_W, CLOCK_BTN_H, 14, UI_INK);
  gfx->setTextColor(UI_INK);
  setSize(4);
  setCur(x + (CLOCK_BTN_W - 24) / 2, y + 15);
  printT(l);
}

static const char *const LANG_CODES[LANG_COUNT] = { "ES", "EN", "FR", "DE", "IT", "PT", "JA", "KO", "NL" };

// tres barras crecientes (brillo, volumen); las `lit` primeras van rellenas
static void drawLevelBars(int x, int pillY, int lit) {
  for (int i = 0; i < 3; i++) {
    int bh = 8 + i * 5, bx = x + i * 14, by = pillY + PILL_H / 2 + 9 - bh;  // bottoms aligned, centred as a group
    if (i < lit) gfx->fillRect(bx, by, 9, bh, UI_BAR_OK);
    gfx->drawRect(bx, by, 9, bh, UI_INK);
  }
}

// X de 3 px de grueso: sonido o vibracion apagados
static void drawOffMark(int xx, int sy) {
  for (int d = -1; d <= 1; d++) {
    gfx->drawLine(xx - 7 + d, sy - 7, xx + 7 + d, sy + 7, UI_BAR_BAD);
    gfx->drawLine(xx - 7 + d, sy + 7, xx + 7 + d, sy - 7, UI_BAR_BAD);
  }
}

// A cross, 3 px thick, in ink.
static void drawCross(int cx, int cy, int r) {
  for (int d = -1; d <= 1; d++) {
    gfx->drawLine(cx - r + d, cy - r, cx + r + d, cy + r, UI_INK);
    gfx->drawLine(cx - r + d, cy + r, cx + r + d, cy - r, UI_INK);
  }
}

// The round close button of the full-screen panels (card, Pokedex, backup). It
// replaced a line of faint text ("tap: back") that few read; the tap areas that
// close the panels stay as they were, the button only shows where to tap.
#define CLOSE_R 20
static void drawCloseButton(int cx, int cy) {
  gfx->fillCircle(cx, cy, CLOSE_R, UI_WHITE);
  gfx->drawCircle(cx, cy, CLOSE_R, UI_INK);
  gfx->drawCircle(cx, cy, CLOSE_R - 1, UI_INK);
  drawCross(cx, cy, 7);
}

#if HAS_SAVE_BACKUP
#define BK_COPY_Y 236  // the two buttons of the backup panel
#define BK_RESTORE_Y 302
#define BK_BTN_H 54

static void drawBackupBtn(int y, const char *label, uint16_t fill) {
  gfx->fillRoundRect(CX - 140, y, 280, BK_BTN_H, 14, fill);
  gfx->setTextColor(fill == UI_TRACK ? UI_MUTED : fill == UI_BAR_WARN ? UI_INK : UI_WHITE);  // greyed: still readable; ink on orange
  setSize(2);
  setCur(centerX(label, 2), y + 19);
  printT(label);
}

// The backup panel, over the settings: whose the newest copy is and when it
// was made, a button to make one now and one to restore it (tapped twice).
static void renderBackupPanel() {
  gfx->fillScreen(RGB565_BLACK);
  fillBackdrop(UI_BG_DAY);
  gfx->setTextColor(UI_INK);
  // the title lower than other screens' so a long one clears the round edge
  setSize(textW(T(S_BACKUP), 3) <= 340 ? 3 : 2);
  setCur(centerX(T(S_BACKUP), textW(T(S_BACKUP), 3) <= 340 ? 3 : 2), 88);
  printT(T(S_BACKUP));
  char l[48];
  if (bkInfo) {
    snprintf(l, sizeof(l), T(S_NAME_FMT), "", bkNick[0] ? bkNick : dexName(bkDex), bkLv);
    gfx->setTextColor(DEX_TBL[bkDex].accent);
    setSize(3);
    setCur(centerX(l, 3), 138);
    printT(l);
    struct tm t = {};
    if (bkWhen && clockLocalTime(bkWhen, t)) {
      dateLabel(l, sizeof(l), t.tm_wday, t.tm_mon + 1, t.tm_mday);
      const size_t n = strlen(l);
      snprintf(l + n, sizeof(l) - n, "  %02d:%02d", t.tm_hour, t.tm_min);
      gfx->setTextColor(UI_INK);
      setSize(2);
      setCur(centerX(l, 2), 178);
      printT(l);
    }
  } else {
    gfx->setTextColor(UI_MUTED);
    setSize(2);
    setCur(centerX(T(S_NO_BACKUP), 2), 150);
    printT(T(S_NO_BACKUP));
  }
  if (bkNote) {
    const char *n = T(bkNote == 1 ? S_BACKUP_DONE : S_BACKUP_FAIL);
    gfx->setTextColor(bkNote == 1 ? UI_TXT_OK : UI_TXT_BAD);
    setSize(2);
    setCur(centerX(n, 2), 206);
    printT(n);
  }
  drawBackupBtn(BK_COPY_Y, T(S_BACKUP_NOW), UI_BTN_OK);
  drawBackupBtn(BK_RESTORE_Y, T(bkConfirm ? S_SURE : S_RESTORE), !bkInfo ? UI_TRACK : bkConfirm ? UI_BTN_BAD : UI_BAR_WARN);
  drawCloseButton(CX, 400);
  flushUI();
}

static void backupPanelTap(int16_t x, int16_t y) {
  (void)x;
  if (y >= BK_COPY_Y - 6 && y < BK_COPY_Y + BK_BTN_H + 6) {
    hapticPlay(HFX_TICK);
    bkConfirm = false;
    bkNote = backupNow() ? 1 : 2;
    sfxPlay(bkNote == 1 ? SFX_MEDAL : SFX_DENY);
    return;
  }
  if (y >= BK_RESTORE_Y - 4 && y < BK_RESTORE_Y + BK_BTN_H + 10) {
    if (!bkInfo) return;
    hapticPlay(HFX_TICK);
    if (!bkConfirm) {
      bkConfirm = true;
      return;
    }
    bkConfirm = false;
    if (backupRestore(0)) {
      sfxPlay(SFX_HATCH);
      bkPanel = false;
      clockOpen = false;  // back to the scene, with the pet that came back
    } else {
      bkNote = 2;
      sfxPlay(SFX_DENY);
    }
    return;
  }
  bkPanel = false;  // anywhere else: back to the settings
  bkConfirm = false;
}
#endif

// The settings page: four tiles (sound, vibration, brightness, language), then
// the date and time and the backup as rows that open their own screens.
static void settingsItemRect(int i, int &x, int &y, int &w, int &h) {
  if (i < 4) {
    x = i % 2 ? CX + 5 : CX - 155;
    y = SET_TILE_Y + (i / 2) * (SET_TILE_H + 10);
    w = 150;
    h = SET_TILE_H;
  } else {
    x = CX - 155;
    y = SET_ROW_Y + (i - 4) * (SET_ROW_H + 10);
    w = 310;
    h = SET_ROW_H;
  }
}

static void renderSettingsHome() {
  gfx->fillScreen(RGB565_BLACK);
  fillBackdrop(UI_BG_DAY);
  drawBattery(0);
  const uint8_t ts = textW(T(S_SETTINGS), 3) <= 250 ? 3 : 2;
  gfx->setTextColor(UI_INK);
  setSize(ts);
  setCur(centerX(T(S_SETTINGS), ts), ts == 3 ? 44 : 50);
  printT(T(S_SETTINGS));
  for (int i = 0; i < SET_ITEMS; i++) {
    if (!settingsItemShown(i)) continue;
    int x, y, w, h;
    settingsItemRect(i, x, y, w, h);
    if (knobSel == i) drawKnobFocus(x - 3, y - 3, w + 6, h + 6, 16, true);
    gfx->fillRoundRect(x, y, w, h, 14, UI_WHITE);
    gfx->drawRoundRect(x, y, w, h, 14, UI_INK);
    const int ix = x + 34, iy = y + h / 2;
    gfx->setTextColor(UI_INK);
    if (i == 0) {  // a speaker
      gfx->fillRect(ix - 12, iy - 6, 8, 12, UI_INK);
      gfx->fillTriangle(ix - 6, iy, ix + 8, iy - 14, ix + 8, iy + 14, UI_INK);
      if (audioEnabled()) drawLevelBars(x + 96, y + 12, VOL_LEVELS - audioVolume());
      else drawOffMark(x + 108, iy);
    } else if (i == 1) {  // a buzzing phone
      gfx->drawRoundRect(ix - 8, iy - 14, 16, 28, 4, UI_INK);
      gfx->drawRoundRect(ix - 7, iy - 13, 14, 26, 3, UI_INK);
      gfx->fillRect(ix - 2, iy + 8, 4, 2, UI_INK);
      for (int s = -1; s <= 1; s += 2) {
        gfx->drawLine(ix + s * 14, iy - 6, ix + s * 14, iy + 6, UI_INK);
        gfx->drawLine(ix + s * 18, iy - 3, ix + s * 18, iy + 3, UI_INK);
      }
      if (hapticLevel()) drawLevelBars(x + 96, y + 12, hapticLevel());
      else drawOffMark(x + 108, iy);
    } else if (i == 2) {  // the sun
      gfx->fillCircle(ix, iy, 7, UI_INK);
      for (int k = 0; k < 8; k++) {
        const float a = k * 0.785f;
        gfx->drawLine(ix + (int)(11 * cosf(a)), iy + (int)(11 * sinf(a)), ix + (int)(16 * cosf(a)), iy + (int)(16 * sinf(a)), UI_INK);
      }
      drawLevelBars(x + 96, y + 12, BRIGHT_LEVELS - userDim);
    } else if (i == 3) {  // the language's code
      char lp[8];
      snprintf(lp, sizeof(lp), "%s >", LANG_CODES[gLang]);
      setSize(3);
      setCur(x + (w - textW(lp, 3)) / 2, y + 22);
      printT(lp);
    } else {  // a row: its name, and the time for the date and time
      const char *t = T(i == 4 ? S_SET_TIME : S_BACKUP_LINK);
      char hm[12] = "";
      if (i == 4) snprintf(hm, sizeof(hm), "%02d:%02d >", clockF.hour, clockF.min);
      setSize(2);
      const bool fits = textW(t, 2) + textW(hm, 2) + 44 <= w;
      setCur(fits && hm[0] ? x + 14 : x + (w - textW(t, 2)) / 2, y + 17);
      printT(t);
      if (fits && hm[0]) {
        setCur(x + w - 14 - textW(hm, 2), y + 17);
        printT(hm);
      }
    }
    if (knobSel == i) drawKnobFocus(x - 3, y - 3, w + 6, h + 6, 16, false);
  }
  drawCloseButton(CX, SET_CLOSE_Y);
  char ver[20];
  snprintf(ver, sizeof(ver), "TamaPoke v%s", FW_VERSION);
  gfx->setTextColor(UI_MUTED);
  setSize(1);
  setCur(centerX(ver, 1), SET_CLOSE_Y + 32);
  printT(ver);
  flushUI();
}

void renderClock() {
#if HAS_SAVE_BACKUP
  if (bkPanel) {
    renderBackupPanel();
    return;
  }
#endif
  if (!clockEdit) {
    renderSettingsHome();
    return;
  }
  gfx->fillScreen(RGB565_BLACK);
  fillBackdrop(UI_BG_DAY);
  drawBattery(0);
  gfx->setTextColor(UI_INK);
  setSize(3);
  setCur(centerX(T(S_SET_TIME), 3), 44);
  printT(T(S_SET_TIME));

  // a tap on the digits picks the field; the buttons and the knob change it
  int bx, by, bw, bh;
  clockFieldBox(clockField, bx, by, bw, bh);
  drawKnobFocus(bx, by, bw, bh, 12, true);
  char t[12];
  snprintf(t, sizeof(t), "%02d:%02d", clockF.hour, clockF.min);
  gfx->setTextColor(UI_INK);
  setSize(7);
  setCur(CX - 105, CLOCK_TIME_Y + 8);
  printT(t);
  snprintf(t, sizeof(t), "%02d/%02d/%04d", clockF.day, clockF.mon, clockF.year);
  setSize(4);
  setCur(CX - 120, CLOCK_DATE_Y);
  printT(t);
  drawKnobFocus(bx, by, bw, bh, 12, false);

  drawClockBtn(CX - 54 - CLOCK_BTN_W, CLOCK_BTN_Y, "-");
  drawClockBtn(CX + 54, CLOCK_BTN_Y, "+");
  const char *fname = T(CLOCK_FIELD_NAME[clockField]);
  setSize(2);
  gfx->setTextColor(UI_INK);
  setCur(centerX(fname, 2), CLOCK_BTN_Y + 22);
  printT(fname);

  // cancel and OK, back to the settings: the date and time only change with OK
  gfx->fillRoundRect(CX - 150, CLOCK_OK_Y, 140, CLOCK_OK_H, 14, UI_WHITE);
  gfx->drawRoundRect(CX - 150, CLOCK_OK_Y, 140, CLOCK_OK_H, 14, UI_INK);
  drawCross(CX - 80, CLOCK_OK_Y + CLOCK_OK_H / 2, 8);
  gfx->fillRoundRect(CX + 10, CLOCK_OK_Y, 140, CLOCK_OK_H, 14, UI_BTN_OK);
  gfx->setTextColor(UI_WHITE);
  setSize(3);
  setCur(CX + 80 - 18, CLOCK_OK_Y + 13);
  printT("OK");

  flushUI();
}

// What each settings pill does when tapped.
static void settingsPillTap(uint8_t i) {
  if (i == PILL_SND) {  // cicla sonido: alto, medio, bajo, apagado
    if (!audioEnabled()) {
      audioSetVolume(0);
      audioSetEnabled(true);
    } else if (audioVolume() + 1 < VOL_LEVELS) {
      audioSetVolume(audioVolume() + 1);
    } else {
      audioSetEnabled(false);
    }
    if (audioEnabled()) sfxPlay(SFX_TAP);    // se oye el nivel nuevo
  } else if (i == PILL_VIB) {  // cicla vibracion: fuerte, media, suave, apagada
    uint8_t lv = hapticLevel();
    hapticSetLevel(lv == 0 ? HAPTIC_LEVELS - 1 : lv - 1);
    hapticPlay(HFX_HEART);                   // se nota la fuerza nueva
  } else if (i == PILL_BRI) {  // cicla brillo: alto, medio, bajo
    userDim = (userDim + 1) % BRIGHT_LEVELS;
    Preferences p;
    p.begin("tamapoke", false);
    p.putUChar("bri", userDim);
    p.end();
    sfxPlay(SFX_TAP);
    hapticPlay(HFX_TICK);
  } else if (i == PILL_LANG) {  // cicla idioma
    setLang((Lang)((gLang + 1) % LANG_COUNT));
    applyLangFont();  // la fuente cambia con el idioma
    sfxPlay(SFX_TAP);
    hapticPlay(HFX_TICK);
  }
}

// The settings screen is a stack of rows of small targets. A tap is matched to
// a row by its whole band, gaps and labels included, and within the row to the
// nearest target, so a finger a little off still lands.
// The settings page: a tile changes its setting, a row opens its screen, the
// close button leaves; a tap off them picks the knob's highlight.
static void settingsHomeTap(int16_t x, int16_t y) {
  if (y >= SET_CLOSE_Y - 28 && abs(x - CX) <= 60) {
    hapticPlay(HFX_TICK);
    clockOpen = false;
    return;
  }
  int hit = -1;
  for (int i = 0; i < SET_ITEMS; i++) {
    int bx, by, bw, bh;
    settingsItemRect(i, bx, by, bw, bh);
    if (settingsItemShown(i) && x >= bx - 4 && x <= bx + bw + 4 && y >= by - 4 && y <= by + bh + 4) hit = i;
  }
  if (hit < 0) hit = knobSel;
  if (hit < 0 || hit >= SET_ITEMS) return;
  if (hit < 4) {
    settingsPillTap((uint8_t)hit);
  } else if (hit == 4) {  // the date and time, from now
    hapticPlay(HFX_TICK);
    clockEditFields(pet.lastSeenEpoch ? pet.lastSeenEpoch : rtcEpoch(), clockF);
    clockDirty = false;
    clockEdit = true;
#if HAS_SAVE_BACKUP
  } else {
    hapticPlay(HFX_TICK);
    bkPanel = true;
    bkNote = 0;
    bkConfirm = false;
    backupRefresh();
#endif
  }
}

void clockTap(int16_t x, int16_t y) {
#if HAS_SAVE_BACKUP
  if (bkPanel) {
    backupPanelTap(x, y);
    return;
  }
#endif
  if (!clockEdit) {
    settingsHomeTap(x, y);
    return;
  }
  if (y >= 84 && y < 214 && x >= CX - 150 && x <= CX + 150) {  // the digits pick the field
    if (y < CLOCK_DATE_Y - 8) clockField = x < CX ? CF_HOUR : CF_MIN;
    else clockField = x < CX - 60 ? CF_DAY : x < CX + 12 ? CF_MON : CF_YEAR;
    hapticPlay(HFX_TICK);
    return;
  }
  if (y >= 214 && y < 280) {  // - and + change it; the field's name between them is a gap
    if (x < CX - 200 || x > CX + 200 || abs(x - CX) < 30) return;
    clockStepField(clockF, clockField, x < CX ? -1 : 1);
    clockDirty = true;
    hapticPlay(HFX_TICK);
    return;
  }
  if (y >= CLOCK_OK_Y - 8 && y <= CLOCK_OK_Y + CLOCK_OK_H + 16 && abs(x - CX) <= 160) {  // cancel | OK
    hapticPlay(HFX_TICK);
    // OK with nothing changed only goes back: setting the clock would put it back
    // to the minute the screen was opened
    if (x >= CX && clockDirty) applyClock();
    clockEdit = false;
  }
}

// llama + numero de racha arriba a la izquierda
void drawStreakBadge() {
  if (pet.streak < 1) return;
  int x = 26, y = 16;
  gfx->fillTriangle(x + 8, y, x + 1, y + 17, x + 15, y + 17, UI_BAR_BAD);
  gfx->fillTriangle(x + 8, y + 7, x + 4, y + 17, x + 12, y + 17, UI_BAR_WARN);
  char s[6];
  snprintf(s, sizeof(s), "%u", pet.streak);
  gfx->setTextColor(inkColor());
  setSize(2);
  setCur(x + 22, y + 2);
  printT(s);
}

// banner temporal: medalla nueva o hito de racha
void drawCelebration() {
  const char *l1 = nullptr, *l2 = nullptr;
  // 32 y no 20: "%u にちれんぞく！" ya pasa de 20 con una sola cifra, y snprintf
  // cortaba a mitad de un caracter de 3 bytes.
  char buf[32];
  if (pet.showMedal()) {
    for (int i = 0; i < MED_COUNT; i++)
      if (pet.newMedal & (1 << i)) { l2 = medalName(i); break; }
    l1 = T(S_MEDAL_BANNER);
  } else if (pet.showMilestone()) {
    snprintf(buf, sizeof(buf), T(S_STREAK_DAYS_FMT), pet.streak);
    l1 = T(S_GREAT);
    l2 = buf;
  }
  if (!l1) return;
  gfx->fillRoundRect(73 + UI_DX, 150, 320, 96, 16, UI_BAR_WARN);
  gfx->drawRoundRect(73 + UI_DX, 150, 320, 96, 16, UI_INK);
  gfx->setTextColor(UI_INK);
  setSize(3);
  setCur(centerX(l1, 3), 176);
  printT(l1);
  setSize(2);
  setCur(centerX(l2, 2), 212);
  printT(l2);
}

// medallas en la ficha: badge con etiqueta, color si conseguida
void drawMedalBadge(int x, int y, int i) {
  bool got = pet.hasMedal(1 << i);
  gfx->fillRoundRect(x, y, 100, 24, 6, got ? UI_BTN_OK : UI_TRACK);
  if (!got) gfx->drawRoundRect(x, y, 100, 24, 6, UI_TRACK);
  gfx->setTextColor(got ? UI_WHITE : UI_MUTED);
  setSize(2);
  setCur(x + (100 - textW(medalLabel(i), 2)) / 2, y + 5);
  printT(medalLabel(i));
}

// pagina 0: perfil (retrato grande, identidad, racha, vinculo, baya)
void renderCardProfile() {
  const DexEntry &d = DEX_TBL[pet.speciesId];
  const char *nm = pet.nick[0] ? pet.nick : dexName(pet.speciesId);
  char head[32];
  snprintf(head, sizeof(head), T(S_NAME_FMT), pet.shiny ? "*" : "", nm, pet.level());
  gfx->setTextColor(deepen(d.accent, UI_BG_DAY, 4.5f));
  // auto-encoge: a tamano 3 los nombres largos no caben en la franja estrecha de
  // arriba de la pantalla redonda, asi que se cortaban por el borde. El ancho se
  // MIDE con textW(): strlen() cuenta bytes, y en una fila UTF-8 no hay un byte
  // por caracter ni todos miden lo mismo. Con la fuente clasica textW() devuelve
  // strlen()*6*size, o sea exactamente la cuenta anterior: no mueve un pixel en
  // los seis idiomas latinos (11 caracteres a tamano 3 son esos 198 px).
  setSize(3);
  int hts = (textW(head, 3) <= 198) ? 3 : 2;
  setSize(hts);
  setCur(centerX(head, hts), hts == 3 ? 34 : 40);
  printT(head);
  if (pet.nick[0]) {  // especie real bajo el apodo
    const char *sp = dexName(pet.speciesId);
    char par[32];
    snprintf(par, sizeof(par), "(%s)", sp);
    gfx->setTextColor(UI_MUTED);
    setSize(2);
    setCur(centerX(par, 2), 64);   // medido, no contado en bytes
    printT(par);
  }

  // retrato grande animado
  if (pmd.loaded) drawPmdAct(PMD_IDLE, CX, 206, millis(), true, false, 4);

  // racha con llama
  int sx = 138 + UI_DX, sy = 224;
  gfx->fillTriangle(sx + 8, sy, sx + 1, sy + 18, sx + 15, sy + 18, UI_BAR_BAD);
  gfx->fillTriangle(sx + 8, sy + 7, sx + 4, sy + 18, sx + 12, sy + 18, UI_BAR_WARN);
  char rl[40];  // en japones pierde cifras con 30 a partir de 100 dias
  snprintf(rl, sizeof(rl), T(S_STREAK_FMT), pet.streak, pet.bestStreak);
  gfx->setTextColor(UI_INK);
  setSize(2);
  setCur(sx + 24, sy + 2);
  printT(rl);

  drawCardStat(252, T(S_VIN), pet.bond, 100, C565(0xd4, 0x52, 0x7e));

  const char *berry = !pet.berryKnown ? T(S_BERRY_UNK)
                      : pet.lovesBerry(0) ? T(S_BERRY_RED)
                      : pet.lovesBerry(1) ? T(S_BERRY_BLUE)
                                          : T(S_BERRY_GREEN);
  char info[64];
  snprintf(info, sizeof(info), T(S_INFO_FMT), berry,
           (unsigned long)(pet.ageMinutes / 1440));
  if (pet.generation > 1) {  // a line of pets that said goodbye: which one it is
    const size_t n = strlen(info);
    snprintf(info + n, sizeof(info) - n, "   ");
    snprintf(info + strlen(info), sizeof(info) - strlen(info), T(S_GEN_FMT), pet.generation);
  }
  gfx->setTextColor(UI_INK);
  setSize(2);
  setCur(centerX(info, 2), 280);
  printT(info);

  // its nature: the name in its colour and what it is like, or the name alone
  // where both do not fit
  const char *nn = T((StrId)(S_NAT_CALM + pet.nature)), *nd = T((StrId)(S_NATD_CALM + pet.nature));
  const int wn = textW(nn, 2), wd = textW(nd, 2), gap = textW(": ", 2);
  const bool both = wn + gap + wd <= 380;
  int nx = CX - (both ? wn + gap + wd : wn) / 2;
  gfx->setTextColor(d.accent);
  setCur(nx, 310);
  printT(nn);
  if (both) {
    gfx->setTextColor(UI_INK);
    setCur(nx + wn, 310);
    printT(": ");
    setCur(nx + wn + gap, 310);
    printT(nd);
  }

  gfx->setTextColor(UI_MUTED);
  setCur(centerX(T(S_RENAME_HINT), 2), 340);
  printT(T(S_RENAME_HINT));
}

// pagina 1: combate (4 barras + boton de entrenar)
void renderCardStats() {
  gfx->setTextColor(UI_INK);
  setSize(3);
  setCur(centerX(T(S_BATTLE), 3), 48);
  printT(T(S_BATTLE));
#if HAS_SHIELD_GAME
#if HAS_ENCOUNTERS
  // the stats, then training (ATK: the bag, DEF: the shield) apart from a sparring match with the wins
  drawCardStat(86, T(S_STAT_ATK), pet.atkStat(), 260, UI_BAR_BAD);
  drawCardStat(114, T(S_STAT_DEF), pet.defStat(), 260, 0x4C98);
  drawCardStat(142, T(S_STAT_SPE), pet.speStat(), 260, UI_BAR_WARN);
  drawCardStat(170, T(S_STAT_WGT), pet.weight, 100, 0xB3C8);
  gfx->setTextColor(UI_MUTED);
  setSize(2);
  setCur(centerX(T(S_TRAIN), 2), 200);
  printT(T(S_TRAIN));
  const StrId LBL[2] = { S_STAT_ATK, S_STAT_DEF };
  const uint16_t FILL[2] = { UI_BTN_BAD, UI_BTN_BLUE };
  for (int i = 0; i < 2; i++) {
    const int bx = CX - 145 + i * 150;
    gfx->fillRoundRect(bx, CARD_TRAIN_Y, 140, 44, 12, FILL[i]);
    gfx->setTextColor(UI_WHITE);
    setCur(bx + 70 - textW(T(LBL[i]), 2) / 2, CARD_TRAIN_Y + 15);
    printT(T(LBL[i]));
  }
  char w[24];
  snprintf(w, sizeof(w), T(S_WINS_FMT), pet.wins);
  gfx->setTextColor(UI_MUTED);
  setCur(centerX(w, 2), CARD_FIGHT_Y - 22);
  printT(w);
  const bool canFight = pet.energy >= 20 && !pet.sleeping;  // greyed while too tired
  gfx->fillRoundRect(CX - 145, CARD_FIGHT_Y, 290, 46, 14, canFight ? UI_BAR_WARN : UI_TRACK);
  gfx->setTextColor(canFight ? UI_INK : UI_MUTED);
  setCur(centerX(T(S_FIGHT), 2), CARD_FIGHT_Y + 16);
  printT(T(S_FIGHT));
#else
  drawCardStat(100, T(S_STAT_ATK), pet.atkStat(), 260, UI_BAR_BAD);
  drawCardStat(136, T(S_STAT_DEF), pet.defStat(), 260, 0x4C98);
  drawCardStat(172, T(S_STAT_SPE), pet.speStat(), 260, UI_BAR_WARN);
  drawCardStat(208, T(S_STAT_WGT), pet.weight, 100, 0xB3C8);
  gfx->setTextColor(UI_MUTED);
  setSize(2);
  setCur(centerX(T(S_TRAIN), 2), 268);
  printT(T(S_TRAIN));
  gfx->fillRoundRect(CX - 150, 290, 140, 46, 12, UI_BAR_BAD);
  gfx->fillRoundRect(CX + 10, 290, 140, 46, 12, 0x4C98);
  gfx->setTextColor(UI_BG_DAY);
  setCur(CX - 80 - textW(T(S_STAT_ATK), 2) / 2, 305);
  printT(T(S_STAT_ATK));
  setCur(CX + 80 - textW(T(S_STAT_DEF), 2) / 2, 305);
  printT(T(S_STAT_DEF));
#endif
  return;
#endif

  drawCardStat(118, T(S_STAT_ATK), pet.atkStat(), 260, UI_BAR_BAD);
  drawCardStat(160, T(S_STAT_DEF), pet.defStat(), 260, 0x4C98);
  drawCardStat(202, T(S_STAT_SPE), pet.speStat(), 260, UI_BAR_WARN);
  drawCardStat(244, T(S_STAT_WGT), pet.weight, 100, 0xB3C8);

  // boton: saco de entrenamiento de fuerza
  gfx->fillRoundRect(96 + UI_DX, 300, 274, 40, 12, UI_BAR_BAD);
  gfx->setTextColor(UI_BG_DAY);
  setSize(2);
  setCur(centerX(T(S_TRAIN_STR), 2), 311);
  printT(T(S_TRAIN_STR));
}

// pagina 2: medallas con etiqueta descriptiva
void renderCardMedals() {
  int got = 0;
  for (int i = 0; i < MED_COUNT; i++)
    if (pet.hasMedal(1 << i)) got++;
  char head[24];
  snprintf(head, sizeof(head), T(S_MEDALS_FMT), got, MED_COUNT);
  gfx->setTextColor(UI_INK);
  setSize(3);
  setCur(centerX(head, 3), 48);
  printT(head);

  for (int i = 0; i < MED_COUNT; i++) {
    int x = 28 + UI_DX + (i % 2) * 206, y = 104 + (i / 2) * 54;
    bool g = pet.hasMedal(1 << i);
    gfx->fillRoundRect(x, y, 196, 44, 10, g ? UI_BAR_OK : UI_TRACK);
    if (g) {  // marca de conseguida
      gfx->fillCircle(x + 22, y + 22, 11, UI_BG_DAY);
      gfx->setTextColor(UI_BAR_OK);
      setSize(2);
      setCur(x + 16, y + 13);
      printT("v");
    }
    gfx->setTextColor(g ? UI_BG_DAY : UI_MUTED);
    setSize(2);
    setCur(x + 44, y + 14);
    printT(medalDesc(i));
  }
}

// pagina 3: progreso (nivel, evolucion, descuidos) — saca a la luz mecanicas
// que antes eran invisibles (cuanto falta para subir/evolucionar y por que)
void renderCardProgress() {
  const DexEntry &d = DEX_TBL[pet.speciesId];
  gfx->setTextColor(UI_INK);
  setSize(3);
  setCur(centerX(T(S_PROGRESS), 3), 44);
  printT(T(S_PROGRESS));

  // nivel grande
  char lv[10];
  snprintf(lv, sizeof(lv), T(S_LVL_FMT), pet.level());
  setSize(5);
  setCur(centerX(lv, 5), 86);
  printT(lv);

  // barra de progreso al siguiente nivel (1 nivel = 60 min de juego)
  uint8_t into = pet.ageMinutes % MINUTES_PER_LEVEL;
  int bx = 93 + UI_DX, bw = 280, by = 158, bh = 22;
  gfx->fillRoundRect(bx, by, bw, bh, 6, UI_TRACK);
  int fw = (bw - 4) * into / MINUTES_PER_LEVEL;
  if (fw > 0) gfx->fillRoundRect(bx + 2, by + 2, fw, bh - 4, 5, UI_BAR_OK);
  char nx[32];
  snprintf(nx, sizeof(nx), T(S_NEXT_LVL_FMT), MINUTES_PER_LEVEL - into, pet.level() + 1);
  gfx->setTextColor(UI_INK);
  setSize(2);
  setCur(centerX(nx, 2), by + 32);
  printT(nx);

  // estado de evolucion
  gfx->setTextColor(UI_MUTED);
  setCur(centerX(T(S_EVO_LABEL), 2), 230);
  printT(T(S_EVO_LABEL));
  char evoBuf[32];
  const char *evo;
  uint16_t evoCol = UI_INK;
  if (d.evolvesTo == 0) {
    evo = T(S_FINAL_FORM);
  } else {
    // its level and the stage's minimum time (slip-ups in the stage add to it)
    const uint32_t left = pet.evolveLeftMinutes();
    if (left == 0) {
      if (pet.lowestStat() >= 40) { evo = T(S_EVO_READY); evoCol = UI_TXT_OK; }
      else { evo = T(S_EVO_BLOCKED); evoCol = UI_TXT_BAD; }
    } else {
      char t[16];
      fmtLeft(left, t, sizeof(t));
      snprintf(evoBuf, sizeof(evoBuf), T(S_EVO_IN_FMT), t);
      evo = evoBuf;
      if (pet.evolvingSoon()) evoCol = UI_TXT_WARN;  // its last day in this form
    }
  }
  gfx->setTextColor(evoCol);
  setCur(centerX(evo, 2), 256);
  printT(evo);

  // descuidos (retrasan la evolucion)
  char ms[24];
  snprintf(ms, sizeof(ms), T(S_MISTAKES_FMT), pet.careMistakes);
  gfx->setTextColor(pet.careMistakes > 0 ? UI_BAR_BAD : UI_INK);
  setCur(centerX(ms, 2), 312);
  printT(ms);
}

// One diary line, in the active language.
static void diaryLine(const DiaryEntry &e, char *out, size_t cap) {
  const int16_t dex = e.arg >= 1 && e.arg <= DEX_COUNT ? (int16_t)e.arg : 0;
  char line[64];
  line[0] = 0;
  switch (e.kind) {
    case DK_HATCH: snprintf(line, sizeof(line), T(S_D_HATCH), dex ? dexName(dex) : "?"); break;
    case DK_EVOLVE: snprintf(line, sizeof(line), T(S_D_EVOLVE), dex ? dexName(dex) : "?"); break;
    case DK_MEDAL: snprintf(line, sizeof(line), T(S_D_MEDAL), e.arg < MED_COUNT ? medalLabel(e.arg) : "?"); break;
    case DK_GAME_HI: snprintf(line, sizeof(line), T(S_D_GAME), e.arg); break;
    case DK_SACK_HI: snprintf(line, sizeof(line), T(S_D_SACK), e.arg); break;
    case DK_SHIELD_HI: snprintf(line, sizeof(line), T(S_D_SHIELD), e.arg); break;
    case DK_STREAK: snprintf(line, sizeof(line), T(S_D_STREAK), e.arg); break;
    case DK_BERRY: snprintf(line, sizeof(line), T(S_D_BERRY), T((StrId)(S_BERRY_RED + (e.arg % 3)))); break;
    case DK_WIN: snprintf(line, sizeof(line), T(S_D_WIN), dex ? dexName(dex) : "?"); break;
    case DK_TRIP: snprintf(line, sizeof(line), T(S_D_TRIP), T((StrId)(S_BIOME_0 + (e.arg % 6)))); break;
    case DK_BIRTHDAY:
      if (e.arg == 1) snprintf(line, sizeof(line), "%s", T(S_D_BDAY_ONE));
      else snprintf(line, sizeof(line), T(S_D_BDAY), e.arg);
      break;
    case DK_WEATHER:
      snprintf(line, sizeof(line), "%s", T(e.arg == 3 ? S_D_SNOW : e.arg == 4 ? S_D_STORM : S_D_RAIN));
      break;
    case DK_HEIR: snprintf(line, sizeof(line), T(S_D_HEIR), dex ? dexName(dex) : "?"); break;
    case DK_BADGE:
      snprintf(line, sizeof(line), T(S_D_BADGE), e.arg < league::kLeaders ? T((StrId)(S_LG_TYPE_0 + e.arg)) : "?");
      break;
    default: break;
  }
  snprintf(out, cap, "%s", line);
}

// pages 4 and 5: the diary, newest first, each line with its date in grey
// before it (left out where the line is too long to have it)
void renderCardDiary(int part) {
  gfx->setTextColor(UI_INK);
  setSize(3);
  setCur(centerX(T(S_DIARY), 3), 44);
  printT(T(S_DIARY));
  const int n = pet.diaryCount();
  for (int i = 0; i < DIARY_PER_PAGE; i++) {
    const int k = n - 1 - part * DIARY_PER_PAGE - i;
    if (k < 0) break;
    const DiaryEntry *e = pet.diaryAt((uint8_t)k);
    char date[24] = "", text[64];
    struct tm t = {};
    if (e->when && clockLocalTime(e->when, t)) dateLabel(date, sizeof(date), -1, t.tm_mon + 1, t.tm_mday);
    diaryLine(*e, text, sizeof(text));
    const int y = 94 + i * 44;
    setSize(2);
    const int wd = date[0] ? textW(date, 2) + 14 : 0, wt = textW(text, 2);
    const int half = (int)sqrtf((float)(CX * CX - (y + 8 - CY) * (y + 8 - CY))) - 22;  // the round panel's width there
    const bool withDate = wd && wd + wt <= 2 * half;
    int x = CX - (withDate ? wd + wt : wt) / 2;
    if (withDate) {
      gfx->setTextColor(UI_MUTED);
      setCur(x, y);
      printT(date);
      x += wd;
    }
    gfx->setTextColor(UI_INK);
    setCur(x, y);
    printT(text);
  }
}

#if HAS_ENCOUNTERS
// A page title in size 3, or 2 where it would not fit the round top.
static void cardTitle(const char *t) {
  const uint8_t sz = textW(t, 3) <= 250 ? 3 : 2;
  gfx->setTextColor(UI_INK);
  setSize(sz);
  setCur(centerX(t, sz), sz == 3 ? 44 : 50);
  printT(t);
}

// each leader's colour, for its badge
static const uint16_t LEAGUE_COL[league::kLeaders] = {
  C565(0xb0, 0x98, 0x60), 0x4C98, C565(0xe8, 0xb8, 0x20), C565(0x58, 0xb0, 0x50),
  C565(0xa0, 0x58, 0xb0), C565(0xe8, 0x60, 0x90), UI_BAR_BAD, C565(0xb8, 0x88, 0x48),
};

// Each leader's type on its badge, 12x12, drawn in one colour.
static const char *const LEAGUE_GLYPH[league::kLeaders][12] = {
  { "............", "....#####...", "...#######..", "..#########.", ".###########", ".#####.#####", ".######.####", ".###########", "..#########.", "...#######..", "............", "............" },
  { ".....##.....", ".....##.....", "....####....", "....####....", "...######...", "..########..", "..########..", ".##########.", ".##########.", ".##########.", "..########..", "....####...." },
  { "......####..", ".....####...", "....####....", "...####.....", "..########..", "..########..", ".....####...", "....####....", "...####.....", "..###.......", ".##.........", "............" },
  { "..........##", "......#####.", "....#######.", "...########.", "..#######.#.", "..######.##.", ".######.###.", ".#####.####.", ".####.####..", ".###.####...", "..#.###.....", ".#.........." },
  { "......##....", ".....####...", "......##....", "..##........", ".####..###..", ".####.#####.", "..##..#####.", "......#####.", "..###..###..", ".#####......", ".#####......", "..###......." },
  { "............", "............", "...######...", ".####..####.", "###..##..###", "##..####..##", "###..##..###", ".####..####.", "...######...", "............", "............", "............" },
  { ".....#......", ".....##.....", "....###.....", "....####..#.", "...######.#.", "..#########.", "..####.####.", ".####...###.", ".###.....##.", ".###.....##.", "..###...##..", "...######..." },
  { "............", "............", "....#.......", "...###......", "..#####..#..", ".##########.", "############", "............", "############", "............", "............", "............" },
};

// The league: the trainer rank, the eight badges (the ones won in their
// leader's colour, the next one ringed in it), and the next leader with the
// button to challenge it, grey until the pet can.
void renderCardLeague() {
  cardTitle(T(S_LEAGUE));
  char b[48];
  snprintf(b, sizeof(b), T(S_RANK_FMT), T((StrId)(S_RANK_0 + league::rank(pet.badges))));
  gfx->setTextColor(UI_INK);
  setSize(2);
  setCur(centerX(b, 2), 84);
  printT(b);
  const uint8_t nx = league::next(pet.badges);
  for (uint8_t i = 0; i < league::kLeaders; i++) {
    const int x = CX - 114 + (i % 4) * 76, y = 132 + (i / 4) * 58, r = 24;
    if (pet.badges & (1 << i)) {  // won: its type in white on the leader's colour
      gfx->fillCircle(x, y, r, deepen(LEAGUE_COL[i], UI_WHITE, 3.0f));
      drawGlyph(LEAGUE_GLYPH[i], 12, x - 12, y - 12, 2, UI_WHITE);
      gfx->drawCircle(x, y, r, UI_INK);
    } else {  // to come: the type in outline, the next one in its colour
      const uint16_t ring = i == nx ? deepen(LEAGUE_COL[i], UI_BG_DAY, 3.0f) : UI_TRACK;
      for (int k = 0; k < (i == nx ? 4 : 2); k++) gfx->drawCircle(x, y, r - k, ring);
      drawGlyph(LEAGUE_GLYPH[i], 12, x - 12, y - 12, 2, ring);
    }
  }
  if (nx >= league::kLeaders) {
    gfx->setTextColor(UI_TXT_OK);
    setSize(2);
    setCur(centerX(T(S_ALL_BADGES), 2), 254);
    printT(T(S_ALL_BADGES));
    return;
  }
  const league::Leader &l = league::leader(nx);
  snprintf(b, sizeof(b), T(S_LEADER_FMT), T((StrId)(S_LG_TYPE_0 + nx)));
  gfx->setTextColor(deepen(LEAGUE_COL[nx], UI_BG_DAY, 4.5f));
  setCur(centerX(b, 2), 228);
  printT(b);
  snprintf(b, sizeof(b), T(S_LEADER_FROM_FMT), l.lv);
  gfx->setTextColor(UI_MUTED);
  setCur(centerX(b, 2), 252);
  printT(b);
  const bool can = league::canChallenge(pet.badges, nx, pet.level()) && !pet.isEgg() && !pet.sleeping &&
                   !pet.away() && pet.energy >= 20;
  gfx->fillRoundRect(CX - 100, 288, 200, 54, 14, can ? UI_BAR_WARN : UI_TRACK);  // as the battle page's FIGHT
  const uint8_t sz = textW(T(S_CHALLENGE), 2) <= 190 ? 2 : 1;
  gfx->setTextColor(can ? UI_INK : UI_MUTED);
  setSize(sz);
  setCur(centerX(T(S_CHALLENGE), sz), 315 - (sz == 2 ? 8 : 4));
  printT(T(S_CHALLENGE));
}

// The hall of fame, newest first: who, how far it got, and when and how it ended.
void renderCardFame(int part) {
  cardTitle(T(S_FAME));
  const int n = pet.fameCount();
  for (int i = 0; i < FAME_PER_PAGE; i++) {
    const int k = n - 1 - part * FAME_PER_PAGE - i;
    if (k < 0) break;
    const FameEntry *f = pet.fameAt((uint8_t)k);
    const int16_t dex = f->dex >= 1 && f->dex <= DEX_COUNT ? f->dex : 0;
    char nk[sizeof(f->nick) + 1];
    memcpy(nk, f->nick, sizeof(f->nick));
    nk[sizeof(f->nick)] = 0;
    char head[48], line[64], date[24] = "";
    snprintf(head, sizeof(head), T(S_NAME_FMT), f->shiny ? "*" : "", nk[0] ? nk : dex ? dexName(dex) : "?", f->level);
    const StrId end = f->end == CER_FAREWELL ? S_END_FAREWELL : f->end == CER_RUNAWAY ? S_END_RUNAWAY : S_END_RELEASE;
    snprintf(line, sizeof(line), T(S_FAME_LINE_FMT), f->days, T(end));
    if (f->gen > 1) {
      snprintf(line + strlen(line), sizeof(line) - strlen(line), "  ");
      snprintf(line + strlen(line), sizeof(line) - strlen(line), T(S_GEN_FMT), f->gen);
    }
    struct tm t = {};
    if (f->when && clockLocalTime(f->when, t)) dateLabel(date, sizeof(date), -1, t.tm_mon + 1, t.tm_mday);
    const int y = 94 + i * 64;
    setSize(2);
    gfx->setTextColor(UI_INK);
    setCur(centerX(head, 2), y);
    printT(head);
    const int wd = date[0] ? textW(date, 2) + 14 : 0, wt = textW(line, 2);
    int x = CX - (wd + wt) / 2;
    if (wd) {
      gfx->setTextColor(UI_MUTED);
      setCur(x, y + 24);
      printT(date);
      x += wd;
    }
    gfx->setTextColor(UI_INK);
    setCur(x, y + 24);
    printT(line);
  }
}
#endif

void renderCard() {
  gfx->fillScreen(RGB565_BLACK);
  fillBackdrop(UI_BG_DAY);
  const int pages = cardPages();
  if (cardPage >= pages) cardPage = pages - 1;
  if (cardPage == 0) renderCardProfile();
  else if (cardPage == 1) renderCardStats();
  else if (cardPage == 2) renderCardMedals();
  else if (cardPage == 3) renderCardProgress();
#if HAS_GAME_MENU
  else if (cardPage == 4) renderCardBag();
#endif
#if HAS_ENCOUNTERS
  else if (cardPage == CARD_LEAGUE) renderCardLeague();
  else if (cardPage < cardDiary0()) renderCardFame(cardPage - CARD_FAME0);
#endif
  else renderCardDiary(cardPage - cardDiary0());

  // a tap on either side turns the page: chevrons where there is one to go to
  gfx->setTextColor(UI_MUTED);
  setSize(2);
  // a dot per section (the hall of fame and the diary are one each), and a
  // section's own pages under its title
  const int f0 = CARD_FAME0, d0 = cardDiary0();
  const int fN = d0 - f0, dN = pages - d0;
  const int dots = f0 + (fN > 0) + (dN > 0);
  int cur = cardPage, sub = 0, subN = 1;
  if (cardPage >= d0) {
    cur = f0 + (fN > 0);
    sub = cardPage - d0;
    subN = dN;
  } else if (cardPage >= f0) {
    cur = f0;
    sub = cardPage - f0;
    subN = fN;
  }
  if (subN > 1) {
    char s[8];
    snprintf(s, sizeof(s), "%d/%d", sub + 1, subN);
    setCur(centerX(s, 2), 74);
    printT(s);
  }
  const int dot0 = CX - (dots - 1) * 13;
  if (cardPage > 0) {
    setCur(dot0 - 34, 367);
    printT("<");
  }
  if (cardPage < pages - 1) {
    setCur(dot0 + (dots - 1) * 26 + 22, 367);
    printT(">");
  }
  for (int i = 0; i < dots; i++) {
    if (i == cur) gfx->fillCircle(dot0 + i * 26, 374, 5, UI_INK);
    else gfx->drawCircle(dot0 + i * 26, 374, 4, UI_INK);
  }
  drawCloseButton(CX, 414);
  flushUI();
}

// ---------- teclado para renombrar ----------

static const char KB_KEYS[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ.-";  // 28 + DEL + OK = 30
#define KB_COLS 6
#define KB_X (40 + UI_DX)
#define KB_Y 150
#define KB_W 64
#define KB_H 52

void openKeyboard() {
  kbOpen = true;
  strncpy(nameBuf, pet.nick, sizeof(nameBuf) - 1);
  nameBuf[sizeof(nameBuf) - 1] = 0;
  nameLen = strlen(nameBuf);
}

void renderKeyboard() {
  gfx->fillScreen(RGB565_BLACK);
  fillBackdrop(UI_BG_DAY);
  gfx->setTextColor(UI_INK);
  setSize(2);
  setCur(centerX(T(S_NAME), 2), 56);
  printT(T(S_NAME));
  // buffer actual
  gfx->fillRoundRect(83 + UI_DX, 84, 300, 40, 8, UI_WHITE);
  gfx->drawRoundRect(83 + UI_DX, 84, 300, 40, 8, UI_INK);
  setSize(3);
  setCur(95 + UI_DX, 94);
  printT(nameLen ? nameBuf : "_");

  for (int i = 0; i < 30; i++) {
    int x = KB_X + (i % KB_COLS) * KB_W, y = KB_Y + (i / KB_COLS) * KB_H;
    bool special = (i >= 28);
    gfx->fillRoundRect(x, y, KB_W - 6, KB_H - 6, 6, special ? UI_BAR_WARN : UI_WHITE);
    gfx->drawRoundRect(x, y, KB_W - 6, KB_H - 6, 6, UI_INK);
    gfx->setTextColor(UI_INK);
    setSize(2);
    if (i < 28) {
      setCur(x + KB_W / 2 - 9, y + KB_H / 2 - 10);
      printT(KB_KEYS[i]);
    } else {
      const char *lab = (i == 28) ? "<-" : "OK";
      setCur(x + KB_W / 2 - 15, y + KB_H / 2 - 10);
      printT(lab);
    }
  }
  flushUI();
}

void keyboardTap(int16_t x, int16_t y) {
  // filtra ANTES de dividir: con x/y menores que KB_X/KB_Y la resta da negativo
  // y la division entera trunca hacia cero (no hacia -inf), asi que col/row
  // saldria 0 en vez de negativo y el filtro de abajo no lo detectaria
  if (x < KB_X || y < KB_Y) return;
  int col = (x - KB_X) / KB_W, row = (y - KB_Y) / KB_H;
  if (col >= KB_COLS || row >= 5) return;
  int i = row * KB_COLS + col;
  if (i >= 30) return;
  if (i == 28) {  // borrar
    if (nameLen) nameBuf[--nameLen] = 0;
  } else if (i == 29) {  // OK
    pet.rename(nameBuf);
    kbOpen = false;
  } else if (nameLen < sizeof(nameBuf) - 1) {
    nameBuf[nameLen++] = KB_KEYS[i];
    nameBuf[nameLen] = 0;
  }
}

// ---------- galeria pokedex ----------

#define GAL_X (73 + UI_DX)
#define GAL_Y 84
#define GAL_CELL 80
#define GAL_CLOSE_Y 418
#define SEEN_DOT 0x4C98  // a species met in the wild but not raised

// dibuja una miniatura centrada en su celda; sil=true la pinta en tinta
void drawThumb(const uint8_t *b, int x, int y, int s, bool sil) {
  uint8_t w = b[0], h = b[1], n = b[2];
  const uint8_t *pal = b + 3;
  const uint8_t *d = pal + n * 2;
  int ox = x + (GAL_CELL - w * s) / 2;
  int oy = y + (GAL_CELL - h * s) / 2;
  for (int r = 0; r < h; r++) {
    const uint8_t *row = d + r * w;
    forRuns(w, [&](int c) { return indexedKey(row[c], sil); },
            [&](int c0, int len, int k) {
              uint16_t col = sil ? INK_K : (uint16_t)(pal[k * 2] | (pal[k * 2 + 1] << 8));
              gfx->fillRect(ox + c0 * s, oy + r * s, len * s, s, col);
            });
  }
}

// The detail view's button that brings the Pokemon shown back to be raised, and
// the dialog that asks first (who would leave for it, if a pet is being raised).
#define ADOPT_DLG_Y 152
#define ADOPT_DLG_BTN_Y 262
#define ADOPT_DLG_BTN_W 100
#define ADOPT_DLG_BTN_H 52
#define ADOPT_YES_X (118 + UI_DX)
#define ADOPT_NO_X (248 + UI_DX)
#define ADOPT_BTN_Y 328
#define ADOPT_BTN_W 220
#define ADOPT_BTN_H 56

// A little past what is drawn, as the round panel's targets are small for a finger.
static bool adoptButtonHit(int16_t x, int16_t y) {
  return y >= ADOPT_BTN_Y - 6 && y <= ADOPT_BTN_Y + ADOPT_BTN_H + 6 && abs(x - CX) <= ADOPT_BTN_W / 2 + 6;
}

static void drawHeart(int cx, int cy, int r, uint16_t col) {
  gfx->fillCircle(cx - r, cy - r / 2, r, col);
  gfx->fillCircle(cx + r, cy - r / 2, r, col);
  gfx->fillTriangle(cx - 2 * r, cy - r / 3, cx + 2 * r, cy - r / 3, cx, cy + 2 * r, col);
}

// A minigame's life: a red heart, grey once lost, outlined in ink to stand out on any sky.
void drawLife(int cx, int cy, bool alive) {
  drawHeart(cx, cy, 6, UI_INK);
  drawHeart(cx, cy, 5, alive ? UI_BAR_BAD : UI_TRACK);
}

void drawAdoptButton() {
  const char *t = T(S_ADOPT);
  const int x0 = CX - ADOPT_BTN_W / 2;
  gfx->fillRoundRect(x0, ADOPT_BTN_Y, ADOPT_BTN_W, ADOPT_BTN_H, 16, UI_BTN_OK);
  gfx->drawRoundRect(x0, ADOPT_BTN_Y, ADOPT_BTN_W, ADOPT_BTN_H, 16, UI_WHITE);
  drawHeart(x0 + 40, ADOPT_BTN_Y + 26, 6, UI_WHITE);
  gfx->setTextColor(UI_WHITE);
  setSize(2);
  setCur(CX + 14 - textW(t, 2) / 2, ADOPT_BTN_Y + 20);
  printT(t);
}

void drawAdoptDialog() {
  const bool leaves = !pet.isEgg();
  const int h = leaves ? 184 : 160, y0 = leaves ? ADOPT_DLG_Y : ADOPT_DLG_Y + 24;
  gfx->fillRoundRect(73 + UI_DX, y0, 320, h, 16, UI_WHITE);
  gfx->drawRoundRect(73 + UI_DX, y0, 320, h, 16, UI_INK);
  char q[48];
  snprintf(q, sizeof(q), T(S_ADOPT_FMT), dexName(galleryDetail));
  gfx->setTextColor(UI_INK);
  setSize(2);
  setCur(centerX(q, 2), leaves ? 176 : 206);
  printT(q);
  if (leaves) {
    char n[48];
    snprintf(n, sizeof(n), T(S_ADOPT_NOTE_FMT), pet.nick[0] ? pet.nick : dexName(pet.speciesId));
    gfx->setTextColor(UI_TXT_BAD);
    setCur(centerX(n, 2), 214);
    printT(n);
  }
  gfx->fillRoundRect(ADOPT_YES_X, ADOPT_DLG_BTN_Y, ADOPT_DLG_BTN_W, ADOPT_DLG_BTN_H, 12, UI_BTN_OK);
  gfx->setTextColor(UI_WHITE);
  setCur(ADOPT_YES_X + (ADOPT_DLG_BTN_W - textW(T(S_YES), 2)) / 2, ADOPT_DLG_BTN_Y + 18);
  printT(T(S_YES));
  gfx->fillRoundRect(ADOPT_NO_X, ADOPT_DLG_BTN_Y, ADOPT_DLG_BTN_W, ADOPT_DLG_BTN_H, 12, UI_BTN_BAD);
  setCur(ADOPT_NO_X + (ADOPT_DLG_BTN_W - textW(T(S_NO), 2)) / 2, ADOPT_DLG_BTN_Y + 18);
  printT(T(S_NO));
}

void renderGallery() {
  if (galleryDetail) {  // vista detalle: se redibuja siempre (animada)
    gfx->fillScreen(RGB565_BLACK);
    fillBackdrop(UI_BG_DAY);
    const DexEntry &d = DEX_TBL[galleryDetail];
#if HAS_ENCOUNTERS
    bool reg = pet.isRegistered(galleryDetail) || pet.isSeen(galleryDetail);  // met: its name and colours
#else
    bool reg = pet.isRegistered(galleryDetail);
#endif
    char head[32];
    snprintf(head, sizeof(head), "N.%03d %s%s", galleryDetail,
             pet.isShinyRegistered(galleryDetail) ? "*" : "", reg ? dexName(galleryDetail) : "???");
    gfx->setTextColor(reg ? deepen(d.accent, UI_BG_DAY, 4.5f) : UI_INK);
    // auto-encoge nombres largos (no caben a t3), midiendo en vez de contar
    // bytes; 13 caracteres a tamano 3 son los 234 px de antes.
    setSize(3);
    int gts = (textW(head, 3) <= 234) ? 3 : 2;
    setSize(gts);
    setCur(centerX(head, gts), gts == 3 ? 56 : 60);
    printT(head);
    if (galleryPmd.loaded) {
      // animado y a color si esta registrado; silueta estatica si no (estilo "?")
      drawPmdActM(galleryPmd, PMD_IDLE, CX, 196, reg ? millis() : 0, true, !reg, 3);
    } else {
      const uint8_t *t = thumbs.get(galleryDetail);
      if (t) drawThumb(t, CX - GAL_CELL / 2 - 8, 96, 3, !reg);
    }
    setSize(2);
    if (reg) {  // where it lives, what it becomes, and its base stats
      gfx->setTextColor(UI_MUTED);
      const char *home = T((StrId)(S_BIOME_0 + d.biome));
      setCur(centerX(home, 2), 206);
      printT(home);
      char evo[40];
      if (!d.evolvesTo) {
        snprintf(evo, sizeof(evo), "%s", T(S_FINAL_FORM));
      } else {
        const bool known = pet.isRegistered(d.evolvesTo) || pet.isSeen(d.evolvesTo);
        char lv[12];
        snprintf(lv, sizeof(lv), T(S_LVL_FMT), d.evolveLevel);
        snprintf(evo, sizeof(evo), "> %s %s", known ? dexName(d.evolvesTo) : "???", lv);
      }
      gfx->setTextColor(UI_INK);
      setCur(centerX(evo, 2), 230);
      printT(evo);
      const uint16_t bar = deepen(d.accent, UI_BG_DAY, 3.0f);
      drawCardStat(258, T(S_STAT_ATK), d.bAtk, 160, bar);
      drawCardStat(280, T(S_STAT_DEF), d.bDef, 160, bar);
      drawCardStat(302, T(S_STAT_SPE), d.bSpe, 160, bar);
    }
    const bool canAdopt = pet.canAdopt(galleryDetail);
    if (canAdopt) drawAdoptButton();
    drawCloseButton(CX, 414);
    if (galleryAsk && canAdopt) drawAdoptDialog();
    flushUI();
    return;
  }

  if (!galleryDirty) return;  // la rejilla es estatica
  galleryDirty = false;

  gfx->fillScreen(RGB565_BLACK);
  fillBackdrop(UI_BG_DAY);
  char head[24];
  snprintf(head, sizeof(head), T(S_POKEDEX_FMT), pet.registeredCount());
  gfx->setTextColor(UI_INK);
  setSize(3);
  setCur(centerX(head, 3), 33);
  printT(head);

  for (int r = 0; r < 4; r++) {
    for (int c = 0; c < 4; c++) {
      int16_t dex = galleryPage * 16 + r * 4 + c + 1;
      if (dex > 151) break;
      int x = GAL_X + c * GAL_CELL, y = GAL_Y + r * GAL_CELL;
      if (dex == knobSel) drawKnobFocus(x + 3, y + 3, GAL_CELL - 6, GAL_CELL - 6, 10, true);
      const uint8_t *t = thumbs.get(dex);
      if (t) {
#if HAS_ENCOUNTERS
        const bool metOnly = !pet.isRegistered(dex) && pet.isSeen(dex);
        drawThumb(t, x, y, 2, !pet.isRegistered(dex) && !metOnly);
        if (metOnly) gfx->fillCircle(x + 10, y + 10, 4, SEEN_DOT);  // met in the wild, not raised
#else
        drawThumb(t, x, y, 2, !pet.isRegistered(dex));
#endif
        if (pet.isShinyRegistered(dex)) {
          gfx->setTextColor(UI_TXT_WARN);
          setSize(2);
          setCur(x + 62, y + 4);
          printT("*");
        }
      } else {
        char num[6];
        snprintf(num, sizeof(num), "%d", dex);
        gfx->setTextColor(UI_MUTED);
        setSize(2);
        setCur(x + 24, y + 32);
        printT(num);
      }
      if (dex == knobSel) drawKnobFocus(x + 3, y + 3, GAL_CELL - 6, GAL_CELL - 6, 10, false);
    }
  }
#if HAS_ENCOUNTERS
  uint16_t seen = 0;
  for (int16_t d = 1; d <= DEX_COUNT; d++) seen += pet.isRegistered(d) || pet.isSeen(d);
  char sn[24];
  snprintf(sn, sizeof(sn), T(S_SEEN_FMT), seen);
  gfx->setTextColor(UI_MUTED);
  setSize(2);
  const int sx = centerX(sn, 2) + 9;  // the dot of the grid first, as its legend
  gfx->fillCircle(sx - 14, 77, 4, SEEN_DOT);
  setCur(sx, 70);
  printT(sn);
#endif
  drawCloseButton(CX, GAL_CLOSE_Y);
  // puntos de pagina
  for (int i = 0; i < 10; i++) {
    if (i == galleryPage) gfx->fillCircle(170 + UI_DX + i * 14, 448, 4, UI_INK);
    else gfx->drawCircle(170 + UI_DX + i * 14, 448, 3, UI_INK);
  }
  flushUI();
}

void galleryTap(int16_t x, int16_t y) {
  if (galleryDetail && galleryAsk) {  // "raise this one?": yes / no
    galleryAsk = false;
    if (x >= ADOPT_YES_X && x <= ADOPT_YES_X + ADOPT_DLG_BTN_W && y >= ADOPT_DLG_BTN_Y &&
        y <= ADOPT_DLG_BTN_Y + ADOPT_DLG_BTN_H && pet.adopt(galleryDetail)) {
      sfxPlay(SFX_TAP);
      galleryOpen = false;  // back to the scene, for the goodbye (or the new egg)
      galleryDetail = 0;
      galleryPmd.unload();
    }
    return;
  }
  if (galleryDetail && pet.canAdopt(galleryDetail) && adoptButtonHit(x, y)) {
    hapticPlay(HFX_TICK);
    galleryAsk = true;
    return;
  }
  if (galleryDetail) {  // volver a la rejilla
    galleryDetail = 0;
    galleryPmd.unload();
    galleryDirty = true;
    return;
  }
  if (y < 72 || (y >= GAL_CLOSE_Y - CLOSE_R - 8 && abs(x - CX) <= CLOSE_R + 20)) {  // the title or the close button
    galleryOpen = false;
    galleryPmd.unload();
    return;
  }
  // mismo motivo que en el teclado: filtrar antes de dividir
  int16_t dex = 0;
  if (x >= GAL_X && y >= GAL_Y) {
    int c = (x - GAL_X) / GAL_CELL, r = (y - GAL_Y) / GAL_CELL;
    if (c <= 3 && r <= 3) dex = galleryPage * 16 + r * 4 + c + 1;
  }
  if (dex == 0) dex = knobSel;  // a tap off the grid confirms the knob's highlight
  if (dex < 1 || dex > 151) return;
  if (knobSel >= 1) knobSel = dex;  // back on the grid, the highlight is where you were
  galleryDetail = dex;
  galleryAsk = false;
  galleryPmd.load(dex, pet.isShinyRegistered(dex));
  prefetchAround(dex);
}

// `ink` is the colour for a healthy, not-charging battery. The pet screen follows
// the day/night ink; the clock/settings screen always has the light day backdrop
// and passes UI_INK, otherwise the gauge is almost invisible there at night.
// On a dark chip with a light rim, so the green while charging (and the ink) read over any sky
// The battery chip at the top; with `streak` (round panels) the streak's flame and days
// lead it, since the old top-left corner is outside the circle.
void drawBattery(uint16_t streak) {
  int pc = batPercent();
  if (pc < 0 && !streak) return;  // sin bateria conectada
  int w = 24, h = 11, nub = 3, y = 12;
  bool charging = batCharging();
  uint16_t col = charging ? UI_BAR_OK
                 : (pc >= 40) ? UI_WHITE
                 : (pc >= 15) ? UI_BAR_WARN
                              : UI_BAR_BAD;
  uint8_t shown = (uint8_t)(pc > 100 ? 100 : pc);
  char label[8];
  snprintf(label, sizeof(label), "%u%%", shown);
  setSize(2);
  const int gap = 4, iconW = w + nub;
  const int batW = pc >= 0 ? iconW + gap + textW(label, 2) : 0;
  char sk[6] = "";
  if (streak) snprintf(sk, sizeof(sk), "%u", streak);
  const int skW = streak ? 15 + gap + textW(sk, 2) + (batW ? 14 : 0) : 0;
  const int x0 = CX - (skW + batW) / 2;
  const int padX = 9, chipY = y - 7, chipH = 25;
  gfx->fillRoundRect(x0 - padX, chipY, skW + batW + 2 * padX, chipH, chipH / 2, C565(0x1b, 0x1b, 0x25));
  gfx->drawRoundRect(x0 - padX, chipY, skW + batW + 2 * padX, chipH, chipH / 2, C565(0xc8, 0xc8, 0xd2));
  if (streak) {
    const int fy = chipY + 4;
    gfx->fillTriangle(x0 + 7, fy, x0, fy + 17, x0 + 14, fy + 17, UI_BAR_BAD);
    gfx->fillTriangle(x0 + 7, fy + 7, x0 + 3, fy + 17, x0 + 11, fy + 17, UI_BAR_WARN);
    gfx->setTextColor(UI_WHITE);
    setCur(x0 + 15 + gap, y - 2);
    printT(sk);
  }
  if (pc < 0) return;
  int x = x0 + skW;
  gfx->drawRoundRect(x, y, w, h, 2, col);
  gfx->fillRect(x + w, y + 3, nub, 5, col);  // borne
  if (charging) {
    // rayo de carga (zigzag) en vez de la barra de nivel; el porcentaje sigue al lado
    uint16_t bolt = C565(0xff, 0xd9, 0x4a);
    int bx = x + w / 2;
    gfx->fillTriangle(bx + 3, y + 1, bx - 4, y + 6, bx + 1, y + 6, bolt);
    gfx->fillTriangle(bx - 1, y + 5, bx + 4, y + 5, bx - 3, y + 10, bolt);
  } else {
    int fw = (w - 4) * pc / 100;
    if (fw > 0) gfx->fillRect(x + 2, y + 2, fw, h - 4, col);
  }
  // cifra al lado del icono (tamano 2, como la racha): se lee de un vistazo
  gfx->setTextColor(col);
  setCur(x + iconW + gap, y - 2);  // texto 16 px, icono 11: centros alineados
  printT(label);
}

void drawHeader(const char *name, uint16_t nameColor, const char *msg, uint16_t streak) {
  drawBattery(streak);
  gfx->setTextColor(nameColor);
  setSize(3);
  setCur(centerX(name, 3), 52);
  printT(name);
  gfx->setTextColor(inkColor());
  setSize(2);
  setCur(centerX(msg, 2), 90);
  printT(msg);
}

// animacion de la ceremonia (10s): despedida = reverencia con corazones y se
// aleja caminando; escapada = se asusta y sale corriendo. Sustituye al idle.
void drawCeremony() {
  if (!pmd.loaded) { drawPet(); return; }  // respaldo si no hay sprite PMD
  uint32_t now = millis();
  float t = pet.ceremonyT();               // 0..1 a lo largo de los 10s
  bool panic = (pet.ceremony == CER_RUNAWAY);
  int x = CX, y = PET_GROUND;
  uint8_t act = PMD_IDLE;

  if (panic) {
    // final triste: penumbra azulada + lluvia
    for (int i = 0; i < 46; i++) {
      int rx = (i * 47 + now / 3) % LCD_WIDTH;
      int ry = (i * 91 + now / 2) % (LCD_HEIGHT + 4);
      gfx->drawLine(rx, ry, rx - 3, ry + 12, C565(0x6a, 0x84, 0xb0));
    }
    bool fade = false;
    if (t < 0.30f) {                       // cabizbajo, temblando
      act = pmd.has(PMD_HURT) ? PMD_HURT : PMD_IDLE;
      x = CX + (int)(4 * sinf(now * 0.04f));
    } else {                               // se aleja despacio y se desvanece
      act = pmd.has(PMD_WALKL) ? PMD_WALKL : PMD_IDLE;
      x = CX - (int)(((t - 0.30f) / 0.70f) * (CX + 120));
      fade = (t > 0.6f) && ((now / 160) % 2 == 0);  // parpadea hacia la silueta
    }
    drawPmdAct(act, x, y, now, true, fade, 5);  // fade=silueta: se difumina al irse
    // lagrima cayendo del bicho
    if (t < 0.55f) {
      int ty = y - 150 + (int)((now / 6) % 40);
      gfx->fillRect(x + 6, ty, 3, 6, C565(0x9a, 0xc4, 0xe8));
    }
    return;
  }

  // despedida epica: halo dorado pulsante + chispas y corazones que ascienden
  int gcy = PET_GROUND - 96;
  for (int k = 0; k < 4; k++) {
    int r = 60 + k * 34 + (int)(10 * sinf(now * 0.02f));
    gfx->drawCircle(CX, gcy, r, C565(0xff, 0xdf, 0x8a));
  }
  for (int i = 0; i < 16; i++) {
    int px = (i * 71 + 28) % LCD_WIDTH;
    int py = 410 - (int)((now / 8 + i * 70) % 360);   // suben y reaparecen abajo
    if (py < 30) continue;
    if (i % 4 == 0) drawMap(SPR_HEART, 32, px - 8, py - 8, 1, false);  // corazoncito
    else gfx->fillRect(px, py, 4, 4, (i % 2) ? C565(0xff, 0xe7, 0x9f) : C565(0xff, 0x9a, 0xc0));
  }

  if (t < 0.45f) {                         // reverencia / pose de despedida
    act = pmd.has(PMD_POSE) ? PMD_POSE : (pmd.has(PMD_NOD) ? PMD_NOD : PMD_IDLE);
  } else {                                 // se aleja por la derecha
    act = pmd.has(PMD_WALKR) ? PMD_WALKR : PMD_IDLE;
    x = CX + (int)(((t - 0.45f) / 0.55f) * (CX + 140));
  }
  drawPmdAct(act, x, y, now, true, false, 5);
  if (pet.showHeart())                     // corazon grande siguiendo al bicho
    drawMap(SPR_HEART, 32, x + 50, y - 190, 2, false);
}

// dialogo de decision (2 botones apilados): evolucionar/mantener o despedirse/quedaros
void drawChoiceDialog() {
  const char *q, *o1, *o2;
  uint16_t c1, c2, t1, t2;
  static char ask[40];
  if (choiceKind == 1) {  // evolucion
    q = T(S_EVO_Q); o1 = T(S_EVO_TAP); o2 = T(S_EVO_KEEP);
    c1 = UI_BTN_BAD; t1 = UI_WHITE; c2 = UI_TRACK; t2 = UI_INK;
#if HAS_GAME_MENU
  } else if (choiceKind == 3) {  // with a stone
    const int8_t st = pet.stoneToOffer();
    snprintf(ask, sizeof(ask), T(S_STONE_ASK_FMT), st >= 0 ? T((StrId)(S_STONE_FIRE + st)) : "?");
    q = ask; o1 = T(S_EVO_TAP); o2 = T(S_EVO_KEEP);
    c1 = UI_BTN_BAD; t1 = UI_WHITE; c2 = UI_TRACK; t2 = UI_INK;
#endif
  } else {                // despedida
    q = T(S_FAR_Q); o1 = T(S_FAR_GO); o2 = T(S_FAR_STAY);
    c1 = UI_BAR_WARN; t1 = UI_INK; c2 = UI_BTN_OK; t2 = UI_WHITE;
  }
  gfx->fillRoundRect(73 + UI_DX, 156, 320, 188, 16, UI_WHITE);
  gfx->drawRoundRect(73 + UI_DX, 156, 320, 188, 16, UI_INK);
  gfx->setTextColor(UI_INK);
  setSize(2);
  setCur(centerX(q, 2), 176);
  printT(q);
  gfx->fillRoundRect(93 + UI_DX, 206, 280, 52, 12, c1);     // boton accion
  gfx->setTextColor(t1);
  setCur(centerX(o1, 2), 224);
  printT(o1);
  gfx->fillRoundRect(93 + UI_DX, 268, 280, 52, 12, c2);     // boton mantener/quedaros
  gfx->setTextColor(t2);
  setCur(centerX(o2, 2), 286);
  printT(o2);
}

// boton-CTA rojo y grande para evolucionar (pulsa para llamar la atencion)
void drawEvolveButton() {
  uint32_t now = millis();
  int p = (int)(5 * sinf(now * 0.006f));  // late: -5..5
  int x = EVO_BTN_X - p, y = EVO_BTN_Y - p, w = EVO_BTN_W + 2 * p, h = EVO_BTN_H + 2 * p;
  gfx->fillRoundRect(x, y, w, h, 18, UI_BTN_BAD);
  gfx->drawRoundRect(x, y, w, h, 18, UI_WHITE);
  gfx->drawRoundRect(x + 2, y + 2, w - 4, h - 4, 16, UI_WHITE);
  gfx->setTextColor(UI_WHITE);
  setSize(3);
  const char *t = T(S_EVO_TAP);
  setCur(centerX(t, 3), y + h / 2 - 11);
  printT(t);
}

// boton-CTA dorado de despedida: "<nombre> quiere decirte algo..."
void drawFarewellButton() {
  uint32_t now = millis();
  int p = (int)(4 * sinf(now * 0.005f));
  int x = FAR_BTN_X - p, y = FAR_BTN_Y - p, w = FAR_BTN_W + 2 * p, h = FAR_BTN_H + 2 * p;
  gfx->fillRoundRect(x, y, w, h, 16, UI_BAR_WARN);
  gfx->drawRoundRect(x, y, w, h, 16, UI_INK);
  char buf[52];
  const char *nm = pet.nick[0] ? pet.nick : dexName(pet.speciesId);
  snprintf(buf, sizeof(buf), T(S_FAREWELL_BTN), nm);
  gfx->setTextColor(UI_INK);
  setSize(2);
  setCur(centerX(buf, 2), y + h / 2 - 8);
  printT(buf);
}

// boton-CTA sombrio de escapada por abandono: "<nombre> se siente abandonado..."
// (final triste: azul-gris oscuro, latido lento y apagado)
void drawRunawayButton() {
  uint32_t now = millis();
  int p = (int)(3 * sinf(now * 0.003f));
  int x = FAR_BTN_X - p, y = FAR_BTN_Y - p, w = FAR_BTN_W + 2 * p, h = FAR_BTN_H + 2 * p;
  gfx->fillRoundRect(x, y, w, h, 16, C565(0x3a, 0x44, 0x5a));
  gfx->drawRoundRect(x, y, w, h, 16, C565(0x70, 0x80, 0x98));
  char buf[52];
  const char *nm = pet.nick[0] ? pet.nick : dexName(pet.speciesId);
  snprintf(buf, sizeof(buf), T(S_RUNAWAY_BTN), nm);
  gfx->setTextColor(C565(0xc8, 0xd2, 0xe0));
  setSize(2);
  setCur(centerX(buf, 2), y + h / 2 - 8);
  printT(buf);
}

// animacion epica de evolucion: halo radial + rayos giratorios + parpadeo del
// sprite acelerando + chispas que salen disparadas + fogonazo final
void drawEvolveFX(uint32_t now) {
  float t = pet.evolveT();          // 0..1
  int cx = CX, cy = PET_GROUND - 96;

  // halo radial que crece y pulsa
  int halo = 36 + (int)(t * 150) + (int)(8 * sinf(now * 0.02f));
  for (int k = 0; k < 4; k++) {
    int r = halo - k * 7;
    if (r > 0) gfx->drawCircle(cx, cy, r, UI_WHITE);
  }
  // rayos giratorios desde el centro del bicho
  float base = now * 0.004f;
  for (int i = 0; i < 12; i++) {
    float a = base + i * (float)(PI / 6);
    int len = 90 + (int)(70 * (0.5f + 0.5f * sinf(now * 0.012f + i)));
    gfx->drawLine(cx, cy, cx + (int)(cosf(a) * len), cy + (int)(sinf(a) * len), UI_WHITE);
  }
  // parpadeo entre la forma ANTERIOR y la NUEVA (siluetas), acelerando; al
  // final (t>0.9) se queda fija en la nueva para el fogonazo de revelado
  int period = 60 + (int)(220 * (1.0f - t));
  bool showOld = t < 0.9f && evoPmd.loaded && ((now / period) % 2) == 0;
  if (showOld) drawPmdActM(evoPmd, PMD_IDLE, cx, PET_GROUND, 0, true, true, 5);
  else drawPmdAct(PMD_IDLE, cx, PET_GROUND, 0, true, true, 5);
#if !HAS_PARTICLES  // with particles, fxEvents() draws sparkles in towards the pet instead
  // chispas que salen disparadas
  for (int i = 0; i < 10; i++) {
    float a = i * (float)(PI / 5) + t * 4.0f;
    int d = (int)((now / 14 + i * 33) % 200);
    int sx = cx + (int)(cosf(a) * d), sy = cy + (int)(sinf(a) * d);
    gfx->fillRect(sx - 2, sy - 2, 5, 5, (i & 1) ? C565(0xff, 0xe0, 0x70) : UI_WHITE);
  }
#endif
  // fogonazo final antes de revelar la forma nueva
  if (t > 0.9f) gfx->fillCircle(cx, cy, (int)(300 * (t - 0.9f) / 0.1f), UI_WHITE);
}

void drawPet() {
  if (pmd.loaded) {
    drawPetPMD();
    return;
  }
  if (mon.loaded) {
    drawPetSD();
    return;
  }
  int fi = flashIdxForDex(pet.speciesId);
  if (fi < 0) {
    // sin SD y sin sprite de flash: aviso claro de que faltan sprites
    gfx->setTextColor(inkColor());
    setSize(6);
    setCur(CX - 18, PET_CY - 80);
    printT("?");
    setSize(2);
    const char *l1 = T(S_NO_SPRITES);
    setCur(centerX(l1, 2), PET_CY - 4);
    printT(l1);
    const char *l2 = T(S_LOAD_SPRITES);
    setCur(centerX(l2, 2), PET_CY + 20);
    printT(l2);
    return;
  }
  const Species &sp = SPECIES[fi];
  int s = sp.scale;
  int x = CX - 16 * s;
  int y = PET_CY - 16 * s;

  // animacion de evolucion: alterna la silueta de la forma anterior y la nueva
  if (pet.evolving()) {
    bool flash = (millis() / 300) % 2;
    int16_t showDex = (flash && pet.prevSpeciesId >= 0) ? pet.prevSpeciesId : pet.speciesId;
    int sfi = flashIdxForDex(showDex);
    if (sfi >= 0) {
      const Species &show = SPECIES[sfi];
      drawMap(show.sprite, SPRITE_H, CX - 16 * show.scale, PET_CY - 16 * show.scale, show.scale, flash);
    }
    return;
  }

  PetMood m = pet.mood();
  if (m == MOOD_HAPPY && (millis() / 500) % 2) y -= 6;  // saltito

  drawMap(sp.sprite, SPRITE_H, x, y, s, false);

  // expresiones superpuestas usando las anclas de la especie
  bool blink = (millis() % 3500 < 300);
  if (m == MOOD_SLEEPING || blink) {
    overlayEye(sp, x, y, s, sp.eyeColL);
    overlayEye(sp, x, y, s, sp.eyeColR);
  }
  if (m == MOOD_EATING) overlayMouth(sp, x, y, s, true);
  else if (m == MOOD_SAD) overlayMouth(sp, x, y, s, false);

  if (pet.showHeart()) drawMap(SPR_HEART, 32, x + 20 * s, y - 2 * s, 2, false);
}

// ---------- escena de bano ----------

#define BATH_MS 3000

void startBath() {
  if (pet.isEgg() || pet.sleeping || pet.ceremony || bathUntil) return;
  bathUntil = millis() + BATH_MS;
  bathPending = true;
  beh.mode = 0;  // it stands still in the tub
  beh.targetX = beh.x;
  beh.until = bathUntil;
}

// A pixel map of rows x cols at scale s, with nothing drawn below clipY (the
// tub rises from the ground and sinks back into it).
static void drawMapClip(const char *const *map, int rows, int cols, int x, int y, int s, int clipY) {
  for (int r = 0; r < rows && y + (r + 1) * s <= clipY; r++)
    for (int c = 0; c < cols; c++)
      if (map[r][c] != '.') gfx->fillRect(x + c * s, y + r * s, s, s, spriteColor(map[r][c]));
}

void drawBath() {
  uint32_t now = millis();
  if (!timeLeft(bathUntil)) {
    bathUntil = 0;
    if (bathPending) {
      bathPending = false;
      pet.clean();
      // pose de alegria al quedar limpio
      if (pmd.has(PMD_POSE)) {
        beh.mode = 2;
        beh.act = PMD_POSE;
        beh.t0 = now;
        beh.until = now + pmdActTotalMs(pmd.acts[PMD_POSE]) * 2;
      }
    }
    return;
  }
  // A tub comes up in front of it (0.4 s), a sponge scrubs its head while the
  // suds pile up, and the tub sinks back (the last 0.5 s) leaving it shining.
  const uint32_t e = BATH_MS - (bathUntil - now);
  const int cx = (int)beh.x, clip = PET_GROUND + 6;
  const float up = e < 400 ? e / 400.0f : e > 2500 ? (BATH_MS - e) / 500.0f : 1.0f;
  const int rim = PET_GROUND + 4 - (int)(44 * up);
  if (e < 2500)
    for (int i = 0; i < 5; i++)  // bubbles rising from the water
      drawMapClip(SPR_BUBBLE, 4, 4, cx - 60 + i * 28 + (i % 2) * 6, rim - 14 - (int)(e * 0.08f + i * 31) % 130,
                  2 + i % 2, clip);
  drawMapClip(SPR_TUB, 11, 44, cx - 88, rim, 4, clip);
  if (e >= 2500) {  // clean: sparkles
    for (int i = 0; i < 7; i++) {
      const int sx = cx - 60 + i * 20, sy = rim - 50 - (i % 3) * 22;
      const uint16_t col = (i % 2) ? UI_BAR_WARN : UI_WHITE;
      gfx->fillRect(sx - 6, sy - 1, 13, 3, col);
      gfx->fillRect(sx - 1, sy - 6, 3, 13, col);
    }
    return;
  }
  static const int8_t SUDS_X[10] = { -84, -20, 52, -62, 28, -40, 70, 4, -6, 40 };
  const int suds = e < 400 ? 3 : 3 + (int)((e - 400) / 300);
  for (int k = 0; k < suds && k < 10; k++)  // on the rim, more and more
    drawMapClip(SPR_SUDS, 6, 6, cx + SUDS_X[k], rim - 16 - (k % 3) * 5, 3 + k % 2, clip);
  if (e > 1000)  // and on its head
    for (int k = 0; k < 3 && k < (int)((e - 1000) / 300); k++)
      drawMapClip(SPR_SUDS, 6, 6, cx - 34 + k * 24, rim - 78 + (k % 2) * 8, 3, clip);
  drawMapClip(SPR_DUCK, 9, 10, cx + 46, rim - 24 + (int)(sinf(e / 200.0f) * 2), 3, clip);
  if (e > 400) {
    const int sx = cx + (int)(sinf(e / 130.0f) * 34), sy = rim - 62 + (int)(cosf(e / 260.0f) * 6);
    drawMapClip(SPR_SPONGE, 8, 12, sx - 24, sy - 16, 4, clip);
  }
}

// ---------- mascota PMD: comportamiento ----------

uint32_t pmdActTotalMs(const PmdAct &a) {
  uint32_t t = 0;
  for (uint8_t i = 0; i < a.frames; i++) t += a.ms[i];
  return t ? t : 100;
}

uint8_t pmdFrameAt(const PmdAct &a, uint32_t t, bool loop) {
  uint32_t total = pmdActTotalMs(a);
  if (!loop && t >= total) return a.frames - 1;
  t %= total;
  uint8_t i = 0;
  // guarda: nunca mas vueltas que frames, por si un .bin corrupto trae ms[]=0
  // pese al saneo de la carga (defensa en profundidad)
  for (uint8_t guard = 0; guard < a.frames && t >= a.ms[i]; guard++) {
    t -= a.ms[i];
    i = (i + 1) % a.frames;
  }
  return i;
}

// dibuja una accion anclada por la base (centro-x, suelo) y devuelve su escala
// dibuja una accion de un PmdMon concreto (m); drawPmdAct usa el global pmd
void drawPmdActM(PmdMon &m, uint8_t actId, int cx, int groundY, uint32_t t, bool loop, bool sil, uint8_t maxS) {
  const PmdAct &a = m.acts[actId];
  if (!a.frames) return;
  uint8_t sBase = m.acts[PMD_IDLE].h ? 170 / m.acts[PMD_IDLE].h : 5;
  if (sBase < 2) sBase = 2;
  if (sBase > maxS) sBase = maxS;
  uint8_t s = sBase;
  while (s > 2 && a.h * s > 250) s--;  // acciones con frame grande (ataque)
  uint8_t fi = pmdFrameAt(a, t, loop);
  const uint8_t *fr = a.data + (uint32_t)fi * a.w * a.h;
  // anclar por los pies (a.base), no por el alto del lienzo: asi las acciones
  // con padding distinto (Hurt, Eat...) quedan todas a la misma altura de suelo
  int x0 = cx - a.w * s / 2, y0 = groundY - (a.base ? a.base : a.h) * s;
  for (int r = 0; r < a.h; r++) {
    const uint8_t *row = fr + r * a.w;
    forRuns(a.w, [&](int c) { return indexedKey(row[c], sil); },
            [&](int c0, int len, int k) { gfx->fillRect(x0 + c0 * s, y0 + r * s, len * s, s, sil ? INK_K : m.pal[k]); });
  }
}
void drawPmdAct(uint8_t actId, int cx, int groundY, uint32_t t, bool loop, bool sil, uint8_t maxS) {
  drawPmdActM(pmd, actId, cx, groundY, t, loop, sil, maxS);
}

// elige el siguiente capricho del bicho cuando esta contento
void behNext() {
  uint32_t now = millis();
  beh.t0 = now;
  int r = random(100);
  // a playful one is always on the move, a calm one mostly stands and breathes
  const int walkP = pet.nature == NAT_PLAYFUL ? 45 : pet.nature == NAT_CALM ? 25 : 35;
  const int flairP = pet.nature == NAT_PLAYFUL ? 80 : pet.nature == NAT_CALM ? 45 : 60;
  if (r < walkP && (pmd.has(PMD_WALKL) || pmd.has(PMD_WALKR))) {
    beh.mode = 1;  // paseo
    beh.targetX = 150 + UI_DX + random(176);
    beh.until = now + 15000;
  } else if (r < flairP) {
    // gesto aleatorio entre los disponibles
    // (Hop fuera: salta demasiado alto; Sit fuera: mira hacia atras)
    // A vain one poses more and a sleepyhead nods more: theirs is in twice.
    const uint8_t extra = pet.nature == NAT_VAIN ? PMD_POSE : pet.nature == NAT_SLEEPY ? PMD_NOD
                        : pet.nature == NAT_CALM ? PMD_BREATH : PMD_IDLE;
    const uint8_t flair[] = { PMD_POSE, PMD_NOD, PMD_BREATH, extra };
    uint8_t pick[4], n = 0;
    for (uint8_t f : flair)
      if (f != PMD_IDLE && pmd.has(f)) pick[n++] = f;
    if (n) {
      beh.mode = 2;
      beh.act = pick[random(n)];
      beh.until = now + pmdActTotalMs(pmd.acts[beh.act]);
      return;
    }
    beh.mode = 0;
    beh.until = now + 2000 + random(3000);
  } else {
    beh.mode = 0;  // mirar al frente
    beh.until = now + 2000 + random(3000);
  }
}

void drawPetPMD() {
  uint32_t now = millis();

  if (pet.evolving()) {
    drawEvolveFX(now);
    return;
  }
  if (evoPmd.loaded) evoPmd.unload();  // termino la evolucion: libera la forma anterior

  PetMood m = pet.mood();
  uint8_t act;
  bool loop = true;
  if (m == MOOD_SLEEPING && pmd.has(PMD_SLEEP)) {
    act = PMD_SLEEP;
    beh.mode = 0;
  } else if (m == MOOD_EATING && pmd.has(PMD_EAT)) {
    act = PMD_EAT;
    beh.t0 = 0;
  } else if (m == MOOD_SAD && pmd.has(PMD_HURT)) {
    act = PMD_HURT;
  } else {
    // contento: el planificador decide (idle / paseo / gesto)
    if (now > beh.until) behNext();
    if (beh.mode != 1) walkLast = 0;  // al volver a caminar no se cuenta el tiempo parado
    if (beh.mode == 1) {
      float d = beh.targetX - beh.x;
      if (fabsf(d) < 4) {
        behNext();
        act = PMD_IDLE;
      } else {
        // 30 px/s de diseno (3 px por frame a 10 fps), midiendo el tiempo real: con menos frames
        // por segundo camina igual de rapido
        uint32_t dt = walkLast ? now - walkLast : 100;
        uint32_t cap = frameIntervalMs(powerCtx(now)) + 100;  // un hueco mayor (otra pantalla de por medio) no es un paso largo
        if (dt > cap) dt = cap;
        walkLast = now;
        float step = 30.0f * dt / 1000.0f;
        if (step > fabsf(d)) step = fabsf(d);  // un frame lento no sobrepasa el destino
        beh.x += d > 0 ? step : -step;
        act = (d > 0) ? PMD_WALKR : PMD_WALKL;
      }
    } else {
      act = (beh.mode == 2) ? beh.act : PMD_IDLE;
      loop = false;
    }
    if (!pmd.has(act)) act = PMD_IDLE;
  }

  int lift = 0;
#if HAS_MIC
  if (m == MOOD_HAPPY && (timeLeft(clapUntil) || dancing)) {  // it turns to the sound
    const bool clap = timeLeft(clapUntil);
    act = !clap && (now / 900) % 2 ? PMD_POSE : PMD_IDLE;  // the hop's frames are drawn smaller: a bounce instead
    if (!pmd.has(act)) act = PMD_IDLE;
    loop = true;
    lift = (int)((clap ? 26 : 12) * fabsf(sinf(now * (clap ? 0.008f : 0.0065f))));
  }
#endif
  drawPmdAct(act, (int)beh.x, PET_GROUND - lift, now - beh.t0, loop || act == PMD_IDLE, false, 5);

#if !HAS_PARTICLES  // with particles, fxEvents() sends up a stream of hearts instead
  if (pet.showHeart()) drawMap(SPR_HEART, 32, (int)beh.x + 50, PET_GROUND - 190, 2, false);
#endif
}

// sprite animado desde la SD: zoom entero por pixel, frames a su ritmo
void drawPetSD() {
  int s = mon.scale;
  int w = mon.w * s, h = mon.h * s;
  int x = CX - w / 2;
  int y = PET_CY - h / 2;

  bool sil = false;
  if (pet.evolving()) {
    sil = (millis() / 300) % 2;
  } else if (pet.mood() == MOOD_HAPPY && (millis() / 500) % 2) {
    y -= 6;  // saltito
  }

  uint16_t fm = mon.frameMs ? mon.frameMs : 100;
  uint16_t fi = pet.sleeping ? 0 : (millis() / fm) % mon.frames;
  const uint8_t *fr = mon.data + (uint32_t)fi * mon.w * mon.h;
  for (int r = 0; r < mon.h; r++) {
    const uint8_t *row = fr + r * mon.w;
    forRuns(mon.w, [&](int c) { return indexedKey(row[c], sil); },
            [&](int c0, int len, int k) { gfx->fillRect(x + c0 * s, y + r * s, len * s, s, sil ? INK_K : mon.pal[k]); });
  }

  // emotes en vez de expresiones (los sprites importados no tienen anclas)
  if (pet.showHeart()) drawMap(SPR_HEART, 32, x + w - 30, y - 50, 2, false);
}

// ojo cerrado: borra el ojo 3x4 y dibuja el parpado
void overlayEye(const Species &sp, int x, int y, int s, int col) {
  gfx->fillRect(x + col * s, y + sp.eyeRow * s, 3 * s, 4 * s, sp.bodyColor);
  gfx->fillRect(x + col * s, y + (sp.eyeRow + 2) * s, 3 * s, s, INK_K);
}

// borra la sonrisa base y pinta boca abierta (comer) o ceno (triste)
void overlayMouth(const Species &sp, int x, int y, int s, bool open) {
  int mc = sp.mouthCol, mr = sp.mouthRow;
  gfx->fillRect(x + (mc - 3) * s, y + mr * s, 7 * s, 2 * s, sp.bodyColor);
  if (open) {
    gfx->fillRect(x + (mc - 2) * s, y + mr * s, 5 * s, 2 * s, INK_K);
  } else {
    gfx->fillRect(x + (mc - 2) * s, y + mr * s, 5 * s, s, INK_K);
    gfx->fillRect(x + (mc - 3) * s, y + (mr + 1) * s, s, s, INK_K);
    gfx->fillRect(x + (mc + 3) * s, y + (mr + 1) * s, s, s, INK_K);
  }
}

void drawPoops() {
  for (int i = 0; i < pet.poops; i++) {
    drawMap(SPR_POOP, 32, 36 + i * 46, 244, 2, false);
  }
}

void drawBars() {
  drawBar(78 + UI_DX, 318, T(S_BAR_FOOD), pet.fullness);
  drawBar(244 + UI_DX, 318, T(S_BAR_JOY), pet.joy);
  drawBar(78 + UI_DX, 346, T(S_BAR_ENE), pet.energy);
  drawBar(244 + UI_DX, 346, T(S_BAR_HYG), pet.hygiene);
}

// Separacion entre la etiqueta y su barra en la fila de necesidades. Estaba fija
// en 48 px, justo lo que ocupan 4 letras latinas a escala 2, sin margen. Las
// etiquetas japonesas son mas anchas (ごきげん son 4 kana, ~64 px) y se metian
// dentro de la barra. Se deriva de la etiqueta mas larga, con el 48 de suelo
// para que en los idiomas latinos no cambie nada.
// Requiere el tamano de texto 2 ya puesto, porque textW() lo necesita.
static int barLabelGap() {
  const StrId ids[] = { S_BAR_FOOD, S_BAR_JOY, S_BAR_ENE, S_BAR_HYG };
  int ancho = 0;
  for (StrId id : ids) {
    int w = textW(T(id), 2);
    if (w > ancho) ancho = w;
  }
  // por debajo del umbral original se deja EXACTAMENTE 48, para no mover nada en
  // los idiomas latinos; por encima se anade aire para que la etiqueta respire
  return ancho <= 48 ? 48 : ancho + 8;
}

void drawBar(int x, int y, const char *label, uint8_t val) {
  gfx->setTextColor(inkColor());
  setSize(2);
  setCur(x, y);
  printT(label);
  int gap = barLabelGap();
  // las dos columnas empiezan en 78 y 244: la barra de la primera tiene que
  // acabar antes de la etiqueta de la segunda, y ambas se pintan igual de anchas
  int bw = 232 - (78 + gap);
  if (bw > 100) bw = 100;   // con etiquetas latinas sale 100, como estaba
  int bx = x + gap, bh = 15;
  uint16_t fill = (val >= 50) ? UI_BAR_OK : (val >= 25) ? UI_BAR_WARN : UI_BAR_BAD;
  gfx->fillRoundRect(bx, y, bw, bh, 4, UI_TRACK);
  int fw = (bw - 4) * val / 100;
  if (fw > 0) gfx->fillRoundRect(bx + 2, y + 2, fw, bh - 4, 3, fill);
}

// Away, the four buttons would do nothing: one button in their place calls it home.
static void drawRecallButton() {
  const uint16_t blue = C565(0x3a, 0x6f, 0xa0);
  gfx->fillRoundRect(CX - RECALL_W / 2, RECALL_Y, RECALL_W, RECALL_H, 16, blue);
  gfx->drawRoundRect(CX - RECALL_W / 2, RECALL_Y, RECALL_W, RECALL_H, 16, UI_WHITE);
  gfx->setTextColor(UI_WHITE);
  setSize(2);
  setCur(centerX(T(S_RECALL), 2), RECALL_Y + 16);
  printT(T(S_RECALL));
}

static void drawRecallAsk() {
  gfx->fillRoundRect(CX - 170, RECALL_DLG_Y, 340, 176, 16, UI_WHITE);
  gfx->drawRoundRect(CX - 170, RECALL_DLG_Y, 340, 176, 16, UI_INK);
  char q[48];
  snprintf(q, sizeof(q), T(S_RECALL_ASK_FMT), pet.nick[0] ? pet.nick : dexName(pet.speciesId));
  setSize(2);
  gfx->setTextColor(UI_INK);
  setCur(centerX(q, 2), RECALL_DLG_Y + 22);
  printT(q);
  gfx->setTextColor(UI_MUTED);
  setCur(centerX(T(S_RECALL_NOTE1), 2), RECALL_DLG_Y + 54);
  printT(T(S_RECALL_NOTE1));
  setCur(centerX(T(S_RECALL_NOTE2), 2), RECALL_DLG_Y + 76);
  printT(T(S_RECALL_NOTE2));
  gfx->fillRoundRect(CX - 130, RECALL_DLG_BTN_Y, 120, 50, 12, UI_BTN_OK);
  gfx->fillRoundRect(CX + 10, RECALL_DLG_BTN_Y, 120, 50, 12, UI_BTN_BAD);
  gfx->setTextColor(UI_WHITE);
  setCur(CX - 70 - textW(T(S_YES), 2) / 2, RECALL_DLG_BTN_Y + 17);
  printT(T(S_YES));
  setCur(CX + 70 - textW(T(S_NO), 2) / 2, RECALL_DLG_BTN_Y + 17);
  printT(T(S_NO));
}

void drawButtons() {
#if HAS_GAME_MENU
  if (pet.away()) {
    drawRecallButton();
    return;
  }
#endif
  for (int i = 0; i < 4; i++) {
    if (pet.sleeping && i != 2) continue;  // asleep only the light works: the others would be empty frames
    bool off = pet.away();  // de expedicion, nada
    int bx = buttons[i].cx - BTN_HALF, by = buttons[i].cy - BTN_HALF;
    // durmiendo, con suelo de brillo (Guition) LUZ conserva su relleno claro: es el unico modo de despertar
    if ((!pet.sleeping || (i == 2 && BRIGHTNESS_FLOOR > 0)) && !pet.away()) gfx->fillRoundRect(bx, by, 2 * BTN_HALF, 2 * BTN_HALF, 14, UI_WHITE);
    gfx->drawRoundRect(bx, by, 2 * BTN_HALF, 2 * BTN_HALF, 14, inkColor());
    const char *const *icon = i == 2 && pet.sleeping ? SPR_ICON_WAKE : buttons[i].icon;
    if (!off) drawMap(icon, 16, buttons[i].cx - 16, buttons[i].cy - 16, 2, false);
  }
}

const char *eggMsg() {
  switch (pet.eggCracks()) {
    case 0: return T(S_EGG_TOUCH);
    case 1: return T(S_EGG_MOVES);
    default: return T(S_EGG_ALMOST);
  }
}

const char *statusMsg() {
  if (pet.evolving()) return T(S_EVOLVING);
#if HAS_GAME_MENU
  if (pet.away()) return T(S_AWAY);
#endif
#if HAS_MIC
  static char bday[32];
  if (timeLeft(bdayDoneUntil)) return T(S_HAPPY_BDAY);
  if (micActive() && pet.birthdayDue()) {
    if (pet.ageDays() == 1) return T(S_BIRTHDAY_ONE);
    snprintf(bday, sizeof(bday), T(S_BIRTHDAY_FMT), pet.ageDays());
    return bday;
  }
  if (timeLeft(clapUntil)) return T(S_HEARD_YOU);
  if (dancing) return T(S_DANCING);
#endif
#if HAS_SKY_DETAIL
  if (timeLeft(goodMorningUntil)) return T(S_GOOD_MORNING);
#endif
  if (bathUntil) return "Splish splash!";  // onomatopeya universal
  if (pet.sleeping) return "Zzz...";
  if (pet.eating()) return T(S_EATING);
  if (pet.showHeart()) return T(S_LIKES);
  if (pet.fullness < 25) return T(S_HUNGRY);
  if (pet.hygiene < 25) return T(S_NEEDS_BATH);
  if (pet.energy < 25) return T(S_EXHAUSTED);
  if (pet.joy < 25) return T(S_SAD);
#if HAS_ENCOUNTERS
  if (wildDex) return wildMsg;
#endif
  // what its nature asks for, a while before the need gets serious
  if (pet.nature == NAT_GLUTTON && pet.fullness < 50) return T(S_WANT_FOOD);
  if (pet.nature == NAT_PLAYFUL && pet.joy < 60) return T(S_WANT_PLAY);
  if (pet.nature == NAT_VAIN && pet.hygiene < 60) return T(S_WANT_BATH);
  if (pet.nature == NAT_SLEEPY && pet.energy < 50) return T(S_SLEEPY);
#if HAS_SKY_DETAIL
  // the weather, every other few seconds
  if (weatherTalk != daylife::WT_NONE && (millis() / 6000) % 2) return T((StrId)(S_WT_LOVES_RAIN + weatherTalk - 1));
  if (daylife::drowsyHour(clockHour(), pet.nature == NAT_SLEEPY)) return T(S_SLEEPY);
#endif
  if (pet.weight > 60) return T(S_CHUBBY);
  if (pet.shiny && pet.ageMinutes < 15) return T(S_IS_SHINY);
  return T(S_HAPPY);
}

// dibuja un mapa de n x n pixeles escalado; silhouette=true lo pinta en tinta
void drawMap(const char *const *map, int n, int x, int y, int s, bool silhouette) {
  for (int r = 0; r < n; r++) {
    const char *row = map[r];
    forRuns(n, [&](int c) { return charKey(row[c], silhouette); },
            [&](int c0, int len, int k) { gfx->fillRect(x + c0 * s, y + r * s, len * s, s, silhouette ? INK_K : spriteColor((char)k)); });
  }
}
