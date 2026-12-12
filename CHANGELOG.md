# Changelog

All notable changes to the firmware. Versions match the number shown at the
bottom of the clock/settings screen (swipe down) and `web/manifest.json`.

Updating from the [web installer](https://socquique.github.io/TamaPoke/web/)
**without** ticking "Erase device" keeps your Pokémon.

## [Unreleased]

### Added

- **Raise again from the Pokédex.** The detail view of a species you raised or
  met in the wild has a RAISE button. After a confirmation that names who would
  leave, the pet being raised goes with the release ceremony and an egg of the
  chosen species comes next: a new one at level 1, shiny if you raised one shiny.
  An egg just changes species. Streak, records and the Pokédex stay.
- **Wild encounters (P4 Knob).** Now and then a wild Pokémon of the biome walks
  into the scene while you watch a happy pet, and stays about 45 s. Tap it for a
  short turn-based battle: attack, guard (the next blow hits harder) or run, by
  touch or with the knob. The quicker one strikes first, ATK against DEF, with
  type advantages, and now and then a critical blow. A win trains all three
  battle stats a little and the one matching how you fought two more: landing
  blows trains ATK, guarding DEF, striking first SPD. Either way the wild one
  counts as seen in the Pokédex (grey dot).
- **Three minigames instead of the ball game (P4 Knob).** The play button opens
  a menu: a **race** along a straight track against a rival, where the knob
  sets the speed in six gears and the speed holds (the top two are a red zone
  that tires it out if it stays there too long) and a tap jumps rocks and
  puddles, as far as the speed carries it; **Diglett** popping out of a ring of holes, to tap before they hide
  (leave Voltorb alone, a golden one is worth three); and **fruit** to catch,
  moving with the knob or a finger (missing one or catching a rock costs a
  life). All train SPEED, each keeps its own record, and the fruit also feeds.
- **Balloon game (P4 Knob).** A fourth game on the play button: blow at the
  board and the balloon lifts your Pokémon, stop and it sinks. Catch the stars
  and dodge the birds for 45 s with three lives. It trains DEF and keeps its own
  record.
- **Evolution stones (P4 Knob).** A good round of a minigame (winning the race,
  25 in Diglett, 20 fruits, 10 stars) can give a random stone: fire, water,
  thunder, leaf or moon, one per game a day, up to 9 of each. They show on a
  new bag page of the card. Pokémon that evolve with a stone in the games
  (Pikachu, Clefairy, Vulpix, Eevee and others) can use the right one from
  level 16 when well cared for; Eevee chooses water, thunder or fire. Level 30
  still evolves them without one.
- **Expeditions (P4 Knob).** The last entry of the game menu sends your Pokémon
  to one of six places for 1, 3 or 8 hours. It needs energy and food. While it
  is away its needs do not drop and the scene shows where it went and when it
  comes back. It returns tired and hungry, with species of that place seen in
  the Pokédex, some SPEED training and, the longer the trip, a better chance of
  a stone. BRING BACK, where the buttons were, calls it home early with the
  share of all that its time away earned. The setup screen closes with ✕.
- **It hears you (P4 Knob).** The board's microphones listen while the pet is on
  screen and awake. A double clap makes it look up with hearts and a "!";
  music for about 5 seconds (heavy metal up to 10) makes it dance, with notes
  and lights, and a little joy up to 5 times a day. Talking, a TV, knocks, its own sounds, the motor, the
  knob and touches are ignored.
- **Birthdays.** Each day of life brings a cake with candles to blow out at the
  board's microphone (P4 Knob), for joy, bond and a line in the diary.
- **Sparring (P4 Knob).** FIGHT on the card's battle page calls a rival of any
  biome for a battle whenever your Pokémon has the energy. Each win in a row
  brings a stronger one; the streak shows at the end.
- **Shield game (P4 Knob).** From the battle page of the card, DEF opens it:
  turn the knob (or drag a finger) to swing a shield round your Pokémon and
  block the rocks thrown at it. The shield narrows as the round goes on. Three
  through and the round ends; every 4 blocks train the defence by 1.
- **Nature.** Each pet hatches calm, sleepy, glutton, playful or vain. It
  changes what drains faster, its bedtime and waking hour, what it does when
  happy, what it asks for and some rewards. Shown on the card's profile page.
  Pets from before get one on the first start.
- **Weather (P4 Knob).** The pet reacts to the scene's weather by its type: rain
  for water and grass types, snow for ice, storms for electric ones; others
  complain of the cold or start at each flash. Liked weather lifts its joy a
  little, disliked weather lowers it.
- **Diary.** The card keeps the last 12 moments with their dates: hatching,
  evolving, medals, records, streak milestones, the favourite berry, wins and
  the first rain, snow or storm.
- **Save backup on the SD card (P4 Knob).** A copy once a day, while the screen
  is dimmed, plus "Backup" on the settings screen to copy now or restore. After
  a wipe, the first-game screen offers to bring the copy back. The previous copy
  is kept too.

- **The clock screen sets the date too.** Tap a field (hour, minute, day, month
  or year) and change it with − / + (or the knob on the P4 Knob). Correcting a
  wrong date keeps the streak and does not age the pet. Laid out and tested on
  the P4 Knob; the other boards share the screen.

- **Battery log (P4 Knob).** A line a minute on the SD card with the battery's
  voltage, the PMU's own gauge, the percentage shown and the screen's state, to
  see how it really discharges away from the computer. `BATLOG` prints it over
  serial, and `PMU?` shows the charger's state and settings.
- **River rescue (P4 Knob).** A fifth game on the play button: a wild Pokémon
  is caught in a river's current, and your Pokémon reels it in to the bank with
  the knob on a rope. Reeling against a surge strains the rope; ease off when the
  gauge turns red, or it snaps. It trains STRENGTH, keeps the quickest rescue as
  its record, can give a stone, and the one it saves counts as seen and leaves
  some food behind.
- **The league (P4 Knob).** Eight leaders, one per type, on a new page of the
  card. Each lets a pet in from its own level (10, 18 … 66) and fields one
  trained Pokémon a little above it; they are beaten in order for their badges.
  The badges give the trainer rank shown on the card, a win brings joy and
  bond, and the diary keeps each badge. A loss costs nothing.
- **Heirs.** A Pokémon that says farewell at the end of its life leaves an
  heir: the next egg starts with a quarter of its training, its best gene (if
  higher) and, half the time, its nature. The card counts the generations and
  the diary names the parent. A pet that runs away or is released leaves none.
- **Hall of fame.** The card remembers the last 8 Pokémon that left: name,
  level, days, how they left, medals and generation, newest first.

### Changed

- **Expeditions of any length (P4 Knob).** Instead of 1, 3 or 8 hours, the
  expedition starts at 3 and - and + set it from 1 to 24 hours, as the clock's
  fields are set. The knob turns the hours, or the place once the window is
  touched, with the orange highlight on whichever it turns. Beside the return
  time the screen says the chance of a stone: 30 % under 3 hours, 70 % from 3,
  sure from 8.
- **Each stage lasts three days.** A level is a play hour, so most pets reached
  their next form within a day and the small one was gone. Now every form waits
  at least three days of play before it can evolve, and each slip-up made in
  the stage adds half a day (up to three) instead of a level. Its last day it
  sparkles now and then (P4 Knob) and the progress page counts the time down
  in days and hours. Keep form puts the offer off a day, not an hour. Stones
  work from half the stage, a day and a half. The farewell comes three days
  after the final form instead of at three days of life, so a three-stage line
  lives about nine days. A pet from an older save starts its stage when the
  new firmware loads it.
- **The league can be won (P4 Knob).** A pet far above a leader still lost
  every match: levels hardly counted, a type against the pet swung the blows
  four times, and the first leader's Omastar beat a level 42 Charmander every
  time. Now each level of gap changes a blow by a thirtieth (up to double, down
  to half), types are half as much again or three quarters, and the leaders
  field their Pokémon at the level they ask for, trained 20 + 8 per leader.
  Wild Pokémon come at 85-115 % of the pet's level, so those battles stay
  about even.
- **A sleeping pet you can watch (P4 Knob).** Asleep, the screen stays at 60
  instead of 25 (of 255), and 25 instead of 10 after a minute and a half
  untouched, so its breathing and Zzz show. After five minutes it still goes
  dark as before.
- **A gamepad on the play button (P4 Knob).** It opens the game menu, and the
  Poké Ball looked like catching more than playing.
- **Text and buttons you can read.** Green, red, blue and orange text on the
  cream background, and white on green, red and blue buttons, fell short of
  4.5:1 contrast; they now use deeper shades of the same colours, and orange
  buttons carry dark text.
- **The streak sits by the battery (P4 Knob).** The flame and its count lead
  the battery chip at the top instead of a badge of their own at the top left,
  which the round panel cut into.
- **Asleep, only the wake button shows.** The other three did nothing while it
  slept and only drew empty frames.
- **The game menu in two columns (P4 Knob).** Six tiles of three rows, each
  with an icon (a chequered flag, Diglett, a melon, a balloon, a lifebuoy and a
  suitcase for the expedition) and the game's record under a cup.
- **The card's sections.** A dot per section instead of one per page (the
  diary and the hall of fame count once), with "1/2" under the title when a
  section has more pages. On the battle page the training buttons and the
  sparring match are apart: ATK and DEF under TRAIN, below the bars, and the
  number of wins over a FIGHT button of its own.
