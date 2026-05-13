//==============================================================================
//
//   game_manager.h
//
//==============================================================================
#pragma once

#include "CollisionManager.h"
#include "game_player.h"
#include "camera.h"
#include "game_stage.h"
#include "mouse.h"
#include "enemy.h"
#include "rock.h"
#include "player_bullet.h"
#include "debug_text.h"
#include <memory>
#include <vector>

class GameManager
{
public:
    static GameManager& instance();

    void Initialize();
    void Finalize();
    void Update(double elapsed_time);
    void Draw();

    float GetTimeScale() const { return m_timeScale; }
    void SetTimeScale(float timeScale) { m_timeScale = timeScale; }

    const char* GetEditModeString() const
    {
        switch (m_editMode)
        {
        case EDIT_MODE_COPY: return "MODE: COPY";
        case EDIT_MODE_CUT:  return "MODE: CUT";
        case EDIT_MODE_PASTE:return "MODE: PASTE";
        }
        return "";
    }

private:
    GameManager();
    ~GameManager();

    // ??R?s?[?^???
    GameManager(const GameManager&) = delete;
    GameManager& operator=(const GameManager&) = delete;
    GameManager(GameManager&&) = delete;
    GameManager& operator=(GameManager&&) = delete;

private:
    float m_timeScale;
    CollisionManager m_collisionManager;
    Camera m_camera;
    Stage m_stage;

    // Enter ????V?[???J??????p
    enum GameState
    {
        GAME_STATE_PLAYING,
        GAME_STATE_KEYINPUT_ACTION,
        GAME_STATE_FADE_OUT,
    };

    GameState m_state;
    double m_accumulatedTime;
    double m_keyInputTime;

    int m_bgIndex = 0;

    bool m_isDragging = false;
    float m_dragStartX = 0.0f;
    float m_dragStartY = 0.0f;
    float m_dragCurrentX = 0.0f;
    float m_dragCurrentY = 0.0f;

    enum EditMode
    {
        EDIT_MODE_COPY,
        EDIT_MODE_CUT,
        EDIT_MODE_PASTE
    };

    struct ClipboardData
    {
        DirectX::XMFLOAT2 size;
        DirectX::XMFLOAT2 offset;
        bool isVisualOnly = false;
        int customTexId = -1;
        bool isPlayer = false;
        bool isEnemy = false;
        bool isRock = false;
        bool isBullet = false;
        DirectX::XMFLOAT2 vel = { 0.0f, 0.0f };
    };

    EditMode m_editMode = EDIT_MODE_COPY;
    std::vector<ClipboardData> m_clipboard;
    DirectX::XMFLOAT2 m_clipboardSize = { 0.0f, 0.0f }; // Added storing overall size

    bool m_pendingCapture = false;

    std::unique_ptr<hal::DebugText> m_pDebugTextActive;
    std::unique_ptr<hal::DebugText> m_pDebugTextControls;

    std::vector<Player*> m_players;
    std::vector<Enemy*> m_enemies;
    std::vector<Rock*> m_rocks;
    std::vector<PlayerBullet*> m_bullets;

    bool m_prevRightButton = false;
    bool m_pendingCut = false;
    float m_capWorldX = 0.0f;
    float m_capWorldY = 0.0f;
    int m_capW = 0;
    int m_capH = 0;

    DirectX::XMFLOAT2 GetGridSnappedPosition(DirectX::XMFLOAT2 pos) const;
    void ResetDrag();
    void UpdateDrag();
    void UpdateCamera(double elapsed_time);
    void UpdateFade(double elapsed_time);
    void UpdateInput(double elapsed_time);
    void DrawStage();
    void DrawDebugInfo();
    void DrawPlayer();
    void DrawEnemy();
    void DrawRock();
    void DrawBullet();
    void DrawClipboard();
    void ProcGameState(double elapsed_time);
    void InitNewGame();
    void InitStage();
    void InitPlayer();
    void InitEnemy();
    void InitRock();
    void InitBullet();
    void CleanUpStage();
public:
    void SpawnBullet(DirectX::XMFLOAT2 pos, DirectX::XMFLOAT2 vel);
};