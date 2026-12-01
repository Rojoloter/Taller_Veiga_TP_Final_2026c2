#include "gift_panel.h"

#include "../../../common/game/item_names.h"

namespace {

constexpr int ANCHO_BOTON = 120;
constexpr int ALTO_BOTON = 36;
constexpr int Y_BOTONES = 110;  // Relativo a la esquina superior del cartel.
constexpr int ENTRE_BOTONES = 24;

}  // namespace

GiftPanel::GiftPanel(int ancho_vista, int alto_vista):
        panel{(ancho_vista - ANCHO_PANEL) / 2, (alto_vista - ALTO_PANEL) / 2, ANCHO_PANEL,
              ALTO_PANEL},
        boton_aceptar{panel.x + (ANCHO_PANEL - 2 * ANCHO_BOTON - ENTRE_BOTONES) / 2,
                      panel.y + Y_BOTONES, ANCHO_BOTON, ALTO_BOTON},
        boton_rechazar{boton_aceptar.x + ANCHO_BOTON + ENTRE_BOTONES, panel.y + Y_BOTONES,
                       ANCHO_BOTON, ALTO_BOTON} {}

bool GiftPanel::is_accept_button(int x, int y) const { return boton_aceptar.contains(x, y); }

bool GiftPanel::is_reject_button(int x, int y) const { return boton_rechazar.contains(x, y); }

std::string GiftPanel::title(const GiftOfferedEvent& regalo) {
    return regalo.from_name + " te quiere regalar:";
}

std::string GiftPanel::gift_text(const GiftOfferedEvent& regalo) {
    return describe_items(regalo.item, regalo.quantity, regalo.quality);
}
