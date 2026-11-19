#include "game_view.h"

#include <algorithm>
#include <cstdlib>
#include <string>
#include <utility>
#include <vector>

#include "game_clock.h"
#include "item_sprites.h"
#include "movement_repeater.h"
#include "status_bar.h"

GameView::GameView(const std::string& title):
        sdl(SDL_INIT_VIDEO),
        window(title, SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED, ANCHO, ALTO,
               SDL_WINDOW_RESIZABLE),
        renderer(window, -1, SDL_RENDERER_ACCELERATED),
        pintor(renderer),
        camara(ANCHO, ALTO, TAM_JUGADOR),
        mapa(renderer),
        vista_panel(renderer),
        vista_fin_dia(renderer),
        texto_reloj(renderer, TAM_TEXTO_RELOJ),
        texto_slot(renderer, TAM_TEXTO_SLOT),
        texto_estado(renderer, TAM_TEXTO_ESTADO),
        texturas(renderer) {
    renderer.SetLogicalSize(ANCHO, ALTO);
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "0");
}

void GameView::forget_missing_players(const GameState& partida) {
    for (auto it = poses.begin(); it != poses.end();) {
        if (partida.get_players().count(it->first) == 0 || !partida.is_in_my_zone(it->first)) {
            it = poses.erase(it);
        } else {
            ++it;
        }
    }
}

const GameView::Pose& GameView::update_pose(PlayerId id, const Position& pos, Uint32 ahora) {
    const WorldPixel destino{pos.x * TAM_JUGADOR, pos.y * TAM_JUGADOR};
    const auto [it, nuevo] = poses.try_emplace(id, Pose{destino, pos, 0, false});
    Pose& pose = it->second;
    if (nuevo || (pose.hasta.x == pos.x && pose.hasta.y == pos.y)) {
        return pose;
    }

    // Arranca desde donde se lo está dibujando: si el paso anterior no había
    // terminado, sigue de ahí y no salta.
    pose.desde = pixel_of(pose, ahora);
    const int distancia = std::abs(pos.x - pose.hasta.x) + std::abs(pos.y - pose.hasta.y);
    if (distancia > 1) {
        // No es un paso (por ejemplo, apareció en otro lado): no se desliza.
        pose.desde = destino;
    }
    if (pos.x != pose.hasta.x) {
        pose.espejado = pos.x < pose.hasta.x;
    }
    pose.hasta = pos;
    pose.inicio_paso = ahora;
    return pose;
}

GameView::WorldPixel GameView::pixel_of(const Pose& pose, Uint32 ahora) const {
    const WorldPixel destino{pose.hasta.x * TAM_JUGADOR, pose.hasta.y * TAM_JUGADOR};
    const Uint32 transcurrido = ahora - pose.inicio_paso;
    if (transcurrido >= MovementRepeater::DURACION_PASO_MS) {
        return destino;
    }
    const float avance = static_cast<float>(transcurrido) /
                         static_cast<float>(MovementRepeater::DURACION_PASO_MS);
    return WorldPixel{
            pose.desde.x + static_cast<int>(static_cast<float>(destino.x - pose.desde.x) * avance),
            pose.desde.y + static_cast<int>(static_cast<float>(destino.y - pose.desde.y) * avance)};
}

void GameView::draw_player(const GameState& partida, PlayerId id, const Pose& pose, Uint32 ahora) {
    const bool corriendo =
            ahora - pose.inicio_paso < MovementRepeater::DURACION_PASO_MS + MARGEN_CORRER_MS;
    const CharacterAnimation animacion =
            corriendo ? CharacterAnimation::RUN : CharacterAnimation::IDLE;
    const Uint32 duracion_frame = corriendo ? FRAME_CORRER_MS : FRAME_REPOSO_MS;

    // Los pies apoyan en el centro del borde inferior de la baldosa.
    const WorldPixel lugar = pixel_of(pose, ahora);
    const ScreenPoint esquina = camara.world_to_screen(lugar.x, lugar.y);
    const SDL2pp::Point pies(esquina.x + TAM_JUGADOR / 2, esquina.y + TAM_JUGADOR);
    pintor.draw(partida.get_hairstyle(id), animacion, static_cast<int>(ahora / duracion_frame),
                pies, pose.espejado, ESCALA_PERSONAJE);
}

