DRAW YOUR GUNS! - SPRITES
=========================

Todos los sprites se generan desde código con un estilo común:

    python3 tools/sprites/build.py              # regenera todo (4 px por unidad)
    python3 tools/sprites/build.py --only ui    # solo las rutas que contengan "ui"
    python3 tools/sprites/build.py --scale 2    # otra densidad (las fuentes son vectoriales)

Requisitos: Python 3.8+, Pillow, numpy, rsvg-convert (paquete librsvg2-bin) y la
fuente Lilita One instalada (assets/fonts/LilitaOne-Regular.ttf, licencia OFL),
usada en el logo y en la lápida.

  assets/source/   fuentes SVG generadas (se pueden abrir en Inkscape)
  assets/sprites/  PNG RGBA con fondo transparente (los que carga el juego)
  assets/sprites/sprites.json  anclajes, fotogramas y tamaños (ver abajo)

Para retocar un sprite, edita su función en tools/sprites/s_*.py y vuelve a
generar. Si se edita el SVG a mano, se perderá en la siguiente generación.


ESCALA
------
1 unidad = 1 píxel de pantalla a 1280x720. Los PNG se exportan a 4 px por
unidad: un sprite de 24x16 u (la pistola) es un PNG de 96x64 px. Se dibuja a su
tamaño en unidades con DrawTexturePro. El fondo se exporta a 2x (2560x1440).

Al dibujar a menos tamaño que el PNG, generad mipmaps para evitar dientes de sierra:

    Texture2D t = LoadTexture("assets/sprites/weapons/pistola.png");
    GenTextureMipmaps(&t);
    SetTextureFilter(t, TEXTURE_FILTER_TRILINEAR);

    const float S = 4.0f; // sprites.json -> "scale"
    Rectangle src = { 0, 0, (float)t.width, (float)t.height };
    Rectangle dst = { x, y, t.width / S, t.height / S };
    DrawTexturePro(t, src, dst, origen, angulo, WHITE);


ESTILO
------
* Cartoon con contorno #231a2e: 1.5 u en objetos grandes y 1 u en objetos pequeños.
* Luz desde arriba a la izquierda: tono base, banda de sombra abajo-derecha y
  brillo arriba-izquierda.
* Paleta única en tools/sprites/core.py (diccionario P). No usar otros colores.
* Armas y proyectiles miran a la DERECHA (rotar/voltear en código).


INVENTARIO
----------
weapons/      pistola 24x16, escopeta 44x14, francotirador 56x16, bazoca 48x18,
              bate 40x10, granada 14x18
projectiles/  bala 12x6, bala_escopeta 10x6, granada_lanzada 16x16 (= radio 8),
              misil 32x12. El centro del PNG es el centro de colisión.
structures/   suelo_ancho 80x20, suelo_largo 128x12, pared 20x72, escalera 64x48
effects/      explosion1/2 100x100 (radio 50), explosion_grande1/2 160x160.
              Fotograma 1 = estallido, fotograma 2 = expansión con humo.
events/       ufo 120x64, misil 15x40 (cae hacia abajo),
              agua 128x64 (repetible en horizontal; olas arriba),
              agua_varias_olas 128x128 (repetible en ambos ejes; para el cuerpo)
ui/           menu (logo, 690x385 = rectángulo de MainMenuState::DrawLogo),
              panel_menu_armas 160x112 (9-slice, márgenes de 14 u = 56 px),
              icono_vida 24x22, icono_credito1/2 24x24
environment/  fondo 1280x720, terreno 128x128 (repetible en ambos ejes),
              terreno_cesped 128x16 (repetible en horizontal; y=0 es la superficie)
player/       ver PERSONAJE
accessories/  gorra, gorro_lana, casco_militar, sombrero_vaquero, corona,
              casco_vikingo, chistera (40x40 u)
player/lapida 28x34 (base apoyada en el suelo)


PERSONAJE
---------
Tiras horizontales de fotogramas de 48x64 u (192x256 px), mirando a la derecha:

    player_quieto.png   4 fotogramas,  4 fps
    player_andar.png    6 fotogramas, 12 fps
    player_saltar.png   3 fotogramas (impulso, subida, caída)
    player_apuntar.png  1 fotograma sin brazo delantero (se usa con brazo.png)

Los pies están en (24, 60) del fotograma y el cuerpo ocupa x 13..35, y 28..60,
igual que GameConfig (PLAYER_WIDTH 22, PLAYER_HEIGHT 32). La cabeza es un
círculo de radio 10 SIN cara, porque la dibuja cada jugador. Su centro en cada
fotograma está en sprites.json -> player.animations.<anim>.heads.
player/cara_defecto.png (20x20) es una cara de ejemplo para cuando no hay dibujo.

