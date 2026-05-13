//==============================================================================
//
// ÉQÅ[ÉÄÇÃêßå‰ [game.cpp]
//
//==============================================================================

#include "game.h"
#include "game_manager.h"

void Game_Initialize()
{
    GameManager::instance().Initialize();
}

void Game_Finalize()
{
    GameManager::instance().Finalize();
}

void Game_Update(double elapsed_time)
{
    GameManager::instance().Update(elapsed_time);
}

void Game_Draw()
{
    GameManager::instance().Draw();
}

float GetTimeScale()
{
    return GameManager::instance().GetTimeScale();
}

void SetTimeScale(float timeScale)
{
    GameManager::instance().SetTimeScale(timeScale);
}

const char* Game_GetEditModeString()
{
    return GameManager::instance().GetEditModeString();
}
