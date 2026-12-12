# TamaPoke en el P4 Knob: pantallas y cómo se juega

**Español** · [English](GUIDE.md)

Cada pantalla es una captura real de la AMOLED redonda de 466x466 de la Waveshare ESP32-P4-Knob-Touch-AMOLED-1.75 con el firmware actual y la placa en español. Algunas (una expedición, un cumpleaños, una doble palmada, el salón de la fama y las insignias) se prepararon solo en RAM para la captura.

Los números de cada regla (lo rápido que bajan las necesidades, los niveles de evolución, las probabilidades) están en el [Game manual](../README.md#game-manual-the-actual-numbers) del README, en inglés; cómo está hecha cada parte, en [PORTING.md](../PORTING.md).

## Cómo se juega

### Cada día

| Para | Haz esto |
| --- | --- |
| Encender la pantalla | Tócala, gira la rueda o pulsa el botón de encendido. Si nadie la toca en 90 s, la escena se atenúa al **reloj de mesa** (la hora grande, el pet pequeño); con batería, la pantalla se apaga a los 5 minutos y la placa duerme hasta un toque, la rueda o un botón. |
| Ver cómo está | Cuatro barras bajo la escena: **COM** (comida), **FEL** (felicidad), **ENE** (energía) y **LIM** (limpieza). La línea bajo el nombre dice qué quiere o cómo se siente. Una barra en 10 o menos cuenta como descuido, y cada descuido retrasa medio día su siguiente evolución. |
| Darle de comer | El botón de las **cerezas** abre la comida: cerezas, plátano, sandía (una de ellas es su favorita secreta) y una piruleta (felicidad, pero engorda). Toca una, o gira la rueda para marcarla y toca en cualquier sitio. |
| Jugar | El botón del **mando** abre el menú de juegos: **CARRERA**, **DIGLETT**, **FRUTAS**, **GLOBO**, **RESCATE** y **EXPEDICION**. Toca uno, o gira la rueda y toca. Se cierra solo a los 6 s. |
| Acostarlo | El botón de la **cama**. Dormido, la pantalla se atenúa, recupera energía y sus necesidades bajan mucho más despacio; el botón muestra un **sol**, que lo despierta. Si lo acuestas de noche, se levanta solo por la mañana (de 7:00 a 11:00) cuando ha descansado. |
| Limpiar | El botón de las **burbujas**: un baño que quita las cacas y llena LIM. |
| Acariciarlo | Toca al Pokémon: un corazón, un poco de felicidad y vínculo. |
| Mantener la racha | Cuídalo al menos una vez cada día real. La llama junto a la batería cuenta los días; saltarte uno la rompe. Racha y vínculo mejoran las probabilidades del siguiente huevo. |

### Crecer

| Para | Haz esto |
| --- | --- |
| Evolucionar | Cada forma dura al menos 3 días de juego. Al cumplirlos, con todas las barras en 40 o más, aparece un botón rojo **EVOLUCIONAR**; tócalo para verlo. Su último día brilla de vez en cuando. También puedes mantener su forma; vuelve a preguntar un día después. |
| Evolucionar con piedra | Pikachu, Clefairy, Vulpix, Eevee y las demás especies que usan piedra muestran **USAR PIEDRA** a mitad de su etapa (día y medio, más sus descuidos) con todas las barras en 40, si la piedra está en la mochila. Eevee pregunta cuál: agua, trueno o fuego. Sin piedra evolucionan igual al acabar la etapa. |
| Ganar piedras | Una buena partida da una al azar: ganar la carrera, 25 en Diglett, 20 frutas, 10 estrellas en el globo o un rescate. Una por juego al día, hasta 9 de cada. Las expediciones también traen. |
| Verlo todo de él | Desliza hacia arriba: la **ficha**, con su perfil, combate, medallas, progreso, la mochila de piedras, la liga, el salón de la fama y el diario. Desliza o toca los lados para pasar de página; la **✕** redonda, un toque en el centro o deslizar arriba la cierra. |
| Cambiarle el nombre | En el perfil de la ficha, toca el nombre. |
| Dejar herencia | Un pet que **se despide** deja a su huevo una cuarta parte de su entrenamiento, su mejor gen y, la mitad de las veces, su carácter. El perfil muestra la generación (GEN 2, GEN 3...). Si se escapa o lo liberas, empieza una línea nueva. |
| Recordarlos | Cada pet que se va entra en el **salón de la fama** de la ficha: nombre, nivel, días, la fecha y cómo terminó. Guarda los últimos 8. |
| Completar la Pokédex | Desliza hacia un lado. Las especies criadas salen en color, las vistas en libertad con un punto azul y el resto como sombras. Desliza o gira la rueda para cambiar de página, toca una para verla en grande y **✕** para cerrar. En una especie criada o vista, **CUIDAR** la trae de vuelta como huevo. |

### Juegos y entrenamiento

| Para | Haz esto |
| --- | --- |
| Carrera | Tras un 3-2-1, la rueda marca la velocidad en seis marchas (las dos más altas lo cansan) y un toque salta piedras y charcos. Gana al rival. Entrena VELOCIDAD. |
| Diglett | 30 s de Diglett asomando: tócalos antes de que se escondan, uno dorado vale tres, y no toques a Voltorb. Entrena VELOCIDAD. |
| Frutas | Muévelo con la rueda o con el dedo para coger la fruta, no las piedras. Tres vidas. Entrena VELOCIDAD y le da algo de comer. |
| Globo | Sopla a la placa: el globo lo eleva y, si paras, baja. Coge las estrellas y esquiva los pájaros, 45 s y tres vidas. Entrena DEF. |
| Rescate | Un Pokémon salvaje se ha quedado atrapado en un río. Gira la rueda a la derecha para recoger cuerda y a la izquierda para soltarla. Recoger tensa la cuerda; en un tirón la placa vibra, la corriente tira más y parpadea **Afloja!**. En rojo la cuerda se rompe, y a 20 m llega a la otra orilla. Si lo salvas, cuenta como visto y te regala una fruta. Entrena FUE. |
| Salir de un juego | Toca la parte de arriba de la pantalla: termina sin resultado. |
| Combatir a uno salvaje | De vez en cuando entra un Pokémon salvaje del lugar si el tuyo está feliz y descansado, y se queda unos 45 s. Tócalo: en cada turno elige **ATACAR**, **PROTEGER** o **HUIR** (o gira la rueda y toca). Ganar entrena sus estadísticas; la especie cuenta como vista. |
| Entrenar en combate | Ficha, página de combate, **LUCHAR**: un rival de cualquier bioma, más fuerte con cada victoria seguida. Sale en gris mientras está demasiado cansado. |
| Retar a la liga | Ficha, página **LIGA**: ocho líderes, uno por tipo, en orden, cada uno desde un nivel (10, 18, 26 y así hasta 66). **RETAR** empieza el combate; sale en gris hasta que el pet llega al nivel, y mientras duerme o está demasiado cansado. Ganar da la insignia. Las insignias son tuyas, no del pet, y suben tu rango de NOVATO a CAMPEON. |
| Entrenar fuerza o defensa | Ficha, página de combate: **FUE** abre el saco (toca rápido) y **DEF** el juego del escudo (gira la rueda o arrastra el dedo para parar las piedras). |

### Expediciones

| Para | Haz esto |
| --- | --- |
| Mandarlo de expedición | Menú de juegos, **EXPEDICION**. Elige uno de seis lugares con las flechas y las horas con **-** y **+** (3 para empezar, de 1 a 24; la rueda cambia lo último que tocaste), y luego **EN MARCHA!**. La pantalla dice cuándo vuelve y su probabilidad de piedra. Necesita energía y comida; la pantalla avisa si no. **✕** sale sin mandarlo. |
| Mientras está fuera | Un cartel dice adónde fue y cuándo vuelve, y el borde se llena según pasa el tiempo. Sus necesidades no bajan. Vuelve a su hora aunque la placa esté apagada. |
| Hacerlo volver antes | **HACER VOLVER** y luego **SI**. Vuelve en el acto con la parte del viaje que ha hecho: de la probabilidad de piedra, las especies, el entrenamiento, y el cansancio y el hambre. |
| Ver lo que trae | Al volver, una tarjeta muestra el lugar, la piedra, la especie vista (ya en la Pokédex) y la VELOCIDAD entrenada. Toca para seguir. |

### Te oye

| Para | Haz esto |
| --- | --- |
| Llamar su atención | Da dos palmadas seguidas (clap-clap): levanta la vista con corazones y un "!". A veces eso le da felicidad. Una sola palmada, un golpe en la mesa u otros ruidos secos no hacen nada. |
| Hacerlo bailar | Pon música cerca de la placa unos 5 segundos (el heavy metal puede tardar hasta 10): baila bajo luces de colores, con algo de felicidad hasta 5 veces al día. Hablar o la tele no lo hacen bailar. |
| Celebrar su cumpleaños | Cada día de vida trae una tarta. Sopla a la placa para apagar las velas: felicidad, vínculo y una línea en el diario. |
| Saber cuándo escucha | Solo con la pantalla encendida, en la escena principal, con el pet despierto y en casa, o en el juego del globo. No hace caso de sus propios sonidos ni del motor, ni del momento justo después de girar la rueda o tocar la pantalla. |

### La placa

| Para | Haz esto |
| --- | --- |
| Cambiar la hora o la fecha | Desliza hacia abajo para los ajustes y toca **FECHA Y HORA**. Toca horas, minutos, día, mes o año y cámbialo con − / + o con la rueda. **OK** lo guarda y **✕** lo descarta; los dos vuelven a los ajustes. Corregir la fecha mantiene la racha y no envejece al pet. |
| Sonido, vibración, brillo, idioma | En la página de ajustes, las cuatro casillas: cada toque pasa al siguiente nivel (tres, o apagado), que se ve en barras, y el idioma recorre nueve. Se aplican al momento. La rueda resalta una casilla o fila y un toque fuera de ellas la elige. |
| Hacer una copia | Ajustes, la fila **Copia de seguridad**: **COPIAR AHORA** guarda la partida en la microSD y **RESTAURAR** (dos toques) la recupera. También se hace una copia al día con la pantalla atenuada, y una placa borrada la ofrece en la primera pantalla. |
| Botón de encendido | Una pulsación corta enciende o apaga la pantalla. Mantenlo 4 s para apagar la placa; el reloj sigue y el pet envejece mientras (hasta dos semanas). Tres pulsaciones rápidas bloquean la pantalla contra toques en el bolsillo. |
| Silenciarlo | El botón BOOT. |
| Volver al launcher | Apaga y enciende la placa: el orb launcher pregunta qué app abrir. |

### Finales

| Para | Haz esto |
| --- | --- |
| Despedirse | Tras 3 días en su forma final muestra un botón dorado: su despedida, que bendice al siguiente huevo. Puedes dejarlo para otro día. |
| Evitar que se escape | Con las cuatro barras a 0 durante una hora se siente abandonado y aparece un botón oscuro. Cualquier cuidado lo anula; si lo tocas, se va y el siguiente huevo es común. |
| Soltarlo | Mantén pulsado al Pokémon 3 s: pregunta antes de soltarlo. Tras cada final llega un huevo nuevo. |

## 1. La escena

Arriba, nombre y nivel con lo que quiere; debajo, las cuatro barras y los cuatro botones. El cielo sigue al reloj y al tiempo de su bioma.

<table>
<tr>
<td valign="top" width="256"><img src="img/es/main.png" width="240" alt="Pantalla principal"><br><b>Pantalla principal</b><br>Comer, jugar, cama y baño. La llama es la racha.</td>
<td valign="top" width="256"><img src="img/es/feed.png" width="240" alt="Comida"><br><b>Comida</b><br>Tres frutas y una piruleta. La rueda marca una; un toque fuera del menú la elige.</td>
<td valign="top" width="256"><img src="img/es/gamemenu.png" width="240" alt="Menú de juegos"><br><b>Menú de juegos</b><br>Cinco juegos y la expedición; cada juego con su récord bajo la copa.</td>
</tr>
<tr>
<td valign="top" width="256"><img src="img/es/asleep.png" width="240" alt="Dormido"><br><b>Dormido</b><br>Solo queda el botón del sol: lo despierta.</td>
</tr>
</table>

## 2. Minijuegos

Una buena partida puede dar una piedra, una vez por juego al día. Cada juego guarda su récord.

<table>
<tr>
<td valign="top" width="256"><img src="img/es/race.png" width="240" alt="Carrera"><br><b>Carrera</b><br>Marchas con la rueda (las dos rojas lo agotan); un toque salta.</td>
<td valign="top" width="256"><img src="img/es/mole.png" width="240" alt="Diglett"><br><b>Diglett</b><br>Tócalos al asomar; a Voltorb, ni tocarlo.</td>
<td valign="top" width="256"><img src="img/es/fruit.png" width="240" alt="Frutas"><br><b>Frutas</b><br>Coge la fruta con la rueda o con el dedo. Los corazones son las vidas que quedan.</td>
</tr>
<tr>
<td valign="top" width="256"><img src="img/es/balloon.png" width="240" alt="Globo"><br><b>Globo</b><br>Sopla para subir; la barra marca la fuerza. Las estrellas puntúan y los pájaros quitan una vida.</td>
<td valign="top" width="256"><img src="img/es/rescue.png" width="240" alt="Rescate"><br><b>Rescate</b><br>Recoge cuerda con la rueda; la barra es la tensión de la cuerda y el número, lo lejos que está.</td>
</tr>
</table>

## 3. Expediciones

De 1 a 24 horas en uno de seis lugares. Cuanto más largas, más trae (más desde 3 horas y desde 8), y más cansado y hambriento vuelve.

<table>
<tr>
<td valign="top" width="256"><img src="img/es/trip.png" width="240" alt="Salida"><br><b>Salida</b><br>Lugar, horas con - y +, hora de vuelta y probabilidad de piedra. ✕ sale sin mandarlo.</td>
<td valign="top" width="256"><img src="img/es/away.png" width="240" alt="Fuera"><br><b>Fuera</b><br>El cartel, el borde que se llena y HACER VOLVER en lugar de los botones.</td>
<td valign="top" width="256"><img src="img/es/recall.png" width="240" alt="Hacerlo volver"><br><b>Hacerlo volver</b><br>Primero pregunta: vuelve ya, con menos.</td>
</tr>
<tr>
<td valign="top" width="256"><img src="img/es/trip_report.png" width="240" alt="De vuelta"><br><b>De vuelta</b><br>Lo que encontró, hasta que tocas.</td>
</tr>
</table>

## 4. Piedras

Fuego, agua, trueno, hoja y lunar, ganadas en los juegos o en expediciones.

<table>
<tr>
<td valign="top" width="256"><img src="img/es/card_bag.png" width="240" alt="La mochila"><br><b>La mochila</b><br>En la ficha. La piedra que usa su especie sale en verde.</td>
<td valign="top" width="256"><img src="img/es/stone_button.png" width="240" alt="Usar una piedra"><br><b>Usar una piedra</b><br>A mitad de su etapa (más los descuidos) con todas las barras en 40.</td>
<td valign="top" width="256"><img src="img/es/stone_pick.png" width="240" alt="Eevee elige"><br><b>Eevee elige</b><br>Agua, trueno o fuego; las que no están en la mochila salen en gris.</td>
</tr>
</table>

## 5. Te oye

Los micrófonos de la placa escuchan mientras el pet está en pantalla y despierto.

<table>
<tr>
<td valign="top" width="256"><img src="img/es/clap.png" width="240" alt="Doble palmada"><br><b>Doble palmada</b><br>Corazones, un bocadillo con "!" y ondas de sonido; levanta la vista.</td>
<td valign="top" width="256"><img src="img/es/dance.png" width="240" alt="Música"><br><b>Música</b><br>Baila bajo luces de colores; el contador muestra la felicidad del día.</td>
<td valign="top" width="256"><img src="img/es/birthday.png" width="240" alt="Su cumpleaños"><br><b>Su cumpleaños</b><br>Una vela por cada día de vida, hasta cinco. Sóplalas.</td>
</tr>
<tr>
<td valign="top" width="256"><img src="img/es/birthday_done.png" width="240" alt="Velas apagadas"><br><b>Velas apagadas</b><br>Confeti, felicidad y vínculo.</td>
</tr>
</table>

## 6. La ficha

Desliza hacia arriba. Desliza o toca los lados para pasar de página; ✕ la cierra.

<table>
<tr>
<td valign="top" width="256"><img src="img/es/card_profile.png" width="240" alt="Perfil"><br><b>Perfil</b><br>Racha, vínculo, fruta favorita (cuando la descubres), edad y carácter. Toca el nombre para cambiarlo.</td>
<td valign="top" width="256"><img src="img/es/card_battle.png" width="240" alt="Combate"><br><b>Combate</b><br>FUE, DEF, VEL y peso. ENTRENAR: FUE abre el saco y DEF el escudo. LUCHAR empieza un combate de práctica; las victorias van encima.</td>
<td valign="top" width="256"><img src="img/es/card_medals.png" width="240" alt="Medallas"><br><b>Medallas</b><br>Ocho, en verde cuando las consigue.</td>
</tr>
<tr>
<td valign="top" width="256"><img src="img/es/card_progress.png" width="240" alt="Progreso"><br><b>Progreso</b><br>Minutos para el siguiente nivel, el tiempo que le falta para evolucionar y los descuidos.</td>
<td valign="top" width="256"><img src="img/es/card_league.png" width="240" alt="Liga"><br><b>Liga</b><br>Tu rango, las insignias por tipo (rellenas al ganarlas, con aro la siguiente) y el siguiente líder, con RETAR.</td>
<td valign="top" width="256"><img src="img/es/card_fame.png" width="240" alt="Salón de la fama"><br><b>Salón de la fama</b><br>Los pets que se fueron, el más reciente primero, con cómo terminaron y su generación.</td>
</tr>
<tr>
<td valign="top" width="256"><img src="img/es/card_diary.png" width="240" alt="Diario"><br><b>Diario</b><br>Los últimos momentos con su fecha, el más reciente primero.</td>
</tr>
</table>

## 7. Pokédex

Desliza hacia un lado desde la escena. 151 especies y sus shinies.

<table>
<tr>
<td valign="top" width="256"><img src="img/es/dex.png" width="240" alt="La cuadrícula"><br><b>La cuadrícula</b><br>Criadas en color, vistas en libertad con un punto azul (VISTOS cuenta las dos) y el resto como sombras. Diez páginas.</td>
<td valign="top" width="256"><img src="img/es/dex_detail.png" width="240" alt="Una especie"><br><b>Una especie</b><br>Animada si la criaste o la viste, con su bioma, en qué evoluciona y sus estadísticas base. ✕ vuelve a la cuadrícula.</td>
</tr>
</table>

## 8. Ajustes

Desliza hacia abajo desde la escena.

<table>
<tr>
<td valign="top" width="256"><img src="img/es/settings.png" width="240" alt="La página de ajustes"><br><b>La página de ajustes</b><br>Sonido, vibración, brillo e idioma se aplican al momento; las filas abren la fecha y hora y la copia. ✕ sale.</td>
<td valign="top" width="256"><img src="img/es/clock.png" width="240" alt="Fecha y hora"><br><b>Fecha y hora</b><br>Toca un campo y usa − / + o la rueda; OK lo guarda y ✕ lo descarta.</td>
<td valign="top" width="256"><img src="img/es/backup.png" width="240" alt="Copia de seguridad"><br><b>Copia de seguridad</b><br>De quién es la copia de la tarjeta y cuándo se hizo. Restaurar pide confirmación.</td>
</tr>
</table>
