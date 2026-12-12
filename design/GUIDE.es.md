# TamaPoke en el P4 Knob: guía de juego

**Español** · [English](GUIDE.md)

TamaPoke es una mascota virtual: crías un Pokémon desde el huevo, lo cuidas cada día, juega contigo, entrena, combate y, cuando llega al final de su vida, se despide y deja un huevo nuevo. Esta guía explica cómo se juega en la Waveshare ESP32-P4-Knob-Touch-AMOLED-1.75, la placa redonda con rueda.

Todas las imágenes son capturas de la pantalla real de 466x466 con el firmware actual y la placa en español. Las escenas que no se pueden provocar sin cambiar la partida (una expedición, una evolución, los finales, el huevo, el baño, los entrenamientos, un combate, un cumpleaños, una palmada, el salón de la fama y las insignias) se prepararon solo en memoria para poder capturarlas. Los números exactos de cada regla están en el [manual del README](../README.md#game-manual-the-actual-numbers), en inglés, y cómo está hecha cada parte, en [PORTING.md](../PORTING.md).

## Contenido

1. [Primeros pasos](#1-primeros-pasos)
2. [Controles](#2-controles)
3. [Cuidarlo cada día](#3-cuidarlo-cada-día)
4. [Minijuegos](#4-minijuegos)
5. [Entrenar y combatir](#5-entrenar-y-combatir)
6. [La liga](#6-la-liga)
7. [Expediciones](#7-expediciones)
8. [Crecer y evolucionar](#8-crecer-y-evolucionar)
9. [Piedras evolutivas](#9-piedras-evolutivas)
10. [Te oye](#10-te-oye)
11. [La ficha](#11-la-ficha)
12. [Pokédex](#12-pokédex)
13. [Ajustes y la placa](#13-ajustes-y-la-placa)
14. [Finales y herencia](#14-finales-y-herencia)
15. [Preguntas frecuentes](#15-preguntas-frecuentes)
16. [Glosario](#16-glosario)

## 1. Primeros pasos

La primera vez eliges tu Pokémon inicial: Bulbasaur, Charmander o Squirtle. Llega como huevo; tócalo tres veces para que eclosione, o espera y lo hará solo. A partir de ahí la partida sigue el reloj real: un minuto en la placa es un minuto de verdad, y el pet sube un nivel cada hora.

Para el primer día basta con esto:

- Mira las cuatro barras bajo la escena y rellena la que esté más baja: comida, un juego, la cama o un baño.
- Acarícialo tocándolo. Sube su felicidad y el vínculo contigo.
- Cuídalo al menos una vez cada día real para empezar una racha, la llama que sale junto a la batería.
- No dejes que ninguna barra llegue a 10. Cada vez que pasa cuenta como un descuido y retrasa su evolución.
- Por la noche, acuéstalo. Se levanta solo por la mañana.

Lo demás (juegos, combates, expediciones, la liga) se va abriendo a medida que crece, y lo explican las secciones siguientes.

<table>
<tr>
<td valign="top" width="256"><img src="img/es/starter.png" width="240" alt="Elegir inicial"><br><b>Elegir inicial</b><br>Solo la primera vez. Si la tarjeta microSD tiene una copia de seguridad, debajo sale también un botón para recuperarla.</td>
<td valign="top" width="256"><img src="img/es/egg.png" width="240" alt="El huevo"><br><b>El huevo</b><br>Tócalo tres veces para que eclosione. Cada toque lo agrieta un poco más.</td>
</tr>
</table>

## 2. Controles

La placa tiene una pantalla táctil redonda, una rueda que gira a clics alrededor de ella y dos botones: el de encendido y BOOT.

Desde la escena principal, cada gesto lleva a un sitio:

| Gesto en la escena | Qué abre |
| --- | --- |
| Deslizar hacia arriba | La ficha del pet: perfil, combate, medallas, progreso, mochila, liga, salón de la fama y diario. |
| Deslizar hacia abajo | Los ajustes: sonido, vibración, brillo, idioma, fecha y hora, copia de seguridad. |
| Deslizar hacia un lado | La Pokédex. |
| Tocar al Pokémon | Una caricia: un corazón, algo de felicidad y vínculo. |
| Mantener pulsado al Pokémon 3 s | Pregunta si quieres soltarlo (ver [Finales](#14-finales-y-herencia)). |
| Tocar un Pokémon salvaje que pasa | Un combate (ver [Entrenar y combatir](#5-entrenar-y-combatir)). |

En los menús y pantallas con varias opciones, la rueda resalta una en naranja y un toque en cualquier sitio fuera de los botones la elige. También puedes tocar directamente la opción que quieras. Las pantallas que se superponen (la ficha, la Pokédex, los ajustes, la expedición) se cierran con la ✕ redonda de abajo.

| Botón | Qué hace |
| --- | --- |
| Encendido, pulsación corta | Enciende o apaga la pantalla. |
| Encendido, mantener 4 s | Apaga la placa. El reloj sigue en marcha y el pet envejece mientras tanto, hasta dos semanas. |
| Encendido, tres pulsaciones rápidas | Bloquea la pantalla para que no reciba toques en el bolsillo. Repite para desbloquear. |
| BOOT | Silencia el sonido. |

Si nadie toca la placa en 90 segundos, la escena pasa al reloj de mesa: la hora en grande sobre fondo negro y el pet pequeño. Con batería, la pantalla se apaga a los 5 minutos y la placa se duerme hasta que la tocas, giras la rueda o pulsas un botón.

<table>
<tr>
<td valign="top" width="256"><img src="img/es/desk_clock.png" width="240" alt="Reloj de mesa"><br><b>Reloj de mesa</b><br>La hora, la fecha y el pet. En la AMOLED el negro es luz apagada, así que puede quedarse encendido en la mesa.</td>
</tr>
</table>

## 3. Cuidarlo cada día

Arriba de la escena salen su nombre, su nivel y una línea que dice qué quiere o cómo se siente. Debajo están las cuatro barras, de 0 a 100, y los cuatro botones de cuidado. El cielo sigue la hora real y el tiempo de su bioma, y cada pet tiene un tiempo que le gusta y otro que no.

| Barra | Qué la baja | Cómo se recupera |
| --- | --- | --- |
| COM (comida) | Pasa el tiempo; también los juegos y combates. | Botón de las cerezas: cualquier fruta, más si es su favorita. |
| FEL (felicidad) | Pasa el tiempo, y baja más deprisa con hambre o sucio. | Juegos, caricias, su fruta favorita, la piruleta, la música. |
| ENE (energía) | Pasa el tiempo, juegos y entrenamiento; el sobrepeso la gasta más. | Dormir. |
| LIM (limpieza) | Pasa el tiempo, y mucho más con cacas en pantalla. | Botón de la bañera. |

Mientras duerme, las barras bajan unas cuatro veces más despacio y no pasan de un mínimo, así que puedes dejarlo durmiendo por la noche sin preocuparte.

Los cuatro botones, de izquierda a derecha:

- Cerezas: abre la comida. Hay cerezas, plátano y sandía; una de las tres es su fruta favorita secreta, que llena más, le alegra y queda apuntada en su perfil cuando la descubres. La piruleta le da felicidad pero engorda, y con mucho peso se cansa antes.
- Mando: abre el menú de juegos, con los cinco minijuegos y la expedición. Cada juego muestra su récord bajo la copa. El menú se cierra solo a los 6 segundos.
- Cama: lo acuesta. La pantalla se oscurece, recupera energía y el botón pasa a ser un sol, que lo despierta. Si lo acuestas de noche, se levanta solo entre las 7:00 y las 11:00 cuando ha descansado.
- Bañera: lo baña en una bañera con espuma, quita las cacas y deja LIM al máximo.

Una barra que llega a 10 o menos cuenta como descuido (como mucho uno cada media hora). Cada descuido de la etapa actual retrasa su evolución medio día y enfría el vínculo. Si las cuatro barras se quedan a 0 durante una hora, puede escaparse (ver [Finales](#14-finales-y-herencia)).

La racha cuenta los días reales seguidos en que lo has cuidado al menos una vez; saltarte un día la rompe. Es tuya, no del pet, así que sigue de un pet al siguiente. La racha y el vínculo mejoran las probabilidades del siguiente huevo.

<table>
<tr>
<td valign="top" width="256"><img src="img/es/main.png" width="240" alt="La escena"><br><b>La escena</b><br>Nombre, nivel y lo que quiere arriba; las cuatro barras y los botones de comer, jugar, dormir y bañar abajo. La llama junto a la batería es la racha.</td>
<td valign="top" width="256"><img src="img/es/feed.png" width="240" alt="Comida"><br><b>Comida</b><br>Tres frutas y una piruleta. Toca una, o márcala con la rueda y toca fuera del menú.</td>
<td valign="top" width="256"><img src="img/es/gamemenu.png" width="240" alt="Menú de juegos"><br><b>Menú de juegos</b><br>Los cinco juegos con su récord, y la expedición abajo.</td>
</tr>
<tr>
<td valign="top" width="256"><img src="img/es/asleep.png" width="240" alt="Dormido"><br><b>Dormido</b><br>La escena se oscurece y solo queda el sol, que lo despierta.</td>
<td valign="top" width="256"><img src="img/es/bath.png" width="240" alt="El baño"><br><b>El baño</b><br>Una bañera sube del suelo y una esponja lo frota durante unos segundos. Al terminar, las cacas desaparecen y LIM queda al máximo.</td>
</tr>
</table>

## 4. Minijuegos

Los cinco juegos se abren desde el botón del mando y solo con el pet despierto. No piden un mínimo de energía, pero cada partida lo cansa y le da algo de hambre. A cambio le da felicidad (más cuanto mejor juegue), entrena una estadística, quema algo de peso, sube el vínculo y cuenta como cuidado del día para la racha.

Una buena partida da además una piedra evolutiva al azar, de las que tengas menos de nueve, una vez por juego y día. Cada juego guarda su récord, que sale en el menú. Al terminar, la pantalla muestra el resultado unos segundos. Para abandonar una partida, toca la parte de arriba de la pantalla: termina sin resultado y sin premio.

| Juego | Cómo se juega | Controles | Piedra y récord | Entrena |
| --- | --- | --- | --- | --- |
| <img src="img/es/race.png" width="160" alt="Carrera"><br>Carrera | Una carrera en línea recta contra un rival de cualquier bioma, que corre por el carril de atrás. Tras la cuenta 3-2-1 eliges la marcha con la rueda: hay seis, se ven como barras en el cielo y la velocidad se mantiene sin seguir girando. La marcha 4 basta para ganar a un rival igualado. Las marchas 5 y 6 son la zona roja: corren más, pero lo calientan, y si la barra de calor se llena se queda sin aliento en marcha 2 hasta que se enfría. En su carril hay piedras y charcos. Salta tanto como le lleva la velocidad, así que los charcos piden marcha 4 o más; si no supera un obstáculo, tropieza y vuelve a marcha 1. | Rueda: cambiar de marcha.<br>Toque: saltar. | Piedra: ganar la carrera.<br>Récord: la victoria más rápida. | VEL |
| <img src="img/es/mole.png" width="160" alt="Diglett"><br>Diglett | Durante 30 segundos asoman Diglett por ocho agujeros, cada vez más deprisa y hasta tres a la vez. Cada uno que tocas vale un punto, y dos a partir de cinco seguidos. Si uno se esconde sin que lo toques, la racha vuelve a empezar. El Diglett dorado vale tres puntos. Voltorb resta tres: déjalo en paz. | Toque. | Piedra: 25 puntos.<br>Récord: la mejor puntuación. | VEL |
| <img src="img/es/fruit.png" width="160" alt="Frutas"><br>Frutas | Caen cerezas, plátanos y sandías, y alguna piruleta, al alcance del pet. Cada fruta que coge vale un punto y la piruleta tres. Hay tres vidas (los corazones): pierdes una si una fruta llega al suelo o si coge una piedra. Con el tiempo caen más deprisa y con más piedras. Por cada cuatro frutas gana un punto de comida, hasta 15. | Rueda o arrastrar el dedo para moverlo. | Piedra: 20 puntos.<br>Récord: la mejor puntuación. | VEL y algo de COM |
| <img src="img/es/balloon.png" width="160" alt="Globo"><br>Globo | El pet cuelga de un globo. Soplar a la placa lo eleva, tanto más cuanto más fuerte soplas, y si paras baja. La barra muestra la fuerza del soplido. Desde la derecha llegan estrellas y pájaros durante 45 segundos, cada vez más deprisa y con más pájaros. Cada estrella vale un punto y cada pájaro quita una de las tres vidas. El juego no hace ruido, porque los micrófonos lo tomarían por un soplido; la vibración marca cada golpe. | Soplar a la placa. | Piedra: 10 estrellas.<br>Récord: la mejor puntuación. | DEF |
| <img src="img/es/rescue.png" width="160" alt="Rescate"><br>Rescate | Un Pokémon salvaje del bioma se ha quedado atrapado en la corriente de un río, a 10 metros, y tu pet lo trae desde la orilla con una cuerda. Cada clic de la rueda hacia la derecha recoge cuerda y la tensa; hacia la izquierda la suelta. Si esperas, la cuerda pierde tensión sola. La corriente lo aleja poco a poco y cada pocos segundos da un tirón: la placa vibra, parpadea "Afloja!" y recoger tensa la cuerda tres veces más. Con la barra de tensión en rojo, deja de recoger; si llega al final, la cuerda se rompe. Si el Pokémon llega a 20 metros, sale por la otra orilla y se escapa. El número de la pantalla es la distancia. | Rueda: derecha recoge, izquierda suelta. | Piedra: rescatarlo.<br>Récord: el rescate más rápido. Además cuenta como visto en la Pokédex y deja 10 de comida. | FUE |

## 5. Entrenar y combatir

Cada pet tiene tres estadísticas de combate: FUE (fuerza, el ataque), DEF (defensa) y VEL (velocidad, que decide quién golpea primero). Salen de la especie, de sus genes, de su nivel y de lo que lo entrenes, que llega hasta 100 en cada una. Están en la página Combate de la ficha.

| Cómo entrenar | Qué hay que hacer | Entrena |
| --- | --- | --- |
| Saco | Ficha, página Combate, botón FUE. Tienes 10 segundos para golpear el saco tocando la pantalla lo más rápido que puedas. Cada cuatro golpes suman un punto (tres si es glotón), hasta 18 por sesión. El botón "Mantén: salir" termina antes si lo mantienes pulsado. Cansa. | FUE |
| Escudo | Ficha, página Combate, botón DEF. Una marca en el borde avisa de dónde va a salir la siguiente piedra; mueve el escudo hacia allí con la rueda o con el dedo. Las piedras van cada vez más deprisa y el escudo se estrecha un poco. Cuando pasan tres, se acaba. Cada cuatro paradas suman un punto, hasta 18. Tocar arriba abandona sin entrenar. | DEF |
| Buen cuidado | Cada 12 horas seguidas con todas las barras en 40 o más suman un punto (9 horas si es tranquilo). | DEF |
| Minijuegos | Carrera, Diglett y frutas entrenan VEL; el globo, DEF; el rescate, FUE. | Según el juego |
| Combates | Cada victoria suma uno a cada estadística y dos más a la que mejor usó. | Las tres |

### Combates

Hay tres tipos de combate y todos funcionan igual: en cada turno eliges ATACAR, PROTEGER o HUIR, tocando el botón o con la rueda y un toque.

- Proteger va siempre primero, reduce a una cuarta parte el golpe que recibes y hace que tu siguiente ataque sea la mitad más fuerte.
- El daño depende del ataque de uno contra la defensa del otro. Cada nivel de diferencia lo cambia un poco (un treintavo por nivel, entre la mitad y el doble).
- El tipo también cuenta: un ataque eficaz hace la mitad más y uno poco eficaz, tres cuartas partes.
- Uno de cada dieciséis golpes es crítico.
- Cada combate cansa (8 de energía y 4 de comida). Ganar entrena, da felicidad y algo de vínculo. Ganes, pierdas o huyas, la especie rival queda como vista en la Pokédex.

Los tres tipos:

- Salvajes. Mientras miras la escena, si el pet está contento y tiene energía de sobra, de vez en cuando entra un Pokémon salvaje de su bioma y se queda unos 45 segundos. Tócalo para luchar. Su nivel ronda el tuyo (del 85 % al 115 %). Después de que se vaya no viene otro en 8 minutos.
- Práctica. En la página Combate de la ficha, LUCHAR empieza un combate en el momento contra un rival de cualquier bioma. Cada victoria seguida sube el nivel del siguiente rival; perder o huir corta la racha.
- La liga, en la sección siguiente.

LUCHAR y RETAR salen en gris cuando el pet no puede combatir: si duerme o si tiene menos de 20 de energía.

<table>
<tr>
<td valign="top" width="256"><img src="img/es/card_battle.png" width="240" alt="Página Combate"><br><b>Página Combate</b><br>FUE, DEF, VEL y peso. Debajo, los botones para entrenar FUE (el saco) y DEF (el escudo), y LUCHAR para un combate de práctica, con las victorias seguidas encima.</td>
<td valign="top" width="256"><img src="img/es/sack.png" width="240" alt="El saco"><br><b>El saco</b><br>Los golpes de la sesión y la barra de tiempo. Mantén el botón de abajo para salir antes.</td>
<td valign="top" width="256"><img src="img/es/shield.png" width="240" alt="El escudo"><br><b>El escudo</b><br>El arco azul es el escudo y la piedra viene hacia el pet. Arriba, las paradas; abajo, las vidas.</td>
</tr>
<tr>
<td valign="top" width="256"><img src="img/es/wild.png" width="240" alt="Un salvaje de visita"><br><b>Un salvaje de visita</b><br>Aparece junto a tu pet con su nombre arriba. Tócalo para luchar.</td>
<td valign="top" width="256"><img src="img/es/battle.png" width="240" alt="Un combate"><br><b>Un combate</b><br>El nivel y la vida de cada uno, y los tres botones del turno.</td>
</tr>
</table>

## 6. La liga

En la página Liga de la ficha hay ocho líderes, uno por tipo, que se vencen en orden. Cada uno acepta el reto a partir de un nivel y saca un Pokémon de ese mismo nivel, así que un pet que acaba de llegar tiene un combate igualado, y cada nivel de más le da ventaja aunque el tipo le vaya en contra.

| # | Tipo | Desde nivel | Pokémon |
| --- | --- | --- | --- |
| 1 | Roca | 10 | Omastar |
| 2 | Agua | 18 | Gyarados |
| 3 | Eléctrico | 26 | Jolteon |
| 4 | Planta | 34 | Exeggutor |
| 5 | Veneno | 42 | Muk |
| 6 | Psíquico | 50 | Hypno |
| 7 | Fuego | 58 | Ninetales |
| 8 | Tierra | 66 | Marowak |

RETAR empieza el combate si el pet tiene el nivel, al menos 20 de energía, está despierto y en casa. Ganar da la insignia del tipo, 20 de felicidad, 5 de vínculo y una línea en el diario. Perder no cuesta nada aparte del cansancio del combate, y puedes volver a intentarlo.

Las insignias son tuyas, no del pet, así que se conservan de un pet a otro. Tu rango sube cada dos insignias, desde NOVATO, y llega a CAMPEON con las ocho.

<table>
<tr>
<td valign="top" width="256"><img src="img/es/card_league.png" width="240" alt="Página Liga"><br><b>Página Liga</b><br>Tu rango, las ocho insignias (rellenas las ganadas, con aro la siguiente) y el siguiente líder con su nivel y el botón RETAR.</td>
</tr>
</table>

## 7. Expediciones

Una expedición manda al pet de viaje a uno de los seis biomas durante unas horas. Vuelve con piedras, con especies vistas para la Pokédex y con algo de velocidad entrenada, pero cansado y con hambre.

Para mandarlo:

1. Abre el menú de juegos y toca EXPEDICION.
2. Elige el lugar con las flechas.
3. Elige las horas con − y +, de 1 a 24. Empieza en 3. La rueda cambia lo último que tocaste: las horas al abrir, o el lugar si tocas su ventana.
4. La línea de abajo dice a qué hora volverá y su probabilidad de piedra. Toca EN MARCHA! para mandarlo, o la ✕ para salir sin mandarlo.

Necesita al menos 50 de energía y 40 de comida; si no, la pantalla lo avisa. Lo que trae crece por tramos:

| Horas | Piedra | Especies vistas | VEL | Energía | Comida |
| --- | --- | --- | --- | --- | --- |
| 1-2 | 30 % | 1 | +1 | −20 | −15 |
| 3-7 | 70 % | 2 | +3 | −30 | −25 |
| 8-24 | segura | 3 | +6 | −40 | −35 |

Mientras está fuera, la escena muestra un cartel con adónde fue y cuándo vuelve, y el borde se llena según pasa el tiempo. Sus barras no bajan, no se puede hacer nada con él y no aparecen salvajes. Vuelve a su hora aunque la placa esté apagada.

Si lo echas de menos, HACER VOLVER (y luego SI) lo trae en el acto con la parte proporcional del viaje: de la probabilidad de piedra, de las especies, del entrenamiento, del cansancio y del hambre. Si lo llamas nada más salir, no trae nada y no le cuesta nada. Al volver, una tarjeta muestra lo que ha traído hasta que la tocas.

<table>
<tr>
<td valign="top" width="256"><img src="img/es/trip.png" width="240" alt="Salida"><br><b>Salida</b><br>El lugar con sus flechas, las horas con − y +, la hora de vuelta y la probabilidad de piedra.</td>
<td valign="top" width="256"><img src="img/es/away.png" width="240" alt="Fuera"><br><b>Fuera</b><br>El cartel, el borde que se llena y HACER VOLVER en lugar de los botones.</td>
<td valign="top" width="256"><img src="img/es/recall.png" width="240" alt="Hacerlo volver"><br><b>Hacerlo volver</b><br>Pregunta antes: si vuelve ya, trae menos.</td>
</tr>
<tr>
<td valign="top" width="256"><img src="img/es/trip_report.png" width="240" alt="De vuelta"><br><b>De vuelta</b><br>El lugar, la piedra, la especie vista y la VEL entrenada.</td>
</tr>
</table>

## 8. Crecer y evolucionar

El nivel sube solo, uno por hora, y sirve para la liga y los combates. La evolución, en cambio, depende del tiempo que lleva en su forma actual:

1. Cada forma dura al menos 3 días de juego.
2. Cada descuido en esa etapa añade medio día, hasta 3 días más.
3. Cumplido el tiempo, necesita todas las barras en 40 o más.

Entonces aparece un botón rojo EVOLUCIONAR; tócalo para ver la evolución. Nunca evoluciona sin que lo veas. Si prefieres que siga pequeño, puedes mantener su forma y volverá a preguntarte un día después. El último día antes de poder evolucionar brilla de vez en cuando y la página Progreso muestra el tiempo que le falta en naranja.

Una línea de tres formas dura unos 9 días: 3 de pequeño, 3 de mediano y 3 en su forma final antes de la despedida. Eevee evoluciona hacia la forma que te falte por criar, y las especies que usan piedra pueden evolucionar antes con ella (ver la sección siguiente).

<table>
<tr>
<td valign="top" width="256"><img src="img/es/evolve.png" width="240" alt="Lista para evolucionar"><br><b>Lista para evolucionar</b><br>El botón rojo sale en la escena. Tócalo para ver la evolución o para mantener su forma.</td>
</tr>
</table>

Al llegar a ciertos hitos gana medallas, que se ven en la ficha: nivel 10, 25 y 50, descubrir su fruta favorita, una racha de 7 días, el vínculo máximo, llegar a su forma final y estar en forma (peso 0 y sin descuidos).

<table>
<tr>
<td valign="top" width="256"><img src="img/es/card_progress.png" width="240" alt="Página Progreso"><br><b>Página Progreso</b><br>Minutos para el siguiente nivel, cuánto falta para que pueda evolucionar y los descuidos de esta etapa.</td>
<td valign="top" width="256"><img src="img/es/card_medals.png" width="240" alt="Página Medallas"><br><b>Página Medallas</b><br>Las ocho medallas; en verde las que ya tiene.</td>
</tr>
</table>

## 9. Piedras evolutivas

Hay cinco piedras: fuego, agua, trueno, hoja y lunar. Se ganan con una buena partida en los minijuegos (una por juego y día) y en las expediciones, y se guardan en la mochila, hasta nueve de cada. Las piedras son tuyas y pasan al siguiente pet.

Solo las usan las especies que evolucionan con piedra en los juegos de Pokémon:

| Piedra | Especies |
| --- | --- |
| Trueno | Pikachu, Eevee (a Jolteon) |
| Fuego | Vulpix, Growlithe, Eevee (a Flareon) |
| Agua | Poliwhirl, Shellder, Staryu, Eevee (a Vaporeon) |
| Hoja | Gloom, Weepinbell, Exeggcute |
| Lunar | Nidorina, Nidorino, Clefairy, Jigglypuff |

Con una piedra que le sirva, el botón USAR PIEDRA aparece donde sale el de evolucionar a mitad de su etapa (día y medio, más medio día por descuido), desde el nivel 16 y con todas las barras en 40 o más. Eevee pregunta cuál usar. La piedra se gasta al evolucionar. Sin piedra, estas especies evolucionan igualmente al acabar la etapa, como las demás.

La mochila dice en cada momento qué necesita tu pet: cuándo podrá usar su piedra o, si su especie no usa piedras, que no las necesita.

<table>
<tr>
<td valign="top" width="256"><img src="img/es/card_bag.png" width="240" alt="La mochila"><br><b>La mochila</b><br>Cuántas piedras tienes de cada una. La que usa su especie sale en verde.</td>
<td valign="top" width="256"><img src="img/es/stone_button.png" width="240" alt="Usar una piedra"><br><b>Usar una piedra</b><br>El botón aparece en la escena cuando se cumplen las condiciones.</td>
<td valign="top" width="256"><img src="img/es/stone_pick.png" width="240" alt="Eevee elige"><br><b>Eevee elige</b><br>Agua, trueno o fuego. Las que no tienes salen en gris.</td>
</tr>
</table>

## 10. Te oye

La placa tiene micrófonos y el pet reacciona a algunos sonidos. Solo escucha con la pantalla encendida, en la escena principal, despierto y en casa (y en el juego del globo). No hace caso de sus propios sonidos, de la vibración ni del ruido justo después de girar la rueda o tocar la pantalla.

| Sonido | Qué hace |
| --- | --- |
| Dos palmadas seguidas | Levanta la vista con corazones y un "!". A veces le da felicidad. Una sola palmada, un golpe en la mesa u otros ruidos secos no lo activan. |
| Música cerca, unos 5 segundos | Baila bajo luces de colores. Le da felicidad hasta 5 veces al día. Algunas músicas, como el heavy metal, pueden tardar hasta 10 segundos. Una conversación o la tele no lo hacen bailar. |
| Soplar el día de su cumpleaños | Cada día de vida trae una tarta con una vela por día, hasta cinco. Sopla a la placa para apagarlas: felicidad, vínculo y una línea en el diario. |

<table>
<tr>
<td valign="top" width="256"><img src="img/es/clap.png" width="240" alt="Doble palmada"><br><b>Doble palmada</b><br>Corazones, un bocadillo con "!" y ondas de sonido.</td>
<td valign="top" width="256"><img src="img/es/dance.png" width="240" alt="Música"><br><b>Música</b><br>Baila; el contador muestra cuántas veces le ha dado felicidad hoy.</td>
<td valign="top" width="256"><img src="img/es/birthday.png" width="240" alt="Su cumpleaños"><br><b>Su cumpleaños</b><br>La tarta, con una vela por cada día de vida.</td>
</tr>
<tr>
<td valign="top" width="256"><img src="img/es/birthday_done.png" width="240" alt="Velas apagadas"><br><b>Velas apagadas</b><br>Confeti, felicidad y vínculo.</td>
</tr>
</table>

## 11. La ficha

Desliza hacia arriba desde la escena para abrir la ficha. Para pasar de página, desliza o toca los lados; los puntos de abajo indican en qué página estás. Se cierra con la ✕, con un toque en el centro o deslizando hacia arriba.

| Página | Qué muestra | Dónde se explica |
| --- | --- | --- |
| Perfil | Racha, vínculo, fruta favorita (cuando la descubres), edad, carácter y generación. Toca el nombre para cambiarlo. | Aquí |
| Combate | FUE, DEF, VEL, peso y los botones de entrenar y LUCHAR. | [Entrenar y combatir](#5-entrenar-y-combatir) |
| Medallas | Las ocho medallas. | [Crecer y evolucionar](#8-crecer-y-evolucionar) |
| Progreso | Siguiente nivel, tiempo para evolucionar y descuidos. | [Crecer y evolucionar](#8-crecer-y-evolucionar) |
| Mochila | Tus piedras y qué necesita tu pet. | [Piedras evolutivas](#9-piedras-evolutivas) |
| Liga | Rango, insignias y siguiente líder. | [La liga](#6-la-liga) |
| Salón de la fama | Los últimos 8 pets que se fueron. | [Finales y herencia](#14-finales-y-herencia) |
| Diario | Los últimos momentos con su fecha. | Aquí |

<table>
<tr>
<td valign="top" width="256"><img src="img/es/card_profile.png" width="240" alt="Perfil"><br><b>Perfil</b><br>Racha, vínculo, fruta favorita, edad y carácter. Toca el nombre para cambiarlo.</td>
<td valign="top" width="256"><img src="img/es/card_fame.png" width="240" alt="Salón de la fama"><br><b>Salón de la fama</b><br>Los pets que se fueron, el más reciente primero, con su nivel, sus días, cómo terminaron y su generación.</td>
<td valign="top" width="256"><img src="img/es/card_diary.png" width="240" alt="Diario"><br><b>Diario</b><br>Eclosiones, evoluciones, medallas, récords y victorias, con su fecha, lo más reciente primero.</td>
</tr>
</table>

## 12. Pokédex

Desliza hacia un lado desde la escena. Están los 151 Pokémon de la primera generación y sus versiones shiny, en diez páginas que pasas deslizando o con la rueda.

Las especies que has criado salen en color; las que has visto en libertad (en combates, expediciones o rescates), con un punto azul, y el resto como sombras. El contador VISTOS suma las dos. Toca una para verla en grande: animada si la conoces, con su bioma, en qué evoluciona y sus estadísticas base. En una especie criada o vista, CUIDAR la trae de vuelta: tras confirmar, el pet actual se va como si lo soltaras y llega un huevo de esa especie.

<table>
<tr>
<td valign="top" width="256"><img src="img/es/dex.png" width="240" alt="La cuadrícula"><br><b>La cuadrícula</b><br>Criadas en color, vistas con un punto azul, el resto como sombras.</td>
<td valign="top" width="256"><img src="img/es/dex_detail.png" width="240" alt="Una especie"><br><b>Una especie</b><br>Su bioma, su evolución y sus estadísticas base. La ✕ vuelve a la cuadrícula.</td>
</tr>
</table>

## 13. Ajustes y la placa

Desliza hacia abajo desde la escena para abrir los ajustes.

- Las cuatro casillas de arriba son sonido, vibración, brillo e idioma. Cada toque pasa al siguiente nivel (tres niveles o apagado, que se ven como barras), y el idioma recorre los nueve disponibles. Se aplican al momento.
- FECHA Y HORA abre su propia pantalla. Toca horas, minutos, día, mes o año y cámbialo con − y + o con la rueda. OK guarda y la ✕ descarta. Corregir la fecha no rompe la racha ni hace envejecer al pet.
- Copia de seguridad guarda la partida en la tarjeta microSD con COPIAR AHORA, y la recupera con RESTAURAR, que pide un segundo toque para confirmar. La placa hace además una copia al día mientras la pantalla está atenuada, y si un día se borra, te ofrece recuperarla en la primera pantalla.

La rueda también funciona aquí: resalta una casilla o una fila y un toque fuera de ellas la elige.

Para volver al launcher y abrir otra app, apaga y enciende la placa: el launcher pregunta qué abrir.

<table>
<tr>
<td valign="top" width="256"><img src="img/es/settings.png" width="240" alt="Ajustes"><br><b>Ajustes</b><br>Las cuatro casillas y las filas de fecha y hora y de copia de seguridad.</td>
<td valign="top" width="256"><img src="img/es/clock.png" width="240" alt="Fecha y hora"><br><b>Fecha y hora</b><br>El campo elegido en naranja; − y + o la rueda lo cambian.</td>
<td valign="top" width="256"><img src="img/es/backup.png" width="240" alt="Copia de seguridad"><br><b>Copia de seguridad</b><br>De qué pet es la copia de la tarjeta y cuándo se hizo.</td>
</tr>
</table>

## 14. Finales y herencia

Un pet puede irse de tres maneras, y ninguna ocurre sin que la veas:

| Final | Cuándo | Qué pasa después |
| --- | --- | --- |
| Despedida | Tras 3 días en su forma final aparece un botón dorado. Puedes dejarlo para otro día. | Es el final bueno: el siguiente huevo tiene más probabilidades de ser raro o shiny, y hereda parte de él. |
| Escapada | Con las cuatro barras a 0 durante una hora se siente abandonado y aparece un botón oscuro. Cualquier cuidado lo anula. | Si tocas el botón, se va y el siguiente huevo es común. |
| Soltarlo | Mantén pulsado al Pokémon 3 segundos; pregunta antes de soltarlo. | Un final neutro. |

<table>
<tr>
<td valign="top" width="256"><img src="img/es/farewell.png" width="240" alt="La despedida"><br><b>La despedida</b><br>El botón dorado de un pet que lleva 3 días en su forma final. Tocarlo abre la despedida, que también se puede aplazar.</td>
<td valign="top" width="256"><img src="img/es/runaway.png" width="240" alt="A punto de escaparse"><br><b>A punto de escaparse</b><br>El botón oscuro, con las cuatro barras vacías. Cualquier cuidado lo quita.</td>
</tr>
</table>

Después de cualquier final llega un huevo nuevo. La especie sale por rareza (común, rara o legendaria), y prefiere las líneas evolutivas que aún no has completado, así que la Pokédex se puede llenar entera. Los legendarios solo empiezan a salir cuando has registrado 25 especies.

Un pet que se despide deja herencia a su huevo: una cuarta parte de su entrenamiento, su mejor gen y, la mitad de las veces, su carácter. El perfil muestra la generación (GEN 2, GEN 3...). Si se escapa o lo sueltas, la línea vuelve a empezar desde la generación 1.

Todos los que se van, de cualquier manera, entran en el salón de la fama de la ficha con su nombre, nivel, días, la fecha y cómo terminaron. Guarda los últimos 8.

## 15. Preguntas frecuentes

**¿Por qué un botón sale en gris?**
Porque ahora no se puede usar. LUCHAR y RETAR necesitan al pet despierto y con al menos 20 de energía, y RETAR además el nivel del líder. EN MARCHA! necesita 50 de energía y 40 de comida. Deja que duerma o dale de comer y vuelve a mirar.

**¿Por qué no evoluciona?**
Mira la página Progreso de la ficha: dice cuánto le falta. Si ya no falta tiempo y no sale el botón, alguna barra está por debajo de 40. Los descuidos de la etapa retrasan medio día cada uno.

**Tengo piedras, pero no me deja usarlas.**
Puede que su especie no use piedras (la mochila lo dice) o que aún no haya llegado a la mitad de su etapa. También necesita todas las barras en 40 o más.

**¿Qué pasa si apago la placa?**
El reloj sigue y el pet envejece mientras tanto, hasta dos semanas. Al encenderla, la partida sigue donde estaba. Si estaba de expedición, vuelve a su hora.

**No reacciona a mis palmadas.**
Tienen que ser dos, seguidas, con la pantalla encendida en la escena y el pet despierto y en casa. Si acabas de girar la rueda o tocar la pantalla, espera un momento.

**¿Puedo volver a tener una especie que ya crié?**
Sí. En la Pokédex, abre la especie y toca CUIDAR.

**¿Cómo protejo mi partida?**
Con una tarjeta microSD puesta, la placa hace una copia al día. Puedes hacer otra cuando quieras desde Ajustes, Copia de seguridad.

## 16. Glosario

| Término | Qué significa |
| --- | --- |
| Descuido | Una barra que llega a 10 o menos. Retrasa la evolución medio día y enfría el vínculo. |
| Vínculo | Lo unido que está el pet a ti. Crece con caricias y cuidados (con un tope diario) y baja con descuidos. Empieza de cero con cada pet. |
| Racha | Días reales seguidos en que lo has cuidado. Es tuya y sigue de un pet al siguiente. Hay hitos a los 3, 7, 30 y 100 días. |
| Etapa | El tiempo que pasa en una forma, al menos 3 días. |
| Carácter | Cada pet nace con uno. Tranquilo: gana DEF por buen cuidado en 9 horas en vez de 12. Dormilón: se cansa antes, pero duerme mejor. Glotón: tiene hambre antes, comer le alegra más y entrena más con el saco. Juguetón: se aburre antes, pero los juegos le alegran y le entrenan más. Presumido: se pone triste si está sucio y un baño le alegra mucho. |
| Genes | Cada pet nace con unos genes únicos, del 90 % al 110 % en cada estadística. |
| Generación | Cuántos pets seguidos llevan la misma línea de herencia. |
| Bioma | El lugar donde vive su especie. Decide el paisaje, el tiempo y los salvajes que aparecen. |
| Shiny | Una versión de otro color, más rara. Se apunta aparte en la Pokédex. |
| Visto | Una especie que has encontrado sin criarla: en combate, en una expedición o en un rescate. |