- **League badges by type (P4 Knob).** Each badge shows its leader's type as a
  glyph: filled once won, a ring for the next leader, grey for those still
  locked. CHALLENGE is orange, as FIGHT on the battle page.
- **The Pokédex detail.** The sprite is bigger, with the biome where it lives,
  what it evolves into and its base attack, defence and speed as bars.
- **Lives as hearts.** The fruit, balloon and shield games show lives as
  outlined hearts, grey once lost, instead of plain circles.
- **The stone button** is white with a ring in the stone's colour, so its label
  reads on every stone.
- **A bath in a tub.** Instead of bubbles over the pet, a tub comes up in front
  of it, a sponge scrubs its head while the suds pile up on the rim and a duck
  floats by, then the tub sinks and it shines. The pet stands still for it, and
  the bath button shows the tub.
- **Easier to read and to leave.** Hints, diary dates, locked medals, greyed
  buttons and the card's page arrows were drawn in the colour of an empty bar
  and could hardly be read; they now use a darker grey with five times the
  contrast. The card, the Pokédex and the backup panel close with a round ✕
  button at the bottom instead of a line of faint text ("tap: back"), and the
  Pokédex no longer hides its exit in the title. Its "seen" count sits under
  the title with the blue dot it explains.
- **A settings page.** Swiping down opens a page titled SETTINGS: four tiles
  for sound, vibration, brightness and language, which change with a tap and
  show their level as bars, then rows for the date and time and the backup,
  each with its own screen, and a round ✕ to leave. The knob highlights each
  item in turn. The date and time screen has ✕ and OK side by side, both back
  to the page; OK only sets the clock when the date or time was changed:
  before, it put the clock back to the minute the screen was opened, losing
  however long you spent on the other settings.
