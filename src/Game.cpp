#include "Game.h"
#include "utils/Palettes.h"

using CHGamePlatform::Screen;


void Game::setup() {

    this->splashScreenVariables.buttonCounter = 16;
    this->gameStateDetails.setCurrState(GAME_STATE_SPLASH_SCREEN_INIT);
    this->gameStateDetails.sequence = 0;

    this->player.setEntityType(EntityType::Player);
    this->player.setStack(&this->playerStack);
    this->enemy.setStack(&this->enemyStack);
    this->princess.setStack(&this->princessStack);

    this->initSound();

}


// The splash and the story use the whole screen; the rest, the Pokitto's
// 110 x 88 in the middle of it.

static bool fullScreen(uint8_t state) {

    switch (state) {

        case GAME_STATE_SPLASH_SCREEN_INIT:
        case GAME_STATE_SPLASH_SCREEN:
        case GAME_STATE_INTRO_TEXT_INIT:
        case GAME_STATE_INTRO_TEXT:
        case GAME_STATE_EXTRO_TEXT_INIT:
        case GAME_STATE_EXTRO_TEXT:
            return true;

        default:
            return false;

    }

}

void Game::drawImage() {

    switch (this->image) {

        case ImageName::Title:      PD::drawBackground(Asset::Title); break;
        case ImageName::Castle:     PD::drawBackground(Asset::Castle); break;
        case ImageName::Mountain:   PD::drawBackground(Asset::Mountain); break;
        case ImageName::Dojo:       PD::drawBackground(Asset::Dojo); break;
        default: break;

    }

}