void GameView::render(const GameState& partida, const SettingsPanel& panel,
                      const DayEndPanel& fin_dia) {
    renderer.SetDrawColor(30, 34, 40, 255);
    renderer.Clear();

    const Uint32 ahora = SDL_GetTicks();
    forget_missing_players(partida);
    std::vector<std::pair<PlayerId, const Pose*>> jugadores;
    for (const auto& [id, pos]: partida.get_players()) {
        if (partida.is_in_my_zone(id)) {
            jugadores.emplace_back(id, &update_pose(id, pos, ahora));
        }
    }

    // La cámara sigue a mi jugador (también a mitad de un paso); el mapa se
    // dibuja antes que los personajes.
    const Zone& zona = partida.get_zone();
    const auto yo = poses.find(partida.get_my_id());
    if (yo != poses.end()) {
        const WorldPixel lugar = pixel_of(yo->second, ahora);
        camara.follow_point(lugar.x, lugar.y, zona.get_width(), zona.get_height());
    }
    mapa.render(zona, partida.get_soil(), camara);
    if (!panel.is_open() && !partida.is_waiting_ok()) {
        draw_hovered_tile(zona);
    }

    // Los de más abajo se dibujan después, así quedan por delante.
    std::sort(jugadores.begin(), jugadores.end(), [&](const auto& a, const auto& b) {
        const int ya = pixel_of(*a.second, ahora).y;
        const int yb = pixel_of(*b.second, ahora).y;
        return ya < yb || (ya == yb && a.first < b.first);
    });
    for (const auto& [id, pose]: jugadores) {
        draw_player(partida, id, *pose, ahora);
    }
    draw_night(partida);
    draw_clock(partida);
    draw_status(partida);
    draw_hotbar(partida);

    vista_fin_dia.draw(fin_dia, partida, ANCHO, ALTO);
    vista_panel.draw(panel, ANCHO, ALTO);
    renderer.Present();
}
Position GameView::tile_at(int x, int y) const { return camara.to_tile(x, y); }

void GameView::draw_hovered_tile(const Zone& zona) {
    // SDL_GetMouseState da coordenadas de la ventana (no de los eventos): hay
    // que pasarlas a la vista lógica.
    int ventana_x = 0;
    int ventana_y = 0;
    SDL_GetMouseState(&ventana_x, &ventana_y);
    float logico_x = 0;
    float logico_y = 0;
    SDL_RenderWindowToLogical(renderer.Get(), ventana_x, ventana_y, &logico_x, &logico_y);

    const int x = static_cast<int>(logico_x);
    const int y = static_cast<int>(logico_y);
    if (slot_at(x, y)) {
        return;  // El mouse está sobre la barra de inventario, no sobre el mapa.
    }
    const Position baldosa = tile_at(x, y);
    const bool en_la_zona = baldosa.x >= 0 && baldosa.y >= 0 && baldosa.x < zona.get_width() &&
                            baldosa.y < zona.get_height();
    if (!en_la_zona) {
        return;
    }
    const ScreenPoint esquina = camara.to_screen(baldosa.x, baldosa.y);
    renderer.SetDrawBlendMode(SDL_BLENDMODE_BLEND);
    renderer.SetDrawColor(255, 255, 255, 140);
    renderer.DrawRect(SDL2pp::Rect(esquina.x, esquina.y, TAM_JUGADOR, TAM_JUGADOR));
    renderer.SetDrawBlendMode(SDL_BLENDMODE_NONE);
}

// --------------------------------------------------
// Reloj y ciclo día/noche
// --------------------------------------------------

void GameView::draw_night(const GameState& partida) {
    const uint8_t alpha = game_clock::night_alpha(partida.get_minute_of_day());
    if (alpha == 0) {
        return;
    }
    renderer.SetDrawBlendMode(SDL_BLENDMODE_BLEND);
    renderer.SetDrawColor(10, 15, 50, alpha);
    renderer.FillRect(SDL2pp::Rect(0, 0, ANCHO, ALTO));
    renderer.SetDrawBlendMode(SDL_BLENDMODE_NONE);
}

void GameView::draw_clock(const GameState& partida) {
    constexpr int MARGEN = 8;
    constexpr int PADDING = 8;
    constexpr int ENTRE_LINEAS = 2;

    const std::string dia = game_clock::format_day(partida.get_day());
    const std::string hora = game_clock::format_time(partida.get_minute_of_day());
    const SDL2pp::Point tam_dia = texto_reloj.measure(dia);
    const SDL2pp::Point tam_hora = texto_reloj.measure(hora);
    const int ancho_texto = std::max(tam_dia.x, tam_hora.x);
    const int alto_texto = tam_dia.y + ENTRE_LINEAS + tam_hora.y;

    const SDL2pp::Rect panel(MARGEN, MARGEN, ancho_texto + 2 * PADDING, alto_texto + 2 * PADDING);

    renderer.SetDrawBlendMode(SDL_BLENDMODE_BLEND);
    renderer.SetDrawColor(20, 20, 20, 190);
    renderer.FillRect(panel);
    renderer.SetDrawBlendMode(SDL_BLENDMODE_NONE);
    renderer.SetDrawColor(200, 170, 110, 255);
    renderer.DrawRect(panel);

    const SDL_Color BLANCO{255, 255, 255, 255};
    texto_reloj.draw(dia, panel.x + PADDING, panel.y + PADDING, BLANCO);
    texto_reloj.draw(hora, panel.x + PADDING, panel.y + PADDING + tam_dia.y + ENTRE_LINEAS, BLANCO);
}

