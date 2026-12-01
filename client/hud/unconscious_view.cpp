#include "unconscious_view.h"

#include "status_bar.h"

namespace {

// Los mismos tamaños y colores que el cartel de fin del día.
constexpr int TAM_TITULO = 22;
constexpr int TAM_TEXTO = 16;
constexpr int ENTRE_LINEAS = 28;

const SDL_Color COLOR_TITULO{255, 214, 102, 255};
const SDL_Color COLOR_TEXTO{240, 234, 214, 255};

}  // namespace

UnconsciousView::UnconsciousView(SDL2pp::Renderer& renderer):
        renderer(renderer), titulo(renderer, TAM_TITULO), texto(renderer, TAM_TEXTO) {}

void UnconsciousView::draw(const GameState& partida, int ancho_vista, int alto_vista) {
    if (!partida.am_i_unconscious() || partida.is_waiting_ok()) {
        return;
    }
    renderer.SetDrawBlendMode(SDL_BLENDMODE_BLEND);
    renderer.SetDrawColor(0, 0, 0, 150);
    renderer.FillRect(SDL2pp::Rect(0, 0, ancho_vista, alto_vista));
    renderer.SetDrawBlendMode(SDL_BLENDMODE_NONE);

    const int centro_x = ancho_vista / 2;
    int y = alto_vista / 2 - 2 * ENTRE_LINEAS;
    titulo.draw_centered("Te desmayaste", centro_x, y, COLOR_TITULO);
    y += ENTRE_LINEAS + 12;
    texto.draw_centered(status_bar::fainted_reason(partida.get_status()), centro_x, y, COLOR_TEXTO);
    y += ENTRE_LINEAS;
    texto.draw_centered("Mañana despertás en tu cama", centro_x, y, COLOR_TEXTO);
    y += ENTRE_LINEAS;
    texto.draw_centered("con la mitad de la vida y la energía.", centro_x, y, COLOR_TEXTO);
}