void Game::loop() {

    PC::buttons.pollButtons();


    // Read in next state ..

    if (this->gameStateDetails.getCurrState() == GAME_STATE_FOLLOW_SEQUENCE) {

        PC::setFrameRate(40);

        this->stateCounter = 0;
        this->gameStateDetails.setCurrState(gameSequence[ (this->gameStateDetails.sequence * GAME_STATE_SEQ_SIZE) ]);
        this->gameStateDetails.delayInterval = gameSequence[ (this->gameStateDetails.sequence * GAME_STATE_SEQ_SIZE) + 1];

        this->gameStateDetails.arch = gameSequence[ (this->gameStateDetails.sequence * GAME_STATE_SEQ_SIZE) + 2];

        if (this->gameStateDetails.arch == 0) {

            this->gameStateDetails.archXPos = 0;

        }
        else {

            if (this->gameStateDetails.arch % 2 == 1) {
                this->gameStateDetails.archXPos = 0;
            }
            else {
                this->gameStateDetails.archXPos = (uint16_t)128;
            }

        }


        this->enemy.setEntityType(static_cast<EntityType>(gameSequence[ (this->gameStateDetails.sequence * GAME_STATE_SEQ_SIZE) + 3]));
        if (this->theme == SoundTheme::DefeatEnemy) this->theme = SoundTheme::None;

        if (this->enemy.getEntityType() == EntityType::Eagle) {
            this->playSoundEffect(SoundEffect::EagleApproaching);
        }

        this->gameStateDetails.showCrevice = (gameSequence[ (this->gameStateDetails.sequence * GAME_STATE_SEQ_SIZE) + 4] == 1);
        this->gameStateDetails.hasDelay = (this->gameStateDetails.delayInterval > 0);
        this->enemy.setActivity(gameSequence[ (this->gameStateDetails.sequence * GAME_STATE_SEQ_SIZE) + 5]);
        this->gameStateDetails.background = static_cast<Background>(gameSequence[ (this->gameStateDetails.sequence * GAME_STATE_SEQ_SIZE) + 6]);
        this->gameStateDetails.minXTravel = gameSequence[ (this->gameStateDetails.sequence * GAME_STATE_SEQ_SIZE) + 7];

        int8_t xPosOverall = gameSequence[ (this->gameStateDetails.sequence * GAME_STATE_SEQ_SIZE) + 8];

        this->enemy.setImmediateAction(gameSequence[ (this->gameStateDetails.sequence * GAME_STATE_SEQ_SIZE) + 9]);
        this->enemy.setRetreatAction(gameSequence[ (this->gameStateDetails.sequence * GAME_STATE_SEQ_SIZE) + 10]);
        this->enemy.setActionPreference(gameSequence[ (this->gameStateDetails.sequence * GAME_STATE_SEQ_SIZE) + 11]);
        this->enemy.setMovementFrequency(gameSequence[ (this->gameStateDetails.sequence * GAME_STATE_SEQ_SIZE) + 12]);

        if (xPosOverall != XPOSOVERALL_NO_CHANGE) {
            this->player.setXPosOverall(xPosOverall);
        }

        this->gameStateDetails.sequence++;

        switch (this->gameStateDetails.getCurrState()) {

            case GAME_STATE_ENTRANCE_INIT:
                this->playTheme(SoundTheme::StartOfScene);
                break;

            case GAME_STATE_FINAL_SCENE:
                this->playTheme(SoundTheme::PrincessNormalEndingShort);
                break;

        }

    }


    // The screen this state is drawn on, cleared (the Pokitto cleared it
    // before each frame, but for the story, which drew straight to its LCD).

    PD::setScreen(fullScreen(this->gameStateDetails.getCurrState()) ? Screen::Full : Screen::Framed);
    PD::clear();


    // Handle currrent state ..

    switch (this->gameStateDetails.getCurrState()) {

        case GAME_STATE_SPLASH_SCREEN_INIT:

            this->gameStateDetails.setCurrState(GAME_STATE_SPLASH_SCREEN);

            [[fallthrough]];

        case GAME_STATE_SPLASH_SCREEN:

            splashScreen();
            break;

        case GAME_STATE_INTRO_TEXT_INIT:

            PC::setFrameRate(10);
            this->gameStateDetails.setCurrState(GAME_STATE_INTRO_TEXT);

            [[fallthrough]];

        case GAME_STATE_INTRO_TEXT:

            introText();
            break;

        case GAME_STATE_EXTRO_TEXT_INIT:

            this->playTheme(SoundTheme::TheEnd);
            PC::setFrameRate(20);                       // the words scroll: see extroText()
            this->introTextVariables.y = 128;
            this->gameStateDetails.setCurrState(GAME_STATE_EXTRO_TEXT);
            this->timeEnd = PC::getTime();

            [[fallthrough]];

        case GAME_STATE_EXTRO_TEXT:

            extroText();
            break;

        case GAME_STATE_TITLE_SCENE_INIT:

            this->readImage(ImageName::Title);
            this->player.reset(20);
            this->enemy.reset(300);
            this->gameStateDetails.setCurrState(GAME_STATE_TITLE_SCENE);
            this->introTextVariables.y = 128;             // the Pokitto's 180: just below the screen

            [[fallthrough]];

        case GAME_STATE_TITLE_SCENE:

            this->showScene();
            titlePlayerY = 90;
            titlePlayerFrame = 0;
            break;

        case GAME_STATE_INSTRUCTIONS_INIT:
            instructions_Init();
            [[fallthrough]];

        case GAME_STATE_INSTRUCTIONS:
            instructions();
            break;

        case GAME_STATE_CASTLE_SCENE_INIT:

            this->readImage(ImageName::Castle);
            this->gameStateDetails.setCurrState(GAME_STATE_CASTLE_SCENE);
            [[fallthrough]];

        case GAME_STATE_CASTLE_SCENE:
        case GAME_STATE_THE_END:
        case GAME_STATE_ENEMY_APPROACH:
        case GAME_STATE_PRINCESS_BANISHMENT:
        case GAME_STATE_PRINCESS_SITTING:

            showScene();
            break;

        case GAME_STATE_EMPEROR_INIT:

            this->player.clear();
            this->enemy.clear();
            this->enemy.setEntityType(EntityType::EnemyTwo);
            emperorMode = EMPEROR_MODE_INIT;
            this->enemy.reset(306);
            this->gameStateDetails.setCurrState(GAME_STATE_EMPEROR);
            this->gameStateDetails.background = Background::Inside;
            break;

        case GAME_STATE_EMPEROR:

            emperor_loop();
            break;

        case GAME_STATE_ENTRANCE_INIT:

            this->player.clear();
            this->enemy.clear();
            this->gameStateDetails.setCurrState(GAME_STATE_ENTRANCE);
            this->player.setStance(STANCE_ENTRANCE_1);
            this->readImage(ImageName::Mountain);
            this->timeStart = PC::getTime();
            [[fallthrough]];

        case GAME_STATE_ENTRANCE:

            this->gameStateDetails.setCurrState(GAME_STATE_FOLLOW_SEQUENCE);
            this->player.setStance(STANCE_ENTRANCE_1);
            this->player.push(STANCE_STANDING_UPRIGHT, STANCE_ENTRANCE_6, STANCE_ENTRANCE_5, true);
            this->player.push(STANCE_ENTRANCE_4, STANCE_ENTRANCE_3, STANCE_ENTRANCE_2, true);
            this->player.push(STANCE_ENTRANCE_1, true);

            break;

        case GAME_STATE_PLAY_INIT:
            this->gameStateDetails.setCurrState(GAME_STATE_PLAY);
            this->player.setXPos(20);
            this->player.setXPosDelta(0);
            this->player.setXPosOverall(0);

            if (this->enemy.getEntityType() == EntityType::Eagle || this->enemy.isNormalEnemy()) {
                if (this->player.getHealth() - 10 < HEALTH_STARTING_POINTS) { this->player.setHealth(this->player.getHealth() + 10); }
                if (this->player.getHealth() - 10 < HEALTH_STARTING_POINTS) { this->player.setHealth(this->player.getHealth() + 10); }
            }

            this->player.setRegainLimit(this->enemy.getHealth() < HEALTH_STARTING_POINTS - (2 * HEALTH_UNIT) ? this->player.getHealth() + (2 * HEALTH_UNIT) : HEALTH_STARTING_POINTS);
            this->enemy.reset(this->enemy.getEntityType() == EntityType::Eagle ? 340 : 300);
            this->enemy.setHealth(((HEALTH_STARTING_POINTS * 2) - this->player.getHealth()  > HEALTH_MAX_POINTS ? HEALTH_MAX_POINTS : (HEALTH_STARTING_POINTS * 2) - this->player.getHealth()));
            this->enemy.setRegainLimit(this->enemy.getHealth());
            [[fallthrough]];

        case GAME_STATE_PLAY:
            play_loop();
            break;

        case GAME_STATE_ENEMY_APPROACH_INIT:
            this->player.clear();
            this->enemy.clear();
            enemy_approach_init();
            break;

        case GAME_STATE_GO_THROUGH_GATE:
            this->player.clear();
            this->enemy.clear();
            this->player.setXPosOverall(-60);
            this->gameStateDetails.setCurrState(GAME_STATE_PLAY);

            switch (this->enemy.getEntityType()) {

                case EntityType::Door:
                    this->enemy.reset(90);
                    this->enemy.setHealth(1);
                    this->enemy.setRegainLimit(1);
                    this->enemy.setXPos(276);
                    this->enemy.setXPosDelta(0);
                    this->enemy.setYPos(20);
                    this->enemy.setActivity(0);
                    break;

                default: break;

            }

            break;

        case GAME_STATE_FINAL_SCENE_INIT:
            this->princess.setXPos(154);
            [[fallthrough]];

        case GAME_STATE_FINAL_SCENE:
            finalScene();
            break;

    }

}


