#pragma once
#include <stdint.h>
#include "micdetect.h"

// Efectos de sonido del juego (cola, no bloqueante). El orden coincide con la
// tabla SFX de audio.cpp.
enum Sfx : uint8_t {
  SFX_TAP = 0,  // tocar / boton
  SFX_EAT,      // comer
  SFX_PLAY,     // punto del minijuego / golpe
  SFX_HEART,    // le gusta / mimo
  SFX_HATCH,    // eclosion
  SFX_EVOLVE,   // evolucion
  SFX_MEDAL,    // medalla / hito
  SFX_DENY,     // accion no permitida
  SFX_BYE,      // despedida
  SFX_LEVEL,    // sube de nivel
  SFX_COUNT
};

void audioBegin();          // init ES8311 + I2S + amplificador + tarea de audio
void sfxPlay(uint8_t id);   // encola un efecto (no bloquea el loop)
void audioSetEnabled(bool on);
bool audioEnabled();
// niveles de volumen de ajustes (#21): 0 = alto (el de siempre), 1 = medio, 2 = bajo
#define VOL_LEVELS 3
void audioSetVolume(uint8_t level);  // guarda el nivel en NVS
uint8_t audioVolume();
// amplitud de la onda cuadrada para cada nivel: unos -8 dB y -17 dB respecto al alto
inline int16_t sfxAmp(uint8_t level) { return level == 1 ? 2000 : level >= 2 ? 700 : 5000; }
void audioSetSleeping(bool sleeping);  // dormida: amplificador apagado
bool audioBusy();                      // un efecto pedido en reposo aun puede estar sonando: no dormir la CPU
void audioSetIdle(bool idle);          // sin uso reciente: amplificador apagado (un efecto lo enciende 4 s)
void audioPause();                     // stop the I2S stream before a light sleep...
void audioResume();                    // ...and start it again after
void audioCheckCodec();                // set the codec up again if it lost its settings
bool audioPlaying();                   // a sound effect is playing or just ended (the microphones hear it)

// The microphones (P4 Knob: an ES7210 on the same I2S stream). Powered down
// unless listening; while active, a task queues the level of each 50 ms.
void micBegin();                       // after audioBegin(): finds the ES7210
bool micAvailable();
void micSetActive(bool on);
bool micActive();
bool micTake(micdet::Window &w);       // the next 50 ms, false if none is waiting
