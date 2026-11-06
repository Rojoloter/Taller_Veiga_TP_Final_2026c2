#ifndef ENEMY_H
#define ENEMY_H


class Enemy {
protected:
    int damage_hp;
    int total_hp;
    int current_hp;

public:
    explicit Enemy(int damage_hp, int total_hp);

    //Hace que el enemigo ataque, y devuelve la cantidad de daño que produce
    virtual int attack();

    //Le quita vida al enemigo
    virtual void receive_damage(int damage_hp);

    //Devuelve la vida actual del enemigo
    int get_current_hp() const;

    virtual ~Enemy() = default;
};


#endif
