# Waveshare ESP32-S3-Touch-AMOLED-1.75C (experimental community support)

(The ESP32-P4 knob board is covered further down, in
[Waveshare ESP32-P4-Knob-Touch-AMOLED-1.75](#waveshare-esp32-p4-knob-touch-amoled-175-experimental).)

The same tree builds for both boards. **The default build is the original
ESP32-S3-Touch-AMOLED-1.75** (microSD, 16 MB flash): CI, the web installer and
an Arduino IDE build without extra flags are unchanged. The 1.75C is selected
with `-DBOARD_AMOLED_175C=1` and its own partition table,
`boards/175c/partitions.csv`. `tools/build_175c.sh` does both, and CI runs that
same script, so the 1.75C build cannot quietly rot.

All 1.75C code is behind `#if BOARD_AMOLED_175C`. On the original board the
pins, SD card, PWR short press, touch handling, training layout and flush path
compile exactly as before.

Tested on a real 1.75C: display, touch, 32 MB flash, LittleFS sprites, the PWR
screen lock, BOOT mute and the strength-training fixes. No original 1.75 was
available to me, so that board is compile-tested only.

## How the boards differ (verified)

Sources: [1.75C pin_config.h](https://github.com/waveshareteam/ESP32-S3-Touch-AMOLED-1.75C/blob/main/examples/arduino/libraries/board_config/pin_config.h), [1.75C schematic](https://files.waveshare.com/wiki/ESP32-S3-Touch-AMOLED-1.75C/ESP32-S3-Touch-AMOLED-1.75C-schematic.pdf), [1.75 hardware reference](https://github.com/waveshareteam/ESP32-S3-Touch-AMOLED-1.75/blob/main/HARDWARE_REFERENCE.md).

| Item | Original 1.75 | 1.75C |
|---|---|---|
| LCD reset | GPIO 39 | GPIO **1** |
| Touch reset | GPIO 40 | GPIO **2** |
| I2S MCLK | GPIO 42 | GPIO **16** |
| QSPI / I2C / I2S BCLK, WS, DO, DI / PA | 38, 4–7, 12; 15/14, INT 11; 9, 45, 8, 10; PA 46 | Same |
| PWR button | AXP2101 PEK IRQ | Key2 → AXP2101 **PWRON** (4 s power-off) and **SYS_OUT → GPIO 3** (high while pressed) |
| OLED power | AXP **BLDO1 3.3 V** | Panel J3 is on **VCC3V3 (DCDC1)**. BLDO1 is 1.2 V and BLDO2 2.8 V on this board, so BLDO1 is **not** reprogrammed. |
| RTC PCF85063 | Present (I2C 0x51) | **Not fitted.** The firmware keeps a software clock (`time()`/`settimeofday()`), set from the clock screen; it is lost when the AXP cuts power. |
| microSD | Yes (sprites) | **No slot**: sprites live in a LittleFS partition in flash |
| Flash | 16 MB | **32 MB** (product page, repo and factory image). The schematic still draws a 16 MB part; check with `esptool flash_id` before the first flash. |
| Touch axes | `setMirrorXY(true, true)` | Same (matches the official 1.75C widgets demo) |
| Speaker | External MX1.25 | Onboard (PA still GPIO 46); volume left at the 1.75 value |

The UI is already laid out for a 466×466 round panel, so nothing is rescaled.

## Building

### arduino-cli

```bash
# original 1.75 (default, exactly what CI and the web installer build)
arduino-cli compile --fqbn "esp32:esp32:esp32s3:CDCOnBoot=cdc,FlashSize=16M,PSRAM=opi,PartitionScheme=app3M_fat9M_16MB" .

# 1.75C: -DBOARD_AMOLED_175C=1 + boards/175c/partitions.csv, output in ../out
tools/build_175c.sh --out ./out
tools/build_spritefs.sh ./out/storage.littlefs.bin
tools/flash_175c.sh --port /dev/ttyACM0 --out ./out      # bootloader + table + app + sprites
```

`tools/build_175c.sh` compiles with FQBN
`esp32:esp32:esp32s3:CDCOnBoot=cdc,FlashSize=32M,PSRAM=opi,PartitionScheme=custom`,
adds `-DBOARD_AMOLED_175C=1` to `compiler.cpp.extra_flags`, and points the ESP32
core's partition prebuild hook at `boards/175c/partitions.csv`. It then checks
that the table that went into the build really is that file. Extra compiler
flags can be added with `--flags '-DSOMETHING=1'`.

There is deliberately **no `partitions.csv` in the sketch root**: the core
copies a root `partitions.csv` into every build, whatever scheme is selected,
which would break the original board. `build_175c.sh` refuses to run if one
appears there.

`tools/flash_175c.sh` writes the partition table it generates from
`boards/175c/partitions.csv` with the core's `gen_esp32part.py`, and reads the
app and LittleFS offsets from the same file.

### Arduino IDE

1. Board **ESP32S3 Dev Module**, Flash Size **32MB (256Mb)**, PSRAM **OPI PSRAM**,
   USB CDC On Boot **Enabled**.
2. Partition Scheme **Custom**, and temporarily copy `boards/175c/partitions.csv`
   into the sketch folder (remove it again before building for the original 1.75).
3. Add `-DBOARD_AMOLED_175C=1` to the extra compile flags, or change the
   fallback in `board.h` locally.
4. The IDE won't upload LittleFS, so flash the sprites separately:
   `tools/build_spritefs.sh` then `tools/flash_175c.sh --port <port> --fs-only`.

### Flash map (32 MB, `boards/175c/partitions.csv`)

| Region | Offset | Size |
|---|---|---|
| bootloader | `0x0` | |
| partition table | `0x8000` | |
| `nvs` (pet save, settings) | `0x9000` | 20 KB |
| `otadata` / boot_app0 | `0xe000` | 8 KB |
| `app0` | `0x10000` | 3 MB (same budget as the original scheme) |
| `storage` (LittleFS sprites) | `0x310000` | 28.875 MB |
| `coredump` | `0x1FF0000` | 64 KB |

**App-only update** (keeps the pet, settings and sprites): write only
`TamaPoke.ino.bin` at `0x10000`, e.g.
`esptool --chip esp32s3 --port <port> --baud 921600 write-flash 0x10000 TamaPoke.ino.bin`.
Don't use `--erase-flash`, and don't write `0x9000` (NVS) or `0x310000`
(LittleFS). `flash_175c.sh --fw-only` also rewrites the bootloader and
partition table, which is harmless when they're unchanged but isn't app-only.

## Sprite storage trade-off

The repo pack at `tools/sdcard/mons/` is about **41.7 MB** with shinies and
**21.0 MB** for the 151 normal sprites plus `thumbs.bin`. That can't fit next to
a 3 MB app in 32 MB, so the 1.75C image (`tools/build_spritefs.sh`) holds **all
151 normal sprites and `thumbs.bin`** in the 28.875 MB `storage` partition.
Shiny forms fall back to the normal sprite (the firmware already did that when a
shiny file was missing). Roughly 7 MB is left for individual shiny files sent
over USB with `tools/send_sd.py`.

`sdBegin()` mounts LittleFS at `/littlefs` (label `storage`) and **does not
auto-format**: a failed mount means the image hasn't been flashed yet. Paths
such as `/mons/p001.bin` are unchanged, and the USB `PUT`/`LS`/`SDINFO` commands
work against LittleFS.

## File-by-file changes

| File | Change |
|---|---|
| `board.h` | **New.** `BOARD_AMOLED_175C`, default `0` (original 1.75). |
| `boards/175c/partitions.csv` | **New.** 32 MB map above. Only used when passed explicitly. |
| `pin_config.h` | 1.75C pins (LCD/touch reset, MCLK, PWR sense, BOOT) behind the switch; original pins unchanged. |
| `sdmon.cpp` / `sdmon.h` | File I/O goes through `SpriteFS`: LittleFS on the 1.75C, still `SD_MMC` on the 1.75. |
| `rtcbat.cpp` / `rtcbat.h` | 1.75C only: no PCF85063 probe, software clock, BLDO1 left alone, PEK IRQ off and GPIO 3 set up for the lock. The 4 s AXP power-off is kept. Original paths unchanged. |
| `screenlock.cpp` / `screenlock.h` | **New.** PWR triple-press detector and lock state (pure logic, compile-time and host tests). |
| `bootbutton.cpp` / `bootbutton.h` | **New.** BOOT single/double/long gesture detector (pure logic, tests). |
| `trainingtouch.*` / `trainingcapture.*` | **New.** 1.75C strength-training tap policy, CST9217 report decoder and the capture worker. |
| `i18n.cpp` / `i18n.h` | One new string, `S_HOLD_EXIT`, in all 8 languages. |
| `TamaPoke.ino` | 1.75C-only lock, BOOT, overlay and training paths; boot banner prints `BOARD_NAME`. |
| `tools/build_175c.sh` | **New.** 1.75C build (flag + partition table), also used by CI. |
| `tools/flash_175c.sh` | **New.** esptool wrapper; table and offsets from `boards/175c/partitions.csv`. |
| `tools/build_spritefs.sh` | **New.** Builds `storage.littlefs.bin` from the normal pack. |
| `test/` | Host tests for the BOOT, lock and training logic. |
| `.github/workflows/ci.yml` | Second compile step for the 1.75C. |

## BOOT button (1.75C)

BOOT / Key1 is **GPIO 0**, active low with `INPUT_PULLUP`.

- **Single press:** toggles sound, using the existing `tamapoke/snd` setting
  shared with the Settings toggle. It fires 350 ms after release, so a double
  press doesn't mute by accident. Shows `Muted` / `Sound on` for 1.2 s.
- **Double press / long press (1.5 s):** detected but unused in this build (they
  log over serial). They are kept free for the separate time-sync work.

Edges are debounced for 25 ms. A button already held at boot is ignored until
released. GPIO 0 is a strapping pin: holding BOOT while resetting enters the ROM
download mode, as on any ESP32-S3.

## Pocket screen lock (1.75C)

**Press PWR three times to lock, three more to unlock.** Each press must be
under **600 ms**, with the next one starting within **350 ms** of the previous
release; edges are debounced for **25 ms**. Single and double presses do
nothing, and a hold of 600 ms or more cancels a partial triple.

**Hardware.** Key2 pulls AXP2101 PWRON low and, through T1 (BSS138), drives
SYS_OUT to **GPIO 3** (high = pressed, 10 k pull-up R9). The firmware samples
GPIO 3 every loop instead of the AXP PEK IRQ, which the 1.75C doesn't enable.
**Holding PWR for about 4 s still powers the board off** (AXP register 0x27
bits [3:2] = 00, set with `setPowerKeyPressOffTime(XPOWERS_POWEROFF_4S)`).

**While locked:**

- Touch and BOOT are ignored straight away, and any half-finished gesture is
  thrown away. The touch interrupt is detached and the CST9217 isn't read.
- `Locked` shows for 600 ms, then brightness goes to 0 and the CO5300 gets
  DISPOFF + SLPIN. DCDC1 stays on (it also powers the ESP32).
- No frames are sent. Auto-dim, pet events and serial feedback can't wake the
  panel. The pet, the clock, battery checks and deferred saves keep running; on
  battery the usual 200 ms light sleep continues, with GPIO 3 as a wake source.
- Unlocking sends DISPON + SLPOUT, restores brightness and shows `Unlocked` for
  1.2 s. A finger or BOOT press held through the unlock is ignored until released.
- The lock lives in RAM only, so the board always boots unlocked. No new NVS keys.

`LOCK?` over serial prints e.g. `LOCK locked=1 panel_sleep=1 pwr=0` (read-only).
`HEALTH` adds `locked=` on the 1.75C.

## Strength training (1.75C)

On the original layout, any touch with y < 72 (an invisible strip, no button)
quit training, so fast taps near the top often ended the session. Taps that
started and ended while a frame was being drawn were also lost.

On the 1.75C:

- Almost the whole round screen counts as a hit, on touch-down, including the
  old top strip.
- You leave with a visible **Hold to exit** button at x 153–312, y 384–431. Hold
  it for **1 s**; its fill shows progress. Quick taps on it neither quit nor
  score. The 10 s session and 3.5 s result screen are unchanged.
- `trainingcapture` keeps polling the CST9217 at the usual **20 ms** while the
  frame is drawn and flushed (that part of the frame does no I2C), and queues
  timestamped hits. An RAII guard joins the worker before the frame returns, so
  nothing else races it on `Wire`. Hits are scored by capture time, so a tap
  just before the deadline still counts.
- Empty/ACK reports count as "no contact", as with SensorLib's `getPoint()`,
  and the first active finger is picked the same way SensorLib does. A no-contact
  sample is needed before the next hit, so a held finger scores once.
- If the worker can't be created, training won't start and says so.

On hardware this went from about 48 to **57 taps** in a session with no
noticeable lag. `TRAINTRACE ON` / `OFF` / `?` prints raw CST9217 reports
(`TRAINRAW ...`) for diagnosis; it's off by default and not saved.

The original board keeps its existing touch polling, training layout and
y < 72 exit; the worker and trace commands are compiled out.

## Tests

- `./test/run_tests.sh` adds `test_bootbutton.cpp`, `test_screenlock.cpp` and
  `test_trainingtouch.cpp` to the host suite.
- `bootbutton.cpp`, `screenlock.cpp` and `trainingtouch.cpp` also carry
  `static_assert` scenarios, so every firmware build checks them.

## Remaining checks

- Panel start-up after a completely flat battery / cold AXP reset.
- Onboard speaker level (ES8311 volume left at the 1.75 value).
- A regression run on a real original 1.75.

# Waveshare ESP32-P4-Knob-Touch-AMOLED-1.75 (experimental)

Selected with `-DBOARD_P4_KNOB_175`. This board is an **ESP32-P4** (P4NRW32X:
32 MB flash, PSRAM in the package), not an S3, so it has its own FQBN and core
requirement. The pins and capabilities are in the `BOARD_P4_KNOB_175` block of
`board.h`; nothing in the S3 builds changes.

## How it differs (verified)

Sources: Waveshare's [P4 Knob examples](https://github.com/waveshareteam/ESP32-P4-Knob-Touch-AMOLED-1.75)
(`examples/arduino/libraries/board_config/pin_config.h`, `board_display`,
`board_audio`), the [product docs](https://docs.waveshare.com/ESP32-P4-Knob-Touch-AMOLED-1.75X),
and the factory firmware read back from a board.

| Item | S3 1.75 / 1.75C | P4 Knob |
|---|---|---|
| Display | CO5300 over QSPI, `Arduino_CO5300` | Same CO5300 466×466, over **1-lane MIPI-DSI**; reset GPIO 29, D-PHY from on-chip LDO 3 (2.5 V) |
| Touch | CST9217, I2C 15/14, INT 11 | CST9217 0x5A, I2C **7/8**, INT **26**, reset **27**; same mirroring |
| PMU / RTC | AXP2101; PCF85063 (1.75 only) | AXP2101 0x34 and PCF85063 0x51, both present |
| Codec | ES8311 0x18 | **ES8389 0x10** (+ ES7210 mics, unused); I2S MCLK 13, BCLK 12, WS 10, DOUT 9; PA **53** |
| microSD | SDMMC slot 1, 1-bit (1.75) | SDMMC **slot 0** (fixed IO MUX: CLK 43, CMD 44, D0 39), card powered from on-chip LDO 4 |
| PWR | AXP PEK IRQ (1.75) / GPIO 3 (1.75C) | AXP PWRON (4 s off) and, through a BSS138, **GPIO 2** high while pressed |
| BOOT | GPIO 0 (1.75C) | **GPIO 35**, active low |
| Wi-Fi / BT | on the S3 | ESP32 co-processor over SDIO (`esp_extconn`) |
| Serial | USB CDC | UART0 through a **CH343** USB-UART bridge |
| Extras | | Knob (two direction switches, GPIO 20/21), DRV8837 vibration motor (22/23), QMI8658 IMU |

## Building and flashing

```bash
arduino-cli core install esp32:esp32@3.3.12   # the version Waveshare's P4 examples require
tools/build_p4knob.sh --out ./out-p4knob
esptool.py --chip esp32p4 -p <port> erase_flash   # first time only
arduino-cli upload -p <port> --input-dir ./out-p4knob \
  --fqbn "esp32:esp32:esp32p4:ChipVariant=postv3,FlashSize=32M,PartitionScheme=app13M_data7M_32MB,PSRAM=enabled" .
```

Arduino IDE: board **ESP32P4 Dev Module**, Chip Variant **v3.00 or newer**,
Flash Size **32MB**, PSRAM **Enabled**, Partition Scheme **32M Flash (13MB
APP/6.75MB SPIFFS)**, and `-DBOARD_P4_KNOB_175` in the extra compile flags.

The factory demo uses its own partition table (one 14 MB factory app), so erase
once before the first flash. Waveshare publishes the demo as
`firmware/ESP32-P4-Knob-Touch-AMOLED-1.75_FactoryOnly_*.bin` in the examples
repo, to restore it.

Sprites stay on the microSD card, as on the original 1.75. Serial goes through
the CH343 at 115200 baud, so the whole pack (41 MB) would take about an hour:
`tools/send_sd.py --port <port> --baud 921600` first sends `BAUD 921600`, which
switches the board's UART until the next reboot, and loads it in about
9 minutes (76 KB/s). Copying `tools/sdcard/mons/` to the card on a computer
also works.

## File-by-file changes

| File | Change |
|---|---|
| `board.h` | `BOARD_P4_KNOB_175` block (pins, capabilities, frame periods, sprite cache budget). New capability macros with defaults that keep the other boards as they were: `HAS_LOCK_CONTROLS` (= `BOARD_AMOLED_175C` unless a board sets it), `HAS_WIFI`, `HAS_BT`, `HAS_LIGHT_SLEEP` (all 1). |
| `pin_config.h` | The S3 Waveshare block also skips `BOARD_P4_KNOB_175`. |
| `p4display.h` / `p4display.cpp` | **New.** `P4Co5300Dsi`: DSI bus, DBI command channel, DPI video panel with three frame buffers, CO5300 init, with `setBrightness`/`displayOn`/`displayOff` like `Arduino_CO5300`. `suspend()`/`resume()` stop and restart the stream for light sleep. `P4Canvas`: the full-frame canvas, drawing straight into those buffers. |
| `TamaPoke.ino` | P4 display objects. Knob handling per screen (`handleKnob`), the highlight, the knob mode of the minigame, the vibration tile and the haptic events (`hapticEvents`). The desk clock (`HAS_DESK_CLOCK`, below) and the pet's evening and morning (`petRoutine`). Bigger hit areas on the settings and card screens: a tap goes to the nearest target of its row, gaps included; on the card the sides turn the page (it used to close on any tap) and a short buzz confirms each tap. The 1.75C lock/BOOT/training blocks are gated by `HAS_LOCK_CONTROLS` instead of `BOARD_AMOLED_175C` (same code). `setTxTimeoutMs` only with USB CDC. Light sleep only with `HAS_LIGHT_SLEEP`. |
| `rtcbat.cpp` | PWR handling follows `HAS_LOCK_CONTROLS`; BLDO1 is left alone on the P4 too. |
| `audio.cpp` | `es8389Init()` behind `AUDIO_CODEC_ES8389`; the synth, I2S format and amplifier logic are shared. `audioPause()`/`audioResume()` stop the I2S channels around a light sleep, and `audioCheckCodec()` sets the ES8389 up again when its bias register (0x64) is back at its default. With `HAS_MIC`, the ES7210 microphone ADC (below): `micBegin()`, `micSetActive()`, `micTake()`, and `audioPlaying()` so the sketch can ignore its own sounds. |
| `power.h` | Frame periods as macros (`FRAME_MS_ACTIVE`, `FRAME_MS_CALM`, `FRAME_MS_GAME`) with the old values as defaults; the P4 sets 33/50/33 ms. |
| `sdmon.cpp` | Sprite cache and read-ahead (below), on when the board sets `SPRITE_CACHE_BYTES`. `SDFORMAT` on the P4 uses slot 0 and the LDO power control. Mounting needs no change: the core's P4 variant already selects slot 0 and LDO 4. New `BAUD <rate>` serial command for faster uploads over a USB-UART bridge (accepted and ignored over USB CDC). With `HAS_BATTERY_LOG` the sketch appends a line a minute to `/tamapoke/battery.csv` (epoch, uptime, battery mV, the AXP2101's own gauge, the shown percentage, charging, USB, screen off, dim stage), for the discharge on battery, when there is no serial; `BATLOG` prints it and `PMU?` the charger's settings. |
| `tools/send_sd.py` | `--baud`: sends `BAUD` (retrying while the board boots, since opening the port resets it) and goes back to 115200 at the end. |
| `nettime.cpp` / `bttime.cpp` | Behind `HAS_WIFI` / `HAS_BT`, with stubs that answer `ERR` to the serial commands. |
| `trainingcapture.*` | Gated by `HAS_LOCK_CONTROLS`. |
| `knob.h` / `knob.cpp` | **New.** Knob decoder: an interrupt per edge and a task that counts a detent once its switch has held low for 2 ms (Waveshare's `knob_service.c`). The loop takes the steps with `knobTakeSteps()`. |
| `haptic.h` / `haptic.cpp` | **New.** Vibration patterns on an `esp_timer`, levels 0-3 saved as `vib`, and the system-timer guard (below). Empty inline versions when `HAS_HAPTIC` is 0. |
| `fx.h` / `fx.cpp` | **New.** Particles at the pet's key moments (below). Empty inline versions when `HAS_PARTICLES` is 0. |
| `daylife.h` / `daylife.cpp` | **New.** Life in the scene (below): which creatures are out, the special days and the pet's own day, as pure rules in `daylife.h` covered by `test/test_daylife.cpp`; `daylife.cpp` draws the creatures, decorations and fireworks. Only with `HAS_SKY_DETAIL`. |
| `sky.h` / `sky.cpp` / `skymath.h` | **New.** The scene's sky (below): `skymath.h` works out the colours, the sun's and the moon's paths, the moon's phase and the weather, and is covered by `test/test_skymath.cpp`; `sky.cpp` draws them. `drawScene()` uses it when `HAS_SKY_DETAIL` is set and keeps the old sky otherwise. |
| `battle.h` | **New.** Battle rules (below): health, damage, type advantages, who strikes first, the wild Pokémon's level, training and species. Pure, covered by `test/test_battle.cpp`. |
| `minigames.h` | **New.** Rules of the race, Diglett, fruit, balloon and rescue games (below), and the score each needs for a stone. Pure, covered by `test/test_minigames.cpp`. |
| `league.h` | **New.** The league's eight leaders (below): their level, Pokémon and training, who may be challenged next and the trainer rank. Pure, covered by `test/test_battle.cpp`. |
| `micdetect.h` | **New.** Turns the microphone's level into double claps, blowing and music (below). Pure, covered by `test/test_micdetect.cpp`. |
| `shield.h` | **New.** Shield game rules (below): the angle a finger or the knob gives, what blocks, the next rock. Pure, covered by `test/test_shield.cpp`. |
| `pet.h` / `pet.cpp` | Nature, the diary, `battleEnd`, `trainDefense`, the Pokédex "seen" bits, how the weather feels, the save as text for the backup (`exportSave` / `importSave` / `peekSave`), stones, expeditions, birthdays, the dance reward, badges, heirs and the hall of fame. Shared by every board; only the P4 sketch calls the battle, shield, weather, backup, stone, expedition, dance and league parts. |
| `species.h` | The five stone icons (`SPR_STONES`), the sleep button's bed and sun (`SPR_ICON_SLEEP`, `SPR_ICON_WAKE`) and `UI_MUTED` for secondary text. Shared by every board. |
| `sdmon.h` / `sdmon.cpp` | `backupWrite` / `backupRead`: `/tamapoke/save.txt` and the one before, `save-1.txt`, written through a temporary file. |
| `tools/shot.py` | **New.** Screenshot over serial (`SHOT`) as a PNG, optionally after `TAP`/`SWIPE`/`KNOB` commands. |
| `tools/build_p4knob.sh` | **New.** P4 build, also used by CI. |
| `.github/workflows/ci.yml` | `firmware-p4` job: the P4 build on core 3.3.12, separate from the S3 builds pinned to 3.3.10. |

## Display path

The DPI controller streams one of three PSRAM frame buffers to the panel
continuously (16 MHz pixel clock, about 60 Hz). `P4Canvas` draws each frame
straight into a buffer that is off screen; `gfx->flush()` passes it to
`esp_lcd_panel_draw_bitmap()`, which only writes the cache back and switches to it
at the end of the refresh in progress. The canvas moves on to the third buffer,
the one shown before the last switch; if no refresh has ended since that switch it
waits for one (an ISR counter on `on_frame_buf_complete`), so frames never tear.
Every screen redraws the whole canvas before it flushes, which this relies on: a
frame starts from the one drawn two frames earlier. `SHOT` sends the buffer on
screen (`shownBuffer()`), not the canvas. Brightness, DISPOFF/SLPIN and
DISPON/SLPOUT go through the DBI command channel while the video keeps running.

Measured on the main screen: a frame takes 12.1 ms to draw and 0.5 ms to flush.
Copying the canvas into a panel buffer, as the first version did, took another
7.8 ms. So the P4 draws at 30 fps while in use (33 ms; 50 ms after a minute
without touching it), including the minigame, whose physics already scale with
the real time between frames. Dimmed, asleep and on low battery it slows down as
on the other boards.

## Sprite cache

Reading a sprite file from the microSD (1-bit SDMMC) takes 65-95 ms, which used
to stop the gallery for a moment on every detent of the knob. `PmdMon::load()`
now keeps each file it reads in an 8 MB PSRAM cache (about 50 sprites; the least
recently used leaves first) and serves a copy from there in 3-5 ms. A
low-priority task reads ahead what the sketch expects next: the numbers either
side of a gallery detail, the one under the knob's highlight in the grid, and the
next form once the pet can evolve. Receiving files over serial (`PUT`) or
formatting the card empties the cache. Boards that do not set
`SPRITE_CACHE_BYTES` read from the card as before.

## Particles

`fx.cpp` keeps a pool of 96 particles that `fxDraw()` moves and draws once per
frame, over the pet and under the bottom panel. They are four-point sparkles that
twinkle, pixel hearts and spinning shell shards. `fxEvents()` in the sketch sends
them out: a stream of hearts while the pet likes something (instead of the fixed
heart), shards on each tap on the egg and a burst at the hatch, and through an
evolution sparkles drawn in towards the pet that burst out with the new form.
While the pet sleeps, Zs float up from it and fade into the sky (in place of the
fixed "Zz" in the corner, which the moon used to cover). Streams only run on the
main screen. The serial command `FX <n>` plays one over the scene without
touching the pet (0 hearts, 1 egg crack, 2 hatch, 3 evolution).

## Sky

With `HAS_SKY_DETAIL` the scene's sky follows the clock minute by minute instead
of switching between four fixed skies: night until 5:00, a pink dawn around 7:00,
day from 8:30, sunset at 18:30 and night again from 21:30, with the ground lit to
match. The sun crosses from 6:00 to 20:00 and the moon from 20:00 to 6:00 on a
low arc that keeps under the name and the status line (the old moon sat on the
level number). The moon shows its real phase for the board's date, with
earthshine on its dark side. About fifty stars twinkle and fade in at dusk, and a
shooting star crosses clear nights every 15 to 45 seconds. While the pet sleeps in
the daytime the sky is that of late evening, as the old night sky was.

The weather changes every four hours, the same for a given date and slot. Each
biome has its own odds: the beach is mostly clear, the forest wetter, the volcano
never wet (its cloud is ash) and the snowfield snows half the time. Rain or snow
depends on the biome and the month: the mountain snows from November to March,
the meadow and the forest about half the time in winter. Cloud greys the sky and
hides the sun or the moon. Rain falls behind the pet with splashes and puddles and
darkens the ground, snow settles over an hour and a half, and storms flash
lightning every 6 to 18 seconds. Each change of weather builds up and dies down
over 20 minutes. The sea catches the sun's or the moon's light, and the volcano's
embers glow brighter at night.

All of it costs about a millisecond a frame: 13 ms on average to draw the main
screen, 17 ms at worst in a storm. `SKY <h>[:<mm>] [<weather>] [<moon phase>]`
over serial fixes the time, the weather (0 clear, 1 cloudy, 2 rain, 3 snow,
4 storm) and the moon for tests and screenshots, `SKY` alone goes back to the
clock and `SKY?` prints what is shown. `SKYDATE <month> <day>` shows another
date (its season, moon and special day) and `SKYBIOME <0-5>` another biome's
landscape, without touching the clock or the pet.

## Life in the scene

With `HAS_SKY_DETAIL` the scene also has its creatures, out by biome, hour and
weather: butterflies by day and fireflies at night over the meadow and the forest,
a flight of birds every half minute or so (gulls at the beach), a fish leaping out
of the sea, sparks rising from the volcano and bats at night in the mountains.
Dawn and dusk are quiet, and rain or snow sends everything with wings to shelter.

Special days decorate it: a fir with a star and twinkling lights from the 1st of
December to the 6th of January, jack-o'-lanterns (lit after dark) and bats in the
last week of October, hearts drifting up on Valentine's Day, and fireworks from
20:00 on New Year's Eve until 2:00.

The pet keeps a day of its own. From 20:00 a pet still up nods off now and then
and the status line says it is sleepy. One put to bed at night gets up by itself
the next morning, stretching, with a little sparkle and a good morning, when
someone looks at it between 7:00 and 11:00 with its energy at 60 or more. A nap
taken in the daytime is left alone, and the light button still decides. This
goes by the real clock, never the one `SKY` fixes.

## Desk clock

With `HAS_DESK_CLOCK`, once the scene dims (90 s without a touch) the screen
turns black with the time large, the date and the pet small, asleep or idle. On
the AMOLED black is light off, so it can stay on a desk. The face moves a few
pixels every minute so no pixel stays lit in place for hours. The first touch or
turn of the knob brings the scene back, as before. `DESK 1` over serial shows
it at once and `DESK 0` goes back.

## Date

The date and time screen (a row on the settings page) sets the date as well as
the time: a tap picks a field (hour, minute, day, month or year), and the − and + buttons or the knob change it.
Putting a wrong date right moves the pet's care calendar with it, so the streak
is not broken, and the pet does not age.

## Wild encounters

With `HAS_ENCOUNTERS`, once a minute while someone looks at a happy pet with
energy to spare there is a 1 in 8 chance that a wild Pokémon of the biome walks
in. It stays about 45 s; after it leaves, none comes for 8 minutes. Base forms
only, no legendaries, and now and then an evolved one once the pet is past its
level. Its level is 85-115 % of the pet's.

A tap on it starts a battle; a pet with energy under 20 is too tired. Each turn
the player picks attack, guard or run. Guards go first, then the blows, the
quicker one first. Damage is ATK against DEF, scaled by the level gap (a
thirtieth more for each level the attacker is above, up to double; a
thirtieth less for each level below, down to half) and by type (half as much
again or three quarters; no immunities). A guard quarters the blow it takes and makes
the guard's next blow half as strong again. One blow in sixteen is critical,
half as strong again on top. The wild one guards one turn in five, never two
in a row. A battle tires the pet (energy −8, food −4); a win adds 1 to each
training stat, joy and a little bond, and 2 more to the stat of how the pet
fought: blows it landed (attack), blows it guarded (defence) or turns it struck
first (speed); on a tie, the one with less training. The first win over each
species goes in the diary.

FIGHT on the card's battle page starts a sparring match at once, against a
rival of any biome, fought in that rival's landscape. Its level is a wild one's
plus 2 for each sparring win in a row (up to +12); a loss or running away ends
the streak, which is not kept over a restart. After it the card comes back to
show the stats. `SPAR` starts one over serial.
Running away, winning or losing, the wild species counts as seen in the
Pokédex. `WILD [dex]` brings one, `WILD -1` sends it off without a result and
`BATTLE` starts the battle.

## Shield game

With `HAS_SHIELD_GAME`, DEF on the card's battle page starts it. A mark on the
rim shows where the next rock comes from (never from below, never within 40°
of the last one), then the rock flies at the pet. The knob turns the shield 15°
a detent; a finger aims it at where it touches. The shield covers 24° each side
at first and a degree less every 4 rocks, down to 16°, still more than half a
detent, so the knob can always meet a rock. Rocks get quicker and their
warning shorter as the round goes on; three through and it ends. Every 4 blocks
add 1 to DEF training (at most 18 a round). A tap at the top gives up without
training. `SHIELD` starts it and `SHIELD?` prints the blocks, misses and angles.

## Minigames

With `HAS_GAME_MENU` the play button opens a menu of five games and the
expedition in place of the ball game, two columns of three rows with an icon
and the game's record on each tile; the knob highlights one and a tap picks it. Each round ends in `Pet::miniResult`: the ball game's rewards
(joy, SPEED training, a little tiredness; DEF for the balloon, ATK for the
rescue) for how hard it worked, and the game's own record (`rbest2`, `mhi`,
`chi`, `bhi`, `rsbest`). A tap at the top leaves without a result. `MINI 0-4` starts one over serial as a
trial (also with the pet asleep, and with no rewards, records or stones),
`MINI -1` leaves and `MINI?` prints its state.

- **Race.** A straight track seen from the side, the rival of any biome on the
  lane behind and the pet in front, after a 3-2-1; the track scrolls under the
  pet. The knob sets its speed in six gears (a detent each, shown as bars in
  the sky) and the speed holds; the top gear's speed grows with the SPEED
  stat. Gears 5 and 6 are a red zone: they heat it up, and a full heat bar
  leaves it out of breath, held in gear 2 until it cools. The rival keeps 60%
  of the pet's top speed against an equal (more or less by the stats), with a
  push near the finish: gear 4 beats it, and the red zone makes up for a trip
  or a stronger rival. Rocks and
  puddles lie on the pet's lane: a tap jumps as far as the speed carries it,
  so puddles need gear 4, and one not cleared trips it to gear 1. The
  rival hops its rocks and now and then trips too. The record is the quickest
  win (`rbest2`: the lap race's times do not compare).
- **Diglett.** Thirty seconds of Diglett popping out of eight holes, quicker as
  it goes, up to three at once. A tap scores one, two from five in a row; a
  golden one scores three, and tapping a Voltorb takes three away. One that
  hides untouched ends the streak.
- **Fruit.** Cherries, bananas and watermelon fall within reach of the pet,
  never where the last one did, quicker and with more rocks among them as the
  round goes on. The knob or a finger moves the pet. A fruit is a point, a
  lollipop three; a fruit on the ground or a rock caught costs one of three
  lives. A point of food for every four fruits, up to 15.
- **Balloon** (`HAS_MIC`). The pet hangs from a balloon; blowing at the board
  lifts it, as hard as the blow, and with no blowing it sinks. Stars and birds
  fly in from the right, quicker and with more birds as the 45 s go on: a star
  is a point, a bird costs one of three lives. It makes no sounds, which the
  microphones would take for a blow; the motor marks each hit instead.
- **Rescue.** A wild Pokémon of the biome is caught in a river's current, 10 m
  out, and the pet on the bank pulls it in on a rope. Each knob detent reels
  0.12 m in (or lets it out), and each one in adds tension; the rope sheds
  tension on its own. The current drifts it 0.3 m/s away, and every 2.5 to 5 s a
  surge (marked by the motor) drifts it faster and strains the rope by itself,
  so reeling then pulls three times as hard. Past 0.8 the gauge is red; at 1 the
  rope snaps and the round is lost, as it is if the Pokémon reaches 20 m and
  climbs out on the far bank. Brought in, it counts as seen and leaves 10 food.
  The record is the quickest rescue (`rsbest`).

## The league

`league.h` and the card's league page (after the bag): eight leaders, one per
type, to beat in order. Each lets a pet in from its level and fields one
Pokémon at that level, trained 20 + 8 per leader in each stat. Its Pokémon is a
final form, so the match is fair for a pet that has just reached the level, and
each level the pet gains on top helps, even against the types:

| # | Type | From level | Pokémon |
|---|---|---|---|
| 1 | Rock | 10 | Omastar |
| 2 | Water | 18 | Gyarados |
| 3 | Electric | 26 | Jolteon |
| 4 | Grass | 34 | Exeggutor |
| 5 | Poison | 42 | Muk |
| 6 | Psychic | 50 | Hypno |
| 7 | Fire | 58 | Ninetales |
| 8 | Ground | 66 | Marowak |

The page shows the rank, the eight badges and the next leader; CHALLENGE needs
the level, energy 20 and an awake pet that is home and in no ceremony. The
match is the battle of wild encounters, without the sparring streak. A win
(`Pet::leagueWin`) sets the badge (`badges`), adds 20 joy and 5 bond and writes
it in the diary; a loss costs nothing. The rank goes up a step every two badges
and to the top with all eight.

## Heirs and hall of fame

When a pet says farewell at the end of its life it leaves an heir (`heir`): a
quarter of its training in each stat, its best gene, its nature, its species
and its generation. The next egg hatches with that training, that gene if it
is higher than the one it rolled, the nature half the time, and the
generation one higher (`gen`, shown on the card's first page from 2); the
diary names the parent. Running away or a release leaves no heir and the next
one starts at generation 1.

Every pet that leaves, by any ceremony, goes into the hall of fame (`fame`,
the last 8): its name, species, level, days, how it left, medals, generation
and date. The card shows it newest first, four to a page, after the league.

## Evolution stones

A round that wins the race or scores 25 in Diglett, 20 fruits or 10 stars gives
a random stone the bag holds fewer than 9 of (`Pet::miniStone`), once per game
a day (`stg`, `stday`); expeditions bring them too. The card's fourth page is
the bag (`stones`). Fourteen species take one, as in the games: Pikachu
(thunder), Nidorina, Nidorino, Clefairy and Jigglypuff (moon), Vulpix and
Growlithe (fire), Gloom, Weepinbell and Exeggcute (leaf), Poliwhirl, Shellder
and Staryu (water), and Eevee (water, thunder or fire). From level 16 and half
its stage (a day and a half, plus half a day per slip-up in the stage), with
every stat at 40 or more, a stone it has puts a USE STONE button where the
evolve one goes; Eevee's opens a picker of its three. A stone is spent on
evolving. Without one, these species still evolve when their stage ends.

## Stages

Every form lasts at least three days of play before it can evolve
(`STAGE_MIN_MINUTES`), whatever its gen-1 level: with a level a play hour, three
days pass every evolution level anyway. Each slip-up made in the stage adds
half a day, up to three (`MISTAKE_DELAY_MIN`, `MISTAKE_DELAY_MAX`). The pet keeps
when its form began and how many slip-ups it had then (`stst`, `stmi`, also in
the SD copy); a save from before stages starts the stage on loading. Its last
day it sparkles now and then (`Pet::evolvingSoon`) and the progress page counts
down in days and hours. Keep form puts the offer off a day, and the farewell
comes three days after the final form, not three days of life.

## Expeditions

The game menu's last entry picks one of the six biomes (the arrows) and the
hours, 3 to begin with, from 1 to 24 with - and +. The knob turns whichever was
touched last, the hours at first, with the orange highlight on it. A line shows
when it will be back and its chance of a stone; ✕ under the start button
leaves without sending it. It needs energy 50 and food
40, awake and with no ceremony. While it is away (`tback`) it only ages: no
needs drop, nothing can be done with it, encounters stay away and the scene
shows a sign with where it went and an arc of how far along it is. It is back
when the clock passes that time, also counted while the board was off. What
it brings grows in steps (`tripStonePct`):

| Hours | Stone | Seen | SPEED | Energy | Food |
|---|---|---|---|---|---|
| 1-2 | 30% | 1 species | +1 | -20 | -15 |
| 3-7 | 70% | 2 species | +3 | -30 | -25 |
| 8-24 | always | 3 species | +6 | -40 | -35 |

The species come from that biome's wild ones and count as seen in the
Pokédex. A report shows what it brought until it is tapped (`trep`, `tloot`),
and the diary keeps the trip.

While it is away the four buttons give way to BRING BACK, which asks first and
then calls it home at once (`Pet::recallTrip`). It brings the share of the
trip it was away for, per mille: that share of the stone's chance, of the
species (rounded down, so none in the first third of an 8 h trip), of the
SPEED training and of the tiredness and hunger. Called back at once, it
brings nothing and costs nothing.

## Microphone

With `HAS_MIC` the ES7210 four-channel ADC (I2C 0x40) shares the ES8389's I2S
clocks as a slave and sends 16-bit data on GPIO11; the init follows
`esp_codec_dev`'s `es7210.c`, with 30 dB of gain on the first two
microphones. It is powered only while the pet can react: screen on and not
dimmed, the main scene with the pet awake and home, or the balloon game.
A task reads 50 ms windows and queues their RMS, their peak, the RMS of their
quietest 10 ms and their biggest jump between two 10 ms RMS in a row;
`micdetect.h` turns them into events. It holds off while the
sketch's own sounds play or the motor runs, and for 500 ms after a knob detent
or a touch: a detent clicks as loud as a clap, and louder on the microphone
next to the knob. A session recorded on the board is in `test/mic_samples.h`:
the room 40–55 RMS; a clap clips and jumps to 6000–10000 within 10 ms, then
rings for about 150 ms; a knock can clip too but dies at once; a voice up close
1000–3000 and a TV show 150–250, both stopping and starting again between
words; music 500–2500, which flows (heavy metal the least, for its drums);
blowing 1500–6800 for over a second.

- **Double clap:** two windows that clip (16000), reach 2500 RMS at three times
  the window before, and keep 18% of it in the next; the second 100–700 ms
  after the first. A single clap does nothing. The pet looks up with hearts and
  a "!" bubble; it gives joy at most every 10 s.
- **Music:** over the last 4 s, a median above 150 RMS, at most 8 windows
  whose quietest 10 ms falls under half of it and at most 10 that jump by over
  half between two 10 ms. Voices and TV give 19 or more of the first and 13 or
  more of the second; heavy metal can take some 10 s to pass. It ends after a
  1.5 s gap. The pet dances under coloured lights with notes; after 4 s it
  counts, for 6 joy and a point of bond, up to 5 times a day (`dance`, `dday`).
- **Blowing:** 1000 RMS for 600 ms. On the main screen it blows out the
  birthday candles; in the balloon game its level is the lift.

**Birthdays.** Every day of age (`ageMinutes / 1440`) is due once (`bday`): the
scene shows a cake with a candle per day (up to five) until they are blown
out, for 20 joy, 5 bond and a diary line. Saves from before start counted at
the pet's current age.

## Nature and weather

Every pet hatches with a nature, saved as `natr` (a pet from before gets one
when it loads). Calm: forges DEF from care sooner and stands still more. Sleepy:
loses energy faster, goes to bed from 19:00, gets up from 8:00 and recovers
more asleep. Glutton: gets hungry faster and enjoys food more. Playful: gets
bored faster, moves more and gains more from the minigame. Vain: sulks when
dirty, poses more and loves its bath. Each says what it wants on the status
line a while before the need is serious.

With `HAS_SKY_DETAIL` the pet also takes the weather by its type: water and
grass types love rain, fire, rock and ground ones hate it; ice types love snow
and fire, grass, bug and dragon types feel the cold; electric ones love storms
and the rest are scared of them, starting at each flash; fire and grass types
enjoy the sun. Every 10 minutes liked weather adds 2 joy and disliked weather
takes 1. A sky fixed with `SKY` changes what it says, never its joy or diary.

## Save backup

With `HAS_SAVE_BACKUP` the save is copied to `/tamapoke/save.txt` once a day
while the screen is dimmed (never an egg or the first-game screen, so a wiped
board does not overwrite the copy), keeping the previous one as `save-1.txt`.
It is plain text, one `key=value` per line. The "Backup" row on the settings
page shows whose the copy is and when it was made, copies now, and restores
it with two taps. After a wipe the first-game screen offers the copy as a fourth
row. A restore keeps the real clock, so the pet does not age for the time the
copy sat on the card.

## What is not supported yet

- **Wi-Fi and Bluetooth time sync.** The radios are on an ESP32 co-processor
  driven by `esp_extconn`; Arduino's `WiFi`/`BLE` libraries expect `esp_hosted`
  and are compiled out. Waveshare's `KnobWireless` archive only exposes a scan
  and an A2DP sink. The clock comes from the PCF85063 and the clock screen.
- **Light sleep with the screen on.** It would stop the DSI video stream, and
  sleeping while the stream runs resets the chip (HP watchdog). With the screen
  off (5 minutes on battery) or locked, `P4Co5300Dsi::suspend()` puts the panel
  to sleep, deletes the DPI panel (which frees its buffers), the command channel
  and the DSI bus, and releases the PHY's LDO; the loop then light-sleeps as on
  the S3, also woken by the knob's two switches. `resume()` builds the link
  again and sends SLPOUT/DISPON without a reset (the CO5300 keeps its settings
  asleep), in about 270 ms; the canvas then takes one of the new buffers.
- The IMU is not used.

## Readability and closing panels

Secondary text on the light panels (hints, diary dates, locked medals, greyed
buttons, the card's page arrows) uses `UI_MUTED` (#6b6556, about 5:1 on the
panel) instead of `UI_TRACK`, the colour of an empty bar, which was 1.3:1.
The card, the Pokédex (grid and detail) and the backup panel draw a round ✕
(`drawCloseButton`) where a line of "tap: back" text was; the tap areas that
close them are as before, plus the button itself on the Pokédex grid. The
settings have ✕ and OK, and OK only writes the clock when a field changed
(`clockDirty`), so the time spent on the screen is not lost.

## Knob and vibration motor

The knob has two switches, CW on GPIO 20 and CCW on GPIO 21, each pulled low
once per detent (5 ms or more, detents at least 12 ms apart). The motor is on a
DRV8837: IN1 (22) high spins it, both high brakes it.

A spinning motor disturbs this board enough that the SYSTIMER counters now and
then jump back by seconds, and the interrupt watchdog then resets the chip
(Waveshare's finding). While a pattern plays and for 200 ms after, a GPTimer
checks the counters every 500 us and puts back one that went backwards, as
Waveshare's `haptic_service.c` does. `haptic:` lines on Serial report each repair.

## Tested on hardware

On a P4 Knob (chip revision v3.2, 32 MB flash): boot, panel image, colours and
orientation, touch position, PMU and RTC detection, and microSD mount.

## Remaining checks (on hardware)

- Knob direction and feel of the clicks; vibration patterns and levels.
- ES8389 sound and level.
- `SDFORMAT`.
- PWR triple-press lock: panel sleep and wake over DSI; BOOT mute.
- Battery reading and the AXP 4 s power-off.
