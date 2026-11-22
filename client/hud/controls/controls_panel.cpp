#include "controls_panel.h"

namespace {

constexpr int ANCHO_BOTON = 160;
constexpr int ALTO_BOTON = 36;
constexpr int MARGEN_INFERIOR = 18;

}  // namespace

ControlsPanel::ControlsPanel(int ancho_vista, int alto_vista):
        panel{(ancho_vista - ANCHO_PANEL) / 2, (alto_vista - ALTO_PANEL) / 2, ANCHO_PANEL,
              ALTO_PANEL},
        boton_volver{panel.x + (ANCHO_PANEL - ANCHO_BOTON) / 2,
                     panel.y + ALTO_PANEL - MARGEN_INFERIOR - ALTO_BOTON, ANCHO_BOTON, ALTO_BOTON} {
}

void ControlsPanel::mouse_down(int x, int y) {
    if (abierto && boton_volver.contains(x, y)) {
        close();
    }
}

std::vector<ControlSection> ControlsPanel::controls() {
    return {
            {"Moverse y objetos",
             {{"Flechas / WASD", "Caminar (mantener para seguir caminando)"},
              {"1 a 9  o  clic en la barra", "Elegir un objeto del inventario"}}},
            {"Acciones",
             {{"Clic izquierdo", "Usar el objeto elegido: arar, regar, plantar..."},
              {"Clic derecho", "Cosechar, ordeñar la vaca, juntar los huevos"},
              {"Clic derecho", "Hablar con un comerciante (y usar sus comandos)"},
              {"Enter  o  clic en Ok", "Confirmar el fin del día"}}},
            {"Chat y comerciantes",
             {{"Enter", "Abrir el chat y mandar el mensaje"},
              {"@nombre mensaje", "Mensaje privado a un jugador"},
              {"/consultar_catalogo", "Ver qué vende y compra el comerciante"},
              {"/comprar producto N", "Comprarle N de un producto"},
              {"/vender producto N", "Venderle N de un producto"}}},
            {"Ventanas",
             {{"M", "Mapa general"},
              {"ESC", "Configuración (volumen, código multiplayer, salir)"},
              {"H", "Esta pantalla de controles"}}},
            {"Trucos (en el chat)",
             {{"/cheat vida N", "Poner la vida en N"},
              {"/cheat energia N", "Poner la energía en N"},
              {"/cheat oro N", "Sumar N de oro (con N negativo, resta)"},
              {"/cheat regar", "Regar todos los cultivos que piden agua"}}},
    };
}
