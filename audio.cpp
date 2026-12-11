#include "audio.h"
#include "pin_config.h"
#include <Arduino.h>
#include <Wire.h>
#include <ESP_I2S.h>
#include <Preferences.h>

#if HAS_AUDIO

// ---------------------------------------------------------------------------
// Audio del TamaPoke: códec ES8311 (DAC -> amplificador PA -> altavoz) por I2S.
// Init del ES8311 portado del driver oficial de Espressif (esp-bsp), fijado a
// MCLK=4.096MHz (256*fs), 16kHz, 16-bit, esclavo I2S. Los efectos son tonos
// cuadrados (estilo Game Boy) sintetizados en una tarea aparte para no
// bloquear el loop de juego.
// The P4 Knob has an ES8389 instead (AUDIO_CODEC_ES8389, es8389Init below);
// the I2S format, the synth and the amplifier handling are the same.
// ---------------------------------------------------------------------------

#if AUDIO_CODEC_ES8389
#define CODEC_ADDR 0x10
#else
#define ES8311_ADDR 0x18
#define CODEC_ADDR ES8311_ADDR
#endif
#define SAMPLE_RATE 16000

static I2SClass i2s;
static bool gReady = false;
static bool gOn = true;
static bool gSleeping = false;
static uint8_t gVol = 0;           // nivel de volumen (audio.h): 0 alto, 1 medio, 2 bajo
static bool gIdle = false;          // sin interaccion reciente (ver power.h): el amplificador consume en reposo
static uint32_t gAmpHoldUntil = 0;  // un efecto pedido en reposo mantiene el amplificador encendido hasta aqui
static bool gAmpHold = false;       // (indicador aparte: asi la comparacion no falla al dar la vuelta millis())
static uint32_t gAmpOnAt = 0;       // cuando se encendio el amplificador
static QueueHandle_t gQ = nullptr;
static volatile uint32_t gSoundUntil = 0;  // a sound effect is playing until about then

// El NS4150B tarda bastante mas de 8 ms en estabilizarse tras cada apagado, asi
// que encenderlo justo antes de cada efecto se comia los cortos: el jingle de
// arranque (440 ms) se oia y los pitidos de 35 ms no. Se deja encendido mientras
// haya sonido y la mascota este despierta, como en el ejemplo verificado de
// Waveshare, y solo se apaga al dormir o al silenciar.
static void updateAmplifierPower() {
  // gReady evita encenderlo en una placa donde el codec no arranco: ahi el
  // amplificador solo aportaria siseo, porque no va a sonar nada.
  if (gAmpHold && (int32_t)(gAmpHoldUntil - millis()) <= 0) gAmpHold = false;
  bool idleOff = gIdle && !gAmpHold;
  static int last = -1;  // solo se escribe el pin si cambia
  int want = (gReady && gOn && !gSleeping && !idleOff) ? HIGH : LOW;
  if (want != last) {
    last = want;
    if (want == HIGH) gAmpOnAt = millis();
    digitalWrite(PA, want);
  }
}

// ---- I2C del códec ----
static bool esW(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(CODEC_ADDR);
  Wire.write(reg);
  Wire.write(val);
  return Wire.endTransmission() == 0;
}
static uint8_t esR(uint8_t reg) {
  Wire.beginTransmission(CODEC_ADDR);
  Wire.write(reg);
  Wire.endTransmission(false);
  Wire.requestFrom(CODEC_ADDR, 1);
  return Wire.available() ? Wire.read() : 0;
}