// ----------------------------------------------------------------------------
//  The Press Play On Tape splash: Scrambler's (from Dark Trails, the CHGame
//  Buttons Trail), as Regicide for CHGame has it: its pictures and animation,
//  on the whole screen, in its own palette (Palettes::Splash, loaded in
//  setup()). The game's palette comes in when it is left.
//
void Game::splashScreen() {

    // Decrease button counter that prevents you skipping straight over PPOt splash ..

    if (this->splashScreenVariables.buttonCounter > 0) this->splashScreenVariables.buttonCounter--;

    bool justPressed = (this->splashScreenVariables.buttonCounter > 0 ? false : PC::buttons.pressed(BTN_A) || PC::buttons.pressed(BTN_B) || PC::buttons.pressed(BTN_C));

    if (justPressed) {

        rndSeed(micros() ^ PC::frameCount);
        pal::init(Palettes::Game);
        pal::setCycling(false);
        this->gameStateDetails.setCurrState(GAME_STATE_FOLLOW_SEQUENCE);
        return;                             // not the splash in the game's colours for a frame

    }


    //  Render the state ..

    constexpr int16_t CentreY = 32;

    PD::drawSprite(32, CentreY + 17, Images::Splash_PPOT);

    uint8_t y = 17;

    switch (PC::frameCount % 48) {

        case 12 ... 23:
            y = 30;
            /*-fallthrough*/

        case 0 ... 11:
            PD::drawSprite(91, CentreY + 25, Images::Splash_Arrow);
            break;

        case 24 ... 35:
            y = 31;
            break;

        default: // 36 ... 47:
            y = 32;
            break;

    }

    // At y = 17 the dot sits on the tape's border, so it is not drawn.

    if (y != 17) gfx_pixel(52, CentreY + y, Palettes::SplashColour::White);

    if (y % 2 == 0) {
        PD::drawSprite(45, CentreY + 28, Images::Splash_Spindle);
    }

}
