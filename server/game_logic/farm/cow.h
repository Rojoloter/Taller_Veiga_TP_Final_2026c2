#ifndef COW_H
#define COW_H


class Cow {
    static constexpr int MINUTES_PER_DAY = 1200;

    int time_since_last_production;

public:
    Cow();

    //Avisa si la vaca ya se puede ordeñar
    bool is_ready_to_milk() const;

    //Avanza el tiempo en minutos del juego para que la vaca produzca leche
    void add_time(int time);

    //Retira la leche disponible (0 o 1) y ordeña a la vaca
    int collect_milk();
};


#endif
