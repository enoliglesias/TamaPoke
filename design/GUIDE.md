# TamaPoke on the P4 Knob: screens and how to play

**English** · [Español](GUIDE.es.md)

Every screen below is a capture of the real 466x466 round AMOLED of the Waveshare ESP32-P4-Knob-Touch-AMOLED-1.75 running the current firmware, with the board set to English. Some (an expedition, a birthday, a double clap, the hall of fame and the badges) were set up in RAM only for the capture.

The numbers behind each rule (how fast needs drop, evolution levels, odds) are in the [Game manual](../README.md#game-manual-the-actual-numbers) of the README; how each part is built is in [PORTING.md](../PORTING.md).

## How to play

### Every day

| To | Do this |
| --- | --- |
| Wake the screen | Tap it, turn the knob or press the power key. Untouched for 90 s the scene dims to the **desk clock** (the time large, the pet small); on battery the screen switches off after 5 minutes and the board sleeps until a touch, the knob or a key. |
| Read how it is | Four bars under the scene: **FOOD**, **JOY**, **ENE** (energy) and **HYG** (hygiene). The line under the name says what it wants or how it feels. A bar that sits at 10 or less counts as a slip-up, and each slip-up delays its next evolution by half a day. |
| Feed it | The **cherries** button opens the food: cherries, banana, watermelon (one of them is its hidden favourite) and a lollipop (joy, but it gains weight). Tap one, or turn the knob to highlight it and tap anywhere. |
| Play | The **gamepad** button opens the game menu: **RACE**, **DIGLETT**, **FRUIT**, **BALLOON**, **RESCUE** and **EXPEDITION**. Tap one, or turn the knob and tap. It closes by itself after 6 s. |
| Put it to bed | The **bed** button. Asleep, the screen dims, energy comes back and its needs drop much slower; the button shows a **sun**, which wakes it. Put to bed at night, it gets up by itself in the morning (7:00 to 11:00) once rested. |
| Clean up | The **bubbles** button: a bath that clears the poops and fills HYG. |
| Pet it | Tap the Pokémon: a heart, a little joy and bond. |
| Keep a streak | Care for it at least once every real day. The flame next to the battery counts the days; skipping one breaks it. Streak and bond improve the odds of the next egg. |

### Growing up

| To | Do this |
| --- | --- |
| Evolve | Each form lasts at least 3 days of play. Once they pass, with every bar at 40 or more, a red **EVOLVE!** button appears; tap it to watch. Its last day it sparkles now and then. You can keep its form instead; it asks again a day later. |
| Evolve with a stone | Pikachu, Clefairy, Vulpix, Eevee and the other species that use a stone show **USE STONE** halfway through their stage (a day and a half, plus their slip-ups) with every bar at 40, if the stone is in the bag. Eevee asks which: water, thunder or fire. Without a stone they still evolve when the stage ends. |
| Win stones | A good round gives a random one: winning the race, 25 in Diglett, 20 fruits, 10 stars in the balloon or a rescue. One per game a day, up to 9 of each. Expeditions bring them too. |
| See everything about it | Swipe up: the **card**, with its profile, battle stats, medals, progress, the bag of stones, the league, the hall of fame and the diary. Swipe or tap the sides to turn the page; the round **✕**, a tap in the middle or a swipe up closes it. |
| Rename it | On the card's profile, tap the name. |
| Pass it on | A pet that **says goodbye** leaves its egg a quarter of its training, its best gene and, half the time, its nature. The profile shows the line (GEN 2, GEN 3...). One that runs away or is released starts a new line. |
| Remember them | Every pet that leaves goes into the **hall of fame** on the card: name, level, days, the date and how it ended. It keeps the last 8. |
| Fill the Pokédex | Swipe sideways. Raised species show in colour, ones met in the wild with a blue dot, the rest as shadows. Swipe or turn the knob for the next page, tap one to see it big, **✕** to close. On a species you raised or met, **RAISE** brings a new one back as an egg. |

### Games and training

| To | Do this |
| --- | --- |
| Race | After a 3-2-1, the knob sets the speed in six gears (the top two tire it out), a tap jumps rocks and puddles. Beat the rival. Trains SPEED. |
| Diglett | 30 s of Diglett popping out: tap them before they hide, a golden one is worth three, leave Voltorb alone. Trains SPEED. |
| Fruit | Move it with the knob or a finger to catch the fruit, not the rocks. Three lives. Trains SPEED and feeds it a little. |
| Balloon | Blow at the board: the balloon lifts it, stop and it sinks. Catch the stars, dodge the birds, 45 s and three lives. Trains DEF. |
| Rescue | A wild Pokémon is caught in a river. Turn the knob clockwise to reel it in, the other way to let rope out. Reeling pulls the rope tight; in a surge the board buzzes, the current pulls harder and **Ease off!** flashes. In the red the rope snaps, and 20 m out it reaches the far bank. Saved, it counts as seen and gives a fruit. Trains ATK. |
| Leave a game | Tap the top of the screen: it ends without a result. |
| Battle a wild one | Now and then a wild Pokémon of the place walks in while it is happy and rested, and stays about 45 s. Tap it: each turn pick **ATTACK**, **GUARD** or **RUN** (or turn the knob and tap). A win trains its stats; the species counts as seen. |
| Spar | Card, battle page, **FIGHT**: a rival of any biome, stronger with every win in a row. Greyed out while it is too tired. |
| Challenge the league | Card, **LEAGUE** page: eight leaders, one per type, in order, each from a level (10, 18, 26 and so on up to 66). **CHALLENGE** starts the match; it is greyed out until the pet reaches the level, and while it is asleep or too tired. A win gives the badge. Badges are yours, not the pet's, and raise your rank from ROOKIE to CHAMPION. |
| Train strength or defence | Card, battle page: **ATK** opens the punching bag (tap fast), **DEF** the shield game (turn the knob or drag a finger to block the rocks). |

### Expeditions

| To | Do this |
| --- | --- |
| Send it away | Game menu, **EXPEDITION**. Pick one of six places with the arrows and the hours with **-** and **+** (3 to begin with, from 1 to 24; the knob turns whichever you touched last), then **OFF WE GO!**. The screen says when it comes back and its chance of a stone. It needs energy and food; the screen says when not. **✕** leaves without sending it. |
| While it is away | A sign says where it went and when it comes back, and the rim fills as the time goes by. Its needs do not drop. It comes back on time even with the board off. |
| Bring it back early | **BRING BACK**, then **YES**. It comes back at once with the share of the trip it was away for: of the stone's chance, the species, the training, and the tiredness and hunger. |
| See what it brought | On its return a card shows the place, the stone, the species seen (now in the Pokédex) and the SPEED trained. Tap to go on. |

### It hears you

| To | Do this |
| --- | --- |
| Call its attention | Clap twice, quickly (clap-clap): it looks up with hearts and a "!". Now and then that gives it joy. One clap, knocks and other bangs do nothing. |
| Make it dance | Play music near the board for about 5 seconds (heavy metal can take up to 10): it dances under coloured lights, with a little joy up to 5 times a day. Talking or a TV show does not make it dance. |
| Celebrate its birthday | Each day of life brings a cake. Blow at the board to put the candles out: joy, bond and a line in the diary. |
| Know when it listens | Only with the screen on, on the main scene, the pet awake and at home, or in the balloon game. Its own sounds and the motor are ignored, and so is the moment after a turn of the knob or a touch. |

### The board

| To | Do this |
| --- | --- |
| Change the time or date | Swipe down for the settings and tap **DATE & TIME**. Tap the hours, minutes, day, month or year and change it with − / + or the knob. **OK** keeps it, **✕** drops it; both go back to the settings. Correcting the date keeps the streak and does not age the pet. |
| Sound, vibration, brightness, language | On the settings page, the four tiles: each tap moves to the next level (three, or off), shown as bars; the language goes through nine. They apply at once. The knob highlights a tile or row, and a tap off them picks it. |
| Back it up | Settings, the **Backup** row: **BACK UP NOW** copies the save to the microSD card, **RESTORE** (tapped twice) brings it back. A copy is also made once a day while the screen is dimmed, and a wiped board offers it on the first screen. |
| Power key | A short press switches the screen on or off. Hold it 4 s to switch the board off; the clock keeps running and the pet ages meanwhile (up to two weeks). Three quick presses lock the screen against pocket touches. |
| Mute it | The BOOT key. |
| Go back to the launcher | Switch the board off and on: the orb launcher asks which app to open. |

### Endings

| To | Do this |
| --- | --- |
| Say goodbye | After 3 days in its final form it shows a golden button: its farewell, which blesses the next egg. You can put it off a day. |
| Avoid a run-away | With all four bars at 0 for an hour it feels abandoned and a dark button appears. Any care at all cancels it; tapping it lets it go and the next egg is common. |
| Let it go | Hold the Pokémon 3 s: it asks before releasing it. Every ending is followed by a new egg. |

## 1. The scene

Name and level at the top with what it wants, the four bars and the four buttons. The sky follows the clock and the weather of its biome.

<table>
<tr>
<td valign="top" width="256"><img src="img/en/main.png" width="240" alt="Main screen"><br><b>Main screen</b><br>Feed, play, bed and bath. The flame is the streak.</td>
<td valign="top" width="256"><img src="img/en/feed.png" width="240" alt="Food"><br><b>Food</b><br>Three fruits and a lollipop. The knob highlights one; a tap off the menu picks it.</td>
<td valign="top" width="256"><img src="img/en/gamemenu.png" width="240" alt="Game menu"><br><b>Game menu</b><br>Five games and the expedition, each game with its record under the cup.</td>
</tr>
<tr>
<td valign="top" width="256"><img src="img/en/asleep.png" width="240" alt="Asleep"><br><b>Asleep</b><br>Only the sun button shows: it wakes it.</td>
</tr>
</table>

## 2. Minigames

A good round can give a stone, once per game a day. Every game keeps its own record.

<table>
<tr>
<td valign="top" width="256"><img src="img/en/race.png" width="240" alt="Race"><br><b>Race</b><br>Gears on the knob (the two red ones overheat), a tap jumps.</td>
<td valign="top" width="256"><img src="img/en/mole.png" width="240" alt="Diglett"><br><b>Diglett</b><br>Tap them as they pop out; leave Voltorb alone.</td>
<td valign="top" width="256"><img src="img/en/fruit.png" width="240" alt="Fruit"><br><b>Fruit</b><br>Catch the fruit with the knob or a finger. The hearts are the lives left.</td>
</tr>
<tr>
<td valign="top" width="256"><img src="img/en/balloon.png" width="240" alt="Balloon"><br><b>Balloon</b><br>Blow to lift it; the bar shows how hard. Stars score, birds cost a life.</td>
<td valign="top" width="256"><img src="img/en/rescue.png" width="240" alt="Rescue"><br><b>Rescue</b><br>Reel it in with the knob; the gauge is the rope's tension, the number how far out it is.</td>
</tr>
</table>

## 3. Expeditions

From 1 to 24 hours in one of six places. The longer, the more it brings back (more from 3 hours and from 8), and the more tired and hungry it comes home.

<table>
<tr>
<td valign="top" width="256"><img src="img/en/trip.png" width="240" alt="Setting off"><br><b>Setting off</b><br>Place, hours with - and +, when it will be back and its chance of a stone. ✕ leaves without sending it.</td>
<td valign="top" width="256"><img src="img/en/away.png" width="240" alt="Away"><br><b>Away</b><br>The sign, the rim filling up, and BRING BACK in place of the buttons.</td>
<td valign="top" width="256"><img src="img/en/recall.png" width="240" alt="Bring it back"><br><b>Bring it back</b><br>It asks first: back now, with less.</td>
</tr>
<tr>
<td valign="top" width="256"><img src="img/en/trip_report.png" width="240" alt="Home again"><br><b>Home again</b><br>What it found, until a tap.</td>
</tr>
</table>

## 4. Stones

Fire, water, thunder, leaf and moon, won in the games or on expeditions.

<table>
<tr>
<td valign="top" width="256"><img src="img/en/card_bag.png" width="240" alt="The bag"><br><b>The bag</b><br>On the card. The stone its species takes shows in green.</td>
<td valign="top" width="256"><img src="img/en/stone_button.png" width="240" alt="Use a stone"><br><b>Use a stone</b><br>Halfway through its stage (plus slip-ups) with every bar at 40.</td>
<td valign="top" width="256"><img src="img/en/stone_pick.png" width="240" alt="Eevee's choice"><br><b>Eevee's choice</b><br>Water, thunder or fire; stones not in the bag are greyed out.</td>
</tr>
</table>

## 5. It hears you

The board's microphones listen while the pet is on screen and awake.

<table>
<tr>
<td valign="top" width="256"><img src="img/en/clap.png" width="240" alt="A double clap"><br><b>A double clap</b><br>Hearts, a "!" bubble and sound waves; it looks up.</td>
<td valign="top" width="256"><img src="img/en/dance.png" width="240" alt="Music"><br><b>Music</b><br>It dances under coloured lights; the counter shows the day's joy.</td>
<td valign="top" width="256"><img src="img/en/birthday.png" width="240" alt="Its birthday"><br><b>Its birthday</b><br>A candle for each day of life, up to five. Blow them out.</td>
</tr>
<tr>
<td valign="top" width="256"><img src="img/en/birthday_done.png" width="240" alt="Candles out"><br><b>Candles out</b><br>Confetti, joy and bond.</td>
</tr>
</table>

## 6. The card

Swipe up. Swipe or tap the sides to turn the page; the dots are the sections. ✕ closes it.

<table>
<tr>
<td valign="top" width="256"><img src="img/en/card_profile.png" width="240" alt="Profile"><br><b>Profile</b><br>Streak, bond, favourite fruit (once found), age and nature. Tap the name to rename it.</td>
<td valign="top" width="256"><img src="img/en/card_battle.png" width="240" alt="Battle"><br><b>Battle</b><br>ATK, DEF, SPEED and weight. TRAIN: ATK opens the bag, DEF the shield. FIGHT starts a sparring match; the wins sit above it.</td>
<td valign="top" width="256"><img src="img/en/card_medals.png" width="240" alt="Medals"><br><b>Medals</b><br>Eight, in green once earned.</td>
</tr>
<tr>
<td valign="top" width="256"><img src="img/en/card_progress.png" width="240" alt="Progress"><br><b>Progress</b><br>Minutes to the next level, the time left to evolve and the slip-ups.</td>
<td valign="top" width="256"><img src="img/en/card_league.png" width="240" alt="League"><br><b>League</b><br>Your rank, the badges by type (filled once won, a ring for the next one) and the next leader, with CHALLENGE.</td>
<td valign="top" width="256"><img src="img/en/card_fame.png" width="240" alt="Hall of fame"><br><b>Hall of fame</b><br>The pets that left, newest first, with how they ended and their line.</td>
</tr>
<tr>
<td valign="top" width="256"><img src="img/en/card_diary.png" width="240" alt="Diary"><br><b>Diary</b><br>The last moments with their dates, newest first.</td>
</tr>
</table>

## 7. Pokédex

Swipe sideways from the scene. 151 species and their shinies.

<table>
<tr>
<td valign="top" width="256"><img src="img/en/dex.png" width="240" alt="The grid"><br><b>The grid</b><br>Raised in colour, met in the wild with a blue dot (SEEN counts both), the rest as shadows. Ten pages.</td>
<td valign="top" width="256"><img src="img/en/dex_detail.png" width="240" alt="A species"><br><b>A species</b><br>Animated if raised or met, with its biome, what it evolves into and its base stats. ✕ goes back to the grid.</td>
</tr>
</table>

## 8. Settings

Swipe down from the scene.

<table>
<tr>
<td valign="top" width="256"><img src="img/en/settings.png" width="240" alt="The settings page"><br><b>The settings page</b><br>Sound, vibration, brightness and language apply at once; the rows open the date and time and the backup. ✕ leaves.</td>
<td valign="top" width="256"><img src="img/en/clock.png" width="240" alt="Date and time"><br><b>Date and time</b><br>Tap a field, − / + or the knob; OK keeps it, ✕ drops it.</td>
<td valign="top" width="256"><img src="img/en/backup.png" width="240" alt="Backup"><br><b>Backup</b><br>Whose the copy on the card is and when it was made. Restore asks twice.</td>
</tr>
</table>
