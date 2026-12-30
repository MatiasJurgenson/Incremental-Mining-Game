#include "upgrades.hpp"
#include <iostream>
#include "shader_utils.hpp"
#include "inventory.hpp"
#include "audio.hpp"

UpgradeMenu::UpgradeMenu()
    : sixth_sense_lvl(0),
      mining_speed(1),
      stamina(100),
      pickaxe_level(1),
      upgrade_requirements{
          {1, 10}, // 10 iron for Mining Speed I
          {2, 10}, // 10 gold for Mining Speed II
          {3, 10}, // 10 diamond for Mining Speed III
          {1, 10}, // 10 iron for Stamina I
          {2, 10}, // 10 gold for Stamina II
          {3, 10}, // 10 diamond for Stamina III
          {0, 10}, // 10 stone for Sixth Sense I
          {1, 10}, // 10 iron for Sixth Sense II
          {2, 10}, // 10 gold for Sixth Sense III
          {1, 10}, // 10 iron for Pickaxe Upgrade I
          {2, 10}, // 10 gold for Pickaxe Upgrade II
          {3, 10}  // 10 diamond for Pickaxe Upgrade III

      },
      upgrade_statuses{0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f} {}

void UpgradeMenu::update(float mouse_x, float mouse_y, glm::vec2 viewport_size, unsigned int block_size, Inventory& inventory) {
    std::vector<int> ores = inventory.get_ore_counts();

    // lambda magic
    const auto has_required_ores = [&](int upgrade_id) {
        
        // get ore type and see if it valid
        // then check if the req is met
        const auto ore_type = static_cast<std::size_t>(upgrade_requirements[upgrade_id].x);
        return ore_type < ores.size() && ores[ore_type] >= upgrade_requirements[upgrade_id].y;
    };

    // Update the upgrade menu based on mouse input
    int regular_buffer = 100;

    int buffer_x = (viewport_size.x - 3 * block_size - regular_buffer * 2) / 2;
    int buffer_y = (viewport_size.y - 4 * block_size - regular_buffer * 2) / 2;

    glm::vec2 positions[4][3];

    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 3; ++j) {
            // Adjust the position to account for the buffer
            positions[i][j] = glm::vec2(buffer_x + regular_buffer * j + j * block_size, buffer_y + regular_buffer * i + i * block_size);    
        }
    }

    // mining speed upgrades are in the first row (indices 0, 1, 2)
    if (upgrade_statuses[0] == 0.5f || upgrade_statuses[1] == 0.5f || upgrade_statuses[2] == 0.5f) {
        int locked_id = -1;
        for (int i = 0; i < 3; ++i) {
            if (upgrade_statuses[i] == 0.5f) {
                locked_id = i;
                break;
            }
        }
        // Check if the mouse is over the mining speed upgrade
        if ((mouse_x >= positions[0][locked_id].x && mouse_x <= positions[0][locked_id].x + block_size &&
            mouse_y >= positions[0][locked_id].y && mouse_y <= positions[0][locked_id].y + block_size) && 
            has_required_ores(locked_id)) {
            mining_speed *= 2; // Double the mining speed
            upgrade_statuses[locked_id] = 1.0f; // Mark as purchased
            if (locked_id + 1 < 3) {
                upgrade_statuses[locked_id + 1] = 0.5f; // Unlock the next mining speed upgrade
            }

            // Deduct the required ores from the inventory
            inventory.update(static_cast<int>(upgrade_requirements[locked_id].x), -static_cast<int>(upgrade_requirements[locked_id].y));
            std::cout << "Mining Speed Upgrade Purchased! current speed: " << mining_speed << std::endl;

            // Play a sound effect
            game_audio.play(TASK_ROOT_PATH "/data/upgrade_get.wav", 0.5f);
        } else if ((mouse_x >= positions[0][locked_id].x && mouse_x <= positions[0][locked_id].x + block_size &&
            mouse_y >= positions[0][locked_id].y && mouse_y <= positions[0][locked_id].y + block_size) && 
            !has_required_ores(locked_id)) {
            // Play a sound effect
            game_audio.play(TASK_ROOT_PATH "/data/denied.wav", 0.5f);
        }
    }

    // stamina upgrades are in the second row (indices 3, 4, 5)
    if (upgrade_statuses[3] == 0.5f || upgrade_statuses[4] == 0.5f || upgrade_statuses[5] == 0.5f) {
        int locked_id = -1;
        for (int i = 3; i < 6; ++i) {
            if (upgrade_statuses[i] == 0.5f) {
                locked_id = i;
                break;
            }
        }
        // Check if the mouse is over the stamina upgrade
        if ((mouse_x >= positions[1][locked_id - 3].x && mouse_x <= positions[1][locked_id - 3].x + block_size &&
            mouse_y >= positions[1][locked_id - 3].y && mouse_y <= positions[1][locked_id - 3].y + block_size) && 
            has_required_ores(locked_id)) {
            stamina *= 2; // Double the stamina
            upgrade_statuses[locked_id] = 1.0f; // Mark as purchased
            if (locked_id + 1 < 6) {
                upgrade_statuses[locked_id + 1] = 0.5f; // Unlock the next stamina upgrade
            }

            // Deduct the required ores from the inventory
            inventory.update(static_cast<int>(upgrade_requirements[locked_id].x), -static_cast<int>(upgrade_requirements[locked_id].y));
            std::cout << "Stamina Upgrade Purchased! current stamina: " << stamina << std::endl;

            // Play a sound effect
            game_audio.play(TASK_ROOT_PATH "/data/upgrade_get.wav", 0.5f);
        } else if ((mouse_x >= positions[1][locked_id - 3].x && mouse_x <= positions[1][locked_id - 3].x + block_size &&
            mouse_y >= positions[1][locked_id - 3].y && mouse_y <= positions[1][locked_id - 3].y + block_size) && 
            !has_required_ores(locked_id)) {
            // Play a sound effect
            game_audio.play(TASK_ROOT_PATH "/data/denied.wav", 0.5f);
        }
    }

    // sixth sense upgrades are in the last row (indices 6, 7, 8)
    if (upgrade_statuses[6] == 0.5f || upgrade_statuses[7] == 0.5f || upgrade_statuses[8] == 0.5f) {
        int locked_id = -1;
        for (int i = 6; i < 9; ++i) {
            if (upgrade_statuses[i] == 0.5f) {
                locked_id = i;
                break;
            }
        }

        // Check if the mouse is over the sixth sense upgrade
        if ((mouse_x >= positions[2][locked_id - 6].x && mouse_x <= positions[2][locked_id - 6].x + block_size &&
            mouse_y >= positions[2][locked_id - 6].y && mouse_y <= positions[2][locked_id - 6].y + block_size) && 
            has_required_ores(locked_id)) {
            this->sixth_sense_lvl++;
            upgrade_statuses[locked_id] = 1.0f; // Mark as purchased
            if (locked_id + 1 < 9) {
                upgrade_statuses[locked_id + 1] = 0.5f; // Unlock the next sixth sense upgrade
            }
            if (locked_id == 6) {
                upgrade_statuses[0] = 0.5f; // Unlock the mining speed upgrade
                upgrade_statuses[3] = 0.5f; // Unlock the stamina upgrade
                upgrade_statuses[9] = 0.5f; // Unlock the pickaxe upgrade
            }

            // Deduct the required ores from the inventory
            inventory.update(static_cast<int>(upgrade_requirements[locked_id].x), -static_cast<int>(upgrade_requirements[locked_id].y));
            std::cout << "Sixth Sense Upgrade Purchased! Level: " << sixth_sense_lvl << std::endl;
            // Play a sound effect
            game_audio.play(TASK_ROOT_PATH "/data/upgrade_get.wav", 0.5f);
        } else if ((mouse_x >= positions[2][locked_id - 6].x && mouse_x <= positions[2][locked_id - 6].x + block_size &&
            mouse_y >= positions[2][locked_id - 6].y && mouse_y <= positions[2][locked_id - 6].y + block_size) && 
            !has_required_ores(locked_id)) {
            // Play a sound effect
            game_audio.play(TASK_ROOT_PATH "/data/denied.wav", 0.5f);
        }
    }

    // pickaxe upgrades are in the fourth row (indices 9, 10, 11)
    if (upgrade_statuses[9] == 0.5f || upgrade_statuses[10] == 0.5f || upgrade_statuses[11] == 0.5f) {
        int locked_id = -1;
        for (int i = 9; i < 12; ++i) {
            if (upgrade_statuses[i] == 0.5f) {
                locked_id = i;
                break;
            }
        }

        // Check if the mouse is over the pickaxe upgrade
        if ((mouse_x >= positions[3][locked_id - 9].x && mouse_x <= positions[3][locked_id - 9].x + block_size &&
            mouse_y >= positions[3][locked_id - 9].y && mouse_y <= positions[3][locked_id - 9].y + block_size) && 
            has_required_ores(locked_id)) {
            pickaxe_level++;
            upgrade_statuses[locked_id] = 1.0f; // Mark as purchased
            if (locked_id + 1 < 12) {
                upgrade_statuses[locked_id + 1] = 0.5f; // Unlock the next pickaxe upgrade
            }

            // Deduct the required ores from the inventory
            inventory.update(static_cast<int>(upgrade_requirements[locked_id].x), -static_cast<int>(upgrade_requirements[locked_id].y));
            std::cout << "Pickaxe Upgrade Purchased! Level: " << pickaxe_level << std::endl;
            // Play a sound effect
            game_audio.play(TASK_ROOT_PATH "/data/upgrade_get.wav", 0.5f);
        } else if ((mouse_x >= positions[3][locked_id - 9].x && mouse_x <= positions[3][locked_id - 9].x + block_size &&
            mouse_y >= positions[3][locked_id - 9].y && mouse_y <= positions[3][locked_id - 9].y + block_size) && 
            !has_required_ores(locked_id)) {
            // Play a sound effect
            game_audio.play(TASK_ROOT_PATH "/data/denied.wav", 0.5f);
        }
    }

    std::cout << "Upgrade statuses: ";
    for (const auto& status : upgrade_statuses) {
        std::cout << status << " ";
    }
    std::cout << std::endl;
}