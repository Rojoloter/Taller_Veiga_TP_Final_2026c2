#include "input_handler.h"

std::optional<ClientMessage> InputHandler::to_command(const SDL_Event& event) const {
    if (event.type != SDL_KEYDOWN || event.key.repeat) {
        return std::nullopt;
    }

    switch (event.key.keysym.sym) {
        case SDLK_UP:
        case SDLK_w:
            return MoveCommand{Direction::UP};
        case SDLK_DOWN:
        case SDLK_s:
            return MoveCommand{Direction::DOWN};
        case SDLK_LEFT:
        case SDLK_a:
            return MoveCommand{Direction::LEFT};
        case SDLK_RIGHT:
        case SDLK_d:
            return MoveCommand{Direction::RIGHT};
        case SDLK_RETURN:
            return ConfirmNextDayCommand{};

        default:
            return std::nullopt;
    }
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