// --------------------------------------------------
// Vida y energía
// --------------------------------------------------

namespace {

constexpr int MARGEN_ESTADO = 8;
constexpr int PADDING_ESTADO = 8;
constexpr int ANCHO_NOMBRE = 52;  // Columna de "Vida" / "Energía".
constexpr int ANCHO_BARRA = 96;
constexpr int ALTO_BARRA = 10;
constexpr int ANCHO_NUMEROS = 52;  // Columna de "100/100".
constexpr int ALTO_FILA = 18;
constexpr int ANCHO_PANEL_ESTADO =
        2 * PADDING_ESTADO + ANCHO_NOMBRE + ANCHO_BARRA + 6 + ANCHO_NUMEROS;
constexpr int ALTO_PANEL_ESTADO = 2 * PADDING_ESTADO + 2 * ALTO_FILA;

const SDL_Color COLOR_VIDA{214, 64, 64, 255};
const SDL_Color COLOR_ENERGIA{108, 186, 72, 255};
// Debilitado: con poca vida o poca energía la barra se pone naranja.
const SDL_Color COLOR_BAJO{240, 150, 40, 255};

}  // namespace

void GameView::draw_status(const GameState& partida) {
    const PlayerStatusEvent& estado = partida.get_status();
    if (estado.max_health == 0 || estado.max_energy == 0) {
        return;  // Todavía no llegó el estado del server.
    }
    const SDL2pp::Rect panel(ANCHO - MARGEN_ESTADO - ANCHO_PANEL_ESTADO, MARGEN_ESTADO,
                             ANCHO_PANEL_ESTADO, ALTO_PANEL_ESTADO);
    renderer.SetDrawBlendMode(SDL_BLENDMODE_BLEND);
    renderer.SetDrawColor(20, 20, 20, 190);
    renderer.FillRect(panel);
    renderer.SetDrawBlendMode(SDL_BLENDMODE_NONE);
    renderer.SetDrawColor(200, 170, 110, 255);
    renderer.DrawRect(panel);

    const int y = panel.y + PADDING_ESTADO;
    draw_status_row(
            "Vida", estado.health, estado.max_health, y, COLOR_VIDA,
            status_bar::is_low(estado.health, estado.max_health, status_bar::LOW_HEALTH_PERCENT));
    draw_status_row(
            "Energía", estado.energy, estado.max_energy, y + ALTO_FILA, COLOR_ENERGIA,
            status_bar::is_low(estado.energy, estado.max_energy, status_bar::LOW_ENERGY_PERCENT));
}

void GameView::draw_status_row(const std::string& nombre, int valor, int maximo, int y,
                               const SDL_Color& color, bool baja) {
    const SDL_Color BLANCO{255, 255, 255, 255};
    const int x = ANCHO - MARGEN_ESTADO - ANCHO_PANEL_ESTADO + PADDING_ESTADO;
    const int alto_texto = texto_estado.measure(nombre).y;
    const int y_texto = y + (ALTO_FILA - alto_texto) / 2;

    texto_estado.draw(nombre, x, y_texto, BLANCO);

    const SDL2pp::Rect barra(x + ANCHO_NOMBRE, y + (ALTO_FILA - ALTO_BARRA) / 2, ANCHO_BARRA,
                             ALTO_BARRA);
    renderer.SetDrawColor(45, 35, 28, 255);
    renderer.FillRect(barra);
    const SDL_Color relleno = baja ? COLOR_BAJO : color;
    renderer.SetDrawColor(relleno.r, relleno.g, relleno.b, 255);
    renderer.FillRect(SDL2pp::Rect(barra.x, barra.y, status_bar::fill_width(valor, maximo, barra.w),
                                   barra.h));
    renderer.SetDrawColor(150, 120, 80, 255);
    renderer.DrawRect(barra);

    texto_estado.draw(std::to_string(valor) + "/" + std::to_string(maximo), barra.x + barra.w + 6,
                      y_texto, baja ? COLOR_BAJO : BLANCO);
}

// --------------------------------------------------
// Barra de inventario
// --------------------------------------------------

SDL2pp::Rect GameView::slot_rect(size_t index) const {
    const int cantidad = static_cast<int>(INVENTORY_SLOTS);
    const int ancho_total = cantidad * TAM_SLOT + (cantidad - 1) * SEPARACION_SLOTS;
    const int x0 = (ANCHO - ancho_total) / 2;
    const int y = ALTO - TAM_SLOT - MARGEN_BARRA;
    return SDL2pp::Rect(x0 + static_cast<int>(index) * (TAM_SLOT + SEPARACION_SLOTS), y, TAM_SLOT,
                        TAM_SLOT);
}