Color de equipo: la camiseta es gris neutro. Cada tira tiene una máscara
"<nombre>_equipo.png" que solo contiene la camiseta. Se dibuja la base y encima
la máscara teñida:

    DrawTexturePro(base,   src, dst, origen, 0, WHITE);
    DrawTexturePro(equipo, src, dst, origen, 0, colorEquipo);   // p. ej. BLUE

Para mirar a la izquierda, usad un ancho negativo en src (src.width = -src.width).

Apuntar: brazo.png (22x10 u) rota sobre el hombro. Su pivote es (4,5) del
sprite y se coloca en player.arm.shoulder_in_frame del fotograma. El arma se
dibuja con su punto "grip" (sprites.json -> weapons) sobre player.arm.hand.

Accesorios: lienzo de 40x40 u con el centro de la cabeza en (20,29). Para
dibujarlo: posición = centroCabeza - (20,29). Ocupan la parte alta de la cabeza
y dejan libre la zona de la cara.


JETPACK
-------
player/jetpack.png y player/jetpack_correa.png usan el mismo lienzo que un
fotograma del personaje (48x64 u). Se dibujan en la misma posición que el
fotograma, en este orden:

    jetpack.png  ->  fotograma del personaje  ->  jetpack_correa.png

Para que sigan el balanceo, desplazarlos en Y por (heads[i].y - 18).
Al voltear el personaje, voltear también los dos sprites.

effects/jetpack_llama.png: 4 fotogramas de 12x22 u (16 fps), apuntando hacia
abajo. El punto (6, 0.5) de cada fotograma va sobre cada tobera
(sprites.json -> jetpack.nozzles). Se dibuja antes que la mochila.

ui/icono_jetpack.png (24x24): icono para el menú de armas/objetos.
ui/barra_combustible_marco.png (48x10) + ui/barra_combustible_relleno.png (36x4):
el relleno va en (9, 3) del marco; recortar su ancho según el combustible:

    Rectangle src = { 0, 0, relleno.width * combustible, (float)relleno.height };


SONIDOS
=======

Todos los sonidos se generan desde código (síntesis con numpy, sin muestras
externas):

    python3 tools/sounds/build.py              # regenera todo
    python3 tools/sounds/build.py --only ui    # solo las rutas que contengan "ui"

Requisitos: Python 3.8+, numpy y ffmpeg (con libvorbis, solo para la música).

  tools/sounds/synth.py   osciladores, ruido, envolventes, filtros y voz
                          (diente de sierra filtrado por los formantes de una vocal)
  tools/sounds/instruments.py  guitarra (Karplus-Strong), bajo, silbido, trompeta,
                          orquesta de guerra (cuerdas, metales, caja militar,
                          bombo, timbales), percusión y un secuenciador
  tools/sounds/s_*.py     un fichero por categoría; cada sonido es una función
                          con @sound("<carpeta>/<nombre>", level=...)
  assets/sounds/          lo que carga el juego

Formatos: WAV 16 bits mono a 44,1 kHz para los efectos (LoadSound) y OGG
Vorbis para la música en bucle (LoadMusicStream + UpdateMusicStream).

Disparos y explosiones se montan por capas, como en el diseño de sonido de
videojuegos (ver la cabecera de s_weapons.py y s_explosions.py): onda de
choque (Friedlander) en vez de un seno que baja de tono, cuerpo de ruido
saturado, graves de ruido filtrado, piezas metálicas con síntesis modal y una
cola de reverberación con los ecos de un cañón del oeste.

El disparo y la carga de la escopeta se ajustaron midiendo dos grabaciones de
referencia (ritmo de los golpes, bandas de frecuencia, caídas). Esas
grabaciones no están en el repositorio ni se copia nada de ellas: solo se
usaron para elegir los parámetros de la síntesis.

Al generar, build.py:
* recorta el silencio inicial de los efectos (suenan en cuanto se reproducen);
* normaliza cada sonido a su "level" (dBFS RMS de su ventana de 50 ms más
  fuerte) con un techo de pico de -1 dBFS, para que ninguno sature ni se quede
  bajo; la interfaz va unos dB por debajo de la acción;
* quita la continua y los infrasonidos (paso alto a 20 Hz);
* corta la cola cuando queda 60 dB por debajo del pico y añade un fundido
  de 5 ms al final para evitar clics;
* muestra una tabla con duración, pico, nivel y silencio inicial de cada uno.

