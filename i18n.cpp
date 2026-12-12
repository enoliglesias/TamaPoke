#include "i18n.h"
#include "pet.h"        // MED_COUNT
#include <Preferences.h>

Lang gLang = LANG_DEFAULT;

// Tabla de cadenas [idioma][id]. Sin acentos ni enes: la fuente bitmap del
// firmware no los tiene (por eso el espanol ya iba "Esta", "bano", etc.).
static const char *const STRINGS[LANG_COUNT][STR_COUNT] = {
  // ---------------- ES ----------------
  {
    "Est\240 evolucionando!", "Nam nam!", "Le gusta!", "Tiene hambre!", "Necesita un ba\244o!",
    "Est\240 agotado...", "Est\240 triste...", "Est\240 rellenito...", "Es SHINY!!", "Est\240 feliz",
    "GRACIAS! Hasta siempre", "Se ha escapado...", "Adi\242s! Se despide...",
    "HUEVO", "Huevo legendario!?", "Huevo raro!", "Toca el huevo...", "Se mueve!", "Est\240 a punto!",
    "POKEDEX %u/151",
    "%s%s Nv.%u",
    "Soltar a %s?", "SI", "NO",
    "%u GOLPES", "FUERZA +%u", "NUEVO RECORD!", "RECORD: %u", "APORREA RAPIDO!",
    "PUNTOS: %u", "Qu\202 felicidad!", "+felicidad",
    "FECHA Y HORA", "HORA", "MIN", "DIA", "MES", "A\245O", "desliza arriba: cancelar", "Idioma",
    "MEDALLA!", "GENIAL!", "RACHA %u DIAS!",
    "RACHA %u  rec %u", "VIN", "FRUTA ???", "CEREZAS", "PLATANO", "SANDIA",
    "%s   EDAD %lud", "toca el nombre: renombrar",
    "COMBATE", "FUE", "DEF", "VEL", "PES", "ENTRENAR FUERZA",
    "MEDALLAS %d/%d",
    "NOMBRE:",
    "COM", "FEL", "ENE", "LIM",
    "REC %u",
    "PROGRESO", "Nv.%u", "%u min para Nv.%u", "EVOLUCION", "Forma final",
    "Listo para evolucionar!", "Sube todo a 40 para evolucionar",
    "Evoluciona en %s", "Descuidos: %u",
    "SON ON", "SON OFF",
    "EVOLUCIONAR", "%s quiere decirte algo...", "%s se siente abandonado...",
    "Evolucionar?", "Mantener forma", "Despedirse?", "Despedirse", "Quedaros juntos",
    "Elige tu inicial",
    "Sin sprites", "C\240rgalos en la SD",
    "Mant\202n: salir",
    "Tiene sue\244o...",
    "Buenos d\241as!",
    "DOM LUN MAR MIE JUE VIE SAB",
    "ENE FEB MAR ABR MAY JUN JUL AGO SEP OCT NOV DIC",
    "w d m",
    "COPIA DE SEGURIDAD", "Copia de seguridad >", "COPIAR AHORA", "RESTAURAR", "SEGURO?",
    "No hay copia en la SD", "Copia guardada!", "No se pudo (SD?)", "Restaurar %s Nv.%u",
    "TRANQUILO", "DORMILON", "GLOTON", "JUGUETON", "PRESUMIDO", "Nada le altera",
    "Duerme mucho y bien", "Siempre tiene hambre", "Quiere jugar siempre",
    "Le encanta estar limpio", "Hay algo de comer?", "Juguemos!", "Quiere un ba\244o!",
    "Le encanta la lluvia!", "No le gusta la lluvia", "Qu\202 fr\241o!", "Nieve! Qu\202 bien!",
    "Truenos! Qu\202 miedo...", "Le encantan los rayos!", "Qu\202 buen sol!",
    "DIARIO", "Naci\242: %s", "Evolucion\242: %s", "Medalla: %s", "R\202cord de toques: %u",
    "R\202cord de golpes: %u", "R\202cord de escudo: %u", "Racha de %u d\241as",
    "Le encanta: %s", "Gan\242 a %s", "Su primera lluvia", "Su primera nevada",
    "Su primera tormenta",
    "Un %s salvaje!", "ATACAR", "PROTEGER", "HUIR", "Es muy eficaz!", "No es muy eficaz...",
    "%s se protege", "Has ganado!", "Est\240 agotado...", "Hab\241is huido", "Est\240 muy cansado",
    "VICTORIAS %u", "VISTOS %u",
    "%u BLOQUEOS", "DEFENSA +%u", "Gira el escudo!", "ENTRENAR",
    "LUCHAR", "Golpe cr\241tico!", "Racha: %u", "%s quiere luchar!",
    "CARRERA", "FRUTAS", "Gira la rueda!", "Toca: saltar", "YA!", "Sin aliento!",
    "Gana %s...", "%u.%u s", "MEJOR %u.%u s", "No toques a %s!", "Coge la fruta!", "VELOCIDAD +%u", "%s ataca",
    "CUIDAR", "Criar a %s?", "%s se despedir\240",
    // stones, the expedition, the balloon, the microphone's reactions, birthdays
    "GLOBO", "EXPEDICION", "FUEGO", "AGUA", "TRUENO", "HOJA", "LUNAR", "MOCHILA", "%s la puede usar",
    "Con piedra: desde Nv.%u", "%s no usa piedras", "Con piedra: en %s", "USAR PIEDRA", "Usar piedra %s?", "Qu\202 piedra le das?", "PIEDRA %s!",
    "PRADERA", "PLAYA", "BOSQUE", "VOLCAN", "MONTA\245A", "NIEVE", "Vuelve a las %02u:%02u", "EN MARCHA!",
    "Necesita comer y descansar", "De expedici\242n", "Ha vuelto: %s!", "Esta vez sin piedra", "piedra %u%%", "piedra segura", "Visto: %s",
    "Toca para seguir", "Te ha o\241do!", "Est\240 bailando!", "+FEL %u/%u", "Sopla las velas!",
    "Cumple %u d\241as!", "Feliz cumple!", "+FEL +VIN", "SOPLA", "Sopla para subir", "Expedici\242n: %s",
    "Cumpli\242 %u d\241as",
    // the expedition, called home early
    "HACER VOLVER", "Llamar a %s?", "Vuelve ya, con menos", "de lo que encuentre",
    // the first birthday, which has no plural
    "Cumple 1 d\241a!", "Cumpli\242 1 d\241a",
    // the river rescue
    "RESCATE", "Gira para tirar de la cuerda", "Afloja!", "%s a salvo!", "%s lleg\242 a la otra orilla",
    "Se rompi\242 la cuerda!", "Te regala una fruta!",
    // the league, the hall of fame and heirs
    "LIGA", "ROCA", "AGUA", "EL\220CTRICO", "PLANTA", "VENENO", "PSIQUICO", "FUEGO", "TIERRA", "NOVATO", "APRENDIZ",
    "ENTRENADOR", "EXPERTO", "MAESTRO", "CAMPEON", "Rango: %s", "L\241der %s", "Desde Nv.%u", "RETAR",
    "%s saca a %s!", "Insignia %s!", "Todas las insignias!", "Insignia %s", "SALON DE LA FAMA", "despedida",
    "se escap\242", "liberado", "%ud  %s", "GEN %u", "Hered\242 de %s",
    // the settings page
    "AJUSTES",
  },
  // ---------------- EN ----------------
  {
    "Evolving!", "Yum yum!", "It likes it!", "It's hungry!", "Needs a bath!",
    "Worn out...", "Feeling sad...", "A bit chubby...", "It's SHINY!!", "It's happy",
    "THANKS! Farewell", "It ran away...", "Bye! Waving goodbye...",
    "EGG", "Legendary egg!?", "Rare egg!", "Tap the egg...", "It moves!", "Almost there!",
    "POKEDEX %u/151",
    "%s%s Lv.%u",
    "Release %s?", "YES", "NO",
    "%u HITS", "STR +%u", "NEW RECORD!", "BEST: %u", "HIT FAST!",
    "SCORE: %u", "So much fun!", "+happiness",
    "DATE & TIME", "HOUR", "MIN", "DAY", "MONTH", "YEAR", "swipe up: cancel", "Lang",
    "MEDAL!", "AWESOME!", "%u DAY STREAK!",
    "STREAK %u  best %u", "BOND", "FRUIT ???", "CHERRIES", "BANANA", "WATERMELON",
    "%s   AGE %lud", "tap name: rename",
    "BATTLE", "ATK", "DEF", "SPD", "WGT", "TRAIN STRENGTH",
    "MEDALS %d/%d",
    "NAME:",
    "FOOD", "JOY", "ENE", "HYG",
    "BEST %u",
    "PROGRESS", "Lv.%u", "%u min to Lv.%u", "EVOLUTION", "Final form",
    "Ready to evolve!", "All needs >=40 to evolve",
    "Evolves in %s", "Slip-ups: %u",
    "SND ON", "SND OFF",
    "EVOLVE!", "%s wants to tell you...", "%s feels abandoned...",
    "Evolve?", "Keep form", "Say goodbye?", "Goodbye", "Stay together",
    "Choose your starter",
    "No sprites", "Load them onto the SD",
    "Hold to exit",
    "Getting sleepy...",
    "Good morning!",
    "SUN MON TUE WED THU FRI SAT",
    "JAN FEB MAR APR MAY JUN JUL AUG SEP OCT NOV DEC",
    "w m d",
    "BACKUP", "Backup >", "BACK UP NOW", "RESTORE", "SURE?", "No backup on the SD",
    "Backup saved!", "Failed (SD?)", "Restore %s Lv.%u",
    "CALM", "SLEEPYHEAD", "GLUTTON", "PLAYFUL", "TIDY", "Nothing fazes it", "Sleeps long and well",
    "Always hungry", "Always wants to play", "Loves being clean", "Anything to eat?",
    "Let's play!", "Wants a bath!",
    "Loves the rain!", "Dislikes the rain", "So cold!", "Snow! Yay!", "Thunder! Scary...",
    "Loves the lightning!", "Lovely sunshine!",
    "DIARY", "Hatched: %s", "Evolved: %s", "Medal: %s", "Ball record: %u", "Bag record: %u",
    "Shield record: %u", "%u-day streak", "Loves %s", "Beat %s", "Its first rain",
    "Its first snow", "Its first storm",
    "A wild %s!", "ATTACK", "GUARD", "RUN", "Super effective!", "Not very effective...",
    "%s guards", "You won!", "It's worn out...", "Got away", "Too tired", "WINS %u", "SEEN %u",
    "%u BLOCKS", "DEF +%u", "Turn the shield!", "TRAIN",
    "FIGHT", "Critical hit!", "Streak: %u", "%s wants to fight!",
    "RACE", "FRUIT", "Spin the knob!", "Tap: jump", "GO!", "Out of breath!",
    "%s wins...", "%u.%u s", "BEST %u.%u s", "Don't hit %s!", "Catch the fruit!", "SPEED +%u", "%s attacks",
    "RAISE", "Raise %s?", "%s will say goodbye",
    // stones, the expedition, the balloon, the microphone's reactions, birthdays
    "BALLOON", "EXPEDITION", "FIRE", "WATER", "THUNDER", "LEAF", "MOON", "BAG", "%s can use it",
    "Stone: from Lv.%u", "%s doesn't use stones", "Stone: in %s", "USE STONE", "Use the %s stone?", "Which stone?", "%s STONE!", "MEADOW", "BEACH",
    "FOREST", "VOLCANO", "MOUNTAIN", "SNOW", "Back at %02u:%02u", "OFF WE GO!", "Needs food and rest",
    "On an expedition", "Back from the %s!", "No stone this time", "stone %u%%", "sure stone", "Seen: %s", "Tap to go on",
    "It heard you!", "It's dancing!", "+JOY %u/%u", "Blow the candles!", "%u days old!", "Happy birthday!",
    "+JOY +BOND", "BLOW", "Blow to rise", "Expedition: %s", "Turned %u days",
    // the expedition, called home early
    "BRING BACK", "Call %s home?", "Back now, with less", "of what it finds",
    // the first birthday, which has no plural
    "1 day old!", "Turned 1 day",
    // the river rescue
    "RESCUE", "Turn to pull the rope", "Ease off!", "%s is safe!", "%s made the far bank",
    "The rope snapped!", "A fruit, as thanks!",
    // the league, the hall of fame and heirs
    "LEAGUE", "ROCK", "WATER", "ELECTRIC", "GRASS", "POISON", "PSYCHIC", "FIRE", "GROUND", "ROOKIE", "APPRENTICE",
    "TRAINER", "EXPERT", "MASTER", "CHAMPION", "Rank: %s", "%s leader", "From Lv.%u", "CHALLENGE", "%s sends out %s!",
    "%s badge!", "Every badge won!", "%s badge", "HALL OF FAME", "said goodbye", "ran away", "released", "%ud  %s",
    "GEN %u", "Heir of %s",
    // the settings page
    "SETTINGS",
  },
  // ---------------- FR ----------------
  {
    "Il \202volue!", "Miam miam!", "Il aime \207a!", "Il a faim!", "Besoin d'un bain!",
    "\220puis\202...", "Triste...", "Un peu rond...", "C'est SHINY!!", "Il est content",
    "MERCI! Adieu", "Il s'est enfui...", "Au revoir!",
    "OEUF", "Oeuf l\202gendaire!?", "Oeuf rare!", "Touche l'oeuf...", "Il bouge!", "Presque l\205!",
    "POKEDEX %u/151",
    "%s%s Niv.%u",
    "Rel\203cher %s?", "OUI", "NON",
    "%u COUPS", "FORCE +%u", "NOUVEAU RECORD!", "RECORD: %u", "FRAPPE VITE!",
    "SCORE: %u", "Trop bien!", "+bonheur",
    "DATE ET HEURE", "HEURE", "MIN", "JOUR", "MOIS", "ANN\220E", "glisse haut: annuler", "Langue",
    "M\220DAILLE!", "SUPER!", "S\220RIE %u JOURS!",
    "S\220RIE %u  rec %u", "LIEN", "FRUIT ???", "CERISES", "BANANE", "PASTEQUE",
    "%s   AGE %lud", "touche le nom: renommer",
    "COMBAT", "ATQ", "DEF", "VIT", "PDS", "ENTRAINER FORCE",
    "M\220DAILLES %d/%d",
    "NOM:",
    "NOUR", "JOIE", "ENE", "HYG",
    "REC %u",
    "PROGRES", "Niv.%u", "%u min pour Niv.%u", "\220VOLUTION", "Forme finale",
    "Pr\210t \205 \202voluer!", "Tout \205 40 pour \202voluer",
    "\220volue dans %s", "N\202gligences: %u",
    "SON ON", "SON OFF",
    "\220VOLUER", "%s veut te parler...", "%s se sent abandonn\202...",
    "\220voluer?", "Garder forme", "Dire adieu?", "Adieu", "Rester ensemble",
    "Choisis ton starter",
    "Pas de sprites", "Charge-les sur la SD",
    "Tenir: sortir",
    "Il a sommeil...",
    "Bonjour!",
    "DIM LUN MAR MER JEU VEN SAM",
    "JANV F\220VR MARS AVR MAI JUIN JUIL AOUT SEPT OCT NOV D\220C",
    "w d m",
    "SAUVEGARDE", "Sauvegarde >", "SAUVEGARDER", "RESTAURER", "CONFIRMER?",
    "Pas de copie sur la SD", "Sauvegard\202!", "\220chec (SD?)", "Restaurer %s Niv.%u",
    "CALME", "DORMEUR", "GOURMAND", "JOUEUR", "COQUET", "Rien ne le trouble",
    "Dort beaucoup et bien", "Toujours faim", "Veut toujours jouer", "Adore \210tre propre",
    "Y a \205 manger?", "On joue?", "Veut un bain!",
    "Adore la pluie!", "N'aime pas la pluie", "Quel froid!", "De la neige! Super!",
    "Le tonnerre! Peur...", "Adore les \202clairs!", "Quel beau soleil!",
    "JOURNAL", "\220clos: %s", "\220volu\202: %s", "M\202daille: %s", "Record balle: %u",
    "Record sac: %u", "Record bouclier: %u", "S\202rie de %u jours", "Adore: %s",
    "A battu %s", "Sa premi\212re pluie", "Sa premi\212re neige", "Son premier orage",
    "Un %s sauvage!", "ATTAQUE", "PROT\220GER", "FUITE", "C'est super efficace!",
    "Pas tr\212s efficace...", "%s se prot\212ge", "Gagn\202!", "Il est \202puis\202...",
    "Fuite r\202ussie", "Trop fatigu\202", "VICTOIRES %u", "VUS %u",
    "%u BLOCAGES", "DEF +%u", "Tourne le bouclier!", "ENTRAINER",
    "COMBAT", "Coup critique!", "S\202rie: %u", "%s veut se battre!",
    "COURSE", "FRUITS", "Tourne la molette!", "Touche: sauter", "PARTEZ!", "Essouffl\202!",
    "%s gagne...", "%u.%u s", "MEILLEUR %u.%u s", "Ne touche pas %s!", "Attrape les fruits!", "VITESSE +%u", "%s attaque",
    "\220LEVER", "\220lever %s?", "%s dira au revoir",
    // stones, the expedition, the balloon, the microphone's reactions, birthdays
    "BALLON", "EXP\220DITION", "FEU", "EAU", "FOUDRE", "PLANTE", "LUNE", "SAC", "%s peut l'utiliser",
    "Pierre: d\212s Niv.%u", "Pas de pierre pour %s", "Pierre: dans %s", "UTILISER", "Pierre %s?", "Quelle pierre?", "PIERRE %s!", "PRAIRIE", "PLAGE",
    "FORET", "VOLCAN", "MONTAGNE", "NEIGE", "Retour \205 %02u:%02u", "EN ROUTE!", "Doit manger et dormir",
    "En exp\202dition", "De retour: %s!", "Pas de pierre cette fois", "pierre %u%%", "pierre assur\202e", "Vu: %s", "Touche pour continuer",
    "Il t'a entendu!", "Il danse!", "+JOIE %u/%u", "Souffle les bougies!", "%u jours!",
    "Joyeux anniversaire!", "+JOIE +LIEN", "SOUFFLE", "Souffle pour monter", "Exp\202dition: %s",
    "A eu %u jours",
    // the expedition, called home early
    "FAIRE REVENIR", "Rappeler %s?", "Il revient, avec moins", "de ce qu\'il trouve",
    // the first birthday, which has no plural
    "1 jour!", "A eu 1 jour",
    // the river rescue
    "SAUVETAGE", "Tourne pour tirer la corde", "Rel\203che!", "%s est sauv\202!", "%s a gagn\202 l\'autre rive",
    "La corde a cass\202!", "Un fruit pour te remercier!",
    // the league, the hall of fame and heirs
    "LIGUE", "ROCHE", "EAU", "\220LECTRIK", "PLANTE", "POISON", "PSY", "FEU", "SOL", "D\220BUTANT", "APPRENTI",
    "DRESSEUR", "EXPERT", "MAITRE", "CHAMPION", "Rang: %s", "Chef %s", "D\212s niv.%u", "D\220FIER", "%s envoie %s!",
    "Badge %s!", "Tous les badges!", "Badge %s", "PANTH\220ON", "adieux", "s\'est enfui", "rel\203ch\202", "%uj  %s",
    "G\220N %u", "H\202rite de %s",
    // the settings page
    "R\220GLAGES",
  },
  // ---------------- DE ----------------
  // El aleman si lleva dieresis: la fuente 5x7 del firmware es una tabla CP437
  // completa (256 glifos), asi que basta con el byte suelto de cada caracter.
  // Van en octal para no depender de la codificacion del fichero fuente:
  //   \204 a   \224 o   \201 u   \216 A   \231 O   \232 U   \341 ss
  // Un byte por caracter: strlen() sigue midiendo bien y el centrado no cambia.
  {
    "Entwickelt sich!", "Mampf mampf!", "Gef\204llt ihm!", "Hat Hunger!", "Braucht ein Bad!",
    "Ersch\224pft...", "Traurig...", "Etwas rundlich...", "Es ist SHINY!!", "Es ist froh",
    "DANKE! Leb wohl", "Es ist weg...", "Tsch\201ss! Winkt",
    "EI", "Legend\204res Ei!?", "Seltenes Ei!", "Ber\201hre das Ei...", "Es bewegt sich!", "Fast so weit!",
    "POKEDEX %u/151",
    "%s%s Lv.%u",
    "%s freilassen?", "JA", "NEIN",
    "%u TREFFER", "KRAFT +%u", "NEUER REKORD!", "REKORD: %u", "SCHNELL HAUEN!",
    "PUNKTE: %u", "Wie sch\224n!", "+Freude",
    "DATUM & ZEIT", "STD", "MIN", "TAG", "MONAT", "JAHR", "hoch wischen: Abbruch", "Sprache",
    "MEDAILLE!", "TOLL!", "%u TAGE SERIE!",
    "SERIE %u  rek %u", "BND", "OBST ???", "KIRSCHEN", "BANANE", "WASSERMELONE",
    "%s   ALTER %lud", "Name tippen: umbenennen",
    "KAMPF", "ANG", "VER", "INI", "GEW", "KRAFT TRAINIEREN",
    "MEDAILLEN %d/%d",
    "NAME:",
    "ESS", "FRO", "ENE", "HYG",
    "REK %u",
    "FORTSCHRITT", "Lv.%u", "%u min bis Lv.%u", "ENTWICKLUNG", "Endform",
    "Bereit zur Entwicklung!", "Alles >=40 zur Entwicklung",
    "Entwicklung in %s", "Patzer: %u",
    "TON AN", "TON AUS",
    "ENTWICKELN", "%s will dir etwas sagen...", "%s f\201hlt sich verlassen...",
    "Entwickeln?", "Form behalten", "Abschied?", "Leb wohl", "Zusammen bleiben",
    "W\204hle deinen Starter",
    "Keine Sprites", "Auf die SD laden",
    "Halten: Ende",
    "Wird m\201de...",
    "Guten Morgen!",
    "SO MO DI MI DO FR SA",
    "JAN FEB M\216R APR MAI JUN JUL AUG SEP OKT NOV DEZ",
    "w d. m",
    "SICHERUNG", "Sicherung >", "JETZT SICHERN", "LADEN", "SICHER?", "Keine Kopie auf der SD",
    "Gesichert!", "Fehler (SD?)", "%s Lv.%u laden",
    "RUHIG", "SCHLAFM\232TZE", "VIELFRASS", "VERSPIELT", "EITEL", "Ganz gelassen",
    "Schl\204ft viel und gut", "Hat immer Hunger", "Will immer spielen", "Liebt es sauber",
    "Gibt's was zu essen?", "Lass uns spielen!", "Will ein Bad!",
    "Liebt den Regen!", "Mag keinen Regen", "So kalt!", "Schnee! Toll!", "Donner! Angst...",
    "Liebt die Blitze!", "Sch\224ner Sonnenschein!",
    "TAGEBUCH", "Geschl\201pft: %s", "Entwickelt: %s", "Medaille: %s", "Ball-Rekord: %u",
    "Sack-Rekord: %u", "Schild-Rekord: %u", "%u Tage in Folge", "Liebt: %s", "Besiegte %s",
    "Sein erster Regen", "Sein erster Schnee", "Sein erstes Gewitter",
    "Ein wildes %s!", "ANGRIFF", "SCHUTZ", "FLUCHT", "Sehr effektiv!", "Nicht sehr effektiv...",
    "%s sch\201tzt sich", "Gewonnen!", "Es ist ersch\224pft...", "Entkommen", "Zu m\201de",
    "SIEGE %u", "GESEHEN %u",
    "%u BLOCKS", "VER +%u", "Dreh den Schild!", "TRAINIEREN",
    "KAMPF", "Volltreffer!", "Serie: %u", "%s will k\204mpfen!",
    "RENNEN", "OBST", "Dreh am Knopf!", "Tippen: springen", "LOS!", "Ersch\224pft!",
    "%s gewinnt...", "%u.%u s", "BESTZEIT %u.%u s", "Nicht %s treffen!", "Fang das Obst!", "TEMPO +%u", "%s greift an",
    "AUFZIEHEN", "%s aufziehen?", "%s sagt Lebewohl",
    // stones, the expedition, the balloon, the microphone's reactions, birthdays
    "BALLON", "EXPEDITION", "FEUER", "WASSER", "DONNER", "BLATT", "MOND", "BEUTEL", "%s kann ihn nutzen",
    "Stein: ab Lv.%u", "%s nutzt keine Steine", "Stein: in %s", "STEIN NUTZEN", "Stein %s nutzen?", "Welcher Stein?", "STEIN: %s!", "WIESE", "STRAND",
    "WALD", "VULKAN", "BERG", "SCHNEE", "Zur\201ck um %02u:%02u", "LOS GEHT'S!", "Braucht Futter und Ruhe",
    "Auf Expedition", "Zur\201ck: %s!", "Diesmal kein Stein", "Stein %u%%", "Stein sicher", "Gesehen: %s", "Tippen: weiter",
    "Es hat dich geh\224rt!", "Es tanzt!", "+FREUDE %u/%u", "Puste die Kerzen aus!", "%u Tage alt!",
    "Alles Gute!", "+FREUDE +BAND", "PUSTEN", "Puste zum Steigen", "Expedition: %s", "Wurde %u Tage alt",
    // the expedition, called home early
    "ZUR\201CKHOLEN", "%s zur\201ckrufen?", "Kommt jetzt, mit weniger", "von dem, was es findet",
    // the first birthday, which has no plural
    "1 Tag alt!", "Wurde 1 Tag alt",
    // the river rescue
    "RETTUNG", "Dreh, um am Seil zu ziehen", "Locker lassen!", "%s ist gerettet!", "%s schwamm ans andere Ufer",
    "Das Seil ist gerissen!", "Eine Frucht als Dank!",
    // the league, the hall of fame and heirs
    "LIGA", "GESTEIN", "WASSER", "ELEKTRO", "PFLANZE", "GIFT", "PSYCHO", "FEUER", "BODEN", "NEULING", "LEHRLING",
    "TRAINER", "EXPERTE", "MEISTER", "CHAMPION", "Rang: %s", "Leiter %s", "Ab Lv.%u", "FORDERN", "%s schickt %s!",
    "%s-Orden!", "Alle Orden!", "%s-Orden", "RUHMESHALLE", "Abschied", "weggelaufen", "freigelassen", "%uT  %s",
    "GEN %u", "Erbt von %s",
    // the settings page
    "EINSTELLUNGEN",
  },
  // ---------------- IT ----------------
  {
    "Si evolve!", "Gnam gnam!", "Gli piace!", "Ha fame!", "Vuole un bagno!",
    "Esausto...", "Triste...", "Un po' cicciotto...", "E' SHINY!!", "E' felice",
    "GRAZIE! Addio", "E' scappato...", "Ciao! Saluta",
    "UOVO", "Uovo leggendario!?", "Uovo raro!", "Tocca l'uovo...", "Si muove!", "Ci siamo quasi!",
    "POKEDEX %u/151",
    "%s%s Lv.%u",
    "Liberare %s?", "SI", "NO",
    "%u COLPI", "FORZA +%u", "NUOVO RECORD!", "RECORD: %u", "COLPISCI VELOCE!",
    "PUNTI: %u", "Che gioia!", "+felicit\205",
    "DATA E ORA", "ORA", "MIN", "GIORNO", "MESE", "ANNO", "scorri su: annulla", "Lingua",
    "MEDAGLIA!", "GRANDE!", "SERIE %u GIORNI!",
    "SERIE %u  rec %u", "LEG", "FRUTTO ???", "CILIEGIE", "BANANA", "ANGURIA",
    "%s   ETA %lud", "tocca il nome: rinomina",
    "LOTTA", "ATT", "DIF", "VEL", "PES", "ALLENA FORZA",
    "MEDAGLIE %d/%d",
    "NOME:",
    "CIB", "GIO", "ENE", "IGI",
    "REC %u",
    "PROGRESSI", "Lv.%u", "%u min per Lv.%u", "EVOLUZIONE", "Forma finale",
    "Pronto a evolvere!", "Tutto a 40 per evolvere",
    "Evolve tra %s", "Disattenzioni: %u",
    "AUD ON", "AUD OFF",
    "EVOLVI", "%s vuole dirti qualcosa...", "%s si sente abbandonato...",
    "Evolvere?", "Mantieni forma", "Salutare?", "Addio", "Restare insieme",
    "Scegli l'iniziale",
    "Senza sprite", "Caricali sulla SD",
    "Tieni: esci",
    "Ha sonno...",
    "Buongiorno!",
    "DOM LUN MAR MER GIO VEN SAB",
    "GEN FEB MAR APR MAG GIU LUG AGO SET OTT NOV DIC",
    "w d m",
    "BACKUP", "Backup >", "SALVA ORA", "RIPRISTINA", "SICURO?", "Nessuna copia sulla SD",
    "Backup salvato!", "Errore (SD?)", "Ripristina %s Lv.%u",
    "CALMO", "DORMIGLIONE", "GOLOSO", "GIOCHERELLONE", "VANITOSO", "Niente lo turba",
    "Dorme tanto e bene", "Ha sempre fame", "Vuole sempre giocare", "Adora essere pulito",
    "C'\212 da mangiare?", "Giochiamo!", "Vuole un bagno!",
    "Adora la pioggia!", "Non ama la pioggia", "Che freddo!", "Neve! Evviva!",
    "Tuoni! Che paura...", "Adora i fulmini!", "Che bel sole!",
    "DIARIO", "Nato: %s", "Evoluto: %s", "Medaglia: %s", "Record palla: %u", "Record sacco: %u",
    "Record scudo: %u", "Serie di %u giorni", "Adora: %s", "Ha battuto %s",
    "La prima pioggia", "La prima neve", "Il primo temporale",
    "Un %s selvatico!", "ATTACCA", "PROTEGGI", "FUGA", "E' superefficace!",
    "Non \212 molto efficace...", "%s si protegge", "Hai vinto!", "E' esausto...", "Sei fuggito",
    "Troppo stanco", "VITTORIE %u", "VISTI %u",
    "%u PARATE", "DIF +%u", "Gira lo scudo!", "ALLENA",
    "LOTTA", "Colpo critico!", "Serie: %u", "%s vuole lottare!",
    "CORSA", "FRUTTA", "Gira la manopola!", "Tocca: salta", "VIA!", "Senza fiato!",
    "Vince %s...", "%u.%u s", "MIGLIORE %u.%u s", "Non toccare %s!", "Prendi la frutta!", "VELOCITA +%u", "%s attacca",
    "ALLEVA", "Allevare %s?", "%s ti saluter\205",
    // stones, the expedition, the balloon, the microphone's reactions, birthdays
    "PALLONE", "SPEDIZIONE", "FUOCO", "ACQUA", "TUONO", "FOGLIA", "LUNARE", "ZAINO", "%s pu\225 usarla",
    "Pietra: dal Lv.%u", "%s non usa pietre", "Pietra: tra %s", "USA PIETRA", "Usare pietra %s?", "Quale pietra?", "PIETRA %s!", "PRATERIA",
    "SPIAGGIA", "BOSCO", "VULCANO", "MONTAGNA", "NEVE", "Torna alle %02u:%02u", "SI PARTE!",
    "Deve mangiare e riposare", "In spedizione", "Tornato: %s!", "Niente pietra stavolta", "pietra %u%%", "pietra sicura", "Visto: %s",
    "Tocca per continuare", "Ti ha sentito!", "Sta ballando!", "+GIOIA %u/%u", "Soffia le candeline!",
    "%u giorni!", "Buon compleanno!", "+GIOIA +LEGAME", "SOFFIA", "Soffia per salire", "Spedizione: %s",
    "Ha compiuto %u giorni",
    // the expedition, called home early
    "FAI TORNARE", "Richiamare %s?", "Torna ora, con meno", "di quel che trova",
    // the first birthday, which has no plural
    "1 giorno!", "Ha compiuto 1 giorno",
    // the river rescue
    "SALVATAGGIO", "Gira per tirare la corda", "Molla un po\'!", "%s \212 salvo!", "%s ha raggiunto l\'altra riva",
    "La corda si \212 rotta!", "Un frutto per ringraziarti!",
    // the league, the hall of fame and heirs
    "LEGA", "ROCCIA", "ACQUA", "ELETTRO", "ERBA", "VELENO", "PSICO", "FUOCO", "TERRA", "NOVELLINO", "APPRENDISTA",
    "ALLENATORE", "ESPERTO", "MAESTRO", "CAMPIONE", "Grado: %s", "Capo %s", "Dal Lv.%u", "SFIDA", "%s manda %s!",
    "Medaglia %s!", "Tutte le medaglie!", "Medaglia %s", "ALBO D\'ORO", "addio", "scappato", "liberato", "%ug  %s",
    "GEN %u", "Eredita da %s",
    // the settings page
    "IMPOSTAZIONI",
  },
  // ---------------- PT ----------------
  {
    "Evoluindo!", "Nham nham!", "Ele gosta!", "Est\240 com fome!", "Precisa de banho!",
    "Exausto...", "Triste...", "Um pouco gordinho...", "\220 SHINY!!", "Est\240 feliz",
    "OBRIGADO! Adeus", "Fugiu...", "Tchau! Acena",
    "OVO", "Ovo lend\240rio!?", "Ovo raro!", "Toque no ovo...", "Mexe-se!", "Quase l\240!",
    "POKEDEX %u/151",
    "%s%s Niv.%u",
    "Soltar %s?", "SIM", "NAO",
    "%u GOLPES", "FOR\200A +%u", "NOVO RECORDE!", "RECORDE: %u", "BATA RAPIDO!",
    "PONTOS: %u", "Que alegria!", "+alegria",
    "DATA E HORA", "HORA", "MIN", "DIA", "MES", "ANO", "deslize cima: cancelar", "Idioma",
    "MEDALHA!", "OTIMO!", "%u DIAS SEGUIDOS!",
    "SEQ %u  rec %u", "LA\200O", "FRUTA ???", "CEREJAS", "BANANA", "MELANCIA",
    "%s   IDADE %lud", "toque no nome: renomear",
    "COMBATE", "ATQ", "DEF", "VEL", "PES", "TREINAR FOR\200A",
    "MEDALHAS %d/%d",
    "NOME:",
    "COM", "ALE", "ENE", "HIG",
    "REC %u",
    "PROGRESSO", "Niv.%u", "%u min para Niv.%u", "EVOLUCAO", "Forma final",
    "Pronto a evoluir!", "Tudo a 40 para evoluir",
    "Evolui em %s", "Descuidos: %u",
    "SOM ON", "SOM OFF",
    "EVOLUIR", "%s quer dizer-te algo...", "%s sente-se abandonado...",
    "Evoluir?", "Manter forma", "Despedir?", "Adeus", "Ficar juntos",
    "Escolhe o inicial",
    "Sem sprites", "Carrega-os no SD",
    "Segure: sair",
    "Est\240 com sono...",
    "Bom dia!",
    "DOM SEG TER QUA QUI SEX SAB",
    "JAN FEV MAR ABR MAI JUN JUL AGO SET OUT NOV DEZ",
    "w d m",
    "BACKUP", "Backup >", "COPIAR AGORA", "RESTAURAR", "CERTEZA?", "Sem c\242pia no SD",
    "C\242pia guardada!", "Falhou (SD?)", "Restaurar %s Niv.%u",
    "CALMO", "DORMINHOCO", "GULOSO", "BRINCALHAO", "VAIDOSO", "Nada o perturba",
    "Dorme muito e bem", "Tem sempre fome", "Quer sempre brincar", "Adora estar limpo",
    "H\240 algo para comer?", "Vamos brincar!", "Quer um banho!",
    "Adora a chuva!", "Nao gosta da chuva", "Que frio!", "Neve! Que bom!", "Trovoada! Que medo...",
    "Adora os rel\203mpagos!", "Que sol bonito!",
    "DIARIO", "Nasceu: %s", "Evoluiu: %s", "Medalha: %s", "Recorde bola: %u", "Recorde saco: %u",
    "Recorde escudo: %u", "Sequ\210ncia de %u dias", "Adora: %s", "Venceu %s",
    "A primeira chuva", "A primeira neve", "A primeira tempestade",
    "Um %s selvagem!", "ATACAR", "PROTEGER", "FUGIR", "\220 super eficaz!", "Pouco eficaz...",
    "%s protege-se", "Voc\210 venceu!", "Est\240 exausto...", "Fugiu a tempo", "Cansado demais",
    "VITORIAS %u", "VISTOS %u",
    "%u DEFESAS", "DEF +%u", "Gire o escudo!", "TREINAR",
    "LUTAR", "Golpe cr\241tico!", "Sequ\210ncia: %u", "%s quer lutar!",
    "CORRIDA", "FRUTA", "Gira o seletor!", "Toca: saltar", "J\240!", "Sem f\223lego!",
    "%s vence...", "%u.%u s", "MELHOR %u.%u s", "Evita o %s!", "Apanha a fruta!", "VELOCIDADE +%u", "%s ataca",
    "CRIAR", "Criar %s?", "%s vai despedir-se",
    // stones, the expedition, the balloon, the microphone's reactions, birthdays
    "BALAO", "EXPEDI\200AO", "FOGO", "AGUA", "TROVAO", "FOLHA", "LUNAR", "MOCHILA", "%s pode us\240-la",
    "Pedra: desde Niv.%u", "%s nao usa pedras", "Pedra: em %s", "USAR PEDRA", "Usar pedra %s?", "Que pedra lhe d\240s?", "PEDRA %s!", "PRADO",
    "PRAIA", "FLORESTA", "VULCAO", "MONTANHA", "NEVE", "Volta \205s %02u:%02u", "A CAMINHO!",
    "Precisa comer e descansar", "Em expedi\207ao", "Voltou: %s!", "Desta vez sem pedra", "pedra %u%%", "pedra certa", "Visto: %s",
    "Toca para seguir", "Ouviu-te!", "Est\240 a dan\207ar!", "+ALE %u/%u", "Sopra as velas!", "%u dias!",
    "Parab\202ns!", "+ALE +LA\200O", "SOPRA", "Sopra para subir", "Expedi\207ao: %s", "Fez %u dias",
    // the expedition, called home early
    "FAZER VOLTAR", "Chamar %s?", "Volta j\240, com menos", "do que encontrar",
    // the first birthday, which has no plural
    "1 dia!", "Fez 1 dia",
    // the river rescue
    "RESGATE", "Gira para puxar a corda", "Afrouxa!", "%s est\240 salvo!", "%s chegou \205 outra margem",
    "A corda partiu!", "Uma fruta de presente!",
    // the league, the hall of fame and heirs
    "LIGA", "PEDRA", "AGUA", "EL\220TRICO", "PLANTA", "VENENO", "PSIQUICO", "FOGO", "TERRA", "NOVATO", "APRENDIZ",
    "TREINADOR", "PERITO", "MESTRE", "CAMPEAO", "Posto: %s", "L\241der %s", "Do Nv.%u", "DESAFIAR", "%s envia %s!",
    "Ins\241gnia %s!", "Todas as ins\241gnias!", "Ins\241gnia %s", "HALL DA FAMA", "despedida", "fugiu", "libertado",
    "%ud  %s", "GER %u", "Herdou de %s",
    // the settings page
    "AJUSTES",
  },
  // ---------------- JA ----------------
  {
    "しんかした！", "おいしい！", "うれしそう！", "おなかすいた！", "おふろにいれて！",
    "つかれた...", "かなしい...", "ちょっとふとった...", "いろちがい！！", "ごきげん！",
    "ありがとう！ またね", "にげちゃった...", "バイバイ！",

    "たまご", "でんせつのたまご！？", "めずらしいたまご！", "たまごをタッチ...", "うごいた！", "もうすぐ！",

    "ずかん %u/151",

    "%s%s Lv.%u",

    "%s とおわかれ？", "はい", "いいえ",

    "わざ %u", "ちから +%u", "しんきろく！", "きろく: %u", "れんだ！",

    "スコア: %u", "たのしい！", "+ごきげん",

    "ひづけとじかん", "じ", "ふん", "にち", "がつ", "ねん", "うえスワイプ: もどる", "ことば",

    "メダル！", "すごい！", "%u にちれんぞく！",

    "れんぞく %u  きろく %u", "なかよし", "くだもの ???", "さくらんぼ", "バナナ", "すいか",

    "%s   %luにち", "なまえをタッチ: へんこう",

    "バトル", "こうげき", "ぼうぎょ", "すばやさ", "たいじゅう", "ちからトレーニング",

    "メダル %d/%d",

    "なまえ:",

    "ごはん", "ごきげん", "げんき", "きれい",

    "きろく %u",

    "せいちょう", "Lv.%u", "あと%uふんで Lv.%u", "しんか", "さいしゅうけい",

    "しんかできる！", "ぜんぶ40でしんか",

    "あと %s で しんか", "おせわミス: %u",

    "おと", "おと",

    "しんか", "%sがなにかいいたそう...", "%sがさびしがっている...",

    "しんかする？", "このまま", "おわかれする？", "さようなら", "いっしょにいる",

    "さいしょのポケモンをえらぶ",

    "スプライトなし", "SDにいれてください",
    "長押しで終了",
    "ねむそう...",
    "おはよう!",
    "にち げつ か すい もく きん ど",
    "1 2 3 4 5 6 7 8 9 10 11 12",
    "mがつdにち (w)",
    "バックアップ", "バックアップ >", "いまほぞん", "もとにもどす", "ほんとうに？", "SDにバックアップがない", "ほぞんしました！", "しっぱい (SD?)",
    "%s Lv.%u をもどす",
    "おっとり", "ねぼすけ", "くいしんぼう", "あそびずき", "きれいずき", "なにがあってもへいき", "よくねむる", "いつもおなかがすいている", "いつもあそびたい",
    "きれいなのがすき", "なにかたべたいな", "あそぼう！", "おふろにはいりたい！",
    "あめがだいすき！", "あめはにがて...", "さむい！", "ゆきだ！うれしい！", "かみなり！こわい...", "かみなりがだいすき！", "いいてんき！",
    "にっき", "うまれた: %s", "しんかした: %s", "メダル: %s", "ボールのきろく: %u", "サンドバッグ: %u", "たてのきろく: %u",
    "%uにちれんぞく", "%sが だいすき", "%sにかった", "はじめてのあめ", "はじめてのゆき", "はじめてのかみなり",
    "やせいの%sがあらわれた！", "たたかう", "まもる", "にげる", "こうかはばつぐんだ！", "こうかはいまひとつ...", "%sはまもっている", "かった！",
    "つかれてしまった...", "うまくにげた", "つかれすぎている", "しょうり %u", "みつけた %u",
    "%u ブロック", "ぼうぎょ +%u", "たてをまわせ！", "トレーニング",
    "バトル", "きゅうしょにあたった！", "%uれんしょう", "%sがしょうぶをしかけてきた！",
    "かけっこ", "くだもの", "ノブをまわせ！", "タッチ: ジャンプ", "よーい ドン！", "いきぎれ！",
    "%sのかち...", "%u.%u びょう", "ベスト %u.%u びょう", "%sにさわるな！", "くだものをキャッチ！", "すばやさ +%u", "%sのこうげき！",
    "そだてる", "%sを そだてる？", "%sとは おわかれ",
    // stones, the expedition, the balloon, the microphone's reactions, birthdays
    "ふうせん", "たんけん", "ほのお", "みず", "かみなり", "リーフ", "つき", "バッグ", "%sが つかえる", "いし: Lv.%uから", "%sは いしを つかわない", "いし: あと %s", "いしを つかう",
    "%sのいしを つかう？", "どの いし？", "%sのいし！", "そうげん", "はまべ", "もり", "かざん", "やま", "ゆきやま", "%02u:%02uに かえる", "しゅっぱつ！",
    "ごはんと やすみが ひつよう", "たんけんちゅう", "%sから かえった！", "こんかいは いしなし", "いし %u%%", "いし かくじつ", "みた: %s", "タッチで つづける", "きこえた！", "おどってる！",
    "+きぶん %u/%u", "ろうそくを ふいて！", "%uにちめ！", "おたんじょうび おめでとう！", "+きぶん +きずな", "ふいて", "ふいて あがる", "たんけん: %s",
    "%uにちめの たんじょうび",
    // the expedition, called home early
    "よびもどす", "%sを よびもどす？", "すぐ もどるけど", "みつけるものが へる",
    // the first birthday, which has no plural
    "1にちめ！", "1にちめの たんじょうび",
    // the river rescue
    "きゅうじょ", "まわして ロープを ひけ！", "ゆるめて！", "%sを たすけた！", "%sは むこうぎしへ",
    "ロープが きれた！", "おれいに くだもの！",
    // the league, the hall of fame and heirs
    "リーグ", "いわ", "みず", "でんき", "くさ", "どく", "エスパー", "ほのお", "じめん", "しんまい", "みならい", "トレーナー", "エキスパート", "マスター", "チャンピオン",
    "ランク: %s", "%sの リーダー", "Lv.%uから", "ちょうせん", "%sは %sを くりだした！", "%sバッジ ゲット！", "バッジ コンプリート！", "%sバッジ", "でんどういり",
    "おわかれ", "にげた", "にがした", "%uにち %s", "%uだいめ", "%sから うけついだ",
    // the settings page
    "設定",
  },
  // ---------------- KO ----------------
  // Los especificadores van en el MISMO ORDEN que en la fila inglesa aunque
  // el coreano natural los colocaria de otra manera (p. ej. S_NEXT_LVL_FMT):
  // T(id) se rellena con varargs en un orden fijo en cada llamada, asi que
  // reordenar %u/%s aqui sin tocar el punto de llamada intercambiaria en
  // silencio que valor cae en que hueco.
  {
    "진화 중!", "냠냠!", "마음에 들어해요!", "배고파요!", "목욕이 필요해요!",
    "지쳤어요...", "슬퍼해요...", "조금 통통해요...", "이로치예요!!", "행복해요",
    "고마워요! 안녕", "가출했어요...", "잘 가! 손을 흔들며...",
    "알", "전설의 알!?", "희귀한 알!", "알을 톡톡...", "움직여요!", "거의 다 됐어요!",
    "도감 %u/151",
    "%s%s Lv.%u",
    "%s 놓아줄까요?", "예", "아니오",
    "%u회 명중", "힘 +%u", "신기록!", "최고: %u", "빠르게!",
    "점수: %u", "정말 즐거워요!", "+행복",
    "날짜와 시간", "시", "분", "일", "월", "년", "위로 스와이프: 취소", "언어",
    "메달!", "최고예요!", "%u일 연속!",
    "연속 %u  최고 %u", "유대감", "과일 ???", "체리", "바나나", "수박",
    "%s   나이 %lud", "이름 탭: 이름변경",
    "배틀", "공격", "방어", "속도", "무게", "힘 훈련",
    "메달 %d/%d",
    "이름:",
    "포만", "기분", "기력", "청결",
    "최고 %u",
    "진행도", "Lv.%u", "%u분 후 Lv.%u", "진화", "최종 형태",
    "진화 준비 완료!", "진화하려면 전부 40 이상",
    "%s 후에 진화", "실수: %u",
    "소리 켬", "소리 끔",
    "진화!", "%s가 할 말이 있대요...", "%s가 버려진 기분이래요...",
    "진화할까요?", "형태 유지", "작별할까요?", "작별", "계속 함께",
    "스타터를 선택하세요",
    "스프라이트 없음", "SD 카드에 넣어주세요",
    "길게 눌러 종료",
    "졸려요...",
    "좋은 아침!",
    "일 월 화 수 목 금 토",
    "1 2 3 4 5 6 7 8 9 10 11 12",
    "m월 d일 (w)",
    "백업", "백업 >", "지금 저장", "복원", "정말요?", "SD에 백업이 없어요", "저장했어요!", "실패 (SD?)", "%s Lv.%u 복원",
    "느긋함", "잠꾸러기", "먹보", "장난꾸러기", "깔끔쟁이", "무엇에도 침착해요", "잘 자요", "늘 배고파요", "늘 놀고 싶어요", "깨끗한 게 좋아요",
    "먹을 거 있어요?", "놀아요!", "목욕하고 싶어요!",
    "비를 좋아해요!", "비가 싫어요...", "추워요!", "눈이다! 신나요!", "천둥! 무서워요...", "번개를 좋아해요!", "햇살이 좋아요!",
    "일기", "태어남: %s", "진화: %s", "메달: %s", "볼 기록: %u", "샌드백 기록: %u", "방패 기록: %u", "%u일 연속", "%s 최고!",
    "%s에게 승리", "첫 비", "첫 눈", "첫 천둥",
    "야생 %s 등장!", "공격", "방어", "도망", "효과가 굉장했다!", "효과가 별로인 듯...", "%s 방어 중", "이겼다!", "지쳤어요...",
    "도망쳤다", "너무 피곤해요", "승리 %u", "발견 %u",
    "%u 막기", "방어 +%u", "방패를 돌려요!", "훈련",
    "배틀", "급소에 맞았다!", "%u연승", "%s이(가) 승부를 걸어왔다!",
    "달리기", "과일", "노브를 돌려요!", "터치: 점프", "출발!", "숨이 차요!",
    "%s 승리...", "%u.%u초", "최고 %u.%u초", "%s는 건드리지 마요!", "과일을 받아요!", "스피드 +%u", "%s의 공격!",
    "키우기", "%s 키울까요?", "%s와 작별해요",
    // stones, the expedition, the balloon, the microphone's reactions, birthdays
    "풍선", "탐험", "불꽃", "물", "천둥", "리프", "달", "가방", "%s가 쓸 수 있어요", "돌: Lv.%u부터", "%s는 돌을 쓰지 않아요", "돌: %s 후", "돌 사용", "%s의 돌을 쓸까요?", "어떤 돌?",
    "%s의 돌!", "초원", "해변", "숲", "화산", "산", "설원", "%02u:%02u에 돌아와요", "출발!", "밥과 휴식이 필요해요", "탐험 중",
    "%s에서 돌아왔어요!", "이번엔 돌이 없어요", "돌 %u%%", "돌 확정", "본 것: %s", "터치해서 계속", "들었어요!", "춤추고 있어요!", "+기분 %u/%u", "촛불을 불어요!", "%u일째!",
    "생일 축하해!", "+기분 +유대", "불기", "불어서 올라가요", "탐험: %s", "%u일째 생일",
    // the expedition, called home early
    "돌아오게 하기", "%s 부를까요?", "바로 돌아오지만", "찾는 것이 줄어요",
    // the first birthday, which has no plural
    "1일째!", "1일째 생일",
    // the river rescue
    "구조", "돌려서 줄을 당겨요", "늦춰요!", "%s 구했어요!", "%s 건너편으로 갔어요",
    "줄이 끊어졌어요!", "고맙다고 과일을 줬어요!",
    // the league, the hall of fame and heirs
    "리그", "바위", "물", "전기", "풀", "독", "에스퍼", "불꽃", "땅", "신참", "견습생", "트레이너", "전문가", "마스터", "챔피언", "랭크: %s", "%s 리더",
    "Lv.%u부터", "도전", "%s: %s 등장!", "%s 배지 획득!", "배지를 모두 모았어요!", "%s 배지", "명예의 전당", "작별", "도망침", "놓아줌", "%u일 %s",
    "%u대", "%s에게 물려받음",
    // the settings page
    "설정",
  },
  // ---------------- NL ----------------
  {
    "Evolueert!", "Nom nom!", "Hij vindt het lekker!", "Hij heeft honger!", "Heeft een bad nodig!",
    "Uitgeput...", "Hij is verdrietig...", "Een beetje mollig...", "Hij is SHINY!!", "Hij is blij",
    "BEDANKT! Vaarwel", "Hij is weggelopen...", "Dag! Zwaait gedag...",
    "EI", "Legendarisch ei!?", "Zeldzaam ei!", "Tik op het ei...", "Het beweegt!", "Bijna zover!",
    "POKEDEX %u/151",
    "%s%s Lv.%u",
    "%s vrijlaten?", "JA", "NEE",
    "%u TREFFERS", "KRACHT +%u", "NIEUW RECORD!", "RECORD: %u", "SLA SNEL!",
    "SCORE: %u", "Zo leuk!", "+geluk",
    "DATUM & TIJD", "UUR", "MIN", "DAG", "MAAND", "JAAR", "veeg omhoog: annuleer", "Taal",
    "MEDAILLE!", "GEWELDIG!", "%u DAGEN OP RIJ!",
    "REEKS %u  best %u", "BAND", "FRUIT ???", "KERSEN", "BANAAN", "WATERMELOEN",
    "%s   LEEFTIJD %lud", "tik naam: hernoem",
    "GEVECHT", "ATK", "DEF", "SNL", "GEW", "KRACHT TRAINEN",
    "MEDAILLES %d/%d",
    "NAAM:",
    "ETEN", "PRET", "ENE", "HYG",
    "BEST %u",
    "VOORTGANG", "Lv.%u", "%u min tot Lv.%u", "EVOLUTIE", "Eindvorm",
    "Klaar om te evolueren!", "Alles >=40 om te evolueren",
    "Evolueert over %s", "Foutjes: %u",
    "SND AAN", "SND UIT",
    "EVOLUEER!", "%s wil je iets vertellen...", "%s voelt zich verlaten...",
    "Evolueren?", "Vorm houden", "Afscheid nemen?", "Vaarwel", "Samen blijven",
    "Kies je starter",
    "Geen sprites", "Zet ze op de SD",
    "Houd: stop",
    "Wordt slaperig...",
    "Goedemorgen!",
    "ZO MA DI WO DO VR ZA",
    "JAN FEB MRT APR MEI JUN JUL AUG SEP OKT NOV DEC",
    "w d m",
    "BACK-UP", "Back-up >", "NU OPSLAAN", "HERSTELLEN", "ZEKER?", "Geen kopie op de SD",
    "Opgeslagen!", "Mislukt (SD?)", "%s Lv.%u herstellen",
    "KALM", "SLAAPKOP", "VEELVRAAT", "SPEELS", "IJDEL", "Niets brengt hem van slag",
    "Slaapt lang en goed", "Heeft altijd honger", "Wil altijd spelen", "Houdt van schoon zijn",
    "Is er wat te eten?", "Laten we spelen!", "Wil in bad!",
    "Houdt van regen!", "Houdt niet van regen", "Wat koud!", "Sneeuw! Leuk!", "Donder! Eng...",
    "Houdt van bliksem!", "Lekker zonnetje!",
    "DAGBOEK", "Uitgekomen: %s", "Ge\211volueerd: %s", "Medaille: %s", "Balrecord: %u",
    "Zakrecord: %u", "Schildrecord: %u", "%u dagen op rij", "Dol op %s", "Versloeg %s",
    "Zijn eerste regen", "Zijn eerste sneeuw", "Zijn eerste onweer",
    "Een wilde %s!", "AANVAL", "VERDEDIG", "VLUCHT", "Super effectief!", "Niet erg effectief...",
    "%s verdedigt", "Gewonnen!", "Hij is uitgeput...", "Ontsnapt", "Te moe", "OVERWINNINGEN %u",
    "GEZIEN %u",
    "%u BLOKKEN", "DEF +%u", "Draai het schild!", "TRAINEN",
    "VECHT", "Voltreffer!", "Reeks: %u", "%s wil vechten!",
    "RACE", "FRUIT", "Draai aan de knop!", "Tik: springen", "START!", "Buiten adem!",
    "%s wint...", "%u.%u s", "BESTE %u.%u s", "Raak %s niet!", "Vang het fruit!", "SNELHEID +%u", "%s valt aan",
    "OPVOEDEN", "%s opvoeden?", "%s neemt afscheid",
    // stones, the expedition, the balloon, the microphone's reactions, birthdays
    "BALLON", "EXPEDITIE", "VUUR", "WATER", "DONDER", "BLAD", "MAAN", "TAS", "%s kan hem gebruiken",
    "Steen: vanaf Lv.%u", "%s gebruikt geen stenen", "Steen: over %s", "GEBRUIK STEEN", "Steen %s gebruiken?", "Welke steen?", "STEEN: %s!", "WEIDE",
    "STRAND", "BOS", "VULKAAN", "BERG", "SNEEUW", "Terug om %02u:%02u", "OP PAD!", "Moet eten en rusten",
    "Op expeditie", "Terug van %s!", "Geen steen deze keer", "steen %u%%", "steen zeker", "Gezien: %s", "Tik om door te gaan",
    "Hij hoorde je!", "Hij danst!", "+PLEZIER %u/%u", "Blaas de kaarsjes uit!", "%u dagen oud!",
    "Gefeliciteerd!", "+PLEZIER +BAND", "BLAZEN", "Blaas om te stijgen", "Expeditie: %s", "Werd %u dagen",
    // the expedition, called home early
    "TERUGROEPEN", "%s terugroepen?", "Nu terug, met minder", "van wat het vindt",
    // the first birthday, which has no plural
    "1 dag oud!", "Werd 1 dag",
    // the river rescue
    "REDDING", "Draai om aan het touw te trekken", "Laat vieren!", "%s is gered!", "%s haalde de overkant",
    "Het touw knapte!", "Een vrucht als dank!",
    // the league, the hall of fame and heirs
    "LIGA", "STEEN", "WATER", "ELEKTRISCH", "GRAS", "GIF", "PSYCHISCH", "VUUR", "GROND", "NIEUWELING", "LEERLING",
    "TRAINER", "EXPERT", "MEESTER", "KAMPIOEN", "Rang: %s", "Leider %s", "Vanaf Lv.%u", "UITDAGEN", "%s stuurt %s!",
    "%s-badge!", "Alle badges!", "%s-badge", "EREGALERIJ", "afscheid", "weggelopen", "vrijgelaten", "%ud  %s",
    "GEN %u", "Erft van %s",
    // the settings page
    "INSTELLINGEN",
  },
};

