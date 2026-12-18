#include "Images.h"

// The Pokitto's tables (original/src/images/images.h and the folders' headers),
// by stance: STANCE_* in src/utils/Enums.h. 0: no picture (the Pokitto's nullptr).

namespace Images {

const uint16_t Player[Stances] = {
    Asset::Player_00,              // 0
    Asset::Player_01,              // 1
    Asset::Player_02,              // 2
    Asset::Player_03,              // 3
    Asset::Player_04,              // 4
    Asset::Player_05,              // 5
    Asset::Player_06,              // 6
    Asset::Player_07,              // 7
    Asset::Player_08,              // 8
    Asset::Player_09,              // 9
    Asset::Player_10,              // 10
    Asset::Player_11,              // 11
    Asset::Player_12,              // 12
    Asset::Player_13,              // 13
    Asset::Player_14,              // 14
    Asset::Player_15,              // 15
    Asset::Player_16,              // 16
    Asset::Player_17,              // 17
    Asset::Player_18,              // 18
    Asset::Player_19,              // 19
    Asset::Player_20,              // 20
    Asset::Player_21,              // 21
    Asset::Player_22,              // 22
    Asset::Player_23,              // 23
    Asset::Player_24,              // 24
    Asset::Player_25,              // 25
    Asset::Player_26,              // 26
    Asset::Player_27,              // 27
    Asset::Player_28,              // 28
    Asset::Player_29,              // 29
    Asset::Player_30,              // 30
    Asset::Player_31,              // 31
    0,                             // 32
    0,                             // 33
    0,                             // 34
    0,                             // 35
    0,                             // 36
    0,                             // 37
    0,                             // 38
    0,                             // 39
    0,                             // 40
    0,                             // 41
    Asset::Player_42,              // 42
    Asset::Player_43,              // 43
    Asset::Player_44,              // 44
    Asset::Player_45,              // 45
    Asset::Player_46,              // 46
    Asset::Player_47,              // 47
    Asset::Player_48,              // 48
    Asset::Player_49,              // 49
    Asset::Fullbody5,              // 50
    Asset::Fullbody6,              // 51
    Asset::Fullbody7,              // 52
    Asset::Fullbody8,              // 53
    Asset::Fullbody9,              // 54
    Asset::Fullbody10,             // 55
    0,                             // 56
    0,                             // 57
    0,                             // 58
    0,                             // 59
    Asset::Princess_Sitting_Body,  // 60
    Asset::Princess_Standing,      // 61
    Asset::Princess_Kissing,       // 62
    0,                             // 63
    0,                             // 64
    0,                             // 65
    0,                             // 66
    Asset::Player_67,              // 67
    Asset::Player_68,              // 68
    Asset::Player_69,              // 69
    0,                             // 70
    0,                             // 71
    Asset::Fullbody11,             // 72
    Asset::Fullbody12,             // 73
};

const uint16_t EnemyOne[Stances] = {
    Asset::EnemyOne_00,            // 0
    Asset::EnemyOne_01,            // 1
    Asset::EnemyOne_02,            // 2
    Asset::EnemyOne_03,            // 3
    Asset::EnemyOne_04,            // 4
    Asset::EnemyOne_05,            // 5
    Asset::EnemyOne_06,            // 6
    Asset::EnemyOne_07,            // 7
    Asset::EnemyOne_08,            // 8
    Asset::EnemyOne_09,            // 9
    Asset::EnemyOne_10,            // 10
    Asset::EnemyOne_11,            // 11
    Asset::EnemyOne_12,            // 12
    Asset::EnemyOne_13,            // 13
    Asset::EnemyOne_14,            // 14
    Asset::EnemyOne_15,            // 15
    Asset::EnemyOne_16,            // 16
    Asset::EnemyOne_17,            // 17
    Asset::EnemyOne_18,            // 18
    Asset::EnemyOne_19,            // 19
    Asset::EnemyOne_20,            // 20
    Asset::EnemyOne_21,            // 21
    Asset::EnemyOne_22,            // 22
    Asset::EnemyOne_23,            // 23
    Asset::EnemyOne_24,            // 24
    Asset::EnemyOne_25,            // 25
    Asset::EnemyOne_26,            // 26
    Asset::EnemyOne_27,            // 27
    Asset::EnemyOne_28,            // 28
    Asset::EnemyOne_29,            // 29
    Asset::EnemyOne_30,            // 30
    Asset::EnemyOne_31,            // 31
    0,                             // 32
    0,                             // 33
    0,                             // 34
    0,                             // 35
    0,                             // 36
    0,                             // 37
    0,                             // 38
    0,                             // 39
    0,                             // 40
    0,                             // 41
    Asset::EnemyOne_42,            // 42
    Asset::EnemyOne_43,            // 43
    Asset::EnemyOne_44,            // 44
    Asset::EnemyOne_45,            // 45
    Asset::EnemyOne_46,            // 46
    Asset::EnemyOne_47,            // 47
    Asset::EnemyOne_48,            // 48
    Asset::EnemyOne_49,            // 49
    0,                             // 50
    0,                             // 51
    0,                             // 52
    0,                             // 53
    0,                             // 54
    0,                             // 55
    0,                             // 56
    0,                             // 57
    0,                             // 58
    0,                             // 59
    0,                             // 60
    0,                             // 61
    0,                             // 62
    0,                             // 63
    0,                             // 64
    0,                             // 65
    0,                             // 66
    Asset::EnemyOne_67,            // 67
    Asset::EnemyOne_68,            // 68
    Asset::EnemyOne_69,            // 69
    0,                             // 70
    0,                             // 71
    0,                             // 72
    0,                             // 73
};

const uint16_t EnemyTwo[Stances] = {
    Asset::EnemyTwo_00,            // 0
    Asset::EnemyTwo_01,            // 1
    Asset::EnemyTwo_02,            // 2
    Asset::EnemyTwo_03,            // 3
    Asset::EnemyTwo_04,            // 4
    Asset::EnemyTwo_05,            // 5
    Asset::EnemyTwo_06,            // 6
    Asset::EnemyTwo_07,            // 7
    Asset::EnemyTwo_08,            // 8
    Asset::EnemyTwo_09,            // 9
    Asset::EnemyTwo_10,            // 10
    Asset::EnemyTwo_11,            // 11
    Asset::EnemyTwo_12,            // 12
    Asset::EnemyTwo_13,            // 13
    Asset::EnemyTwo_14,            // 14
    Asset::EnemyTwo_15,            // 15
    Asset::EnemyTwo_16,            // 16
    Asset::EnemyTwo_17,            // 17
    Asset::EnemyTwo_18,            // 18
    Asset::EnemyTwo_19,            // 19
    Asset::EnemyTwo_20,            // 20
    Asset::EnemyTwo_21,            // 21
    Asset::EnemyTwo_22,            // 22
    Asset::EnemyTwo_23,            // 23
    Asset::EnemyTwo_24,            // 24
    Asset::EnemyTwo_25,            // 25
    Asset::EnemyTwo_26,            // 26
    Asset::EnemyTwo_27,            // 27
    Asset::EnemyTwo_28,            // 28
    Asset::EnemyTwo_29,            // 29
    Asset::EnemyTwo_30,            // 30
    Asset::EnemyTwo_31,            // 31
    0,                             // 32
    0,                             // 33
    0,                             // 34
    0,                             // 35
    0,                             // 36
    0,                             // 37
    0,                             // 38
    0,                             // 39
    0,                             // 40
    0,                             // 41
    Asset::EnemyTwo_42,            // 42
    Asset::EnemyTwo_43,            // 43
    Asset::EnemyTwo_44,            // 44
    Asset::EnemyTwo_45,            // 45
    Asset::EnemyTwo_46,            // 46
    Asset::EnemyTwo_47,            // 47
    Asset::EnemyTwo_48,            // 48
    Asset::EnemyTwo_49,            // 49
    0,                             // 50
    0,                             // 51
    0,                             // 52
    0,                             // 53
    0,                             // 54
    0,                             // 55
    0,                             // 56
    0,                             // 57
    0,                             // 58
    0,                             // 59
    0,                             // 60
    0,                             // 61
    0,                             // 62
    0,                             // 63
    0,                             // 64
    0,                             // 65
    0,                             // 66
    Asset::EnemyTwo_67,            // 67
    Asset::EnemyTwo_68,            // 68
    Asset::EnemyTwo_69,            // 69
    0,                             // 70
    0,                             // 71
    0,                             // 72
    0,                             // 73
};

// Akuma's body: the Pokitto's EnemyThree_* pictures.
const uint16_t EnemyEmperor[Stances] = {
    Asset::EnemyThree_00,          // 0
    Asset::EnemyThree_01,          // 1
    Asset::EnemyThree_02,          // 2
    Asset::EnemyThree_03,          // 3
    Asset::EnemyThree_04,          // 4
    Asset::EnemyThree_05,          // 5
    Asset::EnemyThree_06,          // 6
    Asset::EnemyThree_07,          // 7
    Asset::EnemyThree_08,          // 8
    Asset::EnemyThree_09,          // 9
    Asset::EnemyThree_10,          // 10
    Asset::EnemyThree_11,          // 11
    Asset::EnemyThree_12,          // 12
    Asset::EnemyThree_13,          // 13
    Asset::EnemyThree_14,          // 14
    Asset::EnemyThree_15,          // 15
    Asset::EnemyThree_16,          // 16
    Asset::EnemyThree_17,          // 17
    Asset::EnemyThree_18,          // 18
    Asset::EnemyThree_19,          // 19
    Asset::EnemyThree_20,          // 20
    Asset::EnemyThree_21,          // 21
    Asset::EnemyThree_22,          // 22
    Asset::EnemyThree_23,          // 23
    Asset::EnemyThree_24,          // 24
    Asset::EnemyThree_25,          // 25
    Asset::EnemyThree_26,          // 26
    Asset::EnemyThree_27,          // 27
    Asset::EnemyThree_28,          // 28
    Asset::EnemyThree_29,          // 29
    Asset::EnemyThree_30,          // 30
    Asset::EnemyThree_31,          // 31
    0,                             // 32
    0,                             // 33
    0,                             // 34
    0,                             // 35
    0,                             // 36
    0,                             // 37
    0,                             // 38
    0,                             // 39
    0,                             // 40
    0,                             // 41
    Asset::EnemyThree_42,          // 42
    Asset::EnemyThree_43,          // 43
    Asset::EnemyThree_44,          // 44
    Asset::EnemyThree_45,          // 45
    Asset::EnemyThree_46,          // 46
    Asset::EnemyThree_47,          // 47
    Asset::EnemyThree_48,          // 48
    Asset::EnemyThree_49,          // 49
    0,                             // 50
    0,                             // 51
    0,                             // 52
    0,                             // 53
    0,                             // 54
    0,                             // 55
    0,                             // 56
    0,                             // 57
    0,                             // 58
    0,                             // 59
    0,                             // 60
    0,                             // 61
    0,                             // 62
    0,                             // 63
    0,                             // 64
    0,                             // 65
    0,                             // 66
    Asset::EnemyThree_67,          // 67
    Asset::EnemyThree_68,          // 68
    Asset::EnemyThree_69,          // 69
    0,                             // 70
    0,                             // 71
    0,                             // 72
    0,                             // 73
};

const uint16_t EnemyCommon[Stances] = {
    Asset::EnemyCommon_00,         // 0
    Asset::EnemyCommon_01,         // 1
    Asset::EnemyCommon_02,         // 2
    Asset::EnemyCommon_03,         // 3
    Asset::EnemyCommon_04,         // 4
    Asset::EnemyCommon_05,         // 5
    Asset::EnemyCommon_06,         // 6
    Asset::EnemyCommon_07,         // 7
    Asset::EnemyCommon_08,         // 8
    Asset::EnemyCommon_09,         // 9
    Asset::EnemyCommon_10,         // 10
    Asset::EnemyCommon_11,         // 11
    Asset::EnemyCommon_12,         // 12
    Asset::EnemyCommon_13,         // 13
    Asset::EnemyCommon_14,         // 14
    Asset::EnemyCommon_15,         // 15
    Asset::EnemyCommon_16,         // 16
    Asset::EnemyCommon_17,         // 17
    Asset::EnemyCommon_18,         // 18
    Asset::EnemyCommon_19,         // 19
    Asset::EnemyCommon_20,         // 20
    Asset::EnemyCommon_21,         // 21
    Asset::EnemyCommon_22,         // 22
    Asset::EnemyCommon_23,         // 23
    Asset::EnemyCommon_24,         // 24
    Asset::EnemyCommon_25,         // 25
    Asset::EnemyCommon_26,         // 26
    Asset::EnemyCommon_27,         // 27
    Asset::EnemyCommon_28,         // 28
    Asset::EnemyCommon_29,         // 29
    Asset::EnemyCommon_30,         // 30
    Asset::EnemyCommon_31,         // 31
    0,                             // 32
    0,                             // 33
    0,                             // 34
    0,                             // 35
    0,                             // 36
    0,                             // 37
    0,                             // 38
    0,                             // 39
    0,                             // 40
    0,                             // 41
    Asset::EnemyCommon_42,         // 42
    Asset::EnemyCommon_43,         // 43
    Asset::EnemyCommon_44,         // 44
    Asset::EnemyCommon_45,         // 45
    Asset::EnemyCommon_46,         // 46
    Asset::EnemyCommon_47,         // 47
    Asset::EnemyCommon_48,         // 48
    Asset::EnemyCommon_49,         // 49
    0,                             // 50
    0,                             // 51
    0,                             // 52
    0,                             // 53
    0,                             // 54
    0,                             // 55
    0,                             // 56
    0,                             // 57
    0,                             // 58
    0,                             // 59
    0,                             // 60
    0,                             // 61
    0,                             // 62
    0,                             // 63
    0,                             // 64
    0,                             // 65
    0,                             // 66
    Asset::EnemyCommon_67,         // 67
    Asset::EnemyCommon_68,         // 68
    Asset::EnemyCommon_69,         // 69
    0,                             // 70
    0,                             // 71
    0,                             // 72
    0,                             // 73
};

const uint16_t Player_Idle[3] = { Asset::Player_00, Asset::Player_00_Idle_00, Asset::Player_00_Idle_01 };
const uint16_t EnemyCommon_Idle[3] = { Asset::EnemyCommon_00, Asset::EnemyCommon_00_Idle_00, Asset::EnemyCommon_00_Idle_01 };

const uint16_t Eagles[4] = { Asset::Eagle_00, Asset::Eagle_01, Asset::Eagle_02, Asset::Eagle_03 };
const uint16_t Arch_LH5_Gates[6] = { Asset::Arch_LH5_1, Asset::Arch_LH5_2, Asset::Arch_LH5_3, Asset::Arch_LH5_4, Asset::Arch_LH5_5, Asset::Arch_LH5_6 };
const uint16_t Arch_RH5_Gates[6] = { Asset::Arch_RH5_1, Asset::Arch_RH5_2, Asset::Arch_RH5_3, Asset::Arch_RH5_4, Asset::Arch_RH5_5, Asset::Arch_RH5_6 };
const uint16_t Arch_Doors[4] = { Asset::Arch_Door_00, Asset::Arch_Door_01, Asset::Arch_Door_02, Asset::Arch_Door_03 };
const uint16_t Characters[3] = { Asset::Character_00, Asset::Character_01, Asset::Character_02 };

// The Pokitto's colourEnemyImage(), as colour tables (this game's colours: the
// Pokitto's 15, peach, is 14 here).
//
// The third guard: orange (9) and white (7) to lavender (13), blue (12) to peach.
const uint8_t EnemyThreeColours[16] = { 0, 1, 2, 3, 4, 5, 6, 13, 8, 13, 10, 11, 14, 13, 14, 15 };

// Akuma's head: white (7) to orange (9), blue (12) to peach.
const uint8_t EmperorColours[16] = { 0, 1, 2, 3, 4, 5, 6, 9, 8, 9, 10, 11, 14, 13, 14, 15 };

}
