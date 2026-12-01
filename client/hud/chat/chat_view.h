#ifndef CHAT_VIEW_H
#define CHAT_VIEW_H

#include <string>
#include <vector>

#include <SDL2/SDL.h>
#include <SDL2pp/SDL2pp.hh>

#include "../../game/game_state.h"
#include "../../render/text_renderer.h"

#include "chat_box.h"

// Dibuja el chat abajo a la izquierda, sobre la barra de inventario: los
// mensajes visibles (cada tipo con su color) y, si está abierto, la caja donde
// se escribe.
class ChatView {
    static constexpr int TAM_TEXTO = 13;

    SDL2pp::Renderer& renderer;
    TextRenderer texto;

    // Corta el texto en líneas que entran en `ancho` píxeles.
    std::vector<std::string> wrap(const std::string& linea, int ancho);
    // Texto con una sombra negra, para que se lea sobre cualquier fondo.
    void draw_shadowed(const std::string& linea, int x, int y, const SDL_Color& color);
    void draw_input(const ChatBox& chat, int y, Uint32 ahora);

public:
    // SDL_ttf tiene que estar inicializado mientras viva (ver TextRenderer).
    explicit ChatView(SDL2pp::Renderer& renderer);

    void draw(const ChatBox& chat, const GameState& partida, Uint32 ahora, int alto_vista);

    ChatView(const ChatView&) = delete;
    ChatView& operator=(const ChatView&) = delete;
};

#endif
