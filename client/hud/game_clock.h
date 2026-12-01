#ifndef GAME_CLOCK_H
#define GAME_CLOCK_H

#include <algorithm>
#include <cstdint>
#include <optional>
#include <string>

#include "../../common/map/map.h"

// Conversiones del reloj de la partida para mostrarlo. El server manda los
// minutos de juego transcurridos desde que empezó el día (TimeUpdatedEvent);
// acá solo se formatean, el cliente no avanza el tiempo por su cuenta.
//
// Un día de juego va de las 6:00 am a las 2:00 am: 20 horas = 1200 minutos.
namespace game_clock {

constexpr int DAY_START_HOUR = 6;
constexpr int MINUTES_PER_DAY = 1200;
// A partir de las 6:00 pm (720 minutos desde las 6:00 am) empieza a oscurecer.
constexpr int NIGHT_FALLS_AT = 720;
constexpr int MAX_NIGHT_ALPHA = 130;

// "6:00 AM", "12:30 PM", "2:00 AM"...
inline std::string format_time(uint16_t minute_of_day) {
    const int minutes = std::min<int>(minute_of_day, MINUTES_PER_DAY);
    const int total = (DAY_START_HOUR * 60 + minutes) % (24 * 60);
    const int hour24 = total / 60;
    const int minute = total % 60;
    const int hour12 = (hour24 % 12 == 0) ? 12 : hour24 % 12;

    std::string text = std::to_string(hour12) + ":";
    if (minute < 10) {
        text += "0";
    }
    text += std::to_string(minute);
    text += (hour24 < 12) ? " AM" : " PM";
    return text;
}

// "Día 1", "Día 2"...
inline std::string format_day(uint16_t day) { return "Día " + std::to_string(day); }

// En qué nivel de la mina estoy, para mostrarlo debajo de la hora: "Mina: nivel 3"
// (los niveles se cuentan desde 1). Vacío fuera de la mina.
inline std::string format_mine_level(const std::optional<ZoneId>& zona) {
    if (!zona || zona->kind != ZoneKind::CAVE) {
        return "";
    }
    return "Mina: nivel " + std::to_string(zona->level + 1);
}

// Opacidad (0-255) de la capa oscura que se dibuja sobre el mundo: 0 de día,
// crece linealmente desde las 6:00 pm hasta MAX_NIGHT_ALPHA a las 2:00 am.
inline uint8_t night_alpha(uint16_t minute_of_day) {
    const int minutes = std::min<int>(minute_of_day, MINUTES_PER_DAY);
    if (minutes <= NIGHT_FALLS_AT) {
        return 0;
    }
    const int progress = minutes - NIGHT_FALLS_AT;
    const int span = MINUTES_PER_DAY - NIGHT_FALLS_AT;
    return static_cast<uint8_t>(MAX_NIGHT_ALPHA * progress / span);
}

}  // namespace game_clock
#endif
