# Manual del proyecto

**Stardew Valley — Taller de Programación, cátedra Veiga (2.º cuatrimestre 2026) — Grupo 13**

## Integrantes y trabajo de cada uno

El grupo empezó con 4 integrantes y terminó con 3 (ver "Desvíos del plan inicial"). El trabajo se dividió por componente:

- **Matias Wang:** 
  - Protocolo de comunicación cliente-servidor: formato binario de los mensajes, serialización y deserialización a bytes, y envío y recepción por socket, usando las clases de socket, cola e hilos provistas por la cátedra.
  - Lobby del cliente: clase `Lobby`, mensajes de lobby y las pantallas Qt de conexión (IP y puerto), crear partida, unirse con código, personalización del personaje y Retomar partida (lista local de partidas jugadas).
  - Pantalla de configuración dentro del juego (volumen y Código Multiplayer) con Boton de salida in-game
  - Assets usados en el juego y Archivos TOML

- **Santiago Garcia Tuñon:**
  - Hilos del servidor: `Acceptor`, `ClientHandler`, `ServerReceiver`/`ServerSender` y `Broadcaster` (colas de eventos por jugador).
  - Lobby del servidor: `GameManager` (crear y unirse a partidas con código de invitación, listado de mapas disponibles) y atención de los comandos de lobby en el `ServerReceiver`.
  - Orquestación del servidor: `Match` (game loop por partida, cola de comandos) y la conexión entre el protocolo y la lógica del juego.
  - Handlers de la partida: `ActionHandler` (movimiento, cambio de zona, herramientas, plantar y cosechar, muebles y dormir), `ChatHandler` (chat público, privado con `@usuario` y comandos), `Market` (compra y venta con los comerciantes, catálogo rotativo de Robin) y `CheatHandler`.
  - Mapa compartido (`Map`, `Zone`, lectura de mapas) y zona interior de la cabaña.
  - Mina en la partida: aparición de enemigos, trampas y cofres por nivel, combate con la espada y loot, y los eventos de cada nivel hacia el cliente.
  - Editor de mapas: creación de la granja, el pueblo y los niveles de la cueva, con validación de las reglas de cada zona y guardado en JSON.

- **Santiago Rojo:**
  - Logica de Juego
  - Persistencia

## Desvíos del plan inicial

- **Baja de un integrante:** a final del proyecto un compañero decidio abandonar por falta de compromiso, el cual influyó en la cantidad de trabajo para los integrantes restantes.
- **Audio:** se postergó hasta el final para priorizar un juego funcional y jugable.
- **Assets:** se pensaban por componente (`client/assets`, `server/assets`, `editor/assets`) y se pasó a una única carpeta `assets/` en la raíz, la misma que instala el instalador.
- **Retomar partida:** como no hay cuentas de usuario, el cliente guarda localmente la lista de partidas jugadas y le consulta al servidor si existen y si son multijugador, siguiendo lo hablado con el corrector. El servidor guarda las partidas.
## Herramientas

- **Calidad de código:** tres pre-commit hooks, como en los trabajos anteriores:
  - `clang-format` (v14, estilo definido en `.clang-format`)
  - `cpplint` (1.6.0, configurado con `CPPLINT.cfg`)
  - `cppcheck`
- **Control de versiones:** Git y GitHub. La rama `development` es la de integración, se trabaja en ramas por funcionalidad y se integra con Pull Requests.
- **Comunicación:** Discord realizando reuniones semanales con los correctores y Meet
- **Instalador:** `install.sh` y `uninstall.sh` (instala dependencias, compila, corre los tests y copia a `~/.local/bin`, `~/.local/share/stardew-taller/` y `~/.config/stardew-taller/`).

## Documentación de aprendizaje

Además de las clases de la materia y los ejemplos de la cátedra (sockets en C++ y SDL), se usó:

- Documentación de SDL2 (wiki de libsdl.org) y de SDL2pp, para ventanas, texturas, audio y eventos.
- Documentación de Qt 6 (https://doc.qt.io/qt-6) para los widgets, señales y slots del lobby y del editor.
- Consultas con el corrector en la reunión semanal, sobre todo sobre protocolo, Retomar partida y estructura de las carpetas.


## Sugerencias para Taller

- Una clase o guía práctica de Qt y de SDL antes de empezar el trabajo final, porque se aprenden recién durante el proyecto.

## Reflexión final

### Puntos más problemáticos

- **Integración entre cliente y servidor:** cada cambio en el protocolo obliga a tocar los dos lados y los tests.
- **Persistencia tardía:** al implementarla al final, hubo que tocar muchas clases del servidor que ya estaban escritas.
- **Reorganización de carpetas:** mover archivos de `common` y `server` cambió rutas de `#include` en todos los componentes y las listas de fuentes del CMake.
- **Baja de un integrante:** Con la ausencia de un integrante aumentó la carga del resto.

### Qué cambiaríamos si empezáramos de nuevo

- **Código:**
  - Diseñar desde el principio el estado completo del juego que se guarda en disco, para que la persistencia no obligue a reabrir clases ya terminadas.
  - Partir los archivos grandes y definir la estructura de carpetas de `common` y `server` desde el inicio.
  - Usar un solo idioma en nombres de clases, archivos y comentarios.
- **Organización:**
  - Repartir el trabajo de forma más pareja a lo largo de las semanas y evitar concentrarlo al final.
  - Definir desde la primera semana quién cubre cada componente, con un reemplazo para cada uno por si alguien deja el grupo.
