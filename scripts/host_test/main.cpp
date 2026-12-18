// Plays Karateka on this computer (not the board): an autopilot through the
// splash, the title, the dojo, the story and every scene of the game (fighting
// at random, and skipping a fight with START, the Pokitto's C, when it goes on
// too long; it cannot lose), to the ending and back to the title. It saves a frame of each
// new state, and a few of each fight, to shots/*.ppm (run.sh), and stops on
// any undefined behaviour (UBSan), a bad colour or an SD card error.
#include <stdio.h>
#include <stdlib.h>
#include <string>
#include <map>
#include <set>
#include "CHGame.h"
#include "Fat.h"
#define private public                     // the harness looks at the game's state
#include "src/Game.h"
#undef private
#include "src/data/Data.h"
#include "src/utils/Palettes.h"

extern long sdReads;
Game game;

static std::set<uint16_t> frameBlocks;
static long streamed = 0;
namespace Data {
    void trace(uint16_t b) { frameBlocks.insert(b); }
    void traceStream(uint16_t n) { streamed += n; }
}

// What the panel shows: what the flushes sent it (PD::endFrame()).
static void shot(const std::string &name) {
    std::string path = "shots/" + name + ".ppm";
    FILE *f = fopen(path.c_str(), "wb"); fprintf(f, "P6 128 128 255\n");
    for (int y = 0; y < 128; y++) for (int x = 0; x < 128; x++) {
        uint16_t c = gfx_panel[y * 128 + x];
        uint8_t rgb[3] = { (uint8_t)((c >> 8 & 15) * 17), (uint8_t)((c >> 4 & 15) * 17), (uint8_t)((c & 15) * 17) };
        fwrite(rgb, 1, 3, f);
    }
    fclose(f);
    printf("  frame %6u  seq %2u  %-28s sd reads so far %ld\n", chgame.frameCount, game.gameStateDetails.sequence, name.c_str(), sdReads);
}

static std::string stateName(uint8_t s) {
    switch (s) {
        case GAME_STATE_FOLLOW_SEQUENCE: return "FollowSequence";
        case GAME_STATE_TITLE_SCENE_INIT: case GAME_STATE_TITLE_SCENE: return "Title";
        case GAME_STATE_CASTLE_SCENE_INIT: case GAME_STATE_CASTLE_SCENE: return "Castle";
        case GAME_STATE_EMPEROR_INIT: case GAME_STATE_EMPEROR: return "Emperor";
        case GAME_STATE_PLAY_INIT: case GAME_STATE_PLAY: return "Play";
        case GAME_STATE_ENEMY_APPROACH_INIT: case GAME_STATE_ENEMY_APPROACH: return "EnemyApproach";
        case GAME_STATE_EAGLE_APPROACH_INIT: case GAME_STATE_EAGLE_APPROACH: return "EagleApproach";
        case GAME_STATE_THE_END: return "TheEnd";
        case GAME_STATE_GO_THROUGH_GATE: return "Gate";
        case GAME_STATE_ENTRANCE_INIT: case GAME_STATE_ENTRANCE: return "Entrance";
        case GAME_STATE_PRINCESS_BANISHMENT: return "Banishment";
        case GAME_STATE_PRINCESS_SITTING: return "PrincessSitting";
        case GAME_STATE_FINAL_SCENE_INIT: case GAME_STATE_FINAL_SCENE: return "FinalScene";
        case GAME_STATE_SPLASH_SCREEN_INIT: case GAME_STATE_SPLASH_SCREEN: return "Splash";
        case GAME_STATE_INTRO_TEXT_INIT: case GAME_STATE_INTRO_TEXT: return "Intro";
        case GAME_STATE_EXTRO_TEXT_INIT: case GAME_STATE_EXTRO_TEXT: return "Extro";
        case GAME_STATE_INSTRUCTIONS_INIT: case GAME_STATE_INSTRUCTIONS: return "Dojo";
        default: return "State" + std::to_string(s);
    }
}

// A frame, as the sketch's loop() runs it.
static void frame(uint8_t buttons) {
    chgame.now = buttons;
    chgame.frameCount++;
    frameBlocks.clear();
    Data::newFrame();
    PD::applyClip();
    game.loop();
    if (Data::status() != Data::Status::OK) { printf("Data error %d at frame %u\n", (int)Data::status(), chgame.frameCount); exit(1); }
    PD::endFrame();
}

