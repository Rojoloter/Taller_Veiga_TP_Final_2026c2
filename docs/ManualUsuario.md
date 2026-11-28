# Manual de Usuario — Stardew Taller

Stardew Taller es un juego de granja multijugador: cultivás, criás animales, comprás en el pueblo, bajás a la mina a pelear y picar minerales, y entre todos completan el centro comunitario para terminar el juego. Se juega con un servidor y uno o más clientes (hasta 4 jugadores por partida con la configuración por defecto).

Este manual explica cómo instalarlo, cómo ejecutarlo y cómo jugarlo, paso a paso.

## Índice

1. [Requisitos](#1-requisitos)
2. [Instalación](#2-instalación)
3. [Configuración](#3-configuración)
4. [Desinstalación](#4-desinstalación)
5. [Cómo ejecutar el juego](#5-cómo-ejecutar-el-juego)
6. [Lobby: crear, unirse y retomar una partida](#6-lobby-crear-unirse-y-retomar-una-partida)
7. [Cómo se juega](#7-cómo-se-juega)
8. [Multijugador](#8-multijugador)
9. [Editor de mapas](#9-editor-de-mapas)

---

## 1. Requisitos

- **Sistema operativo:** Ubuntu 24.04 (o Xubuntu 24.04).
- **Conexión a internet** durante la instalación: el instalador baja paquetes con `apt` y CMake descarga SDL2 y otras librerías.
- **Permisos de administrador (`sudo`)**: solo para instalar los paquetes del sistema.
- **Espacio en disco:** unos 2 GB libres para compilar.
- **Pantalla y audio** para jugar.

No hace falta instalar nada a mano: el instalador se ocupa de todo. Esto es lo que instala:

| Qué | Cómo se instala |
| --- | --- |
| Compilador y herramientas (`build-essential`, `cmake`, `git`, `pkg-config`) | `apt` |
| Qt 6 (`qt6-base-dev`), para las ventanas de menú y el editor | `apt` |
| Librerías de pantalla, audio y fuentes que necesita SDL (X11, Wayland, ALSA, PulseAudio, FreeType, Opus, FluidSynth, etc.) | `apt` |
| SDL2, SDL2_image, SDL2_mixer, SDL2_ttf, SDL2pp | las descarga CMake al compilar |
| nlohmann/json, toml++, GoogleTest | las descarga CMake al compilar |

## 2. Instalación

1. Descargá o cloná el repositorio y abrí una terminal en la carpeta del proyecto.
2. Ejecutá el instalador:

```
chmod +x install.sh
./install.sh
```

El instalador hace, en este orden:

1. Instala los paquetes del sistema (te pide la contraseña de `sudo`).
2. Compila el cliente, el servidor y el editor.
3. **Corre los tests.** Si alguno falla, no instala nada.
4. Copia los archivos a tu carpeta de usuario.

Si ya tenés los paquetes del sistema instalados y querés saltear ese paso:

```
./install.sh --sin-dependencias
```

Compilar tarda varios minutos la primera vez.

### Dónde queda instalado

| Qué | Dónde |
| --- | --- |
| Programas (`taller_server`, `taller_client`, `taller_editor`) | `~/.local/bin/` |
| Imágenes, sonidos, fuentes y mapas | `~/.local/share/stardew-taller/` |
| Archivos de configuración (`server.toml`, `client.toml`) | `~/.config/stardew-taller/` |

Para poder escribir `taller_server` (sin ruta) en cualquier terminal, la carpeta `~/.local/bin` tiene que estar en el `PATH`. En Ubuntu 24.04 lo está automáticamente si la carpeta ya existía cuando iniciaste sesión; si no, cerrá la sesión y volvé a entrar, o agregá esta línea al final de `~/.bashrc`:

```
export PATH="$HOME/.local/bin:$PATH"
```

## 3. Configuración

El juego funciona sin tocar nada. Si querés cambiar algo, editá estos archivos con cualquier editor de texto.

### `~/.config/stardew-taller/server.toml`

Lo lee el **servidor al arrancar**, así que hay que reiniciarlo para que los cambios se apliquen. Todas las claves son obligatorias: si falta alguna o tiene un valor inválido, el servidor no arranca y dice cuál es.

| Sección | Qué se puede cambiar |
| --- | --- |
| `[partida]` | `max_jugadores` (4 por defecto) y `oro_inicial_maximo`: al empezar, cada jugador recibe oro al azar entre 0 y ese valor (por defecto 100) |
| `[tiempo]` | `velocidad` = `"lento"`, `"medio"` o `"rapido"`: duración del día (21, 14 o 7 minutos reales por día) |
| `[jugador]` | vida, energía, velocidad al caminar, daño y alcance de la espada |
| `[energia]` | cuánta energía gasta cada acción (arar, regar, plantar, cosechar, picar, atacar...) |
| `[precios.*]` | precios de semillas, cultivos, productos de animales, minerales, muebles y animales |
| `[calidad]` | multiplicador del precio según la calidad del cultivo |
| `[cultivos.*]` | días para cosechar y riegos por día de cada cultivo |
| `[animales]` | cantidad máxima de vacas y de gallinas |
| `[mercado]` | cuántos productos de Robin hay por día |
| `[enemigos]` | oro máximo que suelta cada enemigo |

### `~/.config/stardew-taller/client.toml`

Guarda el volumen de la música y de los sonidos (de 0 a 100). No hace falta editarlo a mano: el juego lo actualiza cuando movés los volúmenes en el menú de configuración (tecla `ESC`).

### Dónde van los mapas y los recursos

Las imágenes, sonidos y mapas están en `~/.local/share/stardew-taller/`. Los mapas son los archivos `.json` de la carpeta `Maps/`. Cada archivo que pongas ahí y que sea un mapa válido aparece en la lista de mundos al crear una partida (ver la sección 9).

## 4. Desinstalación

```
chmod +x uninstall.sh
./uninstall.sh
```

Borra los programas, los recursos y los mapas (incluidos los que hayas creado con el editor) y la configuración. La configuración incluye partidas.json, la lista de partidas que muestra Retomar partida. Si querés conservarla:

```
./uninstall.sh --conservar-config
```
No borra las partidas guardadas por el servidor (la carpeta saves/ donde ejecutaste taller_server): si ya no las querés, borrá esa carpeta a mano. Tampoco desinstala los paquetes del sistema que instaló apt.

## 5. Cómo ejecutar el juego

Hacen falta **dos programas**: el servidor (uno solo) y el cliente (uno por jugador).

### Servidor

En una terminal:

```
taller_server 8080
```

El número es el puerto en el que escucha el servidor (8080 es un valor cómodo). Las partidas guardadas quedan en la carpeta saves/ de la carpeta donde ejecutes este comando, así que ejecutalo siempre desde la misma carpeta si querés retomarlas. Para cerrar el servidor, …

### Cliente

En otra terminal:

```
taller_client
```

Se abre una ventana que pide el servidor y el puerto.

![Pantalla de conexión](images/pantalla_conexion.png)

- **Servidor:** `localhost` si el servidor corre en tu misma computadora; si no, la dirección IP del equipo donde corre.
- **Puerto:** el mismo que usaste al iniciar el servidor (por ejemplo `8080`).

Tocá **Conectar**. Si no se puede conectar, la ventana te avisa y podés corregir los datos.

> Para jugar con otras personas, cada una ejecuta su propio `taller_client` y se conecta a la IP del equipo donde está el servidor (ver la sección 8).

### Editor de mapas

```
taller_editor
```

Se explica en la sección 9.

> Si ejecutás desde la carpeta del proyecto sin haber instalado, los programas están en `build/` y los recursos se toman de la carpeta `assets/` del repositorio.

## 6. Lobby: crear, unirse y retomar una partida

Una vez conectado, aparece el menú principal con tres botones.

![Menú del lobby](images/menu_lobby.png)

### Crear partida

1. Tocá **Crear partida**.
2. **Personalizá tu personaje:** elegí el peinado con las flechas ◄ ► y escribí el nombre del personaje. Tocá **Continuar**.

   ![Personalización del personaje](images/personalizacion.png)

3. **Escribí el nombre de la partida y elegí el mundo** de la lista. Tocá **Crear partida**.

   ![Crear partida](images/crear_partida.png)

Con **Volver** regresás a la pantalla anterior.

### Unirse a una partida

Para entrar a la partida de otra persona necesitás el **código de invitación** que ella genera (ver sección 8).

1. Tocá **Unirse a una partida** y personalizá tu personaje, igual que al crear (acá no se elige el mundo: es el de la partida).
2. Escribí el código y tocá **Unirse**. Si el código no existe o la partida está llena, te muestra un mensaje de error.

![Unirse a una partida](images/unirse_partida.png)

### Retomar partida

El juego se guarda solo al terminar cada día (cuando todos los jugadores dieron Ok, ver "El día"). No hay botón de guardar: si cerrás el juego en medio de un día, ese día se pierde y al retomar volvés al comienzo del día. La pantalla Retomar partida lista tus partidas guardadas. Por cada una muestra la imagen del personaje, el nombre de la partida, el nombre del personaje y si es multijugador.

![Retomar partida](images/retomar_partida.png)

1. Tocá **Retomar partida**.
2. Elegí una partida de la lista para continuarla con tu mismo personaje, tal como quedó al terminar el último día.
3. Con **Volver** regresás al menú del lobby.

Podés retomar cualquier partida, ya sea que la hayas creado vos o que te hayan invitado. No hace falta que el creador esté conectado.

Dónde se guarda cada cosa:

- **En el servidor:** un archivo por partida, `saves/<código>.json`, dentro de la carpeta **desde la que se ejecutó `taller_server`**. Para retomar una partida, iniciá el servidor siempre desde la misma carpeta y conectate a ese servidor.
- **En tu computadora:** la lista de partidas que jugaste (`~/.config/stardew-taller/partidas.json`). Con ella el cliente sabe qué partidas mostrar y le consulta al servidor cuáles existen.

## 7. Cómo se juega

Empezás en tu **granja**, junto a tu cabaña, con las cuatro herramientas en la barra de inventario y una cama. Cada jugador recibe oro al azar entre 0 y 100.

![Partida en la granja](images/partida_granja.png)

### La pantalla

- **Arriba a la izquierda:** el día y la hora. En la mina también dice el nivel.
- **Arriba a la derecha:** tu **vida**, tu **energía** y tu **oro**.
- **Abajo:** la **barra de inventario**, de 9 casilleros. Cada casillero guarda un tipo de objeto y se apila hasta 50 unidades. El casillero elegido se ve resaltado.

### Controles

Con la tecla `H` se abre dentro del juego una pantalla con todos los controles. También se llega desde `ESC` → **Controles**.

| Tecla / botón | Qué hace |
| --- | --- |
| Flechas o `W` `A` `S` `D` | Caminar (mantené apretado para seguir caminando) |
| `1` a `9`, o clic en la barra | Elegir un objeto del inventario |
| Clic izquierdo | Usar el objeto elegido sobre una baldosa: arar, regar, plantar, picar, atacar, colocar un mueble... |
| Clic derecho | Cosechar, ordeñar una vaca, juntar huevos y hablar con un comerciante |
| `Enter` | Abrir el chat y enviar el mensaje; también confirma el fin del día |
| `M` | Mapa general |
| `ESC` | Menú de configuración (cierra también el mapa y los paneles abiertos) |
| `H` | Pantalla de controles |

Las acciones funcionan sobre baldosas **cercanas a tu personaje** (a una baldosa de distancia, también en diagonal). Si estás lejos, el juego te avisa en el chat.

### Vida y energía

- Cada acción (arar, regar, plantar, cosechar, picar, atacar, etc.) **gasta energía**.
- Con **menos del 10% de energía** caminás a la mitad de velocidad.
- Con **menos del 20% de vida** rendís la mitad en lo que hacés (por ejemplo, el daño).
- Si la vida o la energía llegan a **0**, quedás **inconsciente**: no podés actuar y los demás jugadores te ven tirado en el piso.

### El día

Un día va de las **6 AM a las 2 AM**, y a la noche el juego se oscurece. La duración real depende de `velocidad` en `server.toml`.

Al terminar el día aparece un cartel con el botón **Ok**. **El día siguiente empieza cuando todos los jugadores le dieron Ok, y en ese momento el servidor guarda la partida automáticamente. Si no se pudo guardar, el juego sigue y avisa por el chat.**

- Si a las 2 AM estás **en tu cama** y consciente, recuperás toda la vida y la energía.
- Si no, el día siguiente arrancás con la **mitad**.
- Todos se despiertan en su cama.

Para dormir tenés que colocar tu cama **adentro de la cabaña** (una por jugador): elegila en la barra y hacé clic izquierdo en una baldosa libre.

### El mapa general

Con `M` se abre el mapa de la granja y del pueblo, con los puntos de interés (casa, mercado, mina, centro comunitario) y la posición de **todos los jugadores** en tiempo real. Los jugadores que están en la mina o en la cabaña se marcan en su entrada. Se cierra con `M` o `ESC`.

![Mapa general](images/mapa_general.png)

### Cultivar

1. **Comprá semillas** en el pueblo (las vende Pierre). Hay semillas de frutilla, cebolla de verdeo, papa y calabaza.
2. **Arar:** elegí la pala y hacé clic izquierdo sobre la tierra.
3. **Plantá:** elegí las semillas y hacé clic izquierdo sobre la tierra arada.
4. **Regá:** elegí la regadera y hacé clic izquierdo sobre el cultivo. Cada cultivo pide un número de riegos por día; si no lo regás, no crece ese día.
5. **Cosechá:** cuando esté listo, clic derecho sobre el cultivo.

| Cultivo | Días para cosechar | Riegos por día |
| --- | --- | --- |
| Frutilla | 4 (después de cosecharla vuelve a dar cada 2 días) | 2 |
| Cebolla de verdeo | 2 | 3 |
| Papa | 3 | 2 |
| Calabaza | 7 | 1 |

Cuanto mejor cuidado esté el cultivo, mejor es la **calidad** de lo que cosechás (base, bueno, excelente, increíble o perfecta), y más se paga.

### Animales

Marnie vende y compra **vacas** y **gallinas** (hasta 5 vacas y 10 gallinas, según la configuración). Se compran con el chat estando cerca de ella:

```
/comprar vaca 1
/comprar gallina 2
```

Las vacas se **ordeñan** y las gallinas dan **huevos**: clic derecho sobre el animal.

### Mercado y comerciantes

En el pueblo hay cuatro comerciantes. Para usarlos, acercate y hacé **clic derecho** sobre ellos; te saludan y te dicen qué comandos aceptan. Los comandos se escriben en el chat (`Enter`).

| Comerciante | Qué hace |
| --- | --- |
| **Pierre** | Vende semillas. Compra cultivos, leche y huevos |
| **Marnie** | Vende y compra vacas y gallinas |
| **Clint** | Compra los minerales que sacás de la mina |
| **Robin** | Vende muebles y decoración (cofre, silla, mesa, lámpara, alfombra, planta, biblioteca y cuadro). Cada día ofrece un catálogo distinto de 7 productos |

Comandos:

| Comando | Qué hace |
| --- | --- |
| `/consultar_catalogo` | Muestra lo que vende y compra ese comerciante, con precios |
| `/comprar <producto> <cantidad>` | Le comprás al comerciante |
| `/vender <producto> <cantidad>` | Le vendés al comerciante |

Ejemplos: `/comprar semilla_papa 3`, `/vender leche 2`, `/vender orbe_plata 1`.

Los nombres de los productos son: `semilla_frutilla`, `semilla_cebolla`, `semilla_papa`, `semilla_calabaza`, `frutilla`, `cebolla`, `papa`, `calabaza`, `leche`, `huevo`, `orbe_carbon`, `orbe_lapislazuli`, `orbe_plata`, `orbe_oro`, `cofre`, `silla`, `mesa`, `lampara`, `alfombra`, `planta`, `biblioteca` y `cuadro`.

### Decoración y cofres

Lo que le comprás a Robin aparece en tu inventario. Para **colocarlo**, elegilo en la barra y hacé clic izquierdo en la granja (o en la cabaña): mientras apuntás, se ve una vista previa del tamaño que ocupa. Los muebles bloquean el paso.

Un **cofre** guarda hasta 30 objetos distintos (en pilas de hasta 50). Para usarlo:

1. Hacé **clic derecho** sobre el cofre, estando al lado. Se abre un panel con sus 30 lugares.
2. **Clic izquierdo en un objeto de la barra:** lo guarda en el cofre.
3. **Clic izquierdo en un objeto del cofre:** lo pasa a tu inventario.
4. Cerralo con la cruz o con `ESC`. Si te alejás, se cierra solo.

Mientras el cofre está abierto, los clics no llegan al mundo.

![Cofre abierto](images/cofre_abierto.png)

### La mina

En el pueblo está la **entrada a la mina**: caminá hasta ella para bajar. Son **10 niveles**; en cada uno hay una escalera para bajar al siguiente y una salida para volver al pueblo.

![La mina](images/mina.png)

- **Picar:** con el pico elegido, clic izquierdo sobre las rocas. Sueltan minerales: carbón, lapislázuli, plata y oro (el oro aparece desde cierta profundidad). Los vendés a Clint.
- **Pelear:** con la espada elegida, clic izquierdo hacia el enemigo. Hay esqueletos, orcos, vampiros y calaveras, cada uno con su comportamiento. Al morir sueltan oro y, a veces, minerales.
- **Trampas:** pinches y lanzallamas lastiman si te agarran.
- **Cofres de la mina:** guardan oro; se abren con clic derecho.

Si te quedás sin vida en la mina quedás inconsciente: cuidá tu vida antes de bajar.

### El centro comunitario

Es el objetivo del juego. Está en el pueblo y tiene **5 sets** que los jugadores completan **entre todos**:

| Set | Qué hay que donar |
| --- | --- |
| Cultivos | Cultivos de calidad increíble o perfecta |
| Metales | Minerales de la mina |
| Animales | Leche y huevos |
| Pelea | No se dona: se completa derrotando a los enemigos de la mina (esqueletos, orcos, vampiros y calaveras) |
| Dinero | Oro |

Para donar: hacé **clic derecho** sobre el centro comunitario (te muestra qué falta en cada set) y después, en el chat:

```
/donar <producto> <cantidad>
/donar oro <cantidad>
```

Cada set completado da un **premio** a todos los jugadores: semillas (cultivos), vacas y gallinas (animales), más vida y energía máximas (pelea), y, con el de dinero, mejores precios en el mercado al día siguiente. Cuando se completan **los cinco sets**, aparece la pantalla de felicitaciones y el juego se da por terminado; igual podés seguir jugando en ese mundo.

![Centro comunitario completo](images/centro_comunitario.png)

### Chat

Apretá `Enter`, escribí y volvé a apretar `Enter` para enviar.

- **Mensaje público:** lo ven todos los jugadores.
- **Mensaje privado:** `@nombre mensaje`, solo lo ve ese jugador.
- Con las flechas arriba y abajo repetís lo que ya mandaste.
- Los avisos del juego (por ejemplo, "Acercate al cofre para abrirlo") también aparecen en el chat.

### Regalos

Para regalarle algo a otro jugador, elegí el objeto en tu barra y hacé **clic izquierdo sobre el otro jugador**, estando cerca. A él le aparece un cartel con **Aceptar** y **Rechazar**. Si acepta, el objeto pasa a su inventario. Las herramientas y la cama no se pueden regalar.

### Menú de configuración

Con `ESC` se abre el menú:

![Menú de configuración](images/menu_configuracion.png)

- **Música** y **Sonido:** barras de volumen; los cambios se guardan en `client.toml`.
- **Código Multiplayer:** genera el código de la partida y lo copia al portapapeles (ver sección 8).
- **Controles:** la pantalla con todos los controles.
- **Volver al juego** y **Salir del juego**.

### Trucos (cheats)

Para probar el juego sin esperar, el chat acepta estos comandos (escribí `/cheat` para verlos en pantalla):

| Comando | Qué hace |
| --- | --- |
| `/cheat vida <n>` | Pone tu vida en `n` |
| `/cheat energia <n>` | Pone tu energía en `n` |
| `/cheat oro <n>` | Suma `n` de oro (con un número negativo, resta) |
| `/cheat regar` | Riega todos los cultivos que piden agua |
| `/cheat animales` | Junta la leche y los huevos que estén listos |
| `/cheat bajar` | Baja al nivel siguiente de la mina (o entra, si estás afuera) |
| `/cheat set <cultivos\|metales\|animales\|pelea\|dinero>` | Completa ese set del centro comunitario |
| `/cheat set todos` | Completa todos los sets (y termina el juego) |

## 8. Multijugador

Una partida creada se puede abrir a otros jugadores:

1. **El jugador que creó la partida** abre el menú con `ESC` y toca **Código Multiplayer**. Aparece un código de 6 caracteres, único de esa partida, y se copia al portapapeles.
2. **Compartí el código** con los demás.
3. **Cada jugador** ejecuta `taller_client`, se conecta al mismo servidor, toca **Unirse a una partida**, personaliza su personaje y escribe el código.

Cada jugador que entra aparece en la granja con sus objetos iniciales. Los jugadores se ven entre sí, pueden chatear, hacerse regalos y completar juntos el centro comunitario. El máximo de jugadores por partida se cambia en `server.toml` (`max_jugadores`).

Para que otras computadoras se conecten al servidor, tienen que poder alcanzar la IP y el puerto del equipo donde corre `taller_server` (en una red local, la IP de ese equipo; si hay firewall, el puerto tiene que estar abierto).

## 9. Editor de mapas

El editor permite crear **mundos nuevos** o modificar los existentes: la granja, el pueblo y los 10 niveles de la mina. Se ejecuta con `taller_editor`.

### La ventana

- **Pestañas arriba:** *Granja*, *Pueblo* y *Caverna*. La Caverna tiene una sub-pestaña por nivel (*Nivel 1* a *Nivel 10*).
- **Panel izquierdo (paleta):** los tipos de suelo para pintar (pasto, tierra, agua, piedra, camino, pared) y los objetos que se pueden colocar en la zona actual (edificios, comerciantes, árboles, rocas, escaleras, trampas, puntos de aparición de enemigos y de minerales).
- **Panel derecho ("Mundo"):** el nombre del mundo, el tamaño de la zona (ancho x alto, con el botón **Aplicar**), el botón **Rellenar zona con el pincel** y la **validación**.
- **Menú Archivo:** *Nuevo*, *Abrir...*, *Guardar*, *Guardar como...* y *Salir* (con los atajos habituales: `Ctrl+N`, `Ctrl+O`, `Ctrl+S`).

### Cómo se edita

| Acción | Cómo |
| --- | --- |
| Pintar el suelo | Elegí un suelo en la paleta y hacé **clic** (o arrastrá) sobre la zona |
| Colocar un objeto | **Arrastrá** el objeto desde la paleta hasta la zona |
| Borrar un objeto | **Clic derecho** sobre él |
| Zoom | `Ctrl` + rueda del mouse |

Cada edificio, comerciante y escalera se puede colocar una sola vez; árboles, rocas, trampas y puntos de aparición no tienen límite.

### Qué tiene que tener un mundo válido

El panel **Validación** te va diciendo qué falta y muestra "Listo para guardar" cuando está todo. Un mundo tiene que tener:

- **Nombre.**
- **Granja:** la cabaña y la salida al pueblo.
- **Pueblo:** el mercado, el centro comunitario, Pierre, Marnie, Clint, Robin, la salida a la granja y la entrada a la mina.
- **Caverna:** los 10 niveles, y en cada uno la salida de la mazmorra, al menos un punto de aparición de enemigos y uno de minerales. Todos los niveles menos el último tienen una escalera.

Si guardás con errores, el editor te avisa cuáles son y te deja guardarlo igual como borrador, pero **el servidor solo ofrece los mundos válidos** en la lista de "Crear partida".

### Guardar y usar un mundo

1. Completá el nombre y armá el mapa.
2. **Archivo → Guardar** (`Ctrl+S`). Se abre un diálogo; guardá el archivo `.json` en:

   ```
   ~/.local/share/stardew-taller/Maps/
   ```

3. Al **crear una partida**, el nombre del archivo (sin `.json`) aparece en la lista de mapas. Si el servidor ya estaba abierto, no hace falta reiniciarlo: la lista se lee cada vez.

Para modificar un mapa existente, usá **Archivo → Abrir...** y elegí su `.json`.