- **The sleep button shows a bed**, and the sun while it sleeps, to wake it: the
  moon read as a night mode more than as "go to sleep".
- **The battery gauge sits on a dark chip.** The green icon and percentage
  while charging were hard to read against the sky; the gauge now has a dark
  rounded background with a light rim, white text on battery and the same
  orange and red when it runs low.

- **The screen turns off after 5 minutes on battery (P4 Knob).** It used to
  stay at brightness 8 drawing a frame a second, and as the board never slept
  it drained about 40 % of the 800 mAh cell an hour doing nothing. Now the
  panel sleeps and nothing is drawn until a touch, the knob or a button wakes
  it; with USB, while charging or in a game it still only dims
  (`AUTO_SCREEN_OFF` in `board.h`, `screenDark()` in `power.h`).
- **Light sleep on the P4 Knob while the screen is off.** Turning the panel
  off alone saved almost nothing: the chip kept running and streaming frames
  to it. With the screen off or the pocket lock on, the DSI stream now stops
  (its buffers freed and the link powered down) and the chip light-sleeps as
  the S3 boards do, woken by a touch, the knob, BOOT or PWR; the screen is back
  in about 0.3 s. Sleeping with the stream running reset the chip, so it never
  sleeps while the screen shows anything, a vibration plays or sound is on.

- **Fruit instead of three look-alike berries.** The red, blue and green berries
  are now cherries, a banana and a slice of watermelon, each with its own
  shape, and the candy is a pink swirl lollipop. Cherries are the feed button's
  icon. The names follow on the card, the diary and the medal in every
  language; a pet's favourite stays in the same place (red is cherries, blue
  the banana, green the watermelon), so saves keep it.

### Fixed

- **"Hold to exit" could hardly be read at night (P4 Knob).** The strength
  training's exit button drew the night's light ink on a light grey that also
  looked greyed out. It is now white with dark text and border, wider, and
  fills orange while held.
- **The bag promised stones to every pet (P4 Knob).** "Stone: from Lv.16" showed
  whatever the species, though only those that evolve by stone can use one, and
  slip-ups push the level up. It now says when the pet uses no stones, and
  otherwise the level its stone asks for, slip-ups included.
- **"1 days old!" on the first birthday (P4 Knob).** The birthday line and
  its diary entry now say "1 day" in every language.
