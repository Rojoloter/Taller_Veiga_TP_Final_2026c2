#ifndef CROP_H
#define CROP_H


class Crop {
    int crop_growth_time;
    int watering_interval;
    int crop_age;
    int time_from_last_water;

public:
    Crop(int growth_time, int watering_interval);

    //riega el cultivo
    void water();

    //Aumenta el contador de tiempo de edad y desde el ultimo riego
    void add_time(int time);

    //Avisa si el cultivo necesita ser regado
    bool needs_watering() const;

    //Avisa si está listo para ser cosechado
    bool is_ready_to_harvest() const;
};


#endif