Música y otros bucles (loop=True): las piezas son composiciones originales
(victory y draw suenan una vez: Song.render(loop=False) no pliega la cola)
escritas nota a nota en s_music.py. Song.render() añade la reverberación y
pliega lo que sobra tras el último compás (notas largas, eco) sobre el
principio, así que el bucle empalma sin cortes ni clics. Los bucles de efectos
(motor, carga) se hacen con loop_crossfade (funde el final con el principio) o
con frecuencias de un número entero de ciclos por vuelta. Su nivel es la media
de todo el bucle (unos 8-10 dB por debajo de los efectos) y no se recortan ni
se les hace fundido. La tabla indica el salto al empalmar (1-3x el salto normal
entre dos muestras = no se oye).

Para retocar un sonido, edita su función y vuelve a generar. Si se edita el
WAV a mano, se perderá en la siguiente generación.

Autoría y licencia: todos los sonidos de assets/sounds/ son obra original del
equipo de Draw your guns!, generados con tools/sounds/, y se distribuyen con la
licencia MIT del proyecto (fichero LICENSE).

  ui/hover.wav     tic corto al pasar de un botón a otro
  ui/confirm.wav   dos notas que suben (aceptar)
  ui/back.wav      dos notas que bajan (volver / ESC)
  ui/open_menu.wav            soplo que sube y una nota (abrir pausa o submenú)
  ui/toggle.wav               clic-clac de interruptor (marcar/desmarcar)
  ui/value_tick.wav           muesca corta (cambiar un valor con izquierda/derecha, Q/E)
  ui/accessory_select.wav     pop y dos destellos (elegir accesorio)
  ui/confirm_dialog.wav       dos notas de marimba que suben (¿Seguro? S / N)
  ui/start_match.wav          redoble, llamada de metales y platillo (empieza la partida)
  weapons/pistol_shot.wav     disparo seco de pistola
  weapons/shotgun_shot.wav    disparo ancho y grave de escopeta
  weapons/shotgun_pump.wav    carga de la escopeta (chk-chk)
  weapons/sniper_shot.wav     chasquido supersónico, fogonazo de rifle y retumbo
  weapons/bazooka_launch.wav  golpe y soplido del cohete al salir
  weapons/grenade_throw.wav   clic de la anilla y silbido del lanzamiento
  weapons/rocket_loop.wav     motor del cohete en vuelo: petardeo de combustión,
                              rugido grave y silbido del chorro (bucle de 1 s)
  weapons/grenade_bounce.wav  rebote de la granada: clonc metálico y arenilla
  weapons/grenade_fuse.wav    mecha de 3 s (GRENADE_FUSE_SECONDS) con chispas
  weapons/aim_charge.wav      tensión al apuntar (bucle de 1 s); en el juego, subir
                              el tono con la potencia (SetMusicPitch)
  weapons/weapon_draw.wav     roce de la funda y percutor que se amartilla
  weapons/sniper_whizz.wav    bala que pasa cerca: chasquido y silbido (Doppler)
  explosions/small.wav        estallido corto (pistola, escopeta, francotirador)
  explosions/large.wav        estallido con retumbo (bazooka y granada)
  explosions/level3.wav       golpe grave extra para potencia 3 (a la vez que la
                              explosión normal); saturado para que se oiga también
                              en altavoces pequeños
  explosions/terrain_debris.wav  tierra y piedras que caen al romperse el terreno
  impacts/bullet_ground.wav   bala contra la tierra: golpe seco y arena
  impacts/bullet_structure.wav  bala contra un tablón: chasquido y astillas
  player/hurt_1..3.wav        golpe en el cuerpo y quejido corto: "¡uh!", "¡ah!" y
                              "¡oh!" (voz sintética; alternar entre impactos)
  player/death.wav            estertor que se apaga y se quiebra, y el cuerpo que cae
  player/headshot.wav         tiro en la cabeza: golpe seco, "ding" metálico y quejido
  player/death_explosion.wav  el cuerpo explota tras DEATH_EXPLOSION_WAIT: pop y
                              explosión de tamaño medio
  player/drown.wav            chapuzón, gorgoteo bajo el agua y burbujas
  player/gravestone_drop.wav  losa de piedra que golpea la tierra, con polvo
  player/move_budget_empty.wav  resoplido y dos notas que bajan (sin movimiento)
  player/step_1..3.wav        bota sobre tierra (tres variantes para alternar)
  player/jump.wav             arrastre del pie y un "hup" de esfuerzo
  player/land.wav             aterrizaje con los dos pies y una nube de arena
  player/jetpack_start.wav    clic, chispa y la llama que prende
  player/jetpack_loop.wav     llama del jetpack encendido (bucle de 1 s)
  player/jetpack_stop.wav     la llama se corta, petardeo y siseo de la válvula
  player/jetpack_low_fuel.wav  bip-bip de alarma: queda poco combustible (sonar al
                              bajar del 25 %, unos 0,6 s de vuelo)
  player/jetpack_empty.wav    sin combustible: tose y hace clic en vacío
  player/jetpack_refill.wav   tapón, borbotones de combustible y presión que sube
  credits/gain.wav            dos monedas (créditos por daño parcial)
  credits/gain_big.wav        puñado de monedas (créditos por una vida entera)
  credits/power_up.wav        barrido que sube (subir potencia; en el juego, más agudo
                              en cada nivel con SetSoundPitch: 1.0, 1.12, 1.26)
  credits/power_down.wav      el mismo barrido hacia abajo (bajar potencia)
  inventory/wheel_open.wav    trinquete que acelera, soplo y una nota (abrir la rueda)
  inventory/wheel_close.wav   soplo que baja, trinquete que frena y golpe suave
  inventory/wheel_hover.wav   muesca de madera (pasar por un objeto de la rueda)
  inventory/equip.wav         roce de la funda y el arma que encaja en la mano
  inventory/buy.wav           caja registradora con campanilla y monedas
  inventory/denied.wav        dos zumbidos graves (sin saldo / no se puede comprar)
  inventory/replenish.wav     cartuchos que tintinean y tres notas que suben
  build/place.wav             tablón que se asienta con algo de polvo
  build/menu_open.wav         caja de herramientas: cierre, bisagra y herramientas
  build/select.wav            golpecito de bloque de madera (elegir estructura)
  build/flip.wav              el tablón gira y apoya (girar la escalera)
  build/invalid.wav           dos golpes sordos de madera que bajan (no se puede)
  build/damage.wav            golpe en la madera y fibras que crujen
  build/destroy.wav           chasquido, astillas, tablones que caen y polvo
  game/turn_start.wav         campana de recepción de saloon (cambio de turno)
  game/round_start.wav        toque de corneta sobre la caja (nueva ronda)
  game/turn_timeout.wav       tres tics de reloj y una campana grave (fin del turno)
  game/victory_sting.wav      fanfarria en Re mayor con timbales y platillo
  game/draw_sting.wav         dos acordes de metales en suspenso (empate)
  game/team_eliminated.wav    golpe de orquesta en Re menor (cae un equipo)
  events/event_announce.wav   redoble de timbal y acorde de metales (empieza un evento)
  events/ufo_arrive.wav       UFO Loco: silbido de theremin que baja y zumbido que entra
  events/ufo_hover_loop.wav   zumbido del platillo flotando (bucle de 2 s)
  events/ufo_charge.wav       tono que sube con trémolo cada vez más rápido y chispas
  events/ufo_beam.wav         "piuuu" y zumbido eléctrico del rayo
  events/ufo_leave.wav        silbido que sube y se aleja
  events/water_alarm.wav      Subida del mar: sirena de dos tonos
  events/water_rise_loop.wav  oleaje que va y viene y burbujeo (bucle de 3 s)
  events/splash.wav           chapuzón y gotas
  events/airstrike_siren.wav  Ataque aéreo: sirena antiaérea que sube, se mantiene y baja
  events/plane_flyby.wav      avión de hélice que pasa (efecto Doppler)
  events/missile_whistle.wav  silbido de la bomba que cae (las explosiones usan
                              explosions/large.wav)
  music/menu.ogg              bucle de 48 s, 80 BPM, La menor: guitarra arpegiada,
                              bajo, escobillas y un silbido con la melodía
  music/gameplay.ogg          marcha de guerra, bucle de 115 s, 100 BPM, Re menor:
                              cuerdas en staccato, caja militar con redobles,
                              bombo, timbales y metales. Seis secciones (entrada,
                              tema, respiro tenso, segundo tema, clímax y salida)
                              para que en una partida larga no canse la repetición
  music/gameplay_tension.ogg  variante intensa (evento activo o 1 jugador por equipo):
                              bucle de 64 s, 120 BPM, Re menor con Mib (frigio),
                              semicorcheas de cuerdas, bombo en cada tiempo y metales
  music/pause.ogg             la marcha en calma: bucle de 53 s, 72 BPM, colchón de
                              cuerdas, pizzicato y el tema tocado como un arpa
  music/victory.ogg           marcha triunfal en Re mayor (~12 s, sin bucle)
  music/draw.ogg              melodía lenta que acaba en un acorde suspendido que no
                              resuelve (~12 s, sin bucle)