#if !AUDIO_CODEC_ES8389
// Secuencia de init VERIFICADA EN ESTA PLACA (proyecto PlaneRadar2.0, misma
// Waveshare 1.75). Clave: reloj DERIVADO DEL BCLK (reg01=0xBF, sin MCLK externo)
// y referencia interna que alimenta el DAC (reg44=0x58); sin esos dos el codec
// respondia por I2C pero no salia audio. 16kHz, 16-bit, esclavo I2S.
static bool es8311Init() {
  Wire.beginTransmission(ES8311_ADDR);
  if (Wire.endTransmission() != 0) return false;

  // open()
  esW(0x0D, 0xFA); esW(0x44, 0x08); esW(0x44, 0x08);  // power up + quirk de 1a escritura
  esW(0x01, 0x30); esW(0x02, 0x00); esW(0x03, 0x10); esW(0x16, 0x24);
  esW(0x04, 0x10); esW(0x05, 0x00); esW(0x0B, 0x00); esW(0x0C, 0x00);
  esW(0x10, 0x1F); esW(0x11, 0x7F);
  esW(0x00, 0x80); esW(0x00, 0x80);                   // reset clock, esclavo
  esW(0x01, 0xBF);                                    // clk src = BCLK (sin MCLK externo)
  { uint8_t r = esR(0x06); r &= ~0x20; esW(0x06, r); }  // SCLK no invertido
  esW(0x13, 0x10); esW(0x1B, 0x0A); esW(0x1C, 0x6A);
  esW(0x44, 0x58);                                    // referencia interna -> alimenta el DAC

  // config_sample(): BCLK*8 = DIG_MCLK
  esW(0x02, 0x18); esW(0x05, 0x00); esW(0x03, 0x10); esW(0x04, 0x20);
  { uint8_t r = esR(0x07); r &= 0xC0; esW(0x07, r); }
  esW(0x08, 0xFF);
  { uint8_t r = esR(0x06); r &= 0xE0; r |= 0x03; esW(0x06, r); }  // bclk_div=4

  // formato I2S 16-bit
  esW(0x09, 0x0C); esW(0x0A, 0x0C);

  // start() DAC esclavo
  esW(0x00, 0x80); esW(0x01, 0xBF); esW(0x09, 0x0C); esW(0x0A, 0x0C);
  esW(0x17, 0xBF); esW(0x0E, 0x02); esW(0x12, 0x00); esW(0x14, 0x1A);
  esW(0x0D, 0x01); esW(0x15, 0x40); esW(0x37, 0x08); esW(0x45, 0x00);

  // volumen + unmute
  esW(0x32, 0xBF);                                    // volumen DAC ~0 dB
  { uint8_t r = esR(0x31); r &= 0x9F; esW(0x31, r); }  // unmute
  return true;
}

#endif  // !AUDIO_CODEC_ES8389

#if AUDIO_CODEC_ES8389
static bool esU(uint8_t reg, uint8_t mask, uint8_t val) {
  return esW(reg, (esR(reg) & ~mask) | (val & mask));
}

