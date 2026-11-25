#include "input_handler.h"

namespace {

std::optional<Direction> direction_of(SDL_Keycode tecla) {
    switch (tecla) {
        case SDLK_UP:
        case SDLK_w:
            return Direction::UP;
        case SDLK_DOWN:
        case SDLK_s:
            return Direction::DOWN;
        case SDLK_LEFT:
        case SDLK_a:
            return Direction::LEFT;
        case SDLK_RIGHT:
        case SDLK_d:
            return Direction::RIGHT;
        default:
            return std::nullopt;
    }
}

}  // namespace

std::optional<ClientMessage> InputHandler::to_command(const SDL_Event& event) const {
    if (event.type != SDL_KEYDOWN || event.key.repeat) {
        return std::nullopt;
    }

    switch (event.key.keysym.sym) {
        case SDLK_RETURN:
            return ConfirmNextDayCommand{};

        default:
            return std::nullopt;
    }
}

std::optional<Direction> InputHandler::pressed_direction(const SDL_Event& event) const {
    // Las repeticiones automáticas del teclado se ignoran: el ritmo de los
    // pasos lo pone MovementRepeater.
    if (event.type != SDL_KEYDOWN || event.key.repeat) {
        return std::nullopt;
    }
    return direction_of(event.key.keysym.sym);
}

std::optional<Direction> InputHandler::released_direction(const SDL_Event& event) const {
    if (event.type != SDL_KEYUP) {
        return std::nullopt;
    }
    return direction_of(event.key.keysym.sym);
}
std::optional<size_t> InputHandler::slot_selected(const SDL_Event& event) const {
    if (event.type != SDL_KEYDOWN || event.key.repeat) {
        return std::nullopt;
    }
    const SDL_Keycode key = event.key.keysym.sym;
    if (key >= SDLK_1 && key <= SDLK_9) {
        return static_cast<size_t>(key - SDLK_1);
    }
    return std::nullopt;
}

bool InputHandler::is_quit(const SDL_Event& event) const { return event.type == SDL_QUIT; }

bool InputHandler::is_settings_toggle(const SDL_Event& event) const {
    return event.type == SDL_KEYDOWN && !event.key.repeat && event.key.keysym.sym == SDLK_ESCAPE;
}

bool InputHandler::is_chat_key(const SDL_Event& event) const {
    if (event.type != SDL_KEYDOWN || event.key.repeat) {
        return false;
    }
    return event.key.keysym.sym == SDLK_RETURN || event.key.keysym.sym == SDLK_KP_ENTER;
}

bool InputHandler::is_chat_erase(const SDL_Event& event) const {
    // Con la tecla apretada se sigue borrando (key.repeat).
    return event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_BACKSPACE;
}

bool InputHandler::is_chat_history_previous(const SDL_Event& event) const {
    // Con la tecla apretada se sigue yendo para atrás (key.repeat).
    return event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_UP;
}

bool InputHandler::is_chat_history_next(const SDL_Event& event) const {
    return event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_DOWN;
}

bool InputHandler::is_map_toggle(const SDL_Event& event) const {
    return event.type == SDL_KEYDOWN && !event.key.repeat && event.key.keysym.sym == SDLK_m;
}

bool InputHandler::is_controls_toggle(const SDL_Event& event) const {
    return event.type == SDL_KEYDOWN && !event.key.repeat && event.key.keysym.sym == SDLK_h;
}
