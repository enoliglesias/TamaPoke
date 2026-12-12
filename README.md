# TamaPoke

[![Flash in browser](https://img.shields.io/badge/flash-in%20browser-FF6B00?logo=googlechrome&logoColor=white)](https://socquique.github.io/TamaPoke/web/)
[![MakerWorld](https://img.shields.io/badge/MakerWorld-3D%20case-00AE42?logo=bambulab&logoColor=white)](https://makerworld.com/es/models/2937822-tamapoke-a-pokemon-pokeball-tamagotchi)
![Board](https://img.shields.io/badge/board-ESP32--P4%20Knob%20AMOLED%201.75-E7352C?logo=espressif&logoColor=white)
![Firmware](https://img.shields.io/badge/firmware-v1.24-8A2BE2)
[![CI](https://github.com/enoliglesias/TamaPoke/actions/workflows/ci.yml/badge.svg)](https://github.com/enoliglesias/TamaPoke/actions/workflows/ci.yml)
![Code](https://img.shields.io/badge/code-CC%20BY--NC--SA%204.0-blue)
![Languages](https://img.shields.io/badge/languages-9-FFCB05)
[![Stars](https://img.shields.io/github/stars/socquique/TamaPoke?style=flat&logo=github&color=yellow)](https://github.com/socquique/TamaPoke/stargazers)

A gen-1-Pokémon-inspired tamagotchi for the
**Waveshare ESP32-P4-Knob-Touch-AMOLED-1.75** (round 466×466 AMOLED, CO5300
driver over MIPI-DSI, CST9217 touch over I2C). Raise any of the 151, evolve it,
train it and complete them all (shinies included).

> **This is a fork** of [socquique/TamaPoke](https://github.com/socquique/TamaPoke),
> which was written for the Waveshare ESP32-S3-Touch-AMOLED-1.75. This fork
> ports it to the ESP32-P4 knob board: **[build and flash it](#alternative-board-waveshare-esp32-p4-knob-touch-amoled-175-experimental)**.
> The S3 boards still build from the same code (see [Hardware](#hardware)).

## What this fork adds

**On the P4 Knob only** (details in [`PORTING.md`](PORTING.md#waveshare-esp32-p4-knob-touch-amoled-175-experimental)):

- **The port:** the panel over MIPI-DSI drawn straight at 30 fps, sprites cached in PSRAM, ES8389 sound,
  microSD on slot 0 and serial through the CH343 bridge.
- **[Knob and vibration](PORTING.md#knob-and-vibration-motor):** the knob moves through menus, the Pokédex,
  the clock and the games; the motor clicks, beats and buzzes with what happens.
- **[Five minigames](PORTING.md#minigames)** on the play button instead of the ball game: a race, Diglett,
  catching fruit, a balloon you lift by blowing at the board and a river rescue reeled in with the knob.
- **[The league](PORTING.md#the-league):** eight type leaders to beat in order for badges and a trainer rank;
  a pet that says farewell leaves an [heir](PORTING.md#heirs-and-hall-of-fame) to the next egg, and the card
  keeps a hall of fame.
- **[Evolution stones](PORTING.md#evolution-stones)** won in the minigames, for the Pokémon that evolve with
  one, and **[expeditions](PORTING.md#expeditions)** of 1 to 8 hours that bring back stones and new species.
- **[Microphone](PORTING.md#microphone):** the pet reacts to a double clap, dances to music and blows out the candles
  of its birthday cake, one for each day of life.
- **[Wild encounters](PORTING.md#wild-encounters):** Pokémon of the biome walk by and can be battled; FIGHT
  on the card spars with stronger and stronger rivals.
- **[Shield game](PORTING.md#shield-game)** to train DEF.
- **A living scene:** a [sky](PORTING.md#sky) that follows the clock with the moon's phase and weather, the
  pet [reacting to the weather](PORTING.md#nature-and-weather) by its type, [creatures and special
  days](PORTING.md#life-in-the-scene), [sparkles](PORTING.md#particles) and a [desk clock](PORTING.md#desk-clock)
  when the screen dims.
- **[Save backup](PORTING.md#save-backup)** on the SD card once a day, restored from the settings screen or
  after a wipe.
- **[Battery](#battery):** the 800 mAh cell charges full, the percentage comes from the PMU's gauge, the
  screen turns off after 5 minutes untouched on battery and the chip then light-sleeps, and a line a minute
  goes to the SD card (`BATLOG`).

**On every board:**

- **Nature:** each pet hatches calm, sleepy, glutton, playful or vain, which changes its needs, its hours
  and some rewards.
- **Diary:** the card keeps the last 12 moments with their dates.
- **[Date](PORTING.md#date)** on the clock screen, not just the time.
- **Fruit and a lollipop** (cherries, banana, watermelon) instead of three look-alike berries and a candy.
- The battery gauge on a dark chip, easier taps on the settings and card screens, and `BAUD` over serial
  for faster sprite uploads.

> **Personal, non-commercial fan project.** Code is CC BY-NC-SA 4.0 (no selling it or devices that run it); the sprites are from
> PMD SpriteCollab (CC BY-NC, Pokémon © Nintendo/Game Freak), and the 3D case is
> CC BY-NC-SA. See **[License](#license)** and **Credits**.

🔴 For the original **ESP32-S3** board: **3D-printed Pokéball case + print profiles → [on MakerWorld](https://makerworld.com/es/models/2937822-tamapoke-a-pokemon-pokeball-tamagotchi)** · flash it in your browser → **[web installer](https://socquique.github.io/TamaPoke/web/)** (neither fits the P4 knob board).

## Status

Running on hardware. Implemented: the 151 + shinies animated from microSD, full
life cycle (egg by rarity → evolution → farewell/release/runaway, each gated
behind a decision dialog), bred-Pokédex with gallery, battle stats (genes +
training), retention hooks (streak / bond / medals / name), biome + real-time
backgrounds, ball minigame, training bag, animated bath, RTC with offline
progression, battery (AXP2101) and PWR button, anti-burn-in dimming,
**sound (ES8311; ES8389 on the P4)**, **9 UI languages (English default)**,
**starter choice on first run**, and a one-click **web installer** (S3 only).

On the P4 knob board, display, touch, PMU, RTC and microSD are tested on
hardware, and the knob and the vibration motor are used (see its section);
Wi-Fi/Bluetooth time sync is not supported yet.

Pending: a soak test. See **Roadmap**.

## Game manual (the actual numbers)

A quick reference to how the game really works (values straight from the code).

### Time & leveling
- **1 real minute = 1 in-game minute.** Your Pokémon gains **+1 level every hour**
  of real time. Leveling is purely time-based — caring well doesn't speed it up,
  but neglect *delays evolution*.
- It keeps **aging while powered off** (the RTC runs), catching up to **2 weeks** max.

### The four stats (0–100)
Needs: **FOOD**, **JOY**, **ENE** (energy), **HYG** (hygiene). Start 80 / 80 / 80 / 100.
While **awake**, per minute:

| Stat | Drain/min | Notes |
|---|---|---|
| FOOD | −2 | |
| ENE | −1 | −1 extra if overweight (weight > 50 → sluggish) |
| HYG | −1 | **−4 more per poop** on screen (max 3 poops) |
| JOY | −1 | **−2 extra** if FOOD < 30, **−2 extra** if HYG < 30 |

- ~**15 %/min** chance to poop (only if FOOD > 40). Poops tank hygiene fast.
- **Care slip-up** = letting any stat hit **≤ 10** (30-min cooldown so it counts once).
  Each slip-up in the current stage **delays evolution by half a day** (up to 3
  days) and cools the bond.

### Actions
- 🍒 **Fruit** (cherries, banana or watermelon): +25 FOOD. Each species has a
  **hidden favorite** → +35 FOOD, +10 JOY, ♥, bond, and it gets revealed.
- 🍭 **Lollipop:** +10 FOOD, +12 JOY, but **+12 weight** (fattening).
- ⚽ **Play / minigame:** +JOY, −ENE; the minigame trains **SPEED** and burns weight.
- 🥊 **Training bag:** trains **STRENGTH** (~4 hits = 1 pt, cap +18/session), tires it.
- 🫧 **Bath:** clears poops, HYG → 100.
- 👆 **Pet it:** +5 JOY + bond.
- 🛏️ **Sleep:** rest — ENE **+6/min**, needs drain ~**4× slower** with floors
  (FOOD 30 / JOY 35 / HYG 45). No poops, no slip-ups, can't run away while asleep.

### Eggs & who you get (spawn odds)
- **First ever pet:** you pick a starter — **Bulbasaur / Charmander / Squirtle**.
- Hatch the egg: tap it **3×** (or wait — it hatches on its own).
- Every later egg rolls a **rarity tier** (over the ~79 base forms that come from eggs):

| Tier | Base chance | After a proper goodbye | # species |
|---|---|---|---|
| ✨ Legendary | ~3 %\* | ~10 % | 5 |
| 🔵 Rare | ~27 % | ~45 % | 27 |
| ⚪ Common | the rest | the rest | 47 |

  \* Legendaries only start appearing once you've **registered ≥ 25** Pokémon.
- A daily **streak** and high **bond** push rare/legendary odds higher.
- A clean **goodbye blesses** the next egg; a **run-away curses** it (forces Common).
- Within a tier it favors species whose **evolution line you haven't finished** (so
  all 151 are completable).
- **Shiny:** base **1 / 48** (→ **1 / 24** right after a goodbye), improved by
  streak/bond down to a best of **1 / 8**. Tracked separately in the dex.
- Every hatch rolls unique **genes** (90–110 % per stat) — no two are identical.

### Evolution
- Each stage lasts at least **3 days of play** (plus **half a day per slip-up**
  made in it, up to 3 more), so the small forms stay a while. It also needs
  **level ≥ its evolution level** (16 for most base forms; ~30 for stone-style,
  ~40 for trade-style), which three days always pass, **and every stat ≥ 40**.
- Its **last day** before it can evolve it sparkles now and then, and the card's
  progress page counts the time down.
- **Never automatic** — a button appears and **you tap to witness it** (with a
  flicker between the old and new form).
- You can **decline** ("keep form"); it re-offers a day later.
- *Eevee* branches toward whichever evolution you're still missing.

### The three endings (you choose & witness each — none auto-fire)
- 💛 **Farewell** — when it's been a **final form** for **3 days**. A button
  appears; triggering it **blesses your next egg**. You can **postpone** ("stay
  together", re-offered in a day). The good ending.
- 💔 **Run-away** — if you let **all four stats sit at 0 for a full hour**. A single
  act of care cancels it. It **curses the next egg** (forces Common). The sad ending.
- 👋 **Release** — long-press the creature to let it go on your terms (neutral).

After any ending, a **new egg** appears.

### Bonds, streaks, medals, Pokédex
- **Streak** (player-wide, survives across pets): first care each real day; milestones
  at **3 / 7 / 30 / 100** days; skipping a day breaks it.
- **Bond** (per pet, resets on hatch): grows with affection (**cap +8/day**), cools on
  neglect. Both streak & bond improve egg/shiny odds.
- **8 medals** (Lv10/25/50, favorite fruit found, 7-day streak, max bond, final form,
  "fit" = weight 0 & no slip-ups), per-pet + a global counter.
- **Pokédex:** raising a species registers it; **151 + shinies** to complete. On a
  species you raised or met in the wild, **RAISE** in its detail view brings a new
  one back: after a confirmation the pet being raised leaves with the release
  ceremony (an egg just changes species) and an egg of the chosen species comes
  next, at level 1, shiny if you raised one shiny.

### Battle stats
ATK / DEF / SPD = real **Gen-1 base** × genes + level + training (STRENGTH ← bag,
SPEED ← minigame, DEFENSE ← 12 h of unbroken good care and, on the P4 Knob, the shield
game). On the P4 Knob, wild Pokémon come by and can be battled (see that board's section).

## Hardware

This fork's board is the [ESP32-P4-Knob-Touch-AMOLED-1.75](https://docs.waveshare.com/ESP32-P4-Knob-Touch-AMOLED-1.75X)
(see [its section](#alternative-board-waveshare-esp32-p4-knob-touch-amoled-175-experimental)).
The list below is the original S3 board, which still builds by default:

- Board: [ESP32-S3-Touch-AMOLED-1.75](https://www.waveshare.com/wiki/ESP32-S3-Touch-AMOLED-1.75)
  — get the **Standard** (no case) or **-G** (GPS, also fits) version; **not the "-B"**
  (ships with a protective case that won't fit). The separate "1.75**C**" is a different board.
  - **Where to buy**: [Waveshare store](https://www.waveshare.com/esp32-s3-touch-amoled-1.75.htm) (often on backorder), or the **-G** on Amazon — TamaPoke leaves the GPS unused, the board is otherwise identical: 🇺🇸 [.com](https://www.amazon.com/dp/B0F7XWWMJW?tag=capsuleradar-20) · 🇪🇸 [.es](https://www.amazon.es/dp/B0F7XWWMJW?tag=capsuleradar-21) · 🇩🇪 [.de](https://www.amazon.de/dp/B0F7XWWMJW?tag=capsulerada03-21) · 🇬🇧 [.co.uk](https://www.amazon.co.uk/dp/B0F7XWWMJW?tag=capsulerada0d-21) · 🇮🇹 [.it](https://www.amazon.it/dp/B0F7XWWMJW?tag=capsulerada08-21) · 🇫🇷 [.fr](https://www.amazon.fr/dp/B0F7XWWMJW?tag=capsulerada0e-21) · 🇯🇵 [.co.jp](https://www.amazon.co.jp/dp/B0F7XWWMJW?tag=capsuleradar-22) · 🇨🇦 [.ca](https://www.amazon.ca/dp/B0F7XWWMJW?tag=capsulerada09-20). Optional battery — 1100 mAh protected LiPo, MX1.25 plug: 🇪🇸 [.es](https://www.amazon.es/dp/B0F1FGZQS5?tag=capsuleradar-21) · 🇺🇸 [.com](https://www.amazon.com/dp/B0F1FGZQS5?tag=capsuleradar-20) · 🇮🇹 [.it](https://www.amazon.it/dp/B0F1FGZQS5?tag=capsulerada08-21) · 🇫🇷 [.fr](https://www.amazon.fr/dp/B0F1FGZQS5?tag=capsulerada0e-21) (DE/UK: that exact pack is not listed — search for a *protected* 3.7 V LiPo, ~1100 mAh, size **102540**, 1.25 mm micro-JST plug) — check plug polarity against the board first. <sub>Amazon links are affiliate links; as an Amazon Associate I earn from qualifying purchases.</sub>
  - **MicroSD card** (holds the sprite set — any small, class-10 card works): 🇪🇸 [.es](https://www.amazon.es/s?k=microsd+32gb&tag=capsuleradar-21) · 🇺🇸 [.com](https://www.amazon.com/s?k=microsd+32gb&tag=capsuleradar-20) · 🇩🇪 [.de](https://www.amazon.de/s?k=microsd+32gb&tag=capsulerada03-21) · 🇬🇧 [.co.uk](https://www.amazon.co.uk/s?k=microsd+32gb&tag=capsulerada0d-21) · 🇮🇹 [.it](https://www.amazon.it/s?k=microsd+32gb&tag=capsulerada08-21) · 🇫🇷 [.fr](https://www.amazon.fr/s?k=microsd+32gb&tag=capsulerada0e-21) · 🇯🇵 [.co.jp](https://www.amazon.co.jp/s?k=microsd+32gb&tag=capsuleradar-22) · 🇨🇦 [.ca](https://www.amazon.ca/s?k=microsd+32gb&tag=capsulerada09-20)
- Round 466×466 AMOLED, **CO5300** driver (QSPI, 80 MHz)
- Capacitive touch **CST9217** (I2C, address 0x5A)
- **AXP2101** (power management + battery + PWR button), **PCF85063** (RTC),
  microSD slot, **ES8311** audio codec (→ amplifier → external speaker on the
  MX1.25 connector)
- Pins taken from the [official Waveshare repo](https://github.com/waveshareteam/ESP32-S3-Touch-AMOLED-1.75) (see `pin_config.h`)

## Libraries (Arduino IDE / arduino-cli)

| Library | Author | Use |
|---|---|---|
| GFX Library for Arduino (`Arduino_GFX`) | moononournation | CO5300 over QSPI + framebuffer in PSRAM |
| SensorLib | Lewis He | CST9217 touch + PCF85063 RTC |
| XPowersLib | Lewis He | AXP2101 PMU (battery, brightness, PWR button) |
| U8g2 | olikraus | CJK glyphs (`unifont_t_japanese3`, the only Japanese subset that also carries `！？。、「」`; `unifont_t_korean2` for Hangul, 2350 syllables against korean1's 478); only the font data is used, not its display driver |
| ESP_I2S (bundled in the ESP32 core) | Espressif | I2S to the ES8311 codec |

## IDE setup / build

- Board: **ESP32S3 Dev Module** · Flash **16MB** · PSRAM **OPI PSRAM**
  (required: the 466×466×16-bit framebuffer ≈ 434 KB lives in PSRAM) ·
  Partition Scheme with FAT (e.g. `16M Flash (3MB APP/9MB FATFS)`) ·
  USB CDC On Boot **Enabled**

```bash
FQBN="esp32:esp32:esp32s3:CDCOnBoot=cdc,FlashSize=16M,PSRAM=opi,PartitionScheme=app3M_fat9M_16MB"
arduino-cli compile --fqbn "$FQBN" .
arduino-cli upload -p /dev/cu.usbmodemXXXX --fqbn "$FQBN" .
```

### Alternative board: Guition / Sunton ESP32-S3-4848S040

The firmware also targets the **ESP32-S3-4848S040** panel (4.0" IPS 480×480,
**ST7701S** RGB + **GT911** capacitive touch). Select it with a build flag —
the pin/capability layer in `board.h` / `pin_config.h` swaps the QSPI/CO5300 display and the
CST9217 for the RGB panel and the GT911:

```bash
arduino-cli compile --fqbn "$FQBN" \
  --build-property "compiler.cpp.extra_flags=-DBOARD_GUITION_4848S040" .
```

This board has no AXP2101, no battery, no PCF85063 RTC, no ES8311 and no SDMMC
slot, so those features degrade to no-ops (clock comes from the last save,
sound off). Its microSD slot is SPI (slower sprite loads than SDMMC); the card
must be FAT32, as it is never auto-formatted on this board. SD support there is
untested on hardware; without a card the sprites come from flash. In the Arduino IDE set the same flag
under *Extra ESP32 compile flags*. Details in `board.h`.

### Alternative board: Waveshare ESP32-S3-Touch-AMOLED-1.75C (experimental)

The firmware also targets the **ESP32-S3-Touch-AMOLED-1.75C** (same 466×466
CO5300 panel and CST9217 touch, aluminium case, 32 MB flash, **no microSD** and
no PCF85063 RTC). Select it with a build flag and its own partition table;
the script does both:

```bash
tools/build_175c.sh --out ./out          # -DBOARD_AMOLED_175C=1 + boards/175c/partitions.csv
tools/build_spritefs.sh ./out/storage.littlefs.bin
tools/flash_175c.sh --port /dev/ttyACM0 --out ./out
```

Sprites live in a LittleFS partition in flash (151 normal forms; shinies fall
back to the normal sprite), the clock is a software clock set from the clock
screen, and the 1.75C adds a triple-PWR pocket screen lock, BOOT-button mute
and more reliable strength-training taps. The default build is still the
original 1.75. Details, pins and flashing in [`PORTING.md`](PORTING.md).

### Alternative board: SpotPear 1.28" AI Ball (experimental)

The SpotPear **"AI Voice Robot Ball"** (ESP32-S3 N16R8, round 1.28" **GC9A01A**
240×240 SPI LCD, **CST816D** touch, ES8311 + speaker, microSD, battery) runs
TamaPoke too. Select it with a build flag:

```bash
arduino-cli compile --fqbn "$FQBN" \
  --build-property "compiler.cpp.extra_flags=-DBOARD_SPOTPEAR_BALL128" .
```

The panel is half the size of the AMOLED's, and this port doesn't redesign the UI.
The unchanged 466 layout is drawn into a 480×480 PSRAM canvas, and every frame
is shrunk 2:1 (each 2×2 block averaged into one pixel) on its way to the panel;
touch points are scaled back up ×2. Everything works, but text is small.
A native 240 px layout is a possible follow-up. A frame flush (shrink + SPI at
80 MHz) takes about 38 ms (49 ms at 40 MHz), well inside the game's 85–100 ms
frame period, so it runs at the same pace as on the AMOLED.

What degrades: there is no AXP2101 and no PCF85063, as on the Guition, so the
clock comes from the last save. The battery gauge at the top of the screen
reads the battery from an ADC pin with the same table as the stock XiaoZhi
firmware, and shows the charging bolt. The ball can't tell whether USB is
plugged in, so the firmware treats it as always on USB (no light sleep, no
low-battery saving or shutdown). The power button isn't wired up yet. Sound,
the microSD sprites and saving work as on the original board.

Sprites: put a microSD card in the ball and send them over USB with
`python3 tools/send_sd.py --port <port>` (see below), or use the web
installer's "Load sprites" button.

**Flashing replaces the stock XiaoZhi firmware entirely** (no voice/AI). Back
it up first if you may want it back, and erase once so its OTA data can't boot
the old app slot:

```bash
esptool.py --chip esp32s3 -p <port> read_flash 0 0x1000000 xiaozhi-backup.bin
esptool.py --chip esp32s3 -p <port> erase_flash
arduino-cli upload -p <port> --fqbn "$FQBN" \
  --build-property "compiler.cpp.extra_flags=-DBOARD_SPOTPEAR_BALL128" .
```

Pins and details in `board.h`.

### Alternative board: Waveshare ESP32-P4-Knob-Touch-AMOLED-1.75 (experimental)

The **ESP32-P4** knob board has the same 466×466 CO5300 AMOLED, CST9217 touch,
AXP2101, PCF85063 and microSD as the original 1.75, but the panel is on
MIPI-DSI and the codec is an ES8389. It needs ESP32 core 3.3.12 and its own
FQBN; the script sets both the FQBN and the flag:

```bash
tools/build_p4knob.sh --out ./out-p4knob        # -DBOARD_P4_KNOB_175
esptool.py --chip esp32p4 -p <port> erase_flash # once: the stock app has its own partition table
arduino-cli upload -p <port> --input-dir ./out-p4knob \
  --fqbn "esp32:esp32:esp32p4:ChipVariant=postv3,FlashSize=32M,PartitionScheme=app13M_data7M_32MB,PSRAM=enabled" .
```

Serial (flashing, sprites over USB, commands) goes through the board's CH343
USB-UART bridge at 115200. Controls are
those of the 1.75C: triple-PWR pocket lock, BOOT mute. Not supported yet: Wi-Fi
and Bluetooth time sync (the radios sit on an ESP32 co-processor the Arduino
libraries can't drive) and the IMU. Light sleep only while the screen is off or
locked, when the DSI stream is stopped.

**Knob.** It has no push switch, so a tap confirms what it highlights:
- Food menu, starter choice and Pokédex grid: turning moves a highlight (the
  Pokédex turns its pages on its own); a tap anywhere off the items picks the
  highlighted one, and a tap on an item still picks that item. Without turning,
  everything works as on the other boards.
- Pokédex detail: previous / next number. Stat card: its four pages.
- Settings: turning highlights a tile or row; a tap off them picks it. Date and
  time: turning changes the highlighted field; tap a field to choose it.
- Ball minigame: turning moves your Pokémon, and the ball bounces off its head;
  tapping the ball still works.
- Battle: turning highlights attack, guard or run; a tap off the buttons picks it.
- Play button: a menu of five minigames and the expedition instead of the
  ball game. Turning highlights one. Race: turning shifts the speed up or down
  a gear, a tap jumps. Fruit: turning moves your Pokémon. Diglett: touch only.
  Balloon: blow at the board. Rescue: turning reels the rope in or lets it out.
  Expedition: turning picks the place.
- Shield game: turning swings the shield, 15° a detent.

**Also only on this board:** the minigames, stones, expeditions, microphone,
battles, shield game, living scene, save backup and battery work listed in
[What this fork adds](#what-this-fork-adds). Details in [`PORTING.md`](PORTING.md).

**Vibration** (strong, medium, light or off: the tile with a phone on the
settings page): a click per knob detent, a heartbeat when you pet it, a knock on each
egg tap, a shake when it hatches, a tremor that grows through the evolution, a
bump on each ball hit, and a buzz when it gets hungry, can evolve or is about to
run away, also with the screen off and at night.
**Flashing replaces Waveshare's factory demo**; it's in their repo as
`firmware/ESP32-P4-Knob-Touch-AMOLED-1.75_FactoryOnly_*.bin`. The web installer
only carries the S3 build, so flash the P4 with the commands above and load the
sprites with `tools/send_sd.py --port <port> --baud 921600` (about 9 minutes;
at the default 115200 it takes an hour) or by copying the `tools/sdcard/mons/`
folder to the root of a FAT32 card. Details in [`PORTING.md`](PORTING.md).

### Easiest install: the web installer

`web/index.html` flashes the firmware (ESP Web Tools) and pushes the sprites to
the SD over Web Serial, no Arduino needed. Serve it over HTTPS or `localhost`
(secure context) and open it in **Chrome/Edge**. See [`web/README.md`](web/README.md).

### Generate and load the sprites yourself

All sprites come from **[PMD SpriteCollab](https://github.com/PMDCollab/SpriteCollab)**
(CC BY-NC). You can regenerate the whole set and load it onto your board with the
pipeline below — the firmware accepts files over USB (PUT protocol with per-block
ACK), so you don't have to remove the card. It has to be FAT32: if the board can't
read it, the [web installer](https://socquique.github.io/TamaPoke/web/) offers to
format it (that erases the card). The board never formats a card by itself.

```bash
python3 tools/pack_pmd.py       # fetch + pack PMD sprites: the 151 + shiny -> tools/sdcard/mons/p[s]NNN.bin
python3 tools/make_thumbs.py    # Pokédex thumbnails (from the PMD sprites) -> thumbs.bin
python3 tools/send_sd.py        # send tools/sdcard/mons/* to the board's SD over USB
```

To make the **one-click web-installer bundle** instead of sending over USB:

```bash
python3 tools/pack_bundle.py    # bundle tools/sdcard/mons/* into web/sprites.pak
```

Then load it from the web installer's **"Load sprites"** button (or `send_sd.py`
above). `pack_pmd.py` also takes individual dex numbers, e.g. `pack_pmd.py 7 25`.
(~40 MB total, all PMD. Versioned under `tools/sdcard/`.)

## How to play

On the P4 Knob, the [player guide](design/GUIDE.md) ([en español](design/GUIDE.es.md))
covers everything with captures from the board: first steps, controls, daily care,
each minigame, training and battles, the league, expeditions, evolution and
stones, endings, and common questions. What follows is the short version for
every board.

On first run you choose a starter (Bulbasaur, Charmander or Squirtle), which
comes as an egg: tap it 3 times or wait and it hatches. From then on the game
runs on the real clock, a level an hour, and the pet needs looking after every
day.

Four bars drop over time: FOOD, JOY, ENE (energy) and HYG (hygiene). Letting one
reach 10 counts as a slip-up, and each slip-up in the current stage delays its
next evolution by half a day.

The four buttons along the bottom:

- Feed opens the food: cherries, banana and watermelon (one of them is its
  hidden favourite, which gives a bonus) and a lollipop (joy, but it fattens,
  and weight makes it sluggish).
- Play starts the pokéball minigame, which trains SPEED. On the P4 Knob it
  opens a menu of five minigames and the expedition instead.
- Sleep puts it to bed or wakes it. Asleep, it recovers energy, the screen dims
  and its needs drop much slower; the button shows a sun until it wakes.
- Bath cleans up the poops and fills HYG.

On the touch screen:

- Tap the creature to pet it (joy and bond).
- Swipe sideways for the Pokédex.
- Swipe up for the card: profile (tap the name to rename it), battle stats with
  the training bag, medals and progress. The P4 Knob adds the bag of stones,
  the league, the hall of fame and the diary.
- Swipe down for the settings: sound, vibration, brightness and language apply
  at once, and the date and time has its own screen (and, on the P4 Knob, the
  backup).
- Hold the creature for 3 s to let it go.
- The round ✕ at the bottom closes the card and the Pokédex.

The power button switches the screen on or off with a short press and the whole
board off with a 4 s hold. The RTC keeps running, so the pet ages while it is
off, up to two weeks.

### Start over or change Pokémon

You can't pick what hatches: every egg after the first rolls its species by
rarity (see [Eggs & who you get](#eggs--who-you-get-spawn-odds)). To move on:

- **Let it go:** long-press the creature for 3 s and confirm. A new egg appears;
  the Pokédex, streak, language and sound settings stay.
- **Start a new game:** send `WIPE` on the [serial console](#serial-console-115200-debug).
  It erases the saved game (pet, Pokédex, streak, medals, language and sound
  settings) and reboots into the starter choice. The clock keeps running.
- **Debug only:** `SPEC <dex>` turns the current pet into that species on the
  spot, keeping its level and stats.

## Decisions: you choose, and you watch

The three life-cycle endings and evolution **don't happen on their own** — when
the conditions are met a button appears and you tap it (so you're present to
witness it), each opening a two-option dialog:

- **Evolution** (red button): *Evolve* (epic animation: halo, rays, sparkles and
  a **flicker between the old and new form**) or *Keep form* (re-offered a day later).
- **Farewell** (gold button, 3 days in its final form): *Say goodbye* (warm farewell,
  rising hearts → new egg) or *Stay together* (keep your companion; re-offered in
  a day). Tension: a maxed-out friend vs. completing the Pokédex.
- **Runaway** (dark button, total neglect for 1 h): a somber "feels abandoned"
  ending in the rain — caring for the creature cancels it.

## Sprites: PMD SpriteCollab everywhere

- **PMD SpriteCollab** (everything — main screen, stat card, minigame **and the
  Pokédex grid + detail view**): behaviour sprites — `tools/pack_pmd.py` packs
  actions (Idle, Walk L/R, Sleep, Eat, Hurt, Attack, Pose, Nod, DeepBreath) into
  the multi-action **TPK2** format (`/mons/pNNN.bin`). The engine in `TamaPoke.ino`
  makes the creature wander, gesture, curl up to sleep, chew and wince. Anchored by
  the feet (lowest content row), not the canvas. The Pokédex thumbnails
  (`thumbs.bin`, TPTH) are derived from these by `tools/make_thumbs.py`.
- **In-house workshop** (`tools/sprites.py`): 9 primitive-drawn sprites as a
  no-SD fallback + the UI icons. Generates `species.h`. Preview in
  `tools/sheet.png`, emit with `python3 tools/sprites.py emit`.

`sdmon.h/.cpp` loads the PMD sprites into PSRAM (`PmdMon` for TPK2) plus the
thumbnails (`SdThumbs`). `SdMon` (TPK1) remains as a dormant legacy fallback only.

## Pokédex and species data

`tools/dex_data.py` is the **single source**: name, slug, type (accent colour +
background biome), evolution line with gen-1 levels, rarities and starters.
`tools/dex_stats.py` has the real base stats (from PokéAPI). `tools/gen_names.py`
pulls the **official localized names** from PokéAPI into `tools/dex_names.py`
(only French and German differ in gen 1; Spanish, Italian and Portuguese use the
English ones). `gen_dex.py` emits `dex.h` (the `DEX_TBL[152]` table plus the
per-language name tables and the `dexName()` accessor). The pet's identity is its
Pokédex number (persisted in NVS).

- **Evolution** gen-1 style (levels 16/36/…; stones ≈30, trade ≈40; Eevee
  branches to whichever evolution you're missing), with each stage lasting at
  least 3 days of play. Each slip-up in the stage delays it half a day; it won't
  evolve with any stat < 40 or while asleep.

## Battle stats and training

Each creature has ATK/DEF/SPD = real gen-1 base × **genes** (90–110 %, rolled at
hatch) + level + **training**:
- SPEED ← the minigame (on the P4 Knob, any of its three)
- DEFENSE ← sustained good care (12 h with no slip-ups) and the shield game (P4 Knob)
- STRENGTH ← the training bag (whacking)
- All three ← a win against a wild Pokémon or a sparring rival (P4 Knob), the
  stat matching how it fought most

Shown on the Battle page of the stat card. The (hidden) weight goes up with candy
and burns off with training.

## Retention: streak, bond, medals, name

- **Streak** (the player's, persists across creatures): the first care of each
  real day advances the streak; 3/7/30/100 milestones are celebrated; skipping a
  day breaks it. A flame and the count on the main screen (on the P4, next to
  the battery).
- **Bond** (the creature's): rises slowly with care and petting, drops with slip-ups.
- **Medals** for the individual (level, fruit, streak, bond, final form, fit) +
  a global counter. Medals page of the stat card.
- **Name**: touch keyboard; the nickname rules the header and the card.

High streak and bond **improve the egg roll** (rarity and shiny): caring well
always pays off.

## Life cycle, eggs by rarity, languages

The life cycle lasts about **3 days per stage** of play: 9 for a three-stage
line. Three endings (all leave a new egg): **farewell** (3 days in its final
form), **release** (long press), **runaway** (all 4
bars at zero for 1 h). Each bred species is recorded in the **bred Pokédex**
(normal and shiny separately).

The egg rolls rarity over the ~79 base forms (47 common / 27 rare / 5 legendary),
**biased towards the lines you're missing** (all 151 are completable), blessed by
a farewell and punished by a runaway. Legendaries only with 25+ registered.
**Shiny** 1/48 (better with streak/bond/farewell).

**Languages:** the UI ships in 9 languages — English (default), Spanish, French,
German, Italian, Portuguese, Japanese, Korean and Dutch — switchable from the settings
screen (swipe down).
**Pokémon names are localized too**: French, German, Japanese and Korean show
the official names (Bulbizarre, Bisasam, フシギダネ, 이상해씨...). Spanish, Italian,
Portuguese and Dutch use the English ones, which is what those regions officially use
for gen 1. Nidoran♀/♂ read ニドランF/M in Japanese and 니드런 암/수 in Korean: no
U8g2 unifont subset carries ♀ or ♂, so each language picks its own substitute.

## Backgrounds: biome + real time

The idle screen paints the sky from the **RTC's real time** (dawn / day / dusk /
night with moon and stars) and the ground from the **type's biome** (meadow,
beach, forest, volcano, mountain, snow). Sleeping forces night.

### Optional: network time and timezone

Out of the box nothing changes: you set the date and time by hand on the clock
screen (tap a field, then − / + or the knob) and no radio is switched on. If you want, the clock can also set itself, over
the USB serial console (115200):

- **Wi-Fi NTP:** `WIFISSID <name>` and `WIFIPASS <password>` (kept in the
  board's NVS, never in the firmware), then `WIFISYNC`. After that it syncs on
  every boot and turns Wi-Fi off again.
- **Phone over Bluetooth:** `BTPAIR`, then pair **TamaPoke** in the phone's
  Bluetooth settings. It reads the phone's time and, from then on, listens for
  45 s at boot if Wi-Fi isn't set up or fails.
- **Timezone:** network time is UTC, so also set your zone, e.g. `TZ JST-9` or
  `TZ CET-1CEST,M3.5.0,M10.5.0/3` (POSIX format; saved, `TZCLR` removes it).
  Without a zone the clock behaves as before. A board whose clock was set by
  hand needs setting once more after choosing a zone.

Details in [`TIMESYNC.md`](TIMESYNC.md).

## Layout

- `TamaPoke.ino` — init, game loop, render of every screen, gestures, serial console, audio
- `pet.h` / `pet.cpp` — pet state and logic (stats, evolution, life cycle, streak/bond/medals, NVS)
- `sdmon.h` / `sdmon.cpp` — TPK1 (animated) and TPK2 (PMD) sprites + thumbnails, and file reception over USB (PUT/LS)
- `rtcbat.h` / `rtcbat.cpp` — PCF85063 RTC + AXP2101 PMU (battery, brightness, PWR button)
- `audio.h` / `audio.cpp` — ES8311 + I2S + Game-Boy-style tone synth (non-blocking task)
- `i18n.h` / `i18n.cpp` — the 9-language string tables
- `dex.h` — GENERATED (`gen_dex.py`): the 151 table
- `species.h` — GENERATED (`sprites.py`): fallback sprites, UI icons, colours
- `pin_config.h` — the board's official pins
- `tools/` — pipeline: `dex_data.py` (data), `dex_stats.py`, `dex_names.py` +
  `gen_names.py` (localized names), `gen_dex.py`,
  `sprites.py` (workshop), `pack_pmd.py` / `make_thumbs.py`
  (packers), `pack_bundle.py` (web bundle), `send_sd.py` (SD upload), `touch_log.py`
- `tools/sdcard/mons/` — the generated .bin files (animated, shiny, PMD, thumbnails)
- `web/` — the browser installer (ESP Web Tools + Web Serial sprite loader)

## Battery

A battery icon and percentage sit at the top of the pet screen and on the clock/settings screen (swipe down).
While charging, the icon shows a bolt and the number stays visible. The figure comes from a typical single-cell
LiPo discharge curve (`batcurve.h`) over a smoothed
voltage, and only goes down while discharging; on USB or while charging the PMU's own E-gauge is used. On the
P4 Knob, which never sleeps, the voltage under load reads too low for the curve, so the gauge is shown on
battery too (`BAT_PCT_FROM_GAUGE`); it charges its 800 mAh cell at 400 mA down to 50 mA. When the
smoothed voltage stays under 3.30 V for 30 s the pet is saved and the PMU powers off (not in the first 30 s
after boot); the PMU itself is set to cut at 3.1 V as a backstop.

What the firmware does to save power (the policy is in `power.h`, covered by `test/test_power.cpp`):

- **Frame rate follows activity.** 10 fps while you interact; 6.7 fps after 1 min without touching;
  4 fps when the screen dims (90 s); 1 fps when it is almost off (5 min); 2 fps while the pet sleeps and
  nobody touches it. The ball minigame keeps its 85 ms step. Over 10 idle minutes this sends about 68 % fewer
  frames to the panel (each one is a full redraw plus a 434 KB QSPI transfer).
- **Static screens are not redrawn.** Keyboard, clock, card pages 2-4 and the starter choice are painted once
  and again only when something on them changes.
- **Light sleep when nobody is looking.** With the screen off, or almost off (5 min), and on battery, the CPU
  sleeps until the next frame or 200 ms; a touch wakes it at once. With USB connected it never sleeps (the
  serial port for the SD card stays available), and USB is checked right before each sleep.
- **P4 Knob: the screen turns off at 5 min on battery.** Instead of the almost-off dim the panel goes to
  sleep and its DSI stream stops, and only then does the chip light-sleep (with the stream running it resets).
  A touch, the knob or a button wakes it; the screen is back in about 0.3 s. The pocket lock does the same.
  With USB, while charging or in a game it dims as on the other boards.
- **Speaker amplifier only when it can be used.** It is off while the pet sleeps and while the screen is dimmed
  or off; a sound requested meanwhile (e.g. "ready to evolve") switches it on for 4 s, and sounds wait 50 ms
  after a power-up so the start is not cut.
- **Low battery (< 20 %, not charging):** brightness capped (100, then 60 under 10 %) and frames twice as slow.
- **Battery reads over I2C** every 10 s instead of 2 s when the screen is off or almost off.
- The pet walks by real time, so lower frame rates do not slow it down.

## Serial console (115200, debug)

`STATS` (full state) · `SPEC <dex>` (change species) · `LVL <n>` · `HATCH` ·
`SHINY` · `NICK <x>` · `BYE` / `RUN` (farewell / runaway) · `ABANDON` (force the
runaway-ready state) · `WIPE` (factory reset → new game) · `BEEP` (audio test) ·
`REG` (Pokédex) · `EGGS` (simulate 20 eggs) · `GAL` (gallery) · `CAREDAY` ·
`TIME <epoch>` / `RTCSET <epoch>` · `TZ <posix>` / `TZ?` / `TZCLR` (timezone) · `WIFISSID` / `WIFIPASS` / `WIFISYNC` / `WIFI?` / `WIFICLR` (NTP) · `BTPAIR` / `BTSYNC` / `BT?` / `BTCLR` / `BTHEAP [n]` (phone time over Bluetooth; see [`TIMESYNC.md`](TIMESYNC.md)) · `HEALTH` (uptime + heap for the soak test) ·
`LS` / `PUT` (SD files) · `BAUD <rate>` (faster serial for uploads on USB-UART boards, until reboot) ·
`SHOT` (the screen as raw RGB565; `tools/shot.py --port <port> out.png` saves a PNG) · `TAP <x> <y>` /
`SWIPE L|R|U|D` / `KNOB <n>` (input without hands) · `VIB <0-3>` / `BUZZ <n>` (vibration level / play effect n) · `FX <n>` (P4: play a particle effect over the scene) · `SKY <h>[:<mm>] [<weather 0-4>] [<moon 0-1>]` / `SKY` / `SKY?` (P4: fix the scene's time, weather and moon phase, go back to the clock, show them) · `SKYDATE <month> <day>` / `SKYDATE` (P4: show another date's scene: season, moon, special days) · `SKYBIOME <0-5>` / `SKYBIOME` (P4: draw another biome's landscape) · `DESK 1` / `DESK 0` (P4: show the desk clock now, back to normal) · `WILD [dex]` / `WILD -1` / `BATTLE` / `SPAR` (P4: a wild Pokémon comes by, goes away, battle it; a sparring match) · `SHIELD` / `SHIELD?` (P4: start the shield game, its state) · `MINI 0-4` / `MINI -1` / `MINI?` (P4: try the race, Diglett, fruit, balloon or rescue without rewards or records, leave, its state) · `LEAGUE?` (P4: badges, next leader, rank, generation, hall of fame and heir) · `BACKUP` / `RESTORE [0|1]` (P4: copy the save to the SD card, put back the newest or the one before) · `DIARY` (the diary's lines) · `PMU?` (the battery, the charger's state and settings) · `BATLOG` / `BATLOG CLEAR` (P4: print or delete the battery log the board keeps on the SD card, a line a minute).

To test fast: lower `PET_TICK_MS`, `MINUTES_PER_LEVEL` and `FAREWELL_AGE_MIN` in `pet.h`.

## Roadmap

- **Soak test** 24–48 h (instrumentation ready: `HEALTH` command/heartbeat).

*(Done: trainer rank (the P4 Knob's league); 3D-printed case [published on MakerWorld](https://makerworld.com/es/models/2937822-tamapoke-a-pokemon-pokeball-tamagotchi); repo public with the browser installer + one-click sprite bundle.)*

## Community forks

- **[TamaPoke — Expanded](https://github.com/ShadowEnemyx/TamaPoke/tree/tamapoke-expanded-update)** by **ShadowEnemy** — a substantial community fork (different author/branch): a full **type-matchup battle system**, all **151 + shinies** with a **Pokédex / collection box** and daily goals, **6 UI languages**, **ES8311 sound**, starter choice and a one-click web installer. Worth a look. 🎮
- **[TamaPoke](https://github.com/DylanPDao/TamaPoke)** by **DylanPDao** — another substantial fork: **gym battles** and **LAN battles** between two devices, **movesets**, a **party + box** system, an **EV/IV** stat system, and coverage extended **up to Gen 3 (386)**. Keeps the PMD sprite pipeline. 🏆
- **[TamaPoke — Life sim](https://github.com/Mu-Muu/TamaPoke)** by **Mu-Muu** — a gentle, battle-free fork: **all 1025 species** with regions that unlock in order and evolution by age; instead of fights, a **sports tournament** (11 events) and **gyms as 3-on-3 team sports** with badges, the Elite Four and a Champion; **activities by type** (fishing, orchard, mining, treasure hunts) and **Mega Evolution**; **friends**: two boards play together side by side, **trade farm Pokémon** face to face, send postcards and gifts from afar, and **invite each other's Pokémon to stay** for a day, a sleepover or a work day; real **weather**, a farm and album, **nine languages** with the official Pokémon, gym leader and badge names, points from **chess.com** games, optional **Stack-chan** voice control, its own web installer, and a **[website with a player's guide](https://mu-muu.github.io/TamaPoke/guide/)**. 🌱
- **[TamaPoke — Precious Edition](https://github.com/foulusama37/TamaPoke)** by **foulusama37** — an expanded fork: **all 1025 species** across **9 regions** with gyms and rematches, a turn-based **battle system** with moves and items, adventures, **trading and battles between two boards** over radio, **8 languages**, releases with the firmware and an SD card pack, and a manual in English and Portuguese. ⚔️

## Credits

All sprites: [PMD SpriteCollab](https://github.com/PMDCollab/SpriteCollab)
(community, CC BY-NC). Base stats: [PokéAPI](https://pokeapi.co). Pokémon is a ™ of
Nintendo / Game Freak / The Pokémon Company. Non-commercial, personal-use project.
Full list in [`CREDITS.md`](CREDITS.md). Version history in
[`CHANGELOG.md`](CHANGELOG.md) — most of the fixes there came from people
who built one and reported what they found.

## License

- **Source code** (firmware + tooling): **[CC BY-NC-SA 4.0](LICENSE)**. You can build, modify and fork it, but not sell it or devices/kits that run it, and forks keep the same license. Versions up to v1.21 were MIT and stay MIT.
- **Sprites & names**: © Nintendo / Game Freak / The Pokémon Company; pixel art
  from [PMD SpriteCollab](https://github.com/PMDCollab/SpriteCollab) (CC BY-NC 4.0).
  **Non-commercial use only.**
- **3D-printed case**: remix of *"Pokeball"* by **yoyothechicken**
  ([MakerWorld #839922](https://makerworld.com/es/models/839922-pokeball)),
  licensed **CC BY-NC-SA**, and shared here under the same terms.

This is an unofficial fan project, not affiliated with or endorsed by Nintendo.
