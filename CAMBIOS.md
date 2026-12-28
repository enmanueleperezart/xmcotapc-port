# Cambios respecto a cps2recomp

Base: [cps2recomp](https://github.com/tmcleroy/cps2recomp), commit `99c83e0e88da1361a5b1d3e1e72e96bd45f5782d` (22 de
diciembre de 2026). Modificado del 22 al 25 de diciembre de 2026.

**Menús de consola** — nuevos: `port/console.*`, `runtime/console.h`, `runtime/console_letters.h`,
`games/xmcota/src/console.cpp`. Modificados: `port/main.cpp`, `port/port.h`, `port/frontend_sdl.cpp`, `port/controls.h`,
`port/hud.cpp`, `machine/machine.*`, `runtime/game.h`, `games/xmcota/src/game.cpp`, `games/xmcota/src/coins.cpp`, `port/i18n_*.h`.

**Título** — con los menús de consola no muestra «Ver. 3.00» (`games/xmcota/src/console.cpp`).

**Aviso de la primera vez** — `src/port/first_run.h`, `src/port/standalone.cpp`: dice los archivos exactos con su versión y, si no son los
correctos, qué les pasa.

**Icono de tu ROM** — `src/port/rom_icon.*`: al leer la ROM, el programa se hace el icono con los retratos del propio juego. En el
código solo está dónde leerlos (`rom_icon_recipe.h`). Al compilar con ROMs, los scripts lo ponen también en la app.

**Linux** — `linux/` (compilación, icono y acceso directo) y `.github/workflows/compilar.yml`.

**Icono** — `mac/icon.icns`, `pc/icon.ico`, `src/assets/icon/` (también el de la ventana y el menú técnico). Dibujo original en
pixel art hecho para estos ports, no sale de ningún juego; está a su tamaño real en `src/assets/icon/icon-128.png`.

**Survival** — cada rival en su propio escenario y el menú sabe cuándo termina (`fight/battle.*`,
`games/xmcota/src/battle.cpp`).

**Juggernaut y Magneto jugables hasta el final** — la escena posterior al último combate les esperaba 18 minutos, con los
colores de Wolverine, y después no tenían a dónde ir (`games/xmcota/src/choosing.cpp`). En Avalon, el asalto ya no espera la
entrada de Magneto cuando lo lleva una persona (`games/xmcota/src/modes.cpp`).

**Color Edit** — `fight/colour_editor.cpp`, `fight/marvel.*`, `model/model.*`; se salta una animación de Iceman que el propio
juego no puede reproducir (`games/xmcota/src/engine.cpp`).

**Cierre en Color Edit** — algunas entradas de las listas de animaciones del juego no son animaciones y descarrilan su
programa; el programa leía entonces fuera de la memoria de vídeo y se cerraba. Ahora esas lecturas tienen límite
(`video/records.h`, `video/native.cpp`, `video/video.cpp`, `video/native_render.cpp`), cada animación se repasa desde un estado
limpio y las que descarrilan se descartan (`model/model.*`, `fight/marvel.cpp`, `machine/m68k.cpp`).

**Sombras y transparencias** — nuevos: `video/see_through.h`, `games/xmcota/src/see_through.cpp`. Modificados: `video/video.*`,
`video/native_render.*`, `video/records.h`, `port/gpu_picture.cpp`.

**Barras de vida** — la parte vacía es transparente desde el primer píxel perdido (`video/see_through.h`,
`games/xmcota/src/see_through.cpp`).

**VSync** — a la vista en Screen Setup y en el menú técnico (`port/console.cpp`, `port/menu.cpp`).

**Sonido de la demo** — encendido de fábrica con los menús de consola (`games/xmcota/src/board.cpp`).

**Training** — con los menús de consola, la moneda no graba ni repite (`fight/training.cpp`).

**App sin lanzador** — nuevo: `port/standalone.*`. Modificados: `port/main.cpp`, `port/frontend_sdl.cpp`, `CMakeLists.txt`,
`build.mk` (también compila sin Ninja), `port/windows/`.

**Quitado**: los demás juegos (solo quedan los datos que este necesita para compilar), el lanzador, la versión Android, el
servicio en línea, la documentación y las pruebas. Están en el proyecto original.

La versión es `2.7.0-xmcotapc.4` para que el juego en línea de cps2recomp nunca la confunda con una oficial.

**25 de diciembre de 2026**

- **Color Edit** — cambiar de escenario no reinicia la música; el personaje cambia sin esperas ni deslizamientos: los
  siguientes se preparan por detrás (`fight/marvel.cpp`, `fight/alternative.*`, `model/model.*`, `runtime/spare.*` nuevo,
  `machine/machine.*`, `runtime/console.h`). Sin la fila RANDOM (`fight/colour_editor.cpp`).
- **EXIT** en el menú principal (`port/console.*`, `port/frontend_sdl.cpp`).
- **PRESS START BUTTON** en el título y la demo (`runtime/start_button.h` nuevo, `games/xmcota/src/console.cpp`).
- **Avalon en Color Edit** — el escenario ya aparece: su asalto esperaba la entrada de Magneto (`fight/alternative.*`,
  `games/xmcota/src/modes.cpp`).
- **Color Edit, sonidos** — solo la música y los del menú: los golpes de quien pelea sin verse ya no se oyen
  (`fight/marvel.cpp`, `runtime/console.h`, `src/console.cpp` del juego).

**25 de diciembre de 2026, noche** — GitHub publica las versiones en Releases (`.github/workflows/compilar.yml`, `.github/release.md`).

**26 de diciembre de 2026** — compila otra vez en Windows: dos nombres de `video/see_through.h` son palabras reservadas de sus cabeceras.

**27 de diciembre de 2026**

- **Juggernaut** — las sombras de su segundo traje: las líneas de los dedos eran más claras que las manos y dos marrones de
  la armadura eran casi el mismo. Cambian tres colores (`games/xmcota/src/colours.cpp`).
- **Color Edit, sin SIZE** — el personaje se ve siempre a su tamaño (`fight/colour_editor.cpp`, `port/menu.cpp`).
- **Color Edit** — sin la fila MOTION: el personaje se queda en su pose de espera. Las listas de animaciones del juego
  tienen muchas entradas rotas (`fight/colour_editor.cpp`, `port/menu.cpp`).
- **Color Edit, a la izquierda** — el panel pasa a la izquierda y el personaje se queda a la derecha, mirando hacia el panel
  (`fight/colour_editor.cpp`, `model/model.cpp`).
- **Transparencias** — las mallas de puntos se cierran enteras: el borde de los destellos y golpes, el polvo, las barras y las
  cajas de texto (`video/see_through.h`).
- **Magneto** — sus rayos, puntos y estelas se dejan como en el arcade: TRANSPARENCY ya no los toca.
- **Sombras del fondo marino** — en el holograma submarino de la Danger Room, las sombras de la raya y de los peces sobre el
  suelo son negras y translúcidas, como las de los luchadores (`video/see_through.h`, `SeaShadows`).