- **Sound lost until a restart (P4 Knob).** Now and then the ES8389 codec drops
  its analog settings and stays silent while the game keeps sending it sound.
  The loop checks one of its registers every 3 s and sets the codec up again
  when it changed. The I2S stream also stops before each light sleep and starts
  again after it: sleeping with it running left every write timing out.
- **The battery never charged full (P4 Knob).** The PMU kept its defaults: a
  200 mA charge that ended once the current fell under 125 mA, well short of
  full for the board's 800 mAh cell, while its gauge already showed 100 %. It
  now charges at 400 mA and ends at 50 mA (`BAT_CHARGE_CUR`, `BAT_CHARGE_ITERM`
  in `board.h`).

- **The battery percentage fell far too fast on battery (P4 Knob).** Off USB it
  came from a LiPo voltage curve, but the board never sleeps, so the voltage
  under load sat about 0.1 V low: right after unplugging it showed 83 %, and an
  hour later 9 % while the PMU's gauge (and the recharge that followed) said
  58 %. The P4 now shows the PMU's gauge on battery too; it still only goes down
  while discharging, and the voltage still decides the low-battery shutdown
  (`BAT_PCT_FROM_GAUGE` in `board.h`).

- **Battle health bars jumped back up on every act (P4 Knob).** A bar slid down
  from its last value whenever either fighter acted, so after the first blow
  both bars flicked back and slid again on each act. Each bar now slides only
  after a blow to its own fighter. The line under the fighters also says who
  strikes or guards as each act starts, and each act lasts a little longer.

