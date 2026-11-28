#ifndef INPUT_HANDLER_H
#define INPUT_HANDLER_H

#include <optional>

#include <SDL2/SDL.h>

#include "../../common/messages/commands.h"
#include "../../common/messages/types.h"

// Traduce los eventos de input de SDL a comandos para el server.
class InputHandler {
public:
    // El comando que corresponde al evento, o nullopt si no corresponde ninguno.
    // El movimiento no pasa por acá: va por pressed/released_direction, porque
    // se repite mientras la tecla está apretada (ver MovementRepeater).
    std::optional<ClientMessage> to_command(const SDL_Event& event) const;

    // La dirección de la tecla (flechas o WASD) que se apretó o se soltó, o
    // nullopt si el evento no es eso.
    std::optional<Direction> pressed_direction(const SDL_Event& event) const;
    std::optional<Direction> released_direction(const SDL_Event& event) const;

    // True si el evento pide cerrar el juego (cerrar la ventana).
    bool is_quit(const SDL_Event& event) const;
    std::optional<size_t> slot_selected(const SDL_Event& event) const;
    // True si el evento abre o cierra el panel de configuración (Escape).
    bool is_settings_toggle(const SDL_Event& event) const;
    // True si el evento abre el chat (Enter), o manda lo escrito si está abierto.
    bool is_chat_key(const SDL_Event& event) const;
    // True si el evento abre o cierra la pantalla de controles (H).
    bool is_controls_toggle(const SDL_Event& event) const;
    // True si el evento abre o cierra el mapa general (M).
    bool is_map_toggle(const SDL_Event& event) const;
    // True si el evento borra el último caracter del chat (Backspace).
    bool is_chat_erase(const SDL_Event& event) const;
    // True si el evento trae el mensaje anterior (↑) o el siguiente (↓) de los
    // que mandé, con el chat abierto.
    bool is_chat_history_previous(const SDL_Event& event) const;
    bool is_chat_history_next(const SDL_Event& event) const;
};

#endif