std::optional<size_t> GameView::slot_at(int x, int y) const {
    // (x, y) ya viene en la vista lógica: con SetLogicalSize, SDL convierte las
    // coordenadas de los eventos del mouse.
    for (size_t i = 0; i < INVENTORY_SLOTS; ++i) {
        const SDL2pp::Rect rect = slot_rect(i);
        const bool dentro_x = x >= rect.x && x < rect.x + rect.w;
        const bool dentro_y = y >= rect.y && y < rect.y + rect.h;
        if (dentro_x && dentro_y) {
            return i;
        }
    }
    return std::nullopt;
}

void GameView::draw_hotbar(const GameState& partida) {
    const Inventory& inventario = partida.get_inventory();
    const SDL_Color BLANCO{255, 255, 255, 255};
    const SDL_Color GRIS_CLARO{190, 190, 190, 255};
    constexpr int MARGEN_ICONO = 6;

    for (size_t i = 0; i < inventario.size(); ++i) {
        const SDL2pp::Rect rect = slot_rect(i);
        const bool elegido = (i == partida.get_selected_slot());

        renderer.SetDrawColor(60, 48, 36, 235);
        renderer.FillRect(rect);
        if (elegido) {
            renderer.SetDrawColor(255, 220, 80, 255);
            renderer.DrawRect(rect);
            renderer.DrawRect(SDL2pp::Rect(rect.x + 1, rect.y + 1, rect.w - 2, rect.h - 2));
        } else {
            renderer.SetDrawColor(150, 120, 80, 255);
            renderer.DrawRect(rect);
        }

        draw_item(inventario[i],
                  SDL2pp::Rect(rect.x + MARGEN_ICONO, rect.y + MARGEN_ICONO,
                               rect.w - 2 * MARGEN_ICONO, rect.h - 2 * MARGEN_ICONO));

        texto_slot.draw(std::to_string(i + 1), rect.x + 3, rect.y + 1, GRIS_CLARO);

        if (inventario[i].quantity > 1) {
            const std::string cantidad = std::to_string(inventario[i].quantity);
            const SDL2pp::Point tam = texto_slot.measure(cantidad);
            texto_slot.draw(cantidad, rect.x + rect.w - tam.x - 3, rect.y + rect.h - tam.y - 1,
                            BLANCO);
        }
    }
}

void GameView::draw_item(const InventorySlot& slot, const SDL2pp::Rect& area) {
    if (slot.item == ItemType::NONE) {
        return;
    }

    // No hay ícono de regadera en los assets: se dibuja con rectángulos.
    if (slot.item == ItemType::WATERING_CAN) {
        renderer.SetDrawColor(80, 140, 220, 255);
        renderer.FillRect(SDL2pp::Rect(area.x + 3, area.y + 10, 16, 14));
        renderer.FillRect(SDL2pp::Rect(area.x + 19, area.y + 14, 4, 3));
        renderer.FillRect(SDL2pp::Rect(area.x + 22, area.y + 10, 4, 5));
        renderer.SetDrawColor(140, 190, 250, 255);
        renderer.FillRect(SDL2pp::Rect(area.x + 3, area.y + 10, 16, 3));
        renderer.SetDrawColor(170, 170, 170, 255);
        renderer.DrawRect(SDL2pp::Rect(area.x + 5, area.y + 4, 12, 7));
        return;
    }

    const std::optional<SpriteRef> sprite = item_sprite_ref(slot.item, slot.quality);
    if (!sprite) {
        return;
    }
    SDL2pp::Texture& textura = texturas.get(sprite->archivo);
    // Ancho 0: el ícono es la imagen entera.
    const SDL2pp::Rect origen =
            sprite->ancho == 0 ? SDL2pp::Rect(0, 0, textura.GetWidth(), textura.GetHeight()) :
                                 SDL2pp::Rect(sprite->x, sprite->y, sprite->ancho, sprite->alto);

    // Lo más grande que entre en el slot sin deformarse.
    const float escala = std::min(static_cast<float>(area.w) / static_cast<float>(origen.w),
                                  static_cast<float>(area.h) / static_cast<float>(origen.h));
    const int ancho = static_cast<int>(static_cast<float>(origen.w) * escala);
    const int alto = static_cast<int>(static_cast<float>(origen.h) * escala);
    renderer.Copy(
            textura, origen,
            SDL2pp::Rect(area.x + (area.w - ancho) / 2, area.y + (area.h - alto) / 2, ancho, alto));
}


void GameView::show_message(const std::string& title, const std::string& text) {
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_INFORMATION, title.c_str(), text.c_str(), window.Get());
}
