# TamaPoke on the P4 Knob: how to play

**English** · [Español](GUIDE.es.md)

TamaPoke is a virtual pet: you raise a Pokémon from an egg, look after it every day, play with it, train it and battle, and at the end of its life it says goodbye and leaves a new egg. This guide covers playing it on the Waveshare ESP32-P4-Knob-Touch-AMOLED-1.75, the round board with a knob.

Every picture is a capture of the real 466x466 screen running the current firmware, with the board set to English. Scenes that can't be brought about without changing the game (an expedition, an evolution, the endings, the egg, the bath, training, a battle, a birthday, a clap, the hall of fame and the badges) were set up in memory only so they could be captured. The exact numbers behind each rule are in the [README's game manual](../README.md#game-manual-the-actual-numbers), and how each part is built is in [PORTING.md](../PORTING.md).

## Contents

1. [First steps](#1-first-steps)
2. [Controls](#2-controls)
3. [Daily care](#3-daily-care)
4. [Minigames](#4-minigames)
5. [Training and battles](#5-training-and-battles)
6. [The league](#6-the-league)
7. [Expeditions](#7-expeditions)
8. [Growing up and evolving](#8-growing-up-and-evolving)
9. [Evolution stones](#9-evolution-stones)
10. [It hears you](#10-it-hears-you)
11. [The card](#11-the-card)
12. [Pokédex](#12-pokédex)
13. [Settings and the board](#13-settings-and-the-board)
14. [Endings and heirs](#14-endings-and-heirs)
15. [Common questions](#15-common-questions)
16. [Glossary](#16-glossary)

## 1. First steps

The first time, you pick your starter: Bulbasaur, Charmander or Squirtle. It comes as an egg; tap it three times to hatch it, or wait and it hatches by itself. From then on the game follows the real clock: a minute on the board is a real minute, and the pet gains a level every hour.

For the first day this is enough:

- Look at the four bars under the scene and top up the lowest one: food, a game, bed or a bath.
- Pet it by tapping it. That raises its joy and its bond with you.
- Care for it at least once every real day to start a streak, the flame next to the battery.
- Don't let any bar reach 10. Each time one does, it counts as a slip-up and delays its evolution.
- Put it to bed at night. It gets up by itself in the morning.

Everything else (games, battles, expeditions, the league) opens up as it grows, and the sections below explain it.

<table>
<tr>
<td valign="top" width="256"><img src="img/en/starter.png" width="240" alt="Pick a starter"><br><b>Pick a starter</b><br>Only the first time. If the microSD card holds a backup, a button below offers to bring it back.</td>
<td valign="top" width="256"><img src="img/en/egg.png" width="240" alt="The egg"><br><b>The egg</b><br>Tap it three times to hatch it. Each tap cracks it a little more.</td>
</tr>
</table>

## 2. Controls

The board has a round touch screen, a knob that turns in clicks around it, and two keys: power and BOOT.

From the main scene, each gesture opens something:

| Gesture on the scene | What it opens |
| --- | --- |
| Swipe up | The pet's card: profile, battle, medals, progress, bag, league, hall of fame and diary. |
| Swipe down | The settings: sound, vibration, brightness, language, date and time, backup. |
| Swipe sideways | The Pokédex. |
| Tap the Pokémon | A pat: a heart, a little joy and bond. |
| Hold the Pokémon for 3 s | It asks whether to let it go (see [Endings](#14-endings-and-heirs)). |
| Tap a wild Pokémon walking by | A battle (see [Training and battles](#5-training-and-battles)). |

On menus and screens with several options, the knob highlights one in orange and a tap anywhere off the buttons picks it. You can also tap the option you want directly. Screens that open over the scene (the card, the Pokédex, the settings, the expedition) close with the round ✕ at the bottom.

| Key | What it does |
| --- | --- |
| Power, short press | Turns the screen on or off. |
| Power, hold 4 s | Switches the board off. The clock keeps running and the pet ages meanwhile, up to two weeks. |
| Power, three quick presses | Locks the screen against touches in a pocket. Three more unlock it. |
| BOOT | Mutes the sound. |

Untouched for 90 seconds, the scene turns into the desk clock: the time large on black, with the pet small. On battery the screen goes off after 5 minutes and the board sleeps until you touch it, turn the knob or press a key.

<table>
<tr>
<td valign="top" width="256"><img src="img/en/desk_clock.png" width="240" alt="Desk clock"><br><b>Desk clock</b><br>The time, the date and the pet. On the AMOLED black is light off, so it can stay on a desk.</td>
</tr>
</table>

## 3. Daily care

At the top of the scene are its name, its level and a line saying what it wants or how it feels. Below are the four bars, from 0 to 100, and the four care buttons. The sky follows the real time and the weather of its biome, and each pet has a weather it likes and one it doesn't.

| Bar | What lowers it | How to fill it |
| --- | --- | --- |
| FOOD | Time; games and battles too. | The cherries button: any fruit, more if it is its favourite. |
| JOY | Time, faster when it is hungry or dirty. | Games, pats, its favourite fruit, the lollipop, music. |
| ENE (energy) | Time, games and training; extra weight burns it faster. | Sleep. |
| HYG (hygiene) | Time, much faster with poops on screen. | The tub button. |

While it sleeps the bars drop about four times slower and stop at a floor, so it can sleep through the night without trouble.

The four buttons, left to right:

- Cherries: opens the food. There are cherries, banana and watermelon; one of the three is its secret favourite, which fills more, cheers it up and goes on its profile once you find it. The lollipop gives joy but makes it gain weight, and a heavy pet tires sooner.
- Gamepad: opens the game menu, with the five minigames and the expedition. Each game shows its record under the cup. The menu closes by itself after 6 seconds.
- Bed: puts it to bed. The screen dims, it gets its energy back and the button turns into a sun, which wakes it. Put to bed at night, it gets up by itself between 7:00 and 11:00 once rested.
- Tub: gives it a foamy bath, clears the poops and fills HYG.

A bar at 10 or less counts as a slip-up (at most one every half hour). Each slip-up in the current stage delays its evolution by half a day and cools the bond. If all four bars sit at 0 for an hour, it may run away (see [Endings](#14-endings-and-heirs)).

The streak counts the real days in a row you cared for it at least once; skipping a day breaks it. It is yours, not the pet's, so it carries over from one pet to the next. The streak and the bond improve the odds of the next egg.

<table>
<tr>
<td valign="top" width="256"><img src="img/en/main.png" width="240" alt="The scene"><br><b>The scene</b><br>Name, level and what it wants at the top; the four bars and the feed, play, bed and bath buttons below. The flame next to the battery is the streak.</td>
<td valign="top" width="256"><img src="img/en/feed.png" width="240" alt="Food"><br><b>Food</b><br>Three fruits and a lollipop. Tap one, or highlight it with the knob and tap off the menu.</td>
<td valign="top" width="256"><img src="img/en/gamemenu.png" width="240" alt="Game menu"><br><b>Game menu</b><br>The five games with their records, and the expedition below.</td>
</tr>
<tr>
<td valign="top" width="256"><img src="img/en/asleep.png" width="240" alt="Asleep"><br><b>Asleep</b><br>The scene dims and only the sun is left, which wakes it.</td>
<td valign="top" width="256"><img src="img/en/bath.png" width="240" alt="The bath"><br><b>The bath</b><br>A tub rises from the ground and a sponge scrubs it for a few seconds. Then the poops are gone and HYG is full.</td>
</tr>
</table>

## 4. Minigames

The five games open from the gamepad button, with the pet awake. They need no minimum energy, but every round tires it and makes it a little hungry. In return it gets joy (more the better it plays), training in one stat, a little weight burned, bond, and a day's care for the streak.

A good round also gives a random evolution stone, one you have fewer than nine of, once per game a day. Each game keeps its record, shown on the menu. When a round ends the screen shows the result for a few seconds. To quit a round, tap the top of the screen: it ends with no result and no reward.

| Game | How to play | Controls | Stone and record | Trains |
| --- | --- | --- | --- | --- |
| <img src="img/en/race.png" width="160" alt="Race"><br>Race | A straight race against a rival of any biome, running on the lane behind. After the 3-2-1 countdown you pick the gear with the knob: there are six, shown as bars in the sky, and the speed holds without more turning. Gear 4 beats an even rival. Gears 5 and 6 are the red zone: faster, but they heat it up, and when the heat bar fills it runs out of breath and is held in gear 2 until it cools. Rocks and puddles lie on its lane. It jumps as far as its speed carries it, so puddles need gear 4 or more; an obstacle it doesn't clear trips it back to gear 1. | Knob: change gear.<br>Tap: jump. | Stone: win the race.<br>Record: the quickest win. | SPEED |
| <img src="img/en/mole.png" width="160" alt="Diglett"><br>Diglett | For 30 seconds Diglett pop out of eight holes, quicker as it goes and up to three at once. Each one you tap is a point, and two from five in a row. One that hides untouched resets the run. The golden Diglett is worth three. Voltorb takes three away: leave it alone. | Tap. | Stone: 25 points.<br>Record: the best score. | SPEED |
| <img src="img/en/fruit.png" width="160" alt="Fruit"><br>Fruit | Cherries, bananas, watermelons and the odd lollipop fall within the pet's reach. Each fruit caught is a point and a lollipop three. There are three lives (the hearts): you lose one when a fruit hits the ground or the pet catches a rock. Over time they fall faster and with more rocks. Every four fruits give it a point of food, up to 15. | Knob, or drag a finger, to move it. | Stone: 20 points.<br>Record: the best score. | SPEED and a little FOOD |
| <img src="img/en/balloon.png" width="160" alt="Balloon"><br>Balloon | The pet hangs from a balloon. Blowing at the board lifts it, higher the harder you blow, and it sinks when you stop. The bar shows how hard you are blowing. Stars and birds fly in from the right for 45 seconds, quicker and with more birds as it goes. Each star is a point and each bird costs one of three lives. The game makes no sound, which the microphones would take for blowing; the motor buzzes on each hit instead. | Blow at the board. | Stone: 10 stars.<br>Record: the best score. | DEF |
| <img src="img/en/rescue.png" width="160" alt="Rescue"><br>Rescue | A wild Pokémon of the biome is caught in a river's current, 10 metres out, and your pet pulls it in from the bank on a rope. Each click of the knob clockwise reels in and tightens the rope; anticlockwise lets rope out. If you wait, the rope slackens by itself. The current drifts it away slowly and every few seconds surges: the board buzzes, "Ease off!" flashes and reeling tightens the rope three times as much. With the tension gauge in the red, stop reeling; if it reaches the end, the rope snaps. If the Pokémon drifts to 20 metres, it climbs out on the far bank and is gone. The number on screen is the distance. | Knob: clockwise reels in, anticlockwise lets out. | Stone: save it.<br>Record: the quickest rescue. It also counts as seen in the Pokédex and leaves 10 food. | ATK |

## 5. Training and battles

Every pet has three battle stats: ATK (attack), DEF (defence) and SPEED, which decides who strikes first. They come from its species, its genes, its level and its training, which goes up to 100 in each. They are on the card's Battle page.

| How to train | What to do | Trains |
| --- | --- | --- |
| Punching bag | Card, Battle page, ATK button. You have 10 seconds to hit the bag by tapping the screen as fast as you can. Every four hits add a point (three for a glutton), up to 18 a session. Holding the "Hold to exit" button ends it early. It tires the pet. | ATK |
| Shield | Card, Battle page, DEF button. A mark on the rim shows where the next rock will come from; turn the shield there with the knob or a finger. Rocks get quicker and the shield narrows a little. Three through and it ends. Every four blocks add a point, up to 18. A tap at the top quits without training. | DEF |
| Good care | Every 12 hours in a row with every bar at 40 or more adds a point (9 hours for a calm one). | DEF |
| Minigames | Race, Diglett and fruit train SPEED; the balloon, DEF; the rescue, ATK. | By game |
| Battles | Each win adds one to every stat and two more to the one it used best. | All three |

### Battles

There are three kinds of battle and they all play the same way: each turn you pick ATTACK, GUARD or RUN, by tapping the button or with the knob and a tap.

- A guard always goes first, cuts the blow you take to a quarter and makes your next attack half as strong again.
- Damage depends on one side's ATK against the other's DEF. Each level of difference changes it a little (a thirtieth per level, between half and double).
- Types count too: a strong attack does half as much again and a weak one three quarters.
- One blow in sixteen is critical.
- Each battle tires the pet (8 energy and 4 food). A win trains it and gives joy and a little bond. Win, lose or run, the rival species counts as seen in the Pokédex.

The three kinds:

- Wild ones. While you look at the scene, if the pet is happy and has energy to spare, now and then a wild Pokémon of its biome walks in and stays about 45 seconds. Tap it to battle. Its level is close to yours (85 % to 115 %). After it leaves, no other comes for 8 minutes.
- Sparring. On the card's Battle page, FIGHT starts a battle at once against a rival of any biome. Each win in a row raises the next rival's level; losing or running ends the streak.
- The league, in the next section.

FIGHT and CHALLENGE are greyed out when the pet can't battle: asleep or with less than 20 energy.

<table>
<tr>
<td valign="top" width="256"><img src="img/en/card_battle.png" width="240" alt="Battle page"><br><b>Battle page</b><br>ATK, DEF, SPEED and weight. Below, the buttons to train ATK (the bag) and DEF (the shield), and FIGHT for a sparring match, with the wins in a row above it.</td>
<td valign="top" width="256"><img src="img/en/sack.png" width="240" alt="The punching bag"><br><b>The punching bag</b><br>The session's hits and the time bar. Hold the button at the bottom to leave early.</td>
<td valign="top" width="256"><img src="img/en/shield.png" width="240" alt="The shield"><br><b>The shield</b><br>The blue arc is the shield and the rock is flying at the pet. The blocks at the top, the lives at the bottom.</td>
</tr>
<tr>
<td valign="top" width="256"><img src="img/en/wild.png" width="240" alt="A wild visitor"><br><b>A wild visitor</b><br>It turns up next to your pet with its name at the top. Tap it to battle.</td>
<td valign="top" width="256"><img src="img/en/battle.png" width="240" alt="A battle"><br><b>A battle</b><br>Each side's level and HP, and the three buttons for the turn.</td>
</tr>
</table>

## 6. The league

The card's League page has eight leaders, one per type, beaten in order. Each takes a challenge from a level and fields a Pokémon of that same level, so a pet that has just reached it gets an even match, and every level on top helps even against the types.

| # | Type | From level | Pokémon |
| --- | --- | --- | --- |
| 1 | Rock | 10 | Omastar |
| 2 | Water | 18 | Gyarados |
| 3 | Electric | 26 | Jolteon |
| 4 | Grass | 34 | Exeggutor |
| 5 | Poison | 42 | Muk |
| 6 | Psychic | 50 | Hypno |
| 7 | Fire | 58 | Ninetales |
| 8 | Ground | 66 | Marowak |

CHALLENGE starts the match if the pet has the level, at least 20 energy, and is awake and at home. A win gives that type's badge, 20 joy, 5 bond and a line in the diary. A loss costs nothing beyond the battle's tiredness, and you can try again.

Badges are yours, not the pet's, so they carry over from one pet to the next. Your rank goes up every two badges, from ROOKIE, and reaches CHAMPION with all eight.

<table>
<tr>
<td valign="top" width="256"><img src="img/en/card_league.png" width="240" alt="League page"><br><b>League page</b><br>Your rank, the eight badges (filled once won, a ring around the next) and the next leader with its level and the CHALLENGE button.</td>
</tr>
</table>

## 7. Expeditions

An expedition sends the pet to one of the six biomes for a few hours. It comes back with stones, species seen for the Pokédex and some SPEED training, but tired and hungry.

To send it:

1. Open the game menu and tap EXPEDITION.
2. Pick the place with the arrows.
3. Pick the hours with − and +, from 1 to 24. It starts at 3. The knob changes whatever you touched last: the hours at first, or the place if you tap its window.
4. The line at the bottom says when it will be back and its chance of a stone. Tap OFF WE GO! to send it, or ✕ to leave without sending it.

It needs at least 50 energy and 40 food; the screen says so if not. What it brings grows in steps:

| Hours | Stone | Species seen | SPEED | Energy | Food |
| --- | --- | --- | --- | --- | --- |
| 1-2 | 30 % | 1 | +1 | −20 | −15 |
| 3-7 | 70 % | 2 | +3 | −30 | −25 |
| 8-24 | sure | 3 | +6 | −40 | −35 |

While it is away the scene shows a sign with where it went and when it comes back, and the rim fills as time goes by. Its bars don't drop, nothing can be done with it and no wild ones come. It comes back on time even with the board off.

If you miss it, BRING BACK (then YES) calls it home at once with its share of the trip: of the stone's chance, the species, the training, the tiredness and the hunger. Called back right after leaving, it brings nothing and costs nothing. On its return a card shows what it found until you tap it.

<table>
<tr>
<td valign="top" width="256"><img src="img/en/trip.png" width="240" alt="Setting off"><br><b>Setting off</b><br>The place with its arrows, the hours with − and +, the time it will be back and the chance of a stone.</td>
<td valign="top" width="256"><img src="img/en/away.png" width="240" alt="Away"><br><b>Away</b><br>The sign, the rim filling up, and BRING BACK in place of the buttons.</td>
<td valign="top" width="256"><img src="img/en/recall.png" width="240" alt="Bring it back"><br><b>Bring it back</b><br>It asks first: back now means it brings less.</td>
</tr>
<tr>
<td valign="top" width="256"><img src="img/en/trip_report.png" width="240" alt="Home again"><br><b>Home again</b><br>The place, the stone, the species seen and the SPEED trained.</td>
</tr>
</table>

## 8. Growing up and evolving

The level goes up by itself, one an hour, and matters for the league and battles. Evolution depends on how long it has been in its current form:

1. Each form lasts at least 3 days of play.
2. Each slip-up in that stage adds half a day, up to 3 more days.
3. Once the time is up, it needs every bar at 40 or more.

Then a red EVOLVE! button appears; tap it to watch the evolution. It never evolves without you watching. If you'd rather keep it small, you can keep its form and it asks again a day later. On its last day before it can evolve it sparkles now and then, and the Progress page shows the time left in orange.

A line of three forms lasts about 9 days: 3 small, 3 middle and 3 in its final form before the farewell. Eevee evolves into whichever form you haven't raised yet, and species that take a stone can evolve sooner with one (see the next section).

<table>
<tr>
<td valign="top" width="256"><img src="img/en/evolve.png" width="240" alt="Ready to evolve"><br><b>Ready to evolve</b><br>The red button shows on the scene. Tap it to watch the evolution or to keep its form.</td>
</tr>
</table>

At some milestones it earns medals, shown on the card: level 10, 25 and 50, finding its favourite fruit, a 7-day streak, the top bond, reaching its final form, and being fit (weight 0 and no slip-ups).

<table>
<tr>
<td valign="top" width="256"><img src="img/en/card_progress.png" width="240" alt="Progress page"><br><b>Progress page</b><br>Minutes to the next level, the time until it can evolve, and this stage's slip-ups.</td>
<td valign="top" width="256"><img src="img/en/card_medals.png" width="240" alt="Medals page"><br><b>Medals page</b><br>The eight medals; the ones it has are green.</td>
</tr>
</table>

## 9. Evolution stones

There are five stones: fire, water, thunder, leaf and moon. You win them with a good minigame round (one per game a day) and on expeditions, and they go in the bag, up to nine of each. Stones are yours and carry over to the next pet.

Only the species that evolve by stone in the Pokémon games use them:

| Stone | Species |
| --- | --- |
| Thunder | Pikachu, Eevee (to Jolteon) |
| Fire | Vulpix, Growlithe, Eevee (to Flareon) |
| Water | Poliwhirl, Shellder, Staryu, Eevee (to Vaporeon) |
| Leaf | Gloom, Weepinbell, Exeggcute |
| Moon | Nidorina, Nidorino, Clefairy, Jigglypuff |

With a stone it can use, the USE STONE button appears where the evolve one goes, halfway through its stage (a day and a half, plus half a day per slip-up), from level 16 and with every bar at 40 or more. Eevee asks which one. The stone is spent on evolving. Without a stone, these species still evolve when the stage ends, like the rest.

The bag always says what your pet needs: when it can use its stone or, if its species takes none, that it doesn't need one.

<table>
<tr>
<td valign="top" width="256"><img src="img/en/card_bag.png" width="240" alt="The bag"><br><b>The bag</b><br>How many of each stone you have. The one its species takes is green.</td>
<td valign="top" width="256"><img src="img/en/stone_button.png" width="240" alt="Use a stone"><br><b>Use a stone</b><br>The button shows on the scene once the conditions are met.</td>
<td valign="top" width="256"><img src="img/en/stone_pick.png" width="240" alt="Eevee's choice"><br><b>Eevee's choice</b><br>Water, thunder or fire. The ones you don't have are grey.</td>
</tr>
</table>

## 10. It hears you

The board has microphones and the pet reacts to some sounds. It only listens with the screen on, on the main scene, awake and at home (and in the balloon game). It ignores its own sounds, the motor, and noise right after a turn of the knob or a touch.

| Sound | What it does |
| --- | --- |
| Two quick claps | It looks up with hearts and a "!". Sometimes that gives it joy. One clap, a knock on the table and other bangs don't set it off. |
| Music nearby for about 5 seconds | It dances under coloured lights, with joy up to 5 times a day. Some music, like heavy metal, can take up to 10 seconds. Talking or a TV show doesn't make it dance. |
| Blowing on its birthday | Each day of life brings a cake with a candle per day, up to five. Blow at the board to put them out: joy, bond and a line in the diary. |

<table>
<tr>
<td valign="top" width="256"><img src="img/en/clap.png" width="240" alt="A double clap"><br><b>A double clap</b><br>Hearts, a "!" bubble and sound waves.</td>
<td valign="top" width="256"><img src="img/en/dance.png" width="240" alt="Music"><br><b>Music</b><br>It dances; the counter shows how many times it got joy from it today.</td>
<td valign="top" width="256"><img src="img/en/birthday.png" width="240" alt="Its birthday"><br><b>Its birthday</b><br>The cake, with a candle for each day of life.</td>
</tr>
<tr>
<td valign="top" width="256"><img src="img/en/birthday_done.png" width="240" alt="Candles out"><br><b>Candles out</b><br>Confetti, joy and bond.</td>
</tr>
</table>

## 11. The card

Swipe up from the scene to open the card. To turn the page, swipe or tap the sides; the dots at the bottom show which page you are on. It closes with ✕, a tap in the middle or a swipe up.

| Page | What it shows | Explained in |
| --- | --- | --- |
| Profile | Streak, bond, favourite fruit (once found), age, nature and generation. Tap the name to rename it. | Here |
| Battle | ATK, DEF, SPEED, weight and the train and FIGHT buttons. | [Training and battles](#5-training-and-battles) |
| Medals | The eight medals. | [Growing up and evolving](#8-growing-up-and-evolving) |
| Progress | Next level, time to evolve and slip-ups. | [Growing up and evolving](#8-growing-up-and-evolving) |
| Bag | Your stones and what your pet needs. | [Evolution stones](#9-evolution-stones) |
| League | Rank, badges and the next leader. | [The league](#6-the-league) |
| Hall of fame | The last 8 pets that left. | [Endings and heirs](#14-endings-and-heirs) |
| Diary | The latest moments with their dates. | Here |

<table>
<tr>
<td valign="top" width="256"><img src="img/en/card_profile.png" width="240" alt="Profile"><br><b>Profile</b><br>Streak, bond, favourite fruit, age and nature. Tap the name to rename it.</td>
<td valign="top" width="256"><img src="img/en/card_fame.png" width="240" alt="Hall of fame"><br><b>Hall of fame</b><br>The pets that left, newest first, with their level, days, how they ended and their generation.</td>
<td valign="top" width="256"><img src="img/en/card_diary.png" width="240" alt="Diary"><br><b>Diary</b><br>Hatchings, evolutions, medals, records and wins with their dates, newest first.</td>
</tr>
</table>

## 12. Pokédex

Swipe sideways from the scene. It holds the 151 first-generation Pokémon and their shiny versions, on ten pages you turn by swiping or with the knob.

Species you have raised show in colour; ones you have met in the wild (in battles, on expeditions or in rescues) have a blue dot, and the rest are shadows. The SEEN counter adds both. Tap one to see it big: animated if you know it, with its biome, what it evolves into and its base stats. On a species you raised or met, RAISE brings one back: after you confirm, the current pet leaves as if released and an egg of that species comes next.

<table>
<tr>
<td valign="top" width="256"><img src="img/en/dex.png" width="240" alt="The grid"><br><b>The grid</b><br>Raised in colour, met with a blue dot, the rest as shadows.</td>
<td valign="top" width="256"><img src="img/en/dex_detail.png" width="240" alt="A species"><br><b>A species</b><br>Its biome, its evolution and its base stats. ✕ goes back to the grid.</td>
</tr>
</table>

## 13. Settings and the board

Swipe down from the scene to open the settings.

- The four tiles at the top are sound, vibration, brightness and language. Each tap moves to the next level (three levels or off, shown as bars), and the language goes through the nine available. They apply at once.
- DATE & TIME opens its own screen. Tap the hours, minutes, day, month or year and change it with − and + or the knob. OK keeps it and ✕ drops it. Correcting the date doesn't break the streak or age the pet.
- Backup copies the save to the microSD card with BACK UP NOW and brings it back with RESTORE, which asks for a second tap to confirm. The board also makes a copy once a day while the screen is dimmed, and if it is ever wiped it offers the copy on the first screen.

The knob works here too: it highlights a tile or row and a tap off them picks it.

To go back to the launcher and open another app, switch the board off and on: the launcher asks which app to open.

<table>
<tr>
<td valign="top" width="256"><img src="img/en/settings.png" width="240" alt="Settings"><br><b>Settings</b><br>The four tiles and the date and time and backup rows.</td>
<td valign="top" width="256"><img src="img/en/clock.png" width="240" alt="Date and time"><br><b>Date and time</b><br>The chosen field in orange; − and + or the knob change it.</td>
<td valign="top" width="256"><img src="img/en/backup.png" width="240" alt="Backup"><br><b>Backup</b><br>Which pet the copy on the card belongs to and when it was made.</td>
</tr>
</table>

## 14. Endings and heirs

A pet can leave in three ways, and none happens without you watching:

| Ending | When | What comes next |
| --- | --- | --- |
| Farewell | After 3 days in its final form a golden button appears. You can put it off a day. | The good ending: the next egg has better odds of being rare or shiny, and inherits part of it. |
| Running away | With all four bars at 0 for an hour it feels abandoned and a dark button appears. Any care at all cancels it. | If you tap the button it leaves, and the next egg is common. |
| Letting it go | Hold the Pokémon for 3 seconds; it asks before releasing it. | A neutral ending. |

<table>
<tr>
<td valign="top" width="256"><img src="img/en/farewell.png" width="240" alt="The farewell"><br><b>The farewell</b><br>The golden button of a pet that has spent 3 days in its final form. Tapping it opens the farewell, which can also be put off.</td>
<td valign="top" width="256"><img src="img/en/runaway.png" width="240" alt="About to run away"><br><b>About to run away</b><br>The dark button, with all four bars empty. Any care removes it.</td>
</tr>
</table>

After any ending a new egg arrives. Its species is rolled by rarity (common, rare or legendary) and favours evolution lines you haven't finished, so the whole Pokédex can be filled. Legendaries only start to appear once you have registered 25 species.

A pet that says farewell leaves its egg an inheritance: a quarter of its training, its best gene and, half the time, its nature. The profile shows the generation (GEN 2, GEN 3...). One that runs away or is let go starts the line again from generation 1.

Every pet that leaves, in any way, goes into the card's hall of fame with its name, level, days, the date and how it ended. It keeps the last 8.

## 15. Common questions

**Why is a button grey?**
Because it can't be used right now. FIGHT and CHALLENGE need the pet awake with at least 20 energy, and CHALLENGE also needs the leader's level. OFF WE GO! needs 50 energy and 40 food. Let it sleep or feed it and look again.

**Why doesn't it evolve?**
Check the card's Progress page: it says how long is left. If no time is left and the button doesn't show, some bar is under 40. Each slip-up in the stage adds half a day.

**I have stones but it won't let me use them.**
Its species may not take stones (the bag says so), or it may not be halfway through its stage yet. It also needs every bar at 40 or more.

**What happens if I switch the board off?**
The clock keeps going and the pet ages meanwhile, up to two weeks. When you switch it on, the game carries on where it was. If it was on an expedition, it comes back on time.

**It doesn't react to my claps.**
It has to be two, close together, with the screen on the scene and the pet awake and at home. If you have just turned the knob or touched the screen, wait a moment.

**Can I have a species I raised before again?**
Yes. In the Pokédex, open the species and tap RAISE.

**How do I keep my save safe?**
With a microSD card in, the board makes a copy every day. You can make one any time from Settings, Backup.

## 16. Glossary

| Term | Meaning |
| --- | --- |
| Slip-up | A bar that reaches 10 or less. It delays evolution by half a day and cools the bond. |
| Bond | How close the pet is to you. It grows with pats and care (up to a daily cap) and drops with slip-ups. It starts from zero with each pet. |
| Streak | Real days in a row you cared for it. It is yours and carries over to the next pet. There are milestones at 3, 7, 30 and 100 days. |
| Stage | The time it spends in one form, at least 3 days. |
| Nature | Each pet is born with one. Calm: earns DEF from good care in 9 hours instead of 12. Sleepyhead: tires sooner but sleeps better. Glutton: gets hungry sooner, enjoys food more and trains more on the bag. Playful: gets bored sooner, but games cheer it up and train it more. Tidy: sulks when dirty, and a bath cheers it up a lot. |
| Genes | Every pet is born with its own genes, 90 % to 110 % in each stat. |
| Generation | How many pets in a row share the same line of inheritance. |
| Biome | Where its species lives. It sets the landscape, the weather and the wild ones that come by. |
| Shiny | A rarer version in other colours. The Pokédex tracks it separately. |
| Seen | A species you met without raising it: in a battle, on an expedition or in a rescue. |