// ES8389 DAC, 16-bit I2S slave clocked from the external MCLK (256*fs). The
// values are those of Waveshare's board_audio library for the P4 Knob
// (Apache-2.0, adapted from Espressif's esp_codec_dev es8389.c): the startup
// table, the board's clocking fix-ups, then bias on and unmute. The DAC volume
// registers 0x46/0x47 stay at 0xBF (0 dB), the level the ES8311 uses; loudness
// comes from the synth amplitude (sfxAmp), as on the other boards.
static bool es8389Init() {
  static const uint8_t kStartup[][2] = {
    {0xF3, 0x00}, {0x00, 0x7E}, {0xF3, 0x38}, {0x24, 0x64}, {0x25, 0x04},
    {0x45, 0x03}, {0x60, 0x2A}, {0x61, 0xC9}, {0x62, 0x4F}, {0x63, 0x06},
    {0x6B, 0x00}, {0x6D, 0x16}, {0x6E, 0xAA}, {0x6F, 0x66}, {0x70, 0x99},
    {0x23, 0x00}, {0x72, 0x10}, {0x73, 0x10}, {0x10, 0xC4}, {0x01, 0x08},
    {0xF1, 0x00}, {0x12, 0x01}, {0x13, 0x01}, {0x14, 0x01}, {0x15, 0x01},
    {0x16, 0x35}, {0x17, 0x09}, {0x18, 0x91}, {0x19, 0x28}, {0x1A, 0x01},
    {0x1B, 0x01}, {0x1C, 0x11}, {0x2A, 0x00}, {0x20, 0x60}, {0x40, 0x60},
    {0xF0, 0x01}, {0x02, 0x00}, {0x04, 0x00}, {0x05, 0x10}, {0x06, 0x00},
    {0x07, 0xC0}, {0x08, 0x00}, {0x09, 0xC0}, {0x0A, 0x80}, {0x0B, 0x04},
    {0x0C, 0x01}, {0x0D, 0x00}, {0x0F, 0x10}, {0x21, 0x1F}, {0x22, 0x7F},
    {0x2F, 0xC0}, {0x30, 0xF4}, {0x31, 0x00}, {0x44, 0x00}, {0x41, 0x7F},
    {0x42, 0x7F}, {0x43, 0x10}, {0x49, 0x0F}, {0x4C, 0xC0}, {0x00, 0x00},
    {0x03, 0xC1}, {0x00, 0x01}, {0x4D, 0x00}, {0x26, 0xBF}, {0x27, 0xBF},
    {0x28, 0xBF}, {0x46, 0xBF}, {0x47, 0xBF}, {0x48, 0xBE},
  };
  Wire.beginTransmission(CODEC_ADDR);
  if (Wire.endTransmission() != 0) return false;
  for (const auto &rv : kStartup)
    if (!esW(rv[0], rv[1])) return false;
  // external MCLK, I2S slave timing, no internal ADC-to-DAC loopback
  esU(0x01, 0x01, 0x00); esU(0x02, 0xC3, 0x00); esU(0x23, 0x80, 0x00); esW(0xF0, 0x12);
  // bias on
  esW(0x4D, 0x00); esU(0x69, 0x20, 0x20); esW(0x61, 0xD9); esW(0x64, 0x8F);
  esW(0x10, 0xE4); esW(0x00, 0x01); esW(0x03, 0xC3); esW(0x24, 0x6A); esW(0x25, 0x0A);
  return esU(0x40, 0x03, 0x00);  // unmute
}
#define codecInit es8389Init
#define CODEC_NAME "ES8389"
#else
#define codecInit es8311Init
#define CODEC_NAME "ES8311"
#endif

// ---- sintetizador de tono cuadrado ----
struct Note { uint16_t f, ms; };

static const Note N_TAP[]    = {{880, 35}};
static const Note N_EAT[]    = {{660, 45}, {0, 12}, {660, 45}};
static const Note N_PLAY[]   = {{784, 45}, {988, 60}};
static const Note N_HEART[]  = {{1047, 55}, {1319, 90}};
static const Note N_HATCH[]  = {{523, 80}, {659, 80}, {784, 110}, {1047, 170}};
static const Note N_EVOLVE[] = {{523, 80}, {659, 80}, {784, 80}, {1047, 90}, {1319, 230}};
static const Note N_MEDAL[]  = {{784, 70}, {0, 25}, {784, 70}, {0, 25}, {1047, 200}};
static const Note N_DENY[]   = {{300, 110}, {200, 170}};
static const Note N_BYE[]    = {{784, 150}, {659, 150}, {523, 280}};
static const Note N_LEVEL[]  = {{784, 70}, {1047, 130}};

struct SfxDef { const Note *n; uint8_t len; };
static const SfxDef SFX[SFX_COUNT] = {
  {N_TAP, 1}, {N_EAT, 3}, {N_PLAY, 2}, {N_HEART, 2}, {N_HATCH, 4},
  {N_EVOLVE, 5}, {N_MEDAL, 5}, {N_DENY, 2}, {N_BYE, 3}, {N_LEVEL, 2},
};

static int16_t buf[256 * 2];  // estéreo intercalado (L=R)

// reproduce un tono (o silencio si f==0) con rampa de ataque/caida anti-click
static void playTone(uint16_t f, uint16_t ms) {
  int total = SAMPLE_RATE * ms / 1000;
  int half = f ? (SAMPLE_RATE / (2 * f)) : 0;  // medio periodo en muestras
  const int16_t amp = sfxAmp(gVol);
  int phase = 0, done = 0;
  bool high = true;
  while (done < total) {
    int n = total - done; if (n > 256) n = 256;
    for (int i = 0; i < n; i++) {
      int16_t s = 0;
      if (f) {
        s = high ? amp : -amp;
        int idx = done + i;
        if (idx < 64) s = (int16_t)(s * idx / 64);                 // ataque
        else if (idx > total - 96) s = (int16_t)(s * (total - idx) / 96);  // caida
        if (++phase >= half) { phase = 0; high = !high; }
      }
      buf[i * 2] = s; buf[i * 2 + 1] = s;
    }
    i2s.write((uint8_t *)buf, n * 4);
    done += n;
  }
}