// Nombres de medalla en sus tres longitudes [idioma][medalla].
static const char *const MED_NAME[LANG_COUNT][MED_COUNT] = {
  { "Nv.10", "Nv.25", "Nv.50", "FRUTA", "RACHA 7", "VINCULO", "FORMA TOPE", "EN FORMA" },
  { "Lv.10", "Lv.25", "Lv.50", "FRUIT", "7 STREAK", "BOND", "TOP FORM", "IN SHAPE" },
  { "Niv.10", "Niv.25", "Niv.50", "FRUIT", "SERIE 7", "LIEN", "FORME MAX", "EN FORME" },
  { "Lv.10", "Lv.25", "Lv.50", "OBST", "7 SERIE", "BINDUNG", "ENDFORM", "FIT" },
  { "Lv.10", "Lv.25", "Lv.50", "FRUTTA", "SERIE 7", "LEGAME", "FORMA MAX", "IN FORMA" },
  { "Niv.10", "Niv.25", "Niv.50", "FRUTA", "SEQ 7", "LACO", "FORMA MAX", "EM FORMA" },
  { "Lv.10", "Lv.25", "Lv.50", "くだもの", "7にち", "なかよし", "さいしゅう", "げんき" },
  { "Lv.10", "Lv.25", "Lv.50", "과일", "연속 7일", "유대", "최고 컨디션", "건강함" },
  { "Lv.10", "Lv.25", "Lv.50", "FRUIT", "7 DAGEN", "BAND", "TOPVORM", "FIT" },
};
static const char *const MED_LBL[LANG_COUNT][MED_COUNT] = {
  { "Nv10", "Nv25", "Nv50", "FRUTA", "7DIAS", "VINC", "TOPE", "SANO" },
  { "Lv10", "Lv25", "Lv50", "FRUIT", "7DAYS", "BOND", "TOP", "FIT" },
  { "Niv10", "Niv25", "Niv50", "FRUIT", "7JRS", "LIEN", "MAX", "FORME" },
  { "Lv10", "Lv25", "Lv50", "OBST", "7TAGE", "BND", "END", "FIT" },
  { "Lv10", "Lv25", "Lv50", "FRUTTA", "7GG", "LEG", "MAX", "FIT" },
  { "Niv10", "Niv25", "Niv50", "FRUTA", "7DIAS", "LACO", "MAX", "FIT" },
  { "Lv10", "Lv25", "Lv50", "くだもの", "7にち", "なかよし", "しんか", "げんき" },
  { "Lv10", "Lv25", "Lv50", "과일", "7일", "유대", "최고", "건강" },
  { "Lv10", "Lv25", "Lv50", "FRUIT", "7DAG", "BAND", "TOP", "FIT" },
};
static const char *const MED_DSC[LANG_COUNT][MED_COUNT] = {
  { "NIVEL 10", "NIVEL 25", "NIVEL 50", "SU FAVORITA",
    "RACHA 7 DIAS", "VINCULO MAX", "FORMA FINAL", "EN FORMA" },
  { "LEVEL 10", "LEVEL 25", "LEVEL 50", "FAVE FRUIT",
    "7 DAY STREAK", "MAX BOND", "FINAL FORM", "IN SHAPE" },
  { "NIVEAU 10", "NIVEAU 25", "NIVEAU 50", "FRUIT CHERI",
    "SERIE 7 JOURS", "LIEN MAX", "FORME FINALE", "EN FORME" },
  { "LEVEL 10", "LEVEL 25", "LEVEL 50", "LIEBLINGSOBST",
    "7 TAGE SERIE", "MAX BINDUNG", "ENDFORM", "FIT" },
  { "LIVELLO 10", "LIVELLO 25", "LIVELLO 50", "FRUTTO TOP",
    "SERIE 7 GIORNI", "LEGAME MAX", "FORMA FINALE", "IN FORMA" },
  { "NIVEL 10", "NIVEL 25", "NIVEL 50", "SUA FAVORITA",
    "SEQ 7 DIAS", "LACO MAX", "FORMA FINAL", "EM FORMA" },
  { "レベル 10", "レベル 25", "レベル 50", "すきな くだもの",
    "7にち れんぞく", "なかよし MAX", "さいしゅうしんか", "げんきいっぱい" },
  { "레벨 10", "레벨 25", "레벨 50", "좋아하는 과일",
    "연속 7일", "유대감 최대", "최종 진화", "건강함" },
  { "LEVEL 10", "LEVEL 25", "LEVEL 50", "FAVORIET",
    "7 DAGEN OP RIJ", "MAX BAND", "EINDVORM", "IN VORM" },
};

