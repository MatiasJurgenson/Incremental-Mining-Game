#pragma once

#include <vector>

class Block {
public:
    Block(int type, int health);
    void update_health(int health) { this->health = health; }
    void update_type(int type) { this->type = type; }
    int get_damage_level();
    void take_damage(int damage);
    int get_type() const { return type; }
    int get_health() const { return health; }
private:
    int type; // Type of the block (e.g., stone, iron, etc.)
    int health; // Health of the block
    int maxHealth;
};