int main(int argc, char **argv) {

    long frames = argc > 1 ? atol(argv[1]) : 60000;
    pal::init(Palettes::Splash);

    // Where the card's file may be: the top folder, or SDCARD/ (the game's folder copied whole); else NoFile.
    {
        system("rm -rf cardtest && mkdir -p cardtest/SDCARD cardtest/empty && cp ../../sdcard/KARATEKA.DAT cardtest/SDCARD/");
        hostCardRoot = "cardtest";              Data::Status inFolder = Data::begin();
        hostCardRoot = "cardtest/empty";        Data::Status none = Data::begin(); int8_t noneWhy = Data::detail();
        hostCardRoot = "../../sdcard";          Data::Status top = Data::begin();
        system("rm -rf cardtest");
        bool ok = top == Data::Status::OK && inFolder == Data::Status::OK && none == Data::Status::NoFile && noneWhy == fat::E_NOTFOUND;
        printf("card file: top folder %d, SDCARD/ %d, missing %d (%d): %s\n", (int)top, (int)inFolder, (int)none, noneWhy, ok ? "as expected" : "FAILED");
        if (!ok) return 1;
    }

    game.setup();

    std::string last; long since = 0;
    std::map<std::string, int> seen;
    std::map<std::string, std::pair<long, long>> reads;     // frames, reads
    std::map<size_t, long> blocksPerFrame;
    uint8_t held = 0;
    bool dojoDone = false;
    int laps = 0;
    long r0;

    for (long f = 0; f < frames; f++) {

        uint8_t s = game.gameStateDetails.getCurrState();
        std::string name = stateName(s);
        if (name != last) {
            if (last == "TheEnd" && name != "TheEnd" && seen["Extro"]) laps++;
            since = 0; last = name;
        }
        else since++;
        if (laps == 1 && name == "Title") { shot("Title_again"); break; }            // round the whole game once

        uint8_t tap = 0;

        if (name == "Play" || name == "Dojo") {
            if (since % 10 == 0) {
                static const uint8_t moves[] = { A_BUTTON, A_BUTTON | UP_BUTTON, A_BUTTON | RIGHT_BUTTON, A_BUTTON | DOWN_BUTTON,
                                                 B_BUTTON, B_BUTTON | UP_BUTTON, B_BUTTON | RIGHT_BUTTON, B_BUTTON | DOWN_BUTTON,
                                                 RIGHT_BUTTON, RIGHT_BUTTON, UP_BUTTON, DOWN_BUTTON, 0 };
                held = moves[rand() % (sizeof moves)];
            }
            if (name == "Play" && (since == 150 || since == 700)) shot("Play_" + std::to_string(game.gameStateDetails.sequence) + "_" + std::to_string(since));
            if (name == "Dojo" && since % 400 == 200) shot(name + "_" + std::to_string(++seen[name]));
            if (name == "Play" && since == 1600) tap = START_BUTTON;        // skip a long fight (the Pokitto's C)
            if (name == "Dojo" && since == 1200) { tap = START_BUTTON; dojoDone = true; }
        }
        else {
            held = 0;
            if (since == 30 && seen[name]++ == 0) shot(name);
            if (name == "Splash" && since == 40) tap = A_BUTTON;
            if (name == "Title" && since == 60) tap = dojoDone ? A_BUTTON : B_BUTTON;
            if (name == "Intro" && (since == 60 || since == 300 || since == 600)) shot("Intro_" + std::to_string(since));
            if (name == "Intro" && since == 640) tap = A_BUTTON;
            if (name == "Extro" && (since == 100 || since == 250)) shot("Extro_" + std::to_string(since));
            if (name == "Extro" && since == 450) shot("Extro_Time");
            if (name == "Extro" && since == 500) tap = A_BUTTON;
            if (name == "TheEnd" && since == 60) tap = A_BUTTON;
            if ((name == "Emperor" || name == "FinalScene" || name == "PrincessSitting" || name == "Banishment" || name == "Entrance" || name == "Gate"
                 || name == "EnemyApproach") && since % 120 == 60) shot(name + "_" + std::to_string(game.gameStateDetails.sequence) + "_" + std::to_string(since));
        }

        if (getenv("DBG") && name == "Dojo" && since % 100 == 0) printf("dojo %ld held %02x stance %d empty %d count %d frame %d instr %d\n", since, held|tap, game.player.getStance(), game.player.isEmpty(), game.playerStack.getCount(), game.player.getStackFrame(), game.instructionVariables.instruction);
        if (name == "Play" && game.player.getHealth() < 60) game.player.setHealth(HEALTH_STARTING_POINTS);    // the autopilot is no fighter
        r0 = sdReads;
        frame(held | tap);
        reads[name].first++; reads[name].second += sdReads - r0;
        if (name == "Play") blocksPerFrame[frameBlocks.size()]++;
    }

    printf("final state %s after %u frames; laps %d; %ld SD reads (%ld streamed); %d effects, %d melodies\n",
           stateName(game.gameStateDetails.getCurrState()).c_str(), chgame.frameCount, laps, sdReads, streamed, audio::sfxCount, audio::melodies);
    printf("SD reads a frame by state:"); for (auto &k : reads) printf(" %s %.2f (%ld)", k.first.c_str(), (double)k.second.second / k.second.first, k.second.first); printf("\n");
    printf("distinct blocks read per Play frame:"); for (auto &k : blocksPerFrame) printf(" %zu:%ld", k.first, k.second); printf("\n");
    return laps == 1 ? 0 : 2;
}