static void audioTask(void *) {
  uint8_t id;
  for (;;) {
    if (xQueueReceive(gQ, &id, portMAX_DELAY) && gOn && !gSleeping && gReady &&
        id < SFX_COUNT) {
      const SfxDef &d = SFX[id];
      // el NS4150B tarda mas de 8 ms en estabilizarse: si se acaba de encender, el efecto espera
      int32_t since = (int32_t)(millis() - gAmpOnAt);
      if (since >= 0 && since < 50) vTaskDelay(pdMS_TO_TICKS(50 - since));
      gSoundUntil = millis() + 60000;  // until the last tone ends
      for (uint8_t i = 0; i < d.len; i++) playTone(d.n[i].f, d.n[i].ms);
      gSoundUntil = millis() + 250;  // and its echo
    }
  }
}

void audioBegin() {
  // I2S primero: arranca el MCLK que necesita el códec para engancharse
  pinMode(PA, OUTPUT);
  digitalWrite(PA, LOW);   // hasta saber si el sonido esta activado

  i2s.setPins(I2S_BCK_IO, I2S_WS_IO, I2S_DO_IO, I2S_DI_IO, I2S_MCK_IO);
  if (!i2s.begin(I2S_MODE_STD, SAMPLE_RATE, I2S_DATA_BIT_WIDTH_16BIT,
                 I2S_SLOT_MODE_STEREO, I2S_STD_SLOT_BOTH)) {
    Serial.println("I2S begin fallo");
    return;
  }
  if (!codecInit()) { Serial.println(CODEC_NAME " no responde (audio off)"); return; }

  Preferences p;
  p.begin("tamapoke", true);
  gOn = p.getBool("snd", true);
  gVol = p.getUChar("vol", 0) % VOL_LEVELS;
  p.end();

  gReady = true;
  updateAmplifierPower();
  gQ = xQueueCreate(8, sizeof(uint8_t));
  xTaskCreatePinnedToCore(audioTask, "audio", 4096, nullptr, 1, nullptr, 0);
  sfxPlay(SFX_HATCH);  // jingle de arranque (confirma que suena)
}

bool audioBusy() { return gAmpHold && (int32_t)(gAmpHoldUntil - millis()) > 0; }

bool audioPlaying() { return (int32_t)(gSoundUntil - millis()) > 0 || (gQ && uxQueueMessagesWaiting(gQ)); }

void sfxPlay(uint8_t id) {
  if (gReady && gOn && gQ) {
    if (gIdle) {  // un aviso en reposo (p. ej. "listo para evolucionar") tiene que oirse
      gAmpHoldUntil = millis() + 4000;
      gAmpHold = true;
      updateAmplifierPower();
    }
    xQueueSend(gQ, &id, 0);  // descarta si la cola esta llena
  }
}

void audioSetEnabled(bool on) {
  gOn = on;
  updateAmplifierPower();
  Preferences p;
  p.begin("tamapoke", false);
  p.putBool("snd", on);
  p.end();
}
bool audioEnabled() { return gOn; }

void audioSetVolume(uint8_t level) {
  gVol = level % VOL_LEVELS;
  Preferences p;
  p.begin("tamapoke", false);
  p.putUChar("vol", gVol);
  p.end();
}
uint8_t audioVolume() { return gVol; }

void audioSetSleeping(bool sleeping) {
  if (gSleeping == sleeping) return;
  gSleeping = sleeping;
  updateAmplifierPower();  // durmiendo no hay efectos: amp apagado, sin consumo
}

void audioSetIdle(bool idle) {
  gIdle = idle;
  updateAmplifierPower();  // tambien cuando vence el mantenimiento de un aviso
}

// A light sleep with the I2S stream running leaves it stuck on the P4: every write
// then times out and nothing sounds until a restart. The channels stop first.
void audioPause() {
  if (!gReady) return;
  if (i2s.txChan()) i2s_channel_disable(i2s.txChan());
  if (i2s.rxChan()) i2s_channel_disable(i2s.rxChan());
}

