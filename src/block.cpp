#include "upgrades.hpp"
#include <iostream>
#include "shader_utils.hpp"
#include "block.hpp"

Block::Block(int type, int health) : type(type), health(health), maxHealth{health} {}

int Block::get_damage_level() {
    if (health >= maxHealth) {
        return 0; // No damage
    } else if (health >= 0.75 * maxHealth) {
        return 1; // Minor damage
    } else if (health >= 0.5 * maxHealth) {
        return 2; // Moderate damage
    } else if (health >= 0.25 * maxHealth) {
        return 3; // Severe damage
    } else {
        return 4; // Critical damage
    } 
}

void Block::take_damage(int damage) {
    health -= damage;
    if (health < 0) {
        health = 0; // Ensure health doesn't go below 0
    }
}