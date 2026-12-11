# Tests

Bateria de tests que corre **en el PC, sin placa**: compila la logica pura del
firmware (`pet.cpp`, `i18n.cpp`, `dex.h`) contra unos shims de Arduino y la
ejecuta con un reloj y un `random()` falsos, asi que los resultados son
deterministas y tardan menos de un segundo.

```bash
./test/run_tests.sh           # todo
./test/run_tests.sh --asan    # ademas con AddressSanitizer + UBSan
```

O por partes:

```bash
cd test && make               # solo la logica del firmware
cd test && make FILTER=evolve # solo los tests con "evolve" en el nombre
cd test && make asan          # con sanitizers
python3 test/test_tools.py    # solo las herramientas de tools/
```

## Que se cubre

| Fichero | Que comprueba |
|---|---|
| `test_pet.cpp` | huevo y eleccion de inicial, comida, tick de estadisticas, sueno, descuidos, niveles, evolucion (incluida la rama de Eevee), stats de combate, entrenamiento y minijuego, racha y vinculo, medallas, ceremonias, herederos, salon de la fama, medallas de liga, progresion offline y guardado en NVS |
| `test_dex.cpp` | integridad de la Pokedex: nombres ASCII, cadenas evolutivas sin bucles, toda especie alcanzable, ninguna linea imposible de completar, limites de los buffers de la UI |
| `test_i18n.cpp` | los 6 idiomas completos, sin acentos (la fuente GFX es ASCII), y con los mismos `%u`/`%s` que le pasa el sketch en cada llamada |
| `test_screenlock.cpp` | PWR triple-press, lock hint timing, unlocked reboot, BOOT gesture reset, render/brightness/sleep policy and rollover; `screenlock.cpp` also checks 22 gesture/lock scenarios at compile time |
| `test_bootbutton.cpp` | 1.75C BOOT button: debounce, single/double/long press timing and edge cases |
| `test_trainingtouch.cpp` | 1.75C strength training: tap target, hold-to-exit button, CST9217 report decoding |
| `test_clockzone.cpp` | timezone: unset = old UTC pass-through, NVS setting and restart, bad strings, phone CTS offset applied once, local midnight, no double-counted ageing on resync; the clock screen's date and time fields, their wrap and the days of each month |
| `test_skymath.cpp` | P4 Knob sky: colours through the day without jumps, sun by day and moon by night on their arc, moon phase on known dates, weather odds per biome and season, its build-up and die-down |
| `test_daylife.cpp` | P4 Knob scene life: the special days' dates, New Year's fireworks, the creatures of each biome by day and night and in the rain, the pet drowsy at night and up in the morning but not from a nap, a sleepyhead's hours, how each type takes the weather |
| `test_battle.cpp` | P4 Knob battles: health, damage by stats, level and type, guards and charged blows, who strikes first, the wild one's level, training and species by biome, a fair fight lasting a few blows, critical blows, sparring rivals from every biome and stronger with a streak, the stat a win trains by how it fought, the league's leaders in order, their level and the trainer rank |
| `test_minigames.cpp` | P4 Knob minigames: the race (spinning runs, resting brings breath back, a steady pace beats an equal rival and a lazy one loses, rocks), Diglett (timing, what pops out, free holes, points) berries (timing, rocks, drops in reach, rewards), the balloon (lift and fall, stars and birds, what it trains) and the rescue (reeling, surges, the rope snapping, a patient player winning, the far bank) |
| `test_micdetect.cpp` | P4 Knob microphones, replaying windows recorded on the board (`mic_samples.h`): a double clap calls it and one clap, two a second apart or knocks do not; the knob sounds like claps until its detents hold the detector; music dances within 6 s and through a quiet passage until a pause, a voice or a TV show never; a blow is a long loud stretch (once per blow, never a clap); the blow level for the balloon |
| `test_shield.cpp` | P4 Knob shield game: angles wrap, the arc blocks and narrows (the knob can still meet any rock), finger and knob aim within reach, each rock comes from away from the last one and they speed up within limits |
| `test_btpolicy.cpp` | Bluetooth time rules: new bonds only in the pairing window, time only over an encrypted bonded link, unbonded pairing outside the window is dropped |
| `test_tools.py` | los scripts de `tools/` compilan, los datos de la Pokedex son coherentes y `dex.h` sigue coincidiendo con lo que genera `tools/gen_dex.py` |

## Como esta montado

- `shim/Arduino.h` + `shim/Preferences.h` + `shim/shim.cpp`: lo minimo de Arduino
  que usan `pet.cpp` e `i18n.cpp`. El reloj (`millis()`) y `random()` son falsos
  y controlables; `Preferences` es un mapa en memoria que imita la NVS, asi que
  se puede simular un reinicio creando otro `Pet` y llamando a `begin()`.
- `framework.h` + `main.cpp`: micro framework propio, sin dependencias.
- Los tests marcados con `TEST_KNOWN_ISSUE` describen el comportamiento
  **correcto** de algo que hoy falla: no rompen la bateria, salen listados
  aparte, y avisan si algun dia empiezan a pasar (para poder quitar la marca).

## Que NO se cubre

Todo lo que necesita la placa: pantalla y tactil (`TamaPoke.ino`), audio
(`audio.cpp`), tarjeta SD (`sdmon.cpp`) y RTC/bateria (`rtcbat.cpp`). El
`.ino` tampoco se compila aqui: hace falta `arduino-cli` con el core de ESP32.
