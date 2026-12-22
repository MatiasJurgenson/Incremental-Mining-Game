#include "upgrades.hpp"
#include <iostream>
#include "shader_utils.hpp"
#include "block.hpp"

Block::Block(int type, int health) : type(type), health(health) {}

int Block::get_damage_level() {
    if (health == 100) {
        return 0; // No damage
    } else if (health >= 80) {
        return 1; // Minor damage
    } else if (health >= 60) {
        return 2; // Moderate damage
    } else if (health >= 40) {
        return 3; // Severe damage
    } else if (health >= 20) {
        return 4; // Critical damage
    } else {
        return 5; // Destroyed
    }
}

void Block::take_damage(int damage) {
    health -= damage;
    if (health < 0) {
        health = 0; // Ensure health doesn't go below 0
    }
}