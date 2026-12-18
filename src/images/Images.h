#pragma once

// -----------------------------------------------------------------------------
//  The Pokitto's tables of pictures (Images::Player[] ...), as IDs of pictures
//  on the SD card (src/data/Assets.h): 0 where the Pokitto had nullptr. The
//  pictures kept in flash are in Sprites.h.
// -----------------------------------------------------------------------------

#include <stdint.h>
#include "Sprites.h"
#include "../data/Assets.h"

namespace Images {

    constexpr uint8_t Stances = 74;                     // STANCE_DEFAULT .. STANCE_VICTORY_2

    // By stance (STANCE_* in src/utils/Enums.h).
    extern const uint16_t Player[Stances];
    extern const uint16_t EnemyOne[Stances];            // the guards' bodies ...
    extern const uint16_t EnemyTwo[Stances];
    extern const uint16_t EnemyEmperor[Stances];        // ... and Akuma's
    extern const uint16_t EnemyCommon[Stances];         // and their heads

    // STANCE_DEFAULT while idle (Entity::getIdleFrame()).
    extern const uint16_t Player_Idle[3];
    extern const uint16_t EnemyCommon_Idle[3];

    extern const uint16_t Eagles[4];
    extern const uint16_t Arch_LH5_Gates[6];
    extern const uint16_t Arch_RH5_Gates[6];
    extern const uint16_t Arch_Doors[4];
    extern const uint16_t Characters[3];                // the climber on the castle's cliff

    // The Pokitto recoloured the guards' pictures for the third guard and
    // Akuma (Game::colourEnemyImage()); here sprite4() draws them through these.
    extern const uint8_t EnemyThreeColours[16];
    extern const uint8_t EmperorColours[16];

}
