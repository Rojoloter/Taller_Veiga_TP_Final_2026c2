#ifndef DAY_CYCLE_H
#define DAY_CYCLE_H

#include <cstdint>
#include <map>
#include <optional>
#include <set>

#include "../../common/message.h"

#include "player.h"

enum class DayPhase { RUNNING, WAITING_OK };

struct DayTick {
    int minutos;                              
    std::optional<DayEndedEvent> fin_de_dia;  
};

class DayCycle {
    static constexpr int MINUTOS_POR_DIA = 1200;  

    DayPhase fase = DayPhase::RUNNING;
    int dia = 1;
    int minuto_del_dia = 0;       // 0 = 6:00 am, 1200 = 2:00 am
    int64_t ms_acumulados = 0;    
    int64_t ms_por_minuto;        // .toml (lento/medio/rápido)
    std::set<PlayerId> pendientes;  

    bool all_unconscious(const std::map<PlayerId, Player>& jugadores) const;
    // Saca al jugador de los pendientes; si era el último, arranca el día nuevo.
    bool release(PlayerId id);
    void start_new_day();

public:
    explicit DayCycle(int64_t ms_por_minuto);

    // Cada tick del loop. Devuelve los minutos que pasaron y, si el día terminó, el evento.
    DayTick tick(int64_t dt_ms, const std::map<PlayerId, Player>& jugadores);

    // Ok de un jugador. Devuelve true si con este Ok ya confirmaron todos y arrancó el día nuevo.
    bool confirm(PlayerId id);

    // Un jugador se desconectó. Devuelve true si eso hizo que arrancara el día nuevo.
    bool on_player_left(PlayerId id);

    int get_day() const { return dia; }
    int get_minute_of_day() const { return minuto_del_dia; }
    bool is_waiting_ok() const { return fase == DayPhase::WAITING_OK; }
};

#endif