#include "day_cycle.h"

#include "../server_error.h"

#include <algorithm>


DayCycle::DayCycle(const int64_t ms_per_minute, const int initial_day):
        dia(initial_day), ms_por_minuto(ms_per_minute) {
    if (ms_per_minute <= 0 || initial_day < 1) {
        throw InvalidTimeError();
    }
}

bool DayCycle::all_unconscious(const std::map<PlayerId, Player>& jugadores) const {
    return std::all_of(jugadores.begin(), jugadores.end(),
                       [](const auto& par) { return par.second.is_unconscious(); });
}
void DayCycle::start_new_day() {
    ++dia;
    minuto_del_dia = 0;
    ms_acumulados = 0;
    fase = DayPhase::RUNNING;
}
bool DayCycle::release(PlayerId id) {
    pendientes.erase(id);
    if (!pendientes.empty()) {
        return false;
    }
    start_new_day();
    return true;
}
DayTick DayCycle::tick(int64_t dt_ms, const std::map<PlayerId, Player>& jugadores) {
    if (fase != DayPhase::RUNNING || jugadores.empty()) {
        return {0, std::nullopt};
    }
    ms_acumulados += dt_ms;
    int minutos = 0;
    while (ms_acumulados >= ms_por_minuto && minuto_del_dia < MINUTOS_POR_DIA) {
        ms_acumulados -= ms_por_minuto;
        ++minuto_del_dia;
        ++minutos;
    }

    const bool por_reloj = minuto_del_dia >= MINUTOS_POR_DIA;
    if (por_reloj || all_unconscious(jugadores)) {
        fase = DayPhase::WAITING_OK;
        pendientes.clear();
        for (const auto& [id, jugador]: jugadores) {
            pendientes.insert(id);
        }
        return {minutos, DayEndedEvent{dia, por_reloj ? DayEndReason::CLOCK :
                                                        DayEndReason::ALL_UNCONSCIOUS}};
    }
    return {minutos, std::nullopt};
}


bool DayCycle::confirm(PlayerId id) {
    if (fase != DayPhase::WAITING_OK) {
        return false;
    }
    return release(id);
}

bool DayCycle::on_player_left(PlayerId id) {
    if (fase != DayPhase::WAITING_OK) {
        return false;
    }
    return release(id);
}