const char *T(StrId id) { return STRINGS[gLang][id]; }
const char *medalName(int i)  { return MED_NAME[gLang][i]; }
const char *medalLabel(int i) { return MED_LBL[gLang][i]; }
const char *medalDesc(int i)  { return MED_DSC[gLang][i]; }

bool listItem(StrId id, int n, char *out, size_t cap) {
  if (!cap) return false;
  out[0] = 0;
  const char *s = T(id);
  for (int i = 0; i < n && *s; i++) {  // skip n words
    while (*s && *s != ' ') s++;
    while (*s == ' ') s++;
  }
  size_t len = 0;
  while (s[len] && s[len] != ' ') len++;
  if (!len || len >= cap) return false;
  memcpy(out, s, len);
  out[len] = 0;
  return true;
}

void dateLabel(char *out, size_t cap, int wday, int mon, int day) {
  if (!cap) return;
  size_t o = 0;
  for (const char *f = T(S_DATE_FMT); *f && o + 1 < cap; f++) {
    char part[16];
    if (wday < 0 && (*f == 'w' || *f == '(' || *f == ')')) {
      continue;  // no weekday: it goes with its brackets
    } else if (wday < 0 && *f == ' ' && (o == 0 || out[o - 1] == ' ')) {
      continue;  // nor the space that was before or after it
    } else if (*f == 'w' && listItem(S_WEEKDAYS, wday, part, sizeof(part))) {
    } else if (*f == 'm' && listItem(S_MONTHS, mon - 1, part, sizeof(part))) {
    } else if (*f == 'd') {
      snprintf(part, sizeof(part), "%d", day);
    } else {
      part[0] = *f;
      part[1] = 0;
    }
    for (const char *p = part; *p && o + 1 < cap; p++) out[o++] = *p;
  }
  while (wday < 0 && o > 0 && out[o - 1] == ' ') o--;
  out[o] = 0;
}

void loadLang() {
  Preferences p;
  p.begin("tamapoke", true);  // solo lectura
  uint8_t v = p.getUChar("lang", LANG_DEFAULT);
  p.end();
  gLang = (v < LANG_COUNT) ? (Lang)v : LANG_DEFAULT;
}

void setLang(Lang l) {
  if (l >= LANG_COUNT) return;
  gLang = l;
  Preferences p;
  p.begin("tamapoke", false);
  p.putUChar("lang", (uint8_t)l);
  p.end();
}
