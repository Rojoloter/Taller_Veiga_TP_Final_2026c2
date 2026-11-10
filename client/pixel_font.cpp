#include "pixel_font.h"

#include <array>
#include <cstdint>

namespace {

// Cada glifo son 7 filas de 5 bits (el bit más significativo de los 5 es la
// columna de la izquierda).
using Glyph = std::array<uint8_t, PixelFont::GLYPH_HEIGHT>;

constexpr Glyph BLANK = {0, 0, 0, 0, 0, 0, 0};

Glyph glyph_of(char c) {
    switch (c) {
        case '0': return {0b01110, 0b10001, 0b10011, 0b10101, 0b11001, 0b10001, 0b01110};
        case '1': return {0b00100, 0b01100, 0b00100, 0b00100, 0b00100, 0b00100, 0b01110};
        case '2': return {0b01110, 0b10001, 0b00001, 0b00010, 0b00100, 0b01000, 0b11111};
        case '3': return {0b11110, 0b00001, 0b00001, 0b01110, 0b00001, 0b00001, 0b11110};
        case '4': return {0b00010, 0b00110, 0b01010, 0b10010, 0b11111, 0b00010, 0b00010};
        case '5': return {0b11111, 0b10000, 0b11110, 0b00001, 0b00001, 0b10001, 0b01110};
        case '6': return {0b00110, 0b01000, 0b10000, 0b11110, 0b10001, 0b10001, 0b01110};
        case '7': return {0b11111, 0b00001, 0b00010, 0b00100, 0b01000, 0b01000, 0b01000};
        case '8': return {0b01110, 0b10001, 0b10001, 0b01110, 0b10001, 0b10001, 0b01110};
        case '9': return {0b01110, 0b10001, 0b10001, 0b01111, 0b00001, 0b00010, 0b01100};
        case ':': return {0b00000, 0b00100, 0b00100, 0b00000, 0b00100, 0b00100, 0b00000};
        case 'A': return {0b01110, 0b10001, 0b10001, 0b11111, 0b10001, 0b10001, 0b10001};
        case 'D': return {0b11110, 0b10001, 0b10001, 0b10001, 0b10001, 0b10001, 0b11110};
        case 'I': return {0b01110, 0b00100, 0b00100, 0b00100, 0b00100, 0b00100, 0b01110};
        case 'M': return {0b10001, 0b11011, 0b10101, 0b10101, 0b10001, 0b10001, 0b10001};
        case 'P': return {0b11110, 0b10001, 0b10001, 0b11110, 0b10000, 0b10000, 0b10000};
        default: return BLANK;
    }
}

}  // namespace

int PixelFont::text_width(const std::string& text, int scale) {
    if (text.empty()) {
        return 0;
    }
    const int chars = static_cast<int>(text.size());
    return (chars * GLYPH_WIDTH + (chars - 1) * GLYPH_SPACING) * scale;
}

void PixelFont::draw_text(SDL2pp::Renderer& renderer, const std::string& text,
                          int x, int y, int scale, SDL_Color color) {
    renderer.SetDrawColor(color.r, color.g, color.b, color.a);

    int cursor_x = x;
    for (const char c : text) {
        const Glyph glyph = glyph_of(c);
        for (int row = 0; row < GLYPH_HEIGHT; ++row) {
            for (int col = 0; col < GLYPH_WIDTH; ++col) {
                if (glyph[static_cast<size_t>(row)] & (1 << (GLYPH_WIDTH - 1 - col))) {
                    renderer.FillRect(SDL2pp::Rect(cursor_x + col * scale,
                                                   y + row * scale, scale, scale));
                }
            }
        }
        cursor_x += (GLYPH_WIDTH + GLYPH_SPACING) * scale;
    }
}