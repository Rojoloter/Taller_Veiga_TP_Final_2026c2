#ifndef INPUT_HANDLER_H
#define INPUT_HANDLER_H

#include <optional>

#include <SDL2/SDL.h>

#include "../common/message.h"

// Traduce los eventos de input de SDL a comandos para el server.
class InputHandler {
public:
    // El comando que corresponde al evento, o nullopt si no corresponde ninguno.
    std::optional<ClientMessage> to_command(const SDL_Event& event) const;

    // True si el evento pide cerrar el juego (cerrar la ventana).
    bool is_quit(const SDL_Event& event) const;
    std::optional<size_t> slot_selected(const SDL_Event& event) const;
    // True si el evento abre o cierra el panel de configuración (Escape).
    bool is_settings_toggle(const SDL_Event& event) const;
};

#endif