void audioResume() {
  if (!gReady) return;
  if (i2s.txChan()) i2s_channel_enable(i2s.txChan());
  if (i2s.rxChan()) i2s_channel_enable(i2s.rxChan());
}

#if AUDIO_CODEC_ES8389
// ---- the microphones: an ES7210 ADC on the same I2S bus ----
// The ES7210 is a slave on the codec's clocks and sends mics 1 and 2 as the two
// slots of the stream the I2S driver already receives on DIN. Its setup is that
// of Espressif's esp_codec_dev es7210.c (Apache-2.0) in slave mode, 16-bit
// standard I2S, at 30 dB of gain. It stays powered down unless a reaction or a
// game is listening (micSetActive). Only the level of each 50 ms is kept.
#define MIC_ADDR 0x40
#define MIC_GAIN 0x0A  // 30 dB
static bool micW(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(MIC_ADDR);
  Wire.write(reg);
  Wire.write(val);
  return Wire.endTransmission() == 0;
}
static uint8_t micR(uint8_t reg) {
  Wire.beginTransmission(MIC_ADDR);
  Wire.write(reg);
  Wire.endTransmission(false);
  Wire.requestFrom(MIC_ADDR, 1);
  return Wire.available() ? Wire.read() : 0;
}
static void micU(uint8_t reg, uint8_t mask, uint8_t val) { micW(reg, (micR(reg) & ~mask) | (val & mask)); }
static void micSelect() {
  for (uint8_t r = 0x43; r <= 0x46; r++) micU(r, 0x10, 0x00);
  micW(0x4B, 0xFF); micW(0x4C, 0xFF);
  micU(0x01, 0x0B, 0x00); micW(0x4B, 0x00);
  micU(0x43, 0x10, 0x10); micU(0x43, 0x0F, MIC_GAIN);
  micU(0x44, 0x10, 0x10); micU(0x44, 0x0F, MIC_GAIN);
  micW(0x12, 0x00);  // two mics: no TDM
}
static bool micPowerUp() {
  Wire.beginTransmission(MIC_ADDR);
  if (Wire.endTransmission() != 0) return false;
  micW(0x00, 0xFF); micW(0x00, 0x41); micW(0x01, 0x3F); micW(0x09, 0x30); micW(0x0A, 0x30);
  micW(0x23, 0x2A); micW(0x22, 0x0A); micW(0x20, 0x0A); micW(0x21, 0x2A);
  micU(0x08, 0x01, 0x00);  // slave
  micW(0x40, 0x43); micW(0x41, 0x70); micW(0x42, 0x70); micW(0x07, 0x20); micW(0x02, 0xC1);
  micSelect();
  micW(0x11, (micR(0x11) & 0x1C) | 0x60);  // 16-bit, standard I2S
  const uint8_t clocks = micR(0x01);
  micW(0x01, clocks); micW(0x06, 0x00); micW(0x40, 0x43);
  micW(0x47, 0x08); micW(0x48, 0x08); micW(0x49, 0x08); micW(0x4A, 0x08);
  micSelect();
  micW(0x40, 0x43); micW(0x00, 0x71); micW(0x00, 0x41);
  return true;
}
static void micPowerDown() {
  micW(0x47, 0xFF); micW(0x48, 0xFF); micW(0x49, 0xFF); micW(0x4A, 0xFF);
  micW(0x4B, 0xFF); micW(0x4C, 0xFF);
  micW(0x40, 0xC0); micW(0x01, 0x7F); micW(0x06, 0x07);
}

static volatile bool gMicOn = false;
static bool gMicFound = false;
static QueueHandle_t gMicQ = nullptr;
static TaskHandle_t gMicTask = nullptr;

