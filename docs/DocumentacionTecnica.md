# Documentación técnica — Stardew Taller

Para compilar e instalar, ver el [Manual de Usuario](ManualUsuario.md).

## Índice

1. [Visión general](#1-visión-general)
2. [Servidor: hilos](#2-servidor-hilos)
3. [Match: la partida](#3-match-la-partida)
4. [Cliente](#4-cliente)
5. [Protocolo](#5-protocolo)
6. [Formatos de archivo](#6-formatos-de-archivo)

## 1. Visión general

El proyecto son tres programas que comparten código:

| Programa | Target CMake | Qué hace |
|---|---|---|
| Servidor | `taller_server` | Mantiene las partidas y toda la lógica del juego. |
| Cliente | `taller_client` | Lobby, dibujado con SDL, sonido y entrada del jugador. |
| Editor | `taller_editor` | Crea mapas (`.json`) con Qt. |

Además, `taller_common` es una librería estática con lo que usan ambos lados,
y `taller_tests` contiene los tests: `./build/taller_tests`.

### Carpetas

```
common/
  messages/   structs de los mensajes y sus opcodes (el "idioma" del protocolo)
  network/    Socket, Encoder/recv_* (byte_io), Protocol base
  threads/    Thread y Queue
  map/        Map, Zone y lectura/escritura de mapas
  game/       tipos del juego compartidos (cultivos, minerales, ítems)
server/
  network/    Acceptor, ClientHandler, ServerReceiver, ServerSender, ServerProtocol
  match/      GameManager, Match (game loop), Broadcaster, TargetedEvent
  handlers/   lógica por tema: acciones, chat, cheats, cofres, regalos, mercado, centro comunitario
  game_logic/ Game y el modelo (jugadores, granja, mina, etc.)
  persistance/ guardado y carga de partidas
  config/     GameConfig (server.toml)
client/       lobby, GameLoop, estado de la partida, vistas/sprites, audio
editor/       editor de mapas
```

## 2. Servidor: hilos

El servidor usa **un hilo por cada partida** (el game loop) y **dos hilos por
cada cliente** (uno recibe y otro envía). Los hilos se comunican solo por colas
(`Queue<T>`), salvo dos estructuras protegidas por mutex: el `GameManager`
(el mapa de partidas) y el `Broadcaster` (las colas de cada jugador).

![Hilos del servidor](diagramas/hilos_servidor.png)

| Hilo | Cuántos | Qué hace |
|---|---|---|
| main | 1 | Lee `server.toml`, crea el `GameManager`, arranca el `Acceptor` y espera una `q` por entrada estándar para cerrar. |
| `Acceptor` | 1 | Acepta conexiones y crea un `ClientHandler` por cada una. Limpia los que terminaron (`reap_dead`). |
| `ServerReceiver` | 1 por cliente | **Fase lobby:** atiende `CREATE`/`JOIN`/`LIST_MAPS`/`LIST_SAVED_GAMES` y responde él mismo (el sender todavía no corre: un solo escritor en el socket). **Fase juego:** lee comandos y los empuja a la cola de la partida. |
| `ServerSender` | 1 por cliente | Saca eventos de la cola del cliente y los escribe en el socket. Lo arranca el receiver al terminar el lobby. |
| `Match` | 1 por partida | Game loop a 30 ticks/s: procesa comandos, avanza el juego y reparte los eventos. |

### Colas

- **`Queue<PlayerCommand>` (una por partida, en `Match`)**: la llenan los
  `ServerReceiver` de todos sus jugadores (`push`) y la vacía el `Match`
  (`try_pop`, sin bloquear).
- **`Queue<ServerMessage>` (una por cliente, en `ClientHandler`)**: la llena
  el `Match` a través del `Broadcaster` y la vacía el `ServerSender` (`pop`,
  bloqueante).

### Cierre

- **Un cliente se va:** el `recv` del receiver devuelve fin de conexión. El
  receiver llama a `Match::remove_player` (encola un `DisconnectCommand` y
  saca la cola del `Broadcaster`) y cierra la cola de eventos. El `pop` del
  sender lanza `ClosedQueue` y el sender termina. El `Acceptor` lo libera en
  el próximo `reap_dead`.
- **Se cierra el servidor:** al leer `q`, main hace `stop()` y `join()` del
  `Acceptor` (deja de aceptar y frena y joinea a todos los `ClientHandler`).
  Recién después, sin clientes, llama a `GameManager::stop_all()`, que frena
  y joinea cada `Match`.

## 3. Match: la partida

`Match` es la clase central del servidor. Es un `Thread` que tiene el estado
del juego y los *handlers*, que reparten la lógica por tema. Ningún
otro hilo toca el `Game`: todo cambio entra como comando por `command_queue`.

![Clases de Match](diagramas/clases_match.png)

Métodos importantes:

- **`add_player` / `remove_player`**: los llaman los `ServerReceiver`,
  por eso usan `mutex`. Asignan el id del personaje (se conserva entre
  conexiones: `player_ids` va de nombre a id), registran la cola en el
  `Broadcaster` y encolan un `JoinCommand` / `DisconnectCommand` para que el
  loop aplique el cambio sobre el `Game`.
- **`run` → `tick(dt)`**: cada tick llama a `process_commands`, que saca todos
  los comandos de la cola y los despacha con `std::visit` a un `handle(id, Comando)`.
  Después avanza el `Game` (reloj, cultivos, enemigos), junta los
  eventos en `pending` y al final los manda todos juntos con
  `Broadcaster::broadcast`.
- **`send(vector<TargetedEvent>)`**: los handlers devuelven eventos con su
  destinatario (uno o todos). Los de un jugador salen en el momento con
  `send_to`; los de todos se acumulan en `pending`.
- **`save_game`**: al empezar un día nuevo, escribe `saves/<código>.json`.

### Un comando, de punta a punta

![Secuencia de un comando](diagramas/secuencia_comando.png)

### Lobby: crear una partida

![Secuencia del lobby](diagramas/secuencia_lobby.png)

Unirse (`JOIN`) es igual pero `GameManager::join_game` busca la partida por
código en `matches`; si no está en memoria la carga de `saves/` y la arranca.

## 4. Cliente

El cliente tiene **tres hilos**: el principal (SDL: entrada, lógica de
presentación y dibujado) y dos de red, uno que envía y otro que recibe. Igual
que en el servidor, se comunican solo por colas.

![Hilos del cliente](diagramas/hilos_cliente.png)

| Hilo | Qué hace |
|---|---|
| principal (`GameLoop`) | Lee teclado/mouse, encola comandos, aplica los eventos recibidos al estado y dibuja. |
| `ClientSender` | Saca comandos de `Queue<ClientMessage>` y los manda. |
| `ClientReceiver` | Recibe eventos y los pone en `Queue<ServerMessage>`. |

El **lobby** corre antes, en el hilo principal y sin estos hilos: manda un
comando con `send_lobby_command` y espera con `receive_lobby_response`. Recién
con el `JOINED` se arrancan sender y receiver (dentro de `Connection`) y
empieza el `GameLoop`. El `ClientProtocol` se crea para el lobby y el
`GameLoop` lo recibe ya unido a una partida, junto con el `LobbyResult`
(id y código).

### GameLoop

`GameLoop::run` repite, una vez por frame:

1. **`handle_input`**: `InputHandler` (`parser`) traduce cada evento de SDL a
   una acción o a un comando. El orden de los `if` define quién recibe la
   tecla o el click.
2. **`send_movement`**: `MovementRepeater` (`caminata`) recuerda qué
   direcciones están apretadas y decide cuándo toca el próximo paso: manda un
   `MOVE` cada `step_duration_ms`.
3. **`process_server_events`**: saca **todos** los eventos de la cola sin
   bloquear (`try_pop`) y los aplica al `GameState` (`partida.update`). Antes
   de aplicarlos decide sonidos y animaciones comparando con el estado anterior.
4. **`update_music`** y **`render`** (`GameView` dibuja el `GameState`).

El cliente **no decide nada del juego**: dibuja lo que dice el servidor. Las
únicas cosas locales son visuales: la animación de una herramienta al hacer
click (`play_action`), la animación del paso y los sonidos.

### Cierre

- **El jugador sale** (botón Salir o cerrar la ventana): `running = false`.
  Se cierra la cola de salida (el sender termina), se hace shutdown del socket
  (el receiver termina) y se joinean los dos.
- **Se cae el servidor**: el receiver ve el fin de conexión y cierra la cola
  de entrada. `is_connected()` pasa a `false`, el loop termina y muestra
  "Se perdió la conexión con el servidor".

## 5. Protocolo

### Formato

Todo mensaje es `[opcode u8][campos...]`, sin largo total: cada lado sabe qué
campos siguen según el opcode.

| Tipo | Codificación |
|---|---|
| `u8`, `u16`, `u32`, `i16` | enteros en big-endian |
| `bool` | `u8` (0 o 1) |
| `string` | `[largo u16][bytes UTF-8]` |
| enum | `u8` con su valor |
| `Position` | `[x i16][y i16]` |
| lista | `[cantidad u16][elementos...]` |

El envío arma el mensaje entero en un `Encoder` y lo manda con un solo
`sendall` (`send_message`). La recepción lee campo por campo (`recv_u8`,
`recv_string`, ...).

La serialización de cada dirección está en un solo archivo: los comandos se
escriben con las funciones `encode` de `client_protocol.cpp` y se leen en
`ServerProtocol::receive_message_body`; los eventos se escriben con las
`encode` de `server_protocol.cpp` y se leen en `ClientProtocol`.

### Fases

1. **Lobby (sincrónico)**: el cliente manda un comando de lobby y espera la
   respuesta. No hay hilos sender/receiver todavía.
2. **Partida (asincrónico)**: el cliente manda comandos cuando quiere y el
   servidor manda eventos cuando pasan cosas.

### Lobby — cliente → servidor

| Opcode | Mensaje | Campos |
|---|---|---|
| 1 | `JOIN` | `inv_code string`, `player_name string`, `hairstyle u8` |
| 3 | `CREATE` | `game_name string`, `player_name string`, `hairstyle u8`, `map_name string` |
| 12 | `LIST_MAPS` | — |
| 13 | `LIST_SAVED_GAMES` | lista de `{inv_code string, player_name string}` |

### Lobby — servidor → cliente

| Opcode | Mensaje | Campos |
|---|---|---|
| 4 | `JOINED` | `id u8`, `inv_code string` |
| 5 | `LOBBY_ERROR` | `reason string` (texto para mostrar) |
| 30 | `MAPS` | lista de `string` |
| 31 | `SAVED_GAMES` | lista de `{inv_code, game_name, player_name string, hairstyle u8, multiplayer bool}` |

### Partida — cliente → servidor

| Opcode | Mensaje | Campos | Respuesta típica |
|---|---|---|---|
| 2 | `MOVE` | `dir u8` | `PLAYER_MOVED` a todos (o `ZONE` si cambió de zona) |
| 4 | `CONFIRM_NEXT_DAY` | — | `NEW_DAY` cuando confirmaron todos |
| 5 | `USE_ITEM` | `slot u8`, `target Position` | depende del objeto: `SOIL_UPDATED`, `ROCKS`, `ENEMIES`, `FURNITURE`, `PLAYER_ACTION`... |
| 6 | `INTERACT` | `target Position` | cosechar, ordeñar, abrir cofre, hablar con un comerciante, dormir |
| 7 | `CHAT` | `text string` | `CHAT_MESSAGE` (los `/comandos` van al mercado, los cheats, etc.) |
| 8 | `OFFER_GIFT` | `slot u8`, `receiver u8`, `quantity u8` | `GIFT_OFFERED` al otro |
| 9 | `ANSWER_GIFT` | `accept bool` | `INVENTORY_UPDATED` a los dos y `CHAT_MESSAGE` |
| 10 | `CHEST_MOVE` | `to_chest bool`, `slot u8`, `quantity u8` | `CHEST_CONTENTS` e `INVENTORY_UPDATED` |
| 11 | `CLOSE_CHEST` | — | Ninguna: el cliente cierra el panel solo. |
| 14 | `ENABLE_MULTIPLAYER` | — | `CHAT_MESSAGE` de sistema a todos |

### Partida — servidor → cliente

La lista completa de eventos con su opcode está en
`common/messages/opcodes.h` (enum `Event`) y sus campos en los structs de
`common/messages/*_events.h`. Se agrupan así:

| Grupo | Eventos | Cuándo llegan |
|---|---|---|
| Jugadores | `PLAYER_JOINED`, `PLAYER_MOVED`, `PLAYER_LEFT`, `PLAYER_ACTION`, `PLAYER_CONDITION` | Cuando otro jugador entra, se mueve, se va, usa una herramienta o se desmaya. A todos. |
| Mi jugador | `PLAYER_STATUS`, `INVENTORY_UPDATED`, `ZONE` | Cuando cambia mi vida/energía/oro, mi inventario o la zona donde estoy. Solo a mí. |
| Mundo | `TIME_UPDATED`, `DAY_ENDED`, `NEW_DAY`, `WORLD_MAP`, `SOIL_UPDATED`, `ANIMALS`, `FURNITURE` | El reloj, el ciclo del día y la granja. |
| Mina | `ROCKS`, `ENEMIES`, `LOOT`, `FLAMES`, `MINE_CHESTS`, `BLOOD` | Estado de un nivel; cada uno lleva el número de nivel. |
| Interacción | `CHAT_MESSAGE`, `GIFT_OFFERED`, `GIFT_CLOSED`, `CHEST_CONTENTS`, `CHEST_CLOSED`, `GAME_COMPLETED` | Chat, regalos, cofres y fin del juego. |

### Agregar un mensaje nuevo

Ejemplo real: `ENABLE_MULTIPLAYER` (el botón "Código Multiplayer").

1. `common/messages/opcodes.h`: sumar el opcode al enum (`ENABLE_MULTIPLAYER = 14`).
2. `common/messages/commands.h`: definir el struct y sumarlo al variant `ClientMessage`.
3. `ClientProtocol`: su `encode`.
4. `ServerProtocol::receive_message_body`: el `case` que lo lee.
5. `Match`: un `handle(PlayerId, const EnableMultiplayerCommand&)`.
6. Cliente: mandarlo desde donde corresponda (`GameLoop::do_panel_action`).

Para un evento nuevo es lo mismo en la otra dirección: opcode en `Event`,
struct en `*_events.h`, sumarlo a `ServerMessage`, su `encode` en
`ServerProtocol`, su lectura en `ClientProtocol` y aplicarlo en
`GameState::update` del cliente.

## 6. Formatos de archivo

El juego usa cuatro archivos de datos propios: tres en JSON (leídos y escritos
con nlohmann/json) y la configuración, en TOML.

| Archivo | Lo escribe | Lo lee | Dónde |
|---|---|---|---|
| Mapa (`<nombre>.json`) | Editor | Servidor | carpeta de mapas de los recursos |
| `server.toml` | El usuario, a mano | Servidor, al arrancar | `~/.config/stardew-taller/` (si no está, el del repo) |
| Guardado (`<código>.json`) | Servidor, al empezar cada día | Servidor, al retomar | `saves/` dentro de la carpeta desde donde se ejecuta el servidor |
| `partidas.json` | Cliente | Cliente, en el lobby | `~/.config/stardew-taller/` |

### 6.1 Mapa

Lo genera el editor y lo valida el servidor antes de listarlo
(`GameManager::list_maps`): un mapa inválido no aparece para elegir.

```json
{
  "version": 1,
  "name": "ejemplo",
  "farm":  { "width": 40, "height": 30, "ground": [[...]], "objects": [...] },
  "town":  { "width": 40, "height": 40, "ground": [[...]], "objects": [...] },
  "cave":  [ { "width": 15, "height": 15, "ground": [[...]], "objects": [...] }, ... ]
}
```

Cada zona tiene:

- **`ground`**: matriz de `height` filas por `width` columnas
  (`ground[y][x]`). Valores: `grass`, `dirt`, `path`, `water`, `stone`, `wall`.
- **`objects`**: lista de `{"type", "x", "y"}`. `x`, `y` es la esquina
  superior izquierda: los objetos grandes (cabaña, mercado) ocupan varias
  baldosas desde ahí.

| Zona | Objetos posibles |
|---|---|
| `farm` | `cabin` (obligatoria), `farm_gate`, `tree`, `rock` |
| `town` | `town_gate`, `mine_entrance`, `market`, `community_center`, comerciantes: `pierre`, `clint`, `marnie`, `robin` |
| `cave` (cada nivel) | `cave_exit`, `stairs` (salvo el último nivel), `enemy_spawn`, `ore_spawn`, `spikes`, `flamethrower` (solo sobre `wall`) |

Las reglas de cada zona son validadas por el servidor.

### 6.2 Configuración (`server.toml`)

Parámetros del juego, agrupados por sección. **Todas las claves son
obligatorias**.

| Sección | Qué configura |
|---|---|
| `[partida]` | jugadores máximos, oro inicial |
| `[tiempo]` | velocidad del día (`lento`/`medio`/`rapido`) y los ms reales por minuto de juego de cada una |
| `[jugador]` | vida, energía, velocidad, daño y alcance de la espada |
| `[energia]` | lo que cuesta cada acción |
| `[precios.*]` | semillas, cultivos, productos animales, minerales, muebles y animales |
| `[calidad]` | multiplicador de precio por calidad del cultivo |
| `[cultivos.*]` | días para cosechar, riegos por día, días para volver a dar |
| `[animales]`, `[mercado]` | límites de la granja y productos de Robin por día |
| `[enemigos.*]`, `[trampas.*]` | vida, daño, velocidad, alcance e intervalos de la mina |

Se lee en `GameConfig` y se le pasa a cada partida al crearla. La
configuración queda guardada dentro de la partida.

### 6.3 Guardado de una partida (`saves/<código>.json`)

`Match::save_game` lo escribe al empezar cada día nuevo, y 
`GameManager` lo carga al recibir un `JOIN` con un código que no
está en memoria. Lo serializa `GameSerializer`.

```json
{
  "code": "ABC123",
  "multiplayer": false,
  "characters": [ { "name": "Santi", "id": 0, "hairstyle": 3 } ],
  "game": {
    "game_name": "Mi granja",
    "day": 4,
    "map":    { ... el mapa completo, como en 6.1 ... },
    "config": { ... la configuración con la que se creó ... },
    "next_mine_group_id": 7,
    "players": [ { "id": 0, "position": {"x":..,"y":..}, "zone": {"kind":0,"level":0},
                   "health": 100, "energy": 80, "gold_coins": 55,
                   "stats": {...}, "inventory": [ {"type":..,"quality":..,"quantity":..}, null, ... ] } ],
    "farm": { "soil_blocks": [[...]], "cows": [...], "chickens": [...], "pasture": [...],
              "chests": [...], "decorations": [...],
              "cabin": { "beds": [...], "chests": [...], "decorations": [...] } },
    "community_center": { "crops": {...}, "minerals": {...}, "animal_products": {...},
                          "donated_gold": 0, "combat_progress": [...], "rewarded_players": [...] }
  }
}
```

Para tener en cuenta:

- **`characters`** asocia cada nombre de personaje con su id: al volver a
  entrar con el mismo nombre, el jugador recupera su personaje.
- **El mapa y la configuración se copian dentro del guardado**, así la partida
  no depende de que el archivo del mapa o `server.toml` sigan iguales.

### 6.4 Partidas del cliente (`partidas.json`)

No hay cuentas de usuario: el cliente recuerda en qué partidas estuvo para
ofrecer retomarlas. Lo maneja `LocalGames` (`client/lobby/local_games.cpp`).

```json
{
    "partidas": [
        { "codigo": "ABC123", "personaje": "Santi" },
        { "codigo": "XYZ789", "personaje": "Matias" }
    ]
}
```

En el lobby el cliente manda todas en un `LIST_SAVED_GAMES`; las que el
servidor no devuelve (borradas, o sin ese personaje) se sacan del archivo.
