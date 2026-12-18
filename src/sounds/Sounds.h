#pragma once

// -----------------------------------------------------------------------------
//  Sound on CHGame's buzzer.
//
//  The Pokitto played Karateka's music and some of its effects from the SD
//  card, and the rest from flash, all as 8-bit samples (original/src/sound).
//  CHGame plays one note at a time, so:
//
//  - the tunes are the recordings' notes, followed by scripts/make_sounds.py
//    (Themes.h);
//  - the effects are step tables shaped like the samples they replace: the
//    blows and footsteps are thuds, the eagle a screech, the kiai a shout.
// -----------------------------------------------------------------------------

#include <CHGame.h>
#include "Themes.h"

namespace Sounds {

    // karate08, the eagle approaching: a falling cry.
    AUDIO_STEPS(EAGLE_APPROACH) = { AUDIO_STEP(2349, 2093, 40), AUDIO_STEP(2093, 1109, 70) };

    // karate09, the eagle attacking: four screeches.
    AUDIO_STEPS(EAGLE_ATTACK) = { AUDIO_STEP(2960, 2637, 60), AUDIO_REST(160), AUDIO_STEP(2960, 2637, 60), AUDIO_REST(160),
                                  AUDIO_STEP(2960, 2637, 60), AUDIO_REST(160), AUDIO_STEP(2960, 2637, 60) };

    // karate10, a kick landing: a swish into a thud.
    AUDIO_STEPS(KICK) = { AUDIO_STEP(1400, 500, 30), AUDIO_STEP(260, 110, 70) };

    // karate11, the kiai: a shout, falling.
    AUDIO_STEPS(KIAI) = { AUDIO_STEP(1661, 1480, 100), AUDIO_STEP(1480, 1175, 80) };

    // karate12, a punch landing: a sharper, shorter thud.
    AUDIO_STEPS(PUNCH) = { AUDIO_STEP(1800, 700, 24), AUDIO_STEP(220, 90, 60) };

    // karate13 and 14, footsteps: soft taps, the guards' a little lower.
    AUDIO_STEPS(STEP_PLAYER) = { AUDIO_STEP(140, 90, 16) };
    AUDIO_STEPS(STEP_ENEMY) = { AUDIO_STEP(120, 80, 16) };

    // karate15, a blow that misses: a swish.
    AUDIO_STEPS(MISS) = { AUDIO_STEP(2400, 1200, 40) };

    // karate20, the door breaking (a tune on the Pokitto): a crash.
    AUDIO_STEPS(DOOR) = { AUDIO_STEP(600, 150, 40), AUDIO_STEP(300, 500, 30), AUDIO_STEP(450, 120, 60),
                          AUDIO_STEP(200, 80, 140) };

    // In the order of SoundEffect (src/utils/Enums.h), then the door. A higher
    // priority is not cut off by a lower one.
    static const audio::Effect EFFECTS[] = {
        AUDIO_EFFECT(EAGLE_APPROACH, 3),                // EagleApproaching
        AUDIO_EFFECT(EAGLE_ATTACK, 5),                  // EagleAttacking
        AUDIO_EFFECT(KICK, 4),                          // Kick
        AUDIO_EFFECT(KIAI, 2),                          // Kiai
        AUDIO_EFFECT(PUNCH, 4),                         // Punch
        AUDIO_EFFECT(STEP_PLAYER, 1 | audio::SOFT),     // PlayerFootsteps
        AUDIO_EFFECT(STEP_ENEMY, 1 | audio::SOFT),      // EnemyFootsteps
        AUDIO_EFFECT(MISS, 2 | audio::SOFT),            // MissedPunch
        AUDIO_EFFECT(DOOR, 6),                          // the door breaking
    };

    constexpr uint8_t EFFECT_COUNT = sizeof(EFFECTS) / sizeof(EFFECTS[0]);
    constexpr uint8_t DOOR_BREAKING = 8;

    #define MELODY(n) { Themes::n, sizeof(Themes::n) / 2, Themes::UnitMs, 6 }

    // In the order of SoundTheme, up to BreakingDoor (an effect, above).
    static const audio::Melody THEMES[] = {
        MELODY(IntroPrincessToCell),
        MELODY(IntroPrincessCrying),
        MELODY(PrincessKillsPlayer),
        MELODY(PrincessNormalEnding),
        MELODY(PrincessNormalEndingShort),
        MELODY(StartOfScene),
        MELODY(TheEnd),
        MELODY(DefeatEmperor),
        MELODY(DefeatEnemy),
        MELODY(PrincessLookingUp),
        MELODY(SendOutGuard),
    };

    #undef MELODY

}
