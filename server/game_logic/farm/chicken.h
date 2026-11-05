#ifndef CHICKEN_H
#define CHICKEN_H


class Chicken {
    static constexpr int MINUTES_PER_DAY = 1200;

    int time_since_last_production;
    int available_eggs;

public:
    Chicken();

    //Avanza el tiempo en minutos del juego para que se produzcan huevos automaticamente
    void add_time(int time);

    //Devuelve la cantidad de huevos disponibles
    int get_available_eggs() const;

    //Retira todos los huevos disponibles y devuelve la cantidad retirada
    int collect_eggs();
};


#endif
