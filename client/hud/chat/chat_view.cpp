#include "chat_view.h"

#include <algorithm>
#include <iterator>
#include <utility>

#include "../../../common/messages/player_events.h"
#include "../hotbar_view.h"

namespace {

constexpr int MARGEN = 8;
constexpr int ANCHO_CHAT = 420;
constexpr int PADDING = 6;
constexpr int ALTO_LINEA = 16;
constexpr int ALTO_CAJA = 24;
// Parpadeo del cursor de la caja de texto.
constexpr Uint32 MEDIO_PARPADEO_MS = 500;

const SDL_Color COLOR_PUBLICO{255, 255, 255, 255};
const SDL_Color COLOR_PRIVADO{255, 150, 230, 255};
const SDL_Color COLOR_COMERCIANTE{255, 214, 102, 255};
const SDL_Color COLOR_SISTEMA{150, 200, 255, 255};
const SDL_Color COLOR_SOMBRA{0, 0, 0, 255};
const SDL_Color COLOR_AYUDA{140, 140, 140, 255};

// Lo que se ve en la caja vacía.
const char* const AYUDA = "Escribí un mensaje (@nombre para uno privado)";

SDL_Color color_of(ChatKind tipo) {
    switch (tipo) {
        case ChatKind::PUBLIC:
            return COLOR_PUBLICO;
        case ChatKind::PRIVATE:
            return COLOR_PRIVADO;
        case ChatKind::MERCHANT:
            return COLOR_COMERCIANTE;
        case ChatKind::SYSTEM:
            return COLOR_SISTEMA;
    }
    return COLOR_PUBLICO;
}

// Bytes que ocupa el caracter UTF-8 que empieza con `primero`.
size_t utf8_length(unsigned char primero) {
    if (primero >= 0xF0) {
        return 4;
    }
    if (primero >= 0xE0) {
        return 3;
    }
    if (primero >= 0xC0) {
        return 2;
    }
    return 1;
}

}  // namespace

ChatView::ChatView(SDL2pp::Renderer& renderer): renderer(renderer), texto(renderer, TAM_TEXTO) {}

std::vector<std::string> ChatView::wrap(const std::string& linea, int ancho) {
    // Se agrega de a un caracter; al pasarse del ancho se corta en el último
    // espacio (o, si la palabra no entra entera, en el medio de la palabra).
    std::vector<std::string> lineas;
    std::string actual;
    size_t i = 0;
    while (i < linea.size()) {
        const size_t largo = utf8_length(static_cast<unsigned char>(linea[i]));
        const std::string caracter = linea.substr(i, largo);
        if (!actual.empty() && texto.measure(actual + caracter).x > ancho) {
            const size_t espacio = actual.rfind(' ');
            if (espacio != std::string::npos && espacio > 0) {
                lineas.push_back(actual.substr(0, espacio));
                actual = actual.substr(espacio + 1);
            } else {
                lineas.push_back(actual);
                actual.clear();
            }
        }
        actual += caracter;
        i += largo;
    }
    if (!actual.empty()) {
        lineas.push_back(actual);
    }
    return lineas;
}

void ChatView::draw_shadowed(const std::string& linea, int x, int y, const SDL_Color& color) {
    texto.draw(linea, x + 1, y + 1, COLOR_SOMBRA);
    texto.draw(linea, x, y, color);
}

void ChatView::draw(const ChatBox& chat, const GameState& partida, Uint32 ahora, int alto_vista) {
    // La caja de texto va justo arriba de la barra de inventario; los mensajes,
    // arriba de la caja.
    const int y_caja =
            alto_vista - HotbarView::TAM_SLOT - HotbarView::MARGEN_BARRA - MARGEN - ALTO_CAJA;

    std::vector<std::pair<std::string, SDL_Color>> lineas;
    const std::vector<ChatMessageEvent>& mensajes = partida.get_chat();
    for (size_t indice: chat.visible_messages(ahora)) {
        const ChatMessageEvent& mensaje = mensajes.at(indice);
        const SDL_Color color = color_of(mensaje.kind);
        const std::vector<std::string> cortadas =
                wrap(ChatBox::format(mensaje), ANCHO_CHAT - 2 * PADDING);
        std::transform(cortadas.begin(), cortadas.end(), std::back_inserter(lineas),
                       [&color](const std::string& linea) { return std::make_pair(linea, color); });
    }

    if (!lineas.empty()) {
        const int alto_mensajes = static_cast<int>(lineas.size()) * ALTO_LINEA + 2 * PADDING;
        const int y_mensajes = y_caja - MARGEN / 2 - alto_mensajes;
        if (chat.is_open()) {
            renderer.SetDrawBlendMode(SDL_BLENDMODE_BLEND);
            renderer.SetDrawColor(20, 20, 20, 170);
            renderer.FillRect(SDL2pp::Rect(MARGEN, y_mensajes, ANCHO_CHAT, alto_mensajes));
            renderer.SetDrawBlendMode(SDL_BLENDMODE_NONE);
        }
        int y = y_mensajes + PADDING;
        for (const auto& [linea, color]: lineas) {
            draw_shadowed(linea, MARGEN + PADDING, y, color);
            y += ALTO_LINEA;
        }
    }

    if (chat.is_open()) {
        draw_input(chat, y_caja, ahora);
    }
}

void ChatView::draw_input(const ChatBox& chat, int y, Uint32 ahora) {
    const SDL2pp::Rect caja(MARGEN, y, ANCHO_CHAT, ALTO_CAJA);
    renderer.SetDrawBlendMode(SDL_BLENDMODE_BLEND);
    renderer.SetDrawColor(20, 20, 20, 220);
    renderer.FillRect(caja);
    renderer.SetDrawBlendMode(SDL_BLENDMODE_NONE);
    renderer.SetDrawColor(200, 170, 110, 255);
    renderer.DrawRect(caja);

    // Si lo escrito no entra, se muestra el final (lo último que se tipeó).
    std::string visible = chat.get_text();
    const int ancho_disponible = ANCHO_CHAT - 2 * PADDING - texto.measure("|").x;
    while (!visible.empty() && texto.measure(visible).x > ancho_disponible) {
        visible.erase(0, utf8_length(static_cast<unsigned char>(visible[0])));
    }
    const bool cursor = (ahora / MEDIO_PARPADEO_MS) % 2 == 0;
    const int y_texto = y + (ALTO_CAJA - texto.measure("A").y) / 2;
    if (visible.empty()) {
        texto.draw(AYUDA, caja.x + PADDING + texto.measure("|").x, y_texto, COLOR_AYUDA);
    }
    const std::string linea = visible + (cursor ? "|" : "");
    texto.draw(linea, caja.x + PADDING, y_texto, COLOR_PUBLICO);
}