// Reads the stream in 50 ms pieces while listening and queues each one's level.
static void micTask(void *) {
  static int16_t rb[SAMPLE_RATE / 20 * 2];  // 50 ms, both slots
  for (;;) {
    if (!gMicOn) {
      ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
      continue;
    }
    size_t want = sizeof(rb), got = 0;
    while (gMicOn && got < want) {
      const size_t n = i2s.readBytes((char *)rb + got, want - got);
      if (!n) break;  // the stream is paused
      got += n;
    }
    if (got < want) {
      vTaskDelay(pdMS_TO_TICKS(20));
      continue;
    }
    const size_t n = want / 2, subN = n / 5;  // 10 ms of both slots
    double sum = 0, sub[5] = {};
    int peak = 0;
    for (size_t i = 0; i < n; i++) {
      const int s = rb[i];
      sum += (double)s * s;
      sub[i / subN] += (double)s * s;
      if (abs(s) > peak) peak = abs(s);
    }
    double lo = 0, jump = 0;
    for (int k = 0; k < 5; k++) {
      sub[k] = sqrt(sub[k] / subN);
      if (!k || sub[k] < lo) lo = sub[k];
      if (k && sub[k] + sub[k - 1] > 0) {
        const double j = fabs(sub[k] - sub[k - 1]) * 200 / (sub[k] + sub[k - 1]);
        if (j > jump) jump = j;
      }
    }
    micdet::Window w;
    w.rms = (uint16_t)sqrt(sum / n);
    w.peak = (uint16_t)(peak > 65535 ? 65535 : peak);
    w.lo = (uint16_t)lo;
    w.jump = (uint8_t)jump;  // at most 200
    xQueueSend(gMicQ, &w, 0);  // a full queue drops it: the loop is behind
  }
}

void micBegin() {
  if (!gReady) return;
  Wire.beginTransmission(MIC_ADDR);
  gMicFound = Wire.endTransmission() == 0;
  if (!gMicFound) {
    Serial.println("ES7210 no responde (sin microfono)");
    return;
  }
  micPowerDown();
  gMicQ = xQueueCreate(8, sizeof(micdet::Window));
  xTaskCreatePinnedToCore(micTask, "mic", 3072, nullptr, 1, &gMicTask, 0);
}

bool micAvailable() { return gMicFound && gMicQ; }

void micSetActive(bool on) {
  if (!micAvailable() || on == gMicOn) return;
  if (on) {
    if (!micPowerUp()) return;
    xQueueReset(gMicQ);
    gMicOn = true;
    xTaskNotifyGive(gMicTask);
  } else {
    gMicOn = false;
    micPowerDown();
  }
}

bool micActive() { return gMicOn; }

bool micTake(micdet::Window &w) { return gMicOn && gMicQ && xQueueReceive(gMicQ, &w, 0) == pdTRUE; }

// Now and then the ES8389 drops its analog settings (the bias in 0x64 and the
// registers next to it go back to their defaults) and stays silent while the I2S
// stream runs on, until a restart. The bias register tells: set it up again.
void audioCheckCodec() {
  if (!gReady || esR(0x64) == 0x8F) return;
  Serial.println("ES8389: lost its settings, setting it up again");
  if (!codecInit()) Serial.println("ES8389: no reply");
}
#else
void audioCheckCodec() {}
void micBegin() {}
bool micAvailable() { return false; }
void micSetActive(bool) {}
bool micActive() { return false; }
bool micTake(micdet::Window &) { return false; }
#endif

#else
// placa sin codec ES8311 (Guition 4848S040): sin altavoz; los efectos se
// ignoran pero el ajuste de audio sigue pudiendo activarse/desactivarse
static bool gOn = true;
static uint8_t gVol = 0;  // solo en RAM: sin altavoz no hay nada que persistir
void audioBegin() {}
void sfxPlay(uint8_t) {}
void audioSetEnabled(bool on) { gOn = on; }
bool audioEnabled() { return gOn; }
void audioSetVolume(uint8_t level) { gVol = level % VOL_LEVELS; }
uint8_t audioVolume() { return gVol; }
void audioSetSleeping(bool) {}
bool audioBusy() { return false; }
void audioSetIdle(bool) {}
void audioPause() {}
void audioResume() {}
void audioCheckCodec() {}
bool audioPlaying() { return false; }
void micBegin() {}
bool micAvailable() { return false; }
void micSetActive(bool) {}
bool micActive() { return false; }
bool micTake(micdet::Window &) { return false; }
#endif