- **Each Bluetooth session left some free heap unreturned until the next reboot**
  (about 2 KB, reported on the 1.24 merge of #36). One cause found: the time
  service was created with the Arduino `BLEServer::createService()` and
  `createCharacteristic()`, and arduino-esp32 never frees the service and
  characteristic objects (or the NimBLE tables built for them) when
  `BLEDevice::deinit()` runs, so every session leaked them (about 1 KB, measured on a 1.75C). The
  service is now registered with NimBLE from static tables, so there is nothing
  to free. `BTHEAP` shows what is left, if anything. A write to the time
  characteristic from an unbonded link or with a malformed value now gets an ATT
  error instead of a silent "ok".
- A failed Bluetooth server setup no longer leaves the radio and the host task
  running.

### Added

- `BTHEAP [n]` (serial) runs n phone-less Bluetooth sessions and prints the heap
  before and after each one; every normal session also prints
  `BLE heap: session N done ... lost=...`. See `TIMESYNC.md`.

## [1.24] - 2026-12-03

### Added

- **Battery percentage as a number** next to the existing gauge at the top of
  the pet screen, and on the clock/settings screen (swipe down). Charging still
  shows the bolt in the icon, and the number stays visible so the level is not
  hidden while charging. On AXP2101 boards, battery detection is also enabled
  at start (as in Waveshare's example). Boards with no battery still hide the
  gauge. On the clock/settings screen the gauge uses the dark ink at night too,
  and the screen repaints when the level or the charging state changes.
- **Optional network time and timezone.** Over the serial console you can
  store Wi-Fi details for NTP at boot (`WIFISSID`/`WIFIPASS`/`WIFISYNC`), pair a
  phone over Bluetooth to read its time (`BTPAIR`/`BTSYNC`), and set a POSIX
  timezone (`TZ JST-9`, `TZCLR`) that the scene, the clock screen and the pet's
  day follow. All opt-in: with none of it set up, no radio is turned on and the
  clock works exactly as before. Re-syncing the time doesn't count the same
  minutes of ageing twice. Boot never waits for Wi-Fi (NTP runs in the
  background), times from a phone need an encrypted, bonded link, and dates
  more than five years after the build date are refused. On the 1.75C, a long
  press of BOOT opens the same Bluetooth pairing window as `BTPAIR` (existing
  bonds kept); a short busy notice is shown if Wi-Fi NTP is already running.
  New phones can only pair while that window is open; the boot window, `BTSYNC`
  and the `WIFISYNC` fallback only serve phones that are already bonded.
  See `TIMESYNC.md`.

### Fixed

- **Formatting a microSD from the web installer took minutes and timed out**
  (1.23). It used 512-byte clusters; with 32 KB ones a 16 GB card takes about
  7 seconds.

## [1.23] - 2026-12-03

### Changed

- **The board no longer formats the microSD by itself** (original 1.75 and SpotPear Ball). A card
  it couldn't read, such as an exFAT one from a camera, was wiped at boot. Now
  the web installer offers to format it and asks first. Suggested by Mu-Muu (#50).

### Fixed

- Care mistakes stop at 255 instead of going back to 0 (Mu-Muu, #50).
- Setting the clock back across midnight no longer resets the streak (Mu-Muu, #50).
- A sprite that was only half sent over USB is removed from the card (Mu-Muu, #50).

## [1.22] - 2026-11-23

### Changed

- **License: the code is now CC BY-NC-SA 4.0 instead of MIT.** You can still
  build, modify and fork it, but not sell it or devices and kits that run it,
  and forks keep the same license. Versions up to 1.21 stay MIT.

### Fixed

- **The screen could turn itself on or off** (original 1.75). A failed I2C read
  of the PMU came back as 0xFF in XPowersLib, which looked like a PWR press.
  The PWR check now reads the register itself and ignores a failed read. Found
  by Mu-Muu (#47).
- **The ball minigame score went back to 0 after 255** (#48, reported by
  duseillierflorian-sudo). The score is 16-bit now and the record keeps it in
  full; the rewards still count at most 255, as before.

## [1.21] - 2026-11-16

### Changed

- **A screen turned off with PWR now only wakes with PWR** (original 1.75,
  #43). Brushing the screen in a pocket used to turn it back on and drain the
  battery. Touch no longer wakes it (or the CPU) while it's off; the normal
  dimming after a while without touching still wakes with a tap.

### Fixed

- **Touch could freeze the game for exactly one second** after a pause (#46,
  found and tested by LivesAtHome). The touch library reads with `readBytes()`,
  which waited Stream's default 1000 ms when the dozing chip answered short; it
  now gives up after 20 ms.
- **Updating from the web installer wiped the save (#30).** The installer
  flashed one combined image from `0x0`, and its padding overwrote the NVS where
  the pet lives, even without ticking "Erase device". It now flashes the
  bootloader, partition table and app separately and leaves the NVS alone.

### Added

- **Dutch (Nederlands), the ninth language.** Full UI and the medal texts,
  appended after Korean so saved language settings keep their meaning. Species
  names stay English, as Dutch uses the English names for gen 1.
- **SpotPear 1.28" AI Ball** (experimental): build with
  `-DBOARD_SPOTPEAR_BALL128`. Replaces the ball's XiaoZhi firmware. The
  unchanged UI is drawn at 480×480 and shrunk 2:1 to the 240×240 GC9A01 panel,
  with touch (CST816D) scaled back up. Sound, microSD sprites and the battery
  gauge work; no RTC. The other boards' builds are unchanged. See the
  README.

## [1.20] - 2026-11-13

### Added

- **Waveshare ESP32-S3-Touch-AMOLED-1.75C** (experimental community support):
  build with `tools/build_175c.sh` (`-DBOARD_AMOLED_175C=1` plus
  `boards/175c/partitions.csv`). Sprites come from a LittleFS partition in flash
  instead of the microSD slot it doesn't have, and time comes from a software
  clock (no PCF85063). 1.75C only: triple-press PWR locks the screen and touch
  for your pocket (hold 4 s still powers off), BOOT toggles sound, and strength
  training counts taps anywhere on the screen with a 1-second "Hold to exit"
  button. The default build is still the original 1.75 and is unchanged. See
  `PORTING.md`.
- **Volume levels** (#21). The sound button on the clock/settings screen now
  shows a speaker with three bars and cycles **high** (as before), **medium**,
  **low** and **off**. The level is saved, so it survives a restart or update.
- **Guition / Sunton ESP32-S3-4848S040** (4.0" IPS 480×480, ST7701S RGB panel
  + GT911 touch), experimental community support by JonAmes and galadril:
  build with `-DBOARD_GUITION_4848S040`. Its pins and capabilities sit in the
  root `board.h`, next to the 1.75C. The 466-designed UI is centred on the
  480 panel, menu backdrops are square, and the sleeping/dimmed screen keeps a
  minimum brightness so it stays readable on the IPS backlight. Sprites load
  from a FAT32 microSD over SPI (never auto-formatted). That board has no
  PMU/battery/RTC/audio, so those degrade to no-ops (clock from the last save,
  sound off). See the README for the build flag.

### Fixed

- **Pokéball minigame no longer quits when you go for a high ball** (#39). Any
  tap above the record text left the game, and the ball flies up there. Now a
  tap that reaches the ball always counts as a hit, and only a tap at the very
  top edge (above the score) leaves.

## [1.19] - 2026-11-11

### Added

- **Brightness setting** (#34). The clock/settings screen has a new button in
  the middle of the sound/language row: a sun and three bars. Tapping it cycles
  high (as before), medium (60 %) and low (30 %). The level scales every
  brightness the pet uses (awake, asleep, dimmed after a while untouched,
  low-battery caps) and is saved, so it survives a restart or update.

## [1.18] - 2026-10-27

Three contributions from **ViezeVingertjes** (PRs #25, #26 and #27), merged together.

### Added

- **Battery percentage from a LiPo discharge curve** (`batcurve.h`). On battery
  the figure comes from a typical single-cell curve over a smoothed voltage, and
  only goes down while discharging, so the charge-inflated voltage right after
  unplugging does not raise it. On USB or while charging the PMU's own gauge is
  still used.
- **Safe power-off.** When the smoothed voltage stays under 3.30 V for 30 s (and
  not in the first 30 s after boot) the pet is saved and the PMU powers off. The
  PMU is also set to cut at 3.1 V as a backstop. Assumes a 4.2 V LiPo/Li-ion
  cell, like the one the board is designed for.
- **Power policy** (`power.h`): the frame rate follows activity (10 fps in use,
  down to 1 fps when the screen is almost off, 2 fps while the pet sleeps
  untouched), static screens (keyboard, clock, card pages 2-4, starter choice)
  are painted once, the speaker amplifier is off while the pet sleeps or the
  screen is dimmed, and under 20 % battery the brightness is capped and frames
  are slower. About 68 % fewer frames reach the panel over 10 idle minutes.
- **Light sleep** with the screen off or almost off, on battery only. A touch
  wakes it. Never with USB connected, so the serial port for the SD card stays
  available.

### Changed

- Sprites are drawn as runs of equal pixels instead of one rectangle per pixel
  (same output, far fewer draw calls), and `loop()` yields 1 ms on passes that
  do not draw.
- The pet walks by real time, so a lower frame rate does not slow it down.
- Battery is read over I2C every 10 s instead of 2 s when the screen is off.

## [1.17] - 2026-09-18

### Added

- **Korean, the eighth language.** Full UI (85 strings), the three medal name
  lengths and the 151 gen-1 species names, on the same `STRINGS[LANG][StrId]`
  structure as every other language. The text measurement centralised in 1.15
  carries almost all of it; the four byte-based spots a UTF-8 row turned up are
  listed under Fixed.
- `u8g2_font_unifont_t_korean2` for Hangul, selected per language in
  `applyLangFont()` rather than through a single `CJK_FONT`. The Korean added
  uses 296 distinct syllables, all of them in KS X 1001, the 2350-syllable set
  that matches the size of `korean2`; `korean1` holds 478. Coverage was checked
  as membership in KS X 1001 rather than by walking the font table, and the
  ASCII in the strings is assumed present. Not yet checked on the board:
  whether `CJK_SIZE_DIV` suits `korean2` as it does the Japanese subset.

### Fixed

- **The release dialog could cut a Korean name mid-character.**
  `renderRelease()` built into `char q[28]`. `"%s 놓아줄까요?"` is 17 bytes
  before the name, so names of four syllables or more (34 of the 151) did not
  fit, and `snprintf` truncated inside a 3-byte sequence, leaving a tail the
  font cannot decode. Now 48; the longest case needs 33 bytes including the
  terminator.
- **Three places sized and positioned text with `strlen()`**, which counts
  bytes: the stat-card header, the species name under a nickname, and the
  gallery detail header. On a UTF-8 row the centring offset and the auto-shrink
  threshold worked off a byte count rather than a width. All three now go
  through `textW()` / `centerX()`. With the classic font `textW()` returns
  `strlen()*6*size`, the same expression as before, so the six Latin languages
  land on the same coordinate at the same size, checked at every length from 1
  to 25.
- **Three Japanese texts were cut short**, all already in 1.15 and 1.16.
  Their buffers were sized when every string was one byte per character, and
  `snprintf` truncates without a trace. The minigame record read `きろく 2`
  with a best of 219, since `char rec[12]` left room for one digit. The streak
  milestone banner never fit at all: `"%u にちれんぞく！"` passes 20 bytes with a
  single digit, and the cut landed mid-character. The streak line on the stat
  card lost digits from 100 days on. The release dialog fixed above was the
  fourth.
- **Every formatted text is now checked against its buffer, in all eight
  languages.** A new test in `test/test_tools.py` finds each
  `snprintf(buf, sizeof(buf), T(...))` in the sketch, reads the size of `buf`,
  and computes the worst case per language from the argument types (5 digits
  for `%u`/`%d`, 10 for `%lu`, and a declared maximum for each `%s`). It is what
  caught the three above, and it would have caught all four. To keep it passing
  by type rather than by typical value, four more buffers get headroom they had
  not yet needed: the medal count, the next-level line, the evolution countdown
  and the profile line.
- **`tools/test_i18n_formats.py` reads only the first `len(LANGS)` language
  blocks**, and `LANGS` listed six, so later rows were skipped without a
  warning. It now lists all eight, and the docstring notes that it needs to
  stay complete.
- **`test/test_i18n.cpp`'s `LANG_NAME[LANG_COUNT]` had six entries**, fewer
  than `LANG_COUNT`, so every entry past the sixth was null. Four of the tests
  build a label from `LANG_NAME[lang]` on every iteration, not only when a
  check fails, so each run passed a null pointer to `%s`. Now lists all eight.

## [1.16] - 2026-09-09

### Fixed

- **Japanese was silently dropping every `！` and `？`.** 21 exclamation marks
  and 4 question marks — a quarter of the Japanese strings, including the mood
  line on the main screen (`ごきげん！` rendered as `ごきげん`). The cause is that
  `u8g2_font_unifont_t_japanese1` carries kana and kanji but no CJK punctuation
  at all — no `！？。、「」` — and `Arduino_GFX` draws nothing for a glyph it can't
  find, without even advancing the cursor, so the loss is invisible in the
  source and on screen. Switched to `japanese3`, the only U8g2 Japanese font
  that has them. Same unifont family: the metrics header is byte-identical and
  all 226 codepoints the firmware uses have byte-identical bitmaps, so nothing
  moves. Costs 102 KB of flash (705 KB → 810 KB, 22% → 25% of the app
  partition); RAM is unchanged.
- **Nidoran♀ and Nidoran♂ both showed as ニドラン in Japanese**, leaving #29
  and #32 indistinguishable in the Pokédex. No U8g2 unifont subset carries
  ♀ (U+2640) or ♂ (U+2642) — not `japanese*`, `korean*` or `chinese*` — and
  `Arduino_GFX` draws nothing for a glyph it can't find, without even
  advancing the cursor. `gen_names.py` already substituted F and M on the
  Latin path; it now does the same on the UTF-8 one, so the names read
  ニドランF and ニドランM. Convention chosen by @usakomint, who preferred it
  over ニドラン(女)/(男) as closer to a species name and shorter on a small
  round screen.

Both confirmed on hardware by @usakomint, who also — without knowing it —
supplied the evidence for the first one: the missing `！` was visible in a
photo he posted of the v1.15 main screen.

## [1.15] - 2026-09-08

### Added

- **Japanese.** UI, medals and all 151 species names in katakana (フシギダネ,
  ピカチュウ). Selectable from the settings screen like any other language.

### Changed

- Text measurement and cursor positioning are now centralized (`textW()`,
  `centerX()`, `setCur()`, `setSize()`, `printT()`), replacing ~180 sites that
  assumed one byte per character and a fixed 6 px width. Latin languages render
  identically — the equivalence is arithmetic, not approximate. This is what
  makes CJK possible without a per-language branch at every draw site, and
  Chinese and Korean now only need their strings.
- Bar positions on the stat card and the care row are derived from the width of
  the widest translated label instead of fixed coordinates, so they stay aligned
  in any language. With Latin labels the numbers come out identical to before.
- New dependency: **U8g2**, for its CJK font data only.

Japanese font handling, readability and layout were all tuned against real
hardware by @usakomint, who found and diagnosed every issue in the process.

## [1.11] - 2026-09-07

### Fixed

- **The whole loop froze for exactly 1 second when touching the screen.**
  `touch.getPoint()` hung on a sleeping CST9217 for the ESP32 I2C driver's
  default 1000 ms timeout, which `Wire.setTimeOut(50)` doesn't bound because
  SensorLib doesn't route through it. Most visible in the ball minigame, where
  taps come fast and two or three stalls ran together — reported as "freezes for
  2–3 seconds on ball tap". An address-only Wire transaction before the read
  fixes it. Measured on hardware over equivalent play (~470 touch reads): 5
  stalls in 60 s before, 0 after. Reported by @gingsiro.

## [1.10] - 2026-09-07

### Fixed

- TPK2 sprites with zero-length frame durations spun `pmdFrameAt()` forever,
  hanging the render loop. These files arrive over USB, so they aren't trusted
  input: durations are clamped at load time and the loop is bounded regardless.
- `thumbs.bin` was mapped into PSRAM without bounding its size or checking that
  the offsets it contains point inside what was actually read. A truncated file
  (plausible — the transfer takes minutes) could read past the allocation.
- The serial `PUT` handler ignored `f.write()`'s return value, so a full SD card
  still reported `DONE` while leaving a truncated file behind. It also took the
  destination path straight from the serial line, so a crafted `PUT` could write
  anywhere on the card; writes are now confined to `/mons/`.
- Touches just outside the Pokédex grid and the on-screen keyboard were treated
  as cell 0. The guard divided first and then checked for a negative index, but
  integer division truncates toward zero, so it never saw one. On a round screen
  that strip is exactly where a finger lands near the edge.

All four from @ajtudela.

## [1.9] - 2026-09-07

### Fixed

- All ~13 game timers compared `millis()` against an absolute deadline, which
  gives the wrong answer once `millis()` wraps at ~49.7 days of uptime: a timer
  could stay active forever, or a ceremony cut off instantly.
- The sprite transfer restarted from scratch on every attempt. It now records
  each confirmed file, so a reload after a dropped connection doesn't redo the
  full ~40 MB / ~10 min.
- Minigame physics advanced per frame rather than per unit of time, so the ball
  fell measurably slower with a large sprite on screen (Charizard) than a small
  one (Diglett) — high scores weren't comparable between species.

### Security

- `esp-web-tools` was loaded from a floating `@10` range with no integrity
  check. Pinned to 10.4.0 with a verified sha384 SRI hash.

All from @ajtudela.

## [1.8] - 2026-09-07

### Fixed

- **The level counter wrapped to 0 after ~10.6 days of play.** `level()`
  returned `uint8_t` and, at 60 minutes per level, the level is the hour count —
  so it rolled over at 256. Reachable in ordinary play, since "stay together"
  postpones the farewell indefinitely. Now `uint16_t`, capped at 999.
- Two related truncations found while fixing it: `calcStat()` took the level as
  `uint8_t`, so stats would have overflowed anyway; and `canEvolveNow()` compared
  against `(uint8_t)(evolveLevel + careMistakes)`, which wrapped with many care
  mistakes and let evolution happen early. The stat card already computed that
  threshold as `int`, so the screen and the actual check could disagree.

Diagnosed by @ajtudela.

## [1.7] - 2026-09-07

### Fixed

- **The UI had no accents, and the assumption behind that was wrong.** The code
  stated in two places that the font had none. In fact `glcdfont.h` is a full
  256-glyph CP437 table and `write()` doesn't filter bytes ≥ 0x80. Spanish now
  has its tildes and ñ, German its umlauts, French its accents. Characters are
  written as single bytes in octal, never UTF-8, because the UI centres with
  `strlen(t) * 6`. Only strings whose length was unchanged were touched.
  Uppercase accented vowels other than É aren't in CP437, so `EVOLUCION` and
  `PROGRES` stay unaccented, as do Portuguese ã/õ.
- German grammar, from the same contributor: "Wähle deinen Starter" (accusative),
  "Leb wohl" as two words, "Entwicklung" rather than "Entwickelt", and more.

Discovered by @danielberndt.

## [1.6] - 2026-09-07

### Fixed

- **Short sound effects were inaudible.** The amplifier was switched on 8 ms
  before each effect, far less than the NS4150B needs to settle, so a 35 ms tap
  finished before the speaker woke up. The boot jingle survived because it's
  ~440 ms — which is why sound seemed to work at startup and nowhere else. The
  amplifier now stays powered while sound is on and the pet is awake, matching
  Waveshare's reference. Notes and amplitude are unchanged: this doesn't alter
  the sound design, it just makes it audible.

Diagnosed by @djyf1.

## [1.5] - 2026-08-19

### Added

- Localized Pokémon names in French and German (Bulbizarre, Bisasam…). Only
  those two differ in gen 1; Spanish, Italian and Portuguese officially use the
  English names. Names come from PokéAPI via `tools/gen_names.py`.

## [1.4] - 2026-08-07

### Fixed

- **Bond was mathematically stuck.** It could gain at most 12 points a day, but
  a single care mistake cost 3 and could repeat every 30 minutes — up to 144 a
  day. With poops draining hygiene, mistakes chained and bond never recovered.
  Two players independently reported it pinned at exactly 10, which is the
  first-day ceiling of 13 minus one mistake. Daily cap 8 → 20, penalty 3 → 1,
  cooldown 30 → 60 min.

## [1.3] - 2026-08-07

### Fixed

- **The egg hatched by itself during starter selection.** Game time kept running
  while the starter screen was open, so taking more than 3 minutes to choose
  meant the egg hatched into the species already rolled — no egg animation, and
  the player's choice ignored. Three community reports matched (Pikachu twice,
  Eevee once). Time now freezes until a starter is chosen.

## [1.2] - 2026-06

### Added

- Firmware version shown at the bottom of the clock/settings screen.
