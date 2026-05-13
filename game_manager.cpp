//==============================================================================
//
//   game_manager.cpp
//
//==============================================================================

#include "game_manager.h"
#include "fade.h"
#include "sprite.h" 
#include "texture.h"
#include "Audio.h"
#include "scene.h"
#include "key_logger.h"
#include "mouse.h"
#include "direct3d.h"
#include "rock.h"
#include "player_bullet.h"

#include <utility>

GameManager& GameManager::instance()
{
    static GameManager s_instance;
    return s_instance;
}

GameManager::GameManager()
    : m_timeScale(1.0f)
    , m_state(GAME_STATE_PLAYING)
    , m_accumulatedTime(0.0)
    , m_keyInputTime(0.0)
{
}

GameManager::~GameManager()
{
    for (auto p : m_players)
    {
        delete p;
    }
    m_players.clear();

    for (auto e : m_enemies)
    {
        delete e;
    }
    m_enemies.clear();

    for (auto r : m_rocks)
    {
        delete r;
    }
    m_rocks.clear();

    for (auto b : m_bullets)
    {
        delete b;
    }
    m_bullets.clear();
}

void GameManager::Initialize()
{
    Fade_Start(1.0, true);
    m_stage.Initialize();

    for (auto p : m_players)
    {
        delete p;
    }
    m_players.clear();

    for (auto e : m_enemies)
    {
        delete e;
    }
    m_enemies.clear();

    for (auto r : m_rocks)
    {
        delete r;
    }
    m_rocks.clear();

    for (auto b : m_bullets)
    {
        delete b;
    }
    m_bullets.clear();

    Player* initialPlayer = new Player({ 100.0f, 100.0f }, { 128.0f, 80.0f });
    m_players.push_back(initialPlayer);

    Enemy* initialEnemy = new Enemy({ 1200.0f, 100.0f }, { 64.0f, 64.0f });
    m_enemies.push_back(initialEnemy);

    Rock* initialRock = new Rock({ 600.0f, 100.0f }, { 64.0f, 64.0f });
    m_rocks.push_back(initialRock);

    DrawSetCamera(&m_camera); // ?g?p?J????????
    initialPlayer->Initialize();
    initialEnemy->Initialize();
    initialRock->Initialize();

    m_collisionManager.AddObject(initialPlayer);
    m_collisionManager.AddObject(initialEnemy);
    m_collisionManager.AddObject(initialRock);

    for (auto block : m_stage.GetBlocks())
    {
        m_collisionManager.AddObject(block);
    }

    m_pDebugTextActive = std::make_unique<hal::DebugText>(
        Direct3D_GetDevice(), Direct3D_GetDeviceContext(),
        L"resource/texture/consolab_ascii_512.png",
        1920, 1080,
        1920.0f / 2 - 150.0f, 50.0f,
        0, 0, 30.0f, 15.0f);

    m_pDebugTextControls = std::make_unique<hal::DebugText>(
        Direct3D_GetDevice(), Direct3D_GetDeviceContext(),
        L"resource/texture/consolab_ascii_512.png",
        1920, 1080,
        50.0f, 400.0f,
        0, 0, 30.0f, 15.0f);

    // ???n???Z?b?g
    m_state = GAME_STATE_PLAYING;
    m_accumulatedTime = 0.0;
    m_keyInputTime = 0.0;
}

void GameManager::Finalize()
{
    m_stage.Finalize();
}

void GameManager::Update(double elapsed_time)
{

    m_accumulatedTime += elapsed_time;

    // Enter
    switch (m_state)
    {
    case GAME_STATE_PLAYING:
        if (KeyLogger_IsTrigger(KK_ENTER))
        {
            m_state = GAME_STATE_KEYINPUT_ACTION;
            m_keyInputTime = m_accumulatedTime;
        }
        break;
    case GAME_STATE_KEYINPUT_ACTION:
        if (m_accumulatedTime - m_keyInputTime > 1.0)
        {
            m_state = GAME_STATE_FADE_OUT;
            Fade_Start(1.0, false);
        }
        break;
    case GAME_STATE_FADE_OUT:
        if (Fade_GetState() == FADE_STATE_FADE_OUT_FINISHED)
        {
            
            Scene_SetNextScene(SCENE_RESULT);
        }
        break;
    default:
        break;
    }

    Mouse_State mouseState;
    Mouse_GetState(&mouseState);

    bool rightTrigger = mouseState.rightButton && !m_prevRightButton;
    m_prevRightButton = mouseState.rightButton;

    if (rightTrigger)
    {
        m_editMode = (EditMode)((m_editMode + 1) % 3);
    }

    if (KeyLogger_IsTrigger(KK_B))
    {
        m_bgIndex = (m_bgIndex + 1) % 3;
        switch (m_bgIndex)
        {
        case 0: m_stage.SetBackground(L"resource/texture/IMG_1623.jpg"); break;
        case 1: m_stage.SetBackground(L"resource/texture/title.png"); break;
        case 2: m_stage.SetBackground(L"resource/texture/result.png"); break;
        }
    }

    if (KeyLogger_IsTrigger(KK_T))
    {
        if (m_timeScale == 1.0f)
            m_timeScale = 0.2f;
        else
            m_timeScale = 1.0f;
    }

    // Coordinate conversion (simple screen to world)
    float cx = m_camera.GetPosition().x;
    float cy = m_camera.GetPosition().y;
    
    float worldX = (float)mouseState.x + cx;
    float worldY = (float)mouseState.y + cy;

    if (mouseState.leftButton)
    {
        if (!m_isDragging)
        {
            m_isDragging = true;
            m_dragStartX = worldX;
            m_dragStartY = worldY;
            m_dragCurrentX = worldX;
            m_dragCurrentY = worldY;
            
            if (m_editMode == EDIT_MODE_PASTE)
            {
                // Paste immediately on click
                float pasteOrigX = worldX - m_clipboardSize.x * 0.5f;
                float pasteOrigY = worldY - m_clipboardSize.y * 0.5f;
                
                for (const auto& data : m_clipboard)
                {
                    if (data.isPlayer)
                    {
                        Player* newPlayer = new Player({ pasteOrigX + data.offset.x, pasteOrigY + data.offset.y }, data.size);
                        newPlayer->Initialize();
                        m_players.push_back(newPlayer);
                        m_collisionManager.AddObject(newPlayer);
                    }
                    else if (data.isEnemy)
                    {
                        Enemy* newEnemy = new Enemy({ pasteOrigX + data.offset.x, pasteOrigY + data.offset.y }, data.size);
                        newEnemy->Initialize();
                        m_enemies.push_back(newEnemy);
                        m_collisionManager.AddObject(newEnemy);
                    }
                    else if (data.isRock)
                    {
                        Rock* newRock = new Rock({ pasteOrigX + data.offset.x, pasteOrigY + data.offset.y }, data.size);
                        newRock->Initialize();
                        m_rocks.push_back(newRock);
                        m_collisionManager.AddObject(newRock);
                    }
                    else if (data.isBullet)
                    {
                        SpawnBullet({ pasteOrigX + data.offset.x, pasteOrigY + data.offset.y }, data.vel);
                    }
                    else
                    {
                        m_stage.AddBlock({ pasteOrigX + data.offset.x, pasteOrigY + data.offset.y }, data.size);
                        Block* b = m_stage.GetBlocks().back();
                        b->Initialize();
                        
                        // Fix for copied blocks/screenshots changing color:
                        if (data.customTexId != -1)
                        {
                            b->SetColor({ 1.0f, 1.0f, 1.0f, 1.0f });
                        }

                        if (data.isVisualOnly)
                        {
                            b->RemoveCollider();
                        }
                        else if (data.customTexId == -1) // If it's a collision block and we have a visual one, maybe hide it
                        {
                            b->SetVisible(false);
                        }
                        
                        if (data.customTexId != -1)
                        {
                            b->SetCustomTexture(data.customTexId);
                            b->SetCustomUV(0, 0, data.size.x, data.size.y);
                        }
                        
                        if (!data.isVisualOnly)
                        {
                            m_collisionManager.AddObject(b);
                        }
                    }
                }
            }
        }
        else
        {
            m_dragCurrentX = worldX;
            m_dragCurrentY = worldY;
        }
    }
    else
    {
        if (m_isDragging)
        {
            m_isDragging = false;
            float w = fabsf(worldX - m_dragStartX);
            float h = fabsf(worldY - m_dragStartY);
            
            if (m_editMode != EDIT_MODE_PASTE && w > 10.0f && h > 10.0f)
            {
                float minX = std::min(m_dragStartX, worldX);
                float minY = std::min(m_dragStartY, worldY);
                
                m_pendingCapture = true;
                m_pendingCut = (m_editMode == EDIT_MODE_CUT);
                m_capWorldX = minX;
                m_capWorldY = minY;
                m_capW = (int)w;
                m_capH = (int)h;
            }
        }
    }

    // ????Q?[???X?V
    double game_elapsed_time = elapsed_time * m_timeScale;
    for (auto p : m_players)
    {
        p->Update(game_elapsed_time);
    }
    for (auto e : m_enemies)
    {
        e->Update(game_elapsed_time);
    }
    for (auto r : m_rocks)
    {
        r->Update(game_elapsed_time);
    }

    for (auto it = m_bullets.begin(); it != m_bullets.end(); )
    {
        (*it)->Update(game_elapsed_time);
        if (!(*it)->IsUse())
        {
            m_collisionManager.RemoveObject(*it);
            delete *it;
            it = m_bullets.erase(it);
        }
        else
        {
            ++it;
        }
    }

    m_stage.Update(game_elapsed_time);

    m_collisionManager.Update();

    if (!m_players.empty())
    {
        m_camera.SetPosition(m_players[0]->GetPosition().x, m_players[0]->GetPosition().y);
    }
    m_camera.Update(elapsed_time);
}

void GameManager::Draw()
{
    m_stage.Draw();
    for (auto p : m_players)
    {
        p->Draw();
    }
    for (auto e : m_enemies)
    {
        e->Draw();
    }
    for (auto r : m_rocks)
    {
        r->Draw();
    }
    for (auto b : m_bullets)
    {
        b->Draw();
    }
    m_collisionManager.Draw();

    if (m_pendingCapture)
    {
        m_pendingCapture = false;
        
        float w = (float)m_capW;
        float h = (float)m_capH;
        float minX = m_capWorldX;
        float minY = m_capWorldY;
        float maxX = minX + w;
        float maxY = minY + h;

        float screenMinX = minX - m_camera.GetPosition().x;
        float screenMinY = minY - m_camera.GetPosition().y;

        int capTexId = Texture_CreateFromBackBuffer((int)screenMinX, (int)screenMinY, m_capW, m_capH);
        
        // Copy or Cut
        m_clipboard.clear();
        m_clipboardSize = { w, h };
        
        if (capTexId != -1)
        {
            ClipboardData visData;
            visData.size = { w, h };
            visData.offset = { 0.0f, 0.0f };
            visData.isVisualOnly = true;
            visData.customTexId = capTexId;
            m_clipboard.push_back(visData);
        }

        bool hasPartial = false;
        float captureThreshold = 1.0f;

        // ?v???C???[???????????`?F?b?N
        bool hasPlayer = false;
        for (auto p : m_players)
        {
            DirectX::XMFLOAT2 pPos = p->GetPosition();
            DirectX::XMFLOAT2 pSize = p->GetSize();
            float pMinX = pPos.x;
            float pMinY = pPos.y;
            float pMaxX = pPos.x + pSize.x;
            float pMaxY = pPos.y + pSize.y;

            float interMinX = std::max(pMinX, minX);
            float interMinY = std::max(pMinY, minY);
            float interMaxX = std::min(pMaxX, maxX);
            float interMaxY = std::min(pMaxY, maxY);

            if (interMinX < interMaxX && interMinY < interMaxY)
            {
                float interArea = (interMaxX - interMinX) * (interMaxY - interMinY);
                float totalArea = pSize.x * pSize.y;
                bool isFull = (interArea / totalArea) >= (captureThreshold - 0.001f);

                if (isFull)
                {
                    ClipboardData data;
                    data.size = pSize;
                    data.offset = { pMinX - minX, pMinY - minY };
                    data.isPlayer = true;
                    m_clipboard.push_back(data);
                    hasPlayer = true;
                }
                else
                {
                    hasPartial = true;
                }
            }
        }

        bool hasEnemy = false;
        for (auto e : m_enemies)
        {
            DirectX::XMFLOAT2 ePos = e->GetPosition();
            DirectX::XMFLOAT2 eSize = e->GetSize();
            float eMinX = ePos.x;
            float eMinY = ePos.y;
            float eMaxX = ePos.x + eSize.x;
            float eMaxY = ePos.y + eSize.y;

            float interMinX = std::max(eMinX, minX);
            float interMinY = std::max(eMinY, minY);
            float interMaxX = std::min(eMaxX, maxX);
            float interMaxY = std::min(eMaxY, maxY);

            if (interMinX < interMaxX && interMinY < interMaxY)
            {
                float interArea = (interMaxX - interMinX) * (interMaxY - interMinY);
                float totalArea = eSize.x * eSize.y;
                bool isFull = (interArea / totalArea) >= (captureThreshold - 0.001f);

                if (isFull)
                {
                    ClipboardData data;
                    data.size = eSize;
                    data.offset = { eMinX - minX, eMinY - minY };
                    data.isEnemy = true;
                    m_clipboard.push_back(data);
                    hasEnemy = true;
                }
                else
                {
                    hasPartial = true;
                }
            }
        }

        bool hasRock = false;
        for (auto r : m_rocks)
        {
            DirectX::XMFLOAT2 rPos = r->GetPosition();
            DirectX::XMFLOAT2 rSize = r->GetSize();
            float rMinX = rPos.x;
            float rMinY = rPos.y;
            float rMaxX = rPos.x + rSize.x;
            float rMaxY = rPos.y + rSize.y;

            float interMinX = std::max(rMinX, minX);
            float interMinY = std::max(rMinY, minY);
            float interMaxX = std::min(rMaxX, maxX);
            float interMaxY = std::min(rMaxY, maxY);

            if (interMinX < interMaxX && interMinY < interMaxY)
            {
                float interArea = (interMaxX - interMinX) * (interMaxY - interMinY);
                float totalArea = rSize.x * rSize.y;
                bool isFull = (interArea / totalArea) >= (captureThreshold - 0.001f);

                if (isFull)
                {
                    ClipboardData data;
                    data.size = rSize;
                    data.offset = { rMinX - minX, rMinY - minY };
                    data.isRock = true;
                    m_clipboard.push_back(data);
                    hasRock = true;
                }
                else
                {
                    hasPartial = true;
                }
            }
        }

        bool hasBullet = false;
        for (auto b : m_bullets)
        {
            DirectX::XMFLOAT2 bPos = b->GetPosition();
            DirectX::XMFLOAT2 bSize = b->GetSize();
            float bMinX = bPos.x;
            float bMinY = bPos.y;
            float bMaxX = bPos.x + bSize.x;
            float bMaxY = bPos.y + bSize.y;

            float interMinX = std::max(bMinX, minX);
            float interMinY = std::max(bMinY, minY);
            float interMaxX = std::min(bMaxX, maxX);
            float interMaxY = std::min(bMaxY, maxY);

            if (interMinX < interMaxX && interMinY < interMaxY)
            {
                float interArea = (interMaxX - interMinX) * (interMaxY - interMinY);
                float totalArea = bSize.x * bSize.y;
                bool isFull = (interArea / totalArea) >= (captureThreshold - 0.001f);

                if (isFull)
                {
                    ClipboardData data;
                    data.size = bSize;
                    data.offset = { bMinX - minX, bMinY - minY };
                    data.isBullet = true;
                    data.vel = b->GetVelocity();
                    m_clipboard.push_back(data);
                    hasBullet = true;
                }
                else
                {
                    hasPartial = true;
                }
            }
        }

        if (!hasPartial && (hasPlayer || hasEnemy || hasRock || hasBullet) && capTexId != -1)
        {
            auto it = std::remove_if(m_clipboard.begin(), m_clipboard.end(), [](const ClipboardData& data) {
                return data.isVisualOnly;
            });
            m_clipboard.erase(it, m_clipboard.end());
        }

        std::vector<Block*> toRemove;
        std::vector<std::pair<DirectX::XMFLOAT2, DirectX::XMFLOAT2>> toAdd;

        for (auto block : m_stage.GetBlocks())
        {
            DirectX::XMFLOAT2 bPos = block->GetPosition();
            DirectX::XMFLOAT2 bSize = block->GetSize();
            
            float bMinX = bPos.x;
            float bMinY = bPos.y;
            float bMaxX = bPos.x + bSize.x;
            float bMaxY = bPos.y + bSize.y;
            

            float interMinX = std::max(bMinX, minX);
            float interMinY = std::max(bMinY, minY);
            float interMaxX = std::min(bMaxX, maxX);
            float interMaxY = std::min(bMaxY, maxY);
            
            if (interMinX < interMaxX && interMinY < interMaxY)
            {
                ClipboardData data;
                data.size = { interMaxX - interMinX, interMaxY - interMinY };
                data.offset = { interMinX - minX, interMinY - minY };
                m_clipboard.push_back(data);
                
                if (m_pendingCut)
                {
                    toRemove.push_back(block);
                    
                    if (bMinX < interMinX)
                        toAdd.push_back({ {bMinX, bMinY}, {interMinX - bMinX, bMaxY - bMinY} });
                    if (interMaxX < bMaxX)
                        toAdd.push_back({ {interMaxX, bMinY}, {bMaxX - interMaxX, bMaxY - bMinY} });
                    if (bMinY < interMinY)
                        toAdd.push_back({ {interMinX, bMinY}, {interMaxX - interMinX, interMinY - bMinY} });
                    if (interMaxY < bMaxY)
                        toAdd.push_back({ {interMinX, interMaxY}, {interMaxX - interMinX, bMaxY - interMaxY} });
                }
            }
        }
        
        if (m_pendingCut)
        {
            std::vector<Stage::BgRect>& bgRects = m_stage.GetBgRects();
            std::vector<Stage::BgRect> newBgRects;
            for (auto it = bgRects.begin(); it != bgRects.end(); )
            {
                float bgMinX = it->x;
                float bgMinY = it->y;
                float bgMaxX = it->x + it->w;
                float bgMaxY = it->y + it->h;

                float iMinX = std::max(bgMinX, minX);
                float iMinY = std::max(bgMinY, minY);
                float iMaxX = std::min(bgMaxX, maxX);
                float iMaxY = std::min(bgMaxY, maxY);

                if (iMinX < iMaxX && iMinY < iMaxY)
                {
                    if (bgMinX < iMinX)
                        newBgRects.push_back({ bgMinX, bgMinY, iMinX - bgMinX, bgMaxY - bgMinY });
                    if (iMaxX < bgMaxX)
                        newBgRects.push_back({ iMaxX, bgMinY, bgMaxX - iMaxX, bgMaxY - bgMinY });
                    if (bgMinY < iMinY)
                        newBgRects.push_back({ iMinX, bgMinY, iMaxX - iMinX, iMinY - bgMinY });
                    if (iMaxY < bgMaxY)
                        newBgRects.push_back({ iMinX, iMaxY, iMaxX - iMinX, bgMaxY - iMaxY });

                    it = bgRects.erase(it);
                }
                else
                {
                    ++it;
                }
            }
            bgRects.insert(bgRects.end(), newBgRects.begin(), newBgRects.end());
        }

        for (auto block : toRemove)
        {
            m_collisionManager.RemoveObject(block);
            m_stage.RemoveBlock(block);
            block->Finalize();
            delete block;
        }
        
        for (auto& newBlock : toAdd)
        {
            m_stage.AddBlock(newBlock.first, newBlock.second);
            m_stage.GetBlocks().back()->Initialize();
            m_collisionManager.AddObject(m_stage.GetBlocks().back());
        }
    }

    if (m_isDragging && m_editMode != EDIT_MODE_PASTE)
    {
        float minX = std::min(m_dragStartX, m_dragCurrentX);
        float minY = std::min(m_dragStartY, m_dragCurrentY);
        float w = fabsf(m_dragCurrentX - m_dragStartX);
        float h = fabsf(m_dragCurrentY - m_dragStartY);

        if (w > 0.0f && h > 0.0f)
        {
            DirectX::XMFLOAT4 color = { 0.0f, 1.0f, 0.0f, 0.5f }; // Green for COPY
            if (m_editMode == EDIT_MODE_CUT)
            {
                color = { 1.0f, 0.0f, 0.0f, 0.5f }; // Red for CUT
            }

            int tex = TextureManager::Instance().Get(TexID::WHITE);
            Sprite_ScrollDraw(tex, minX, minY, w, h, color);
        }
    }

    if (m_pDebugTextControls)
    {
        m_pDebugTextControls->Clear();
        m_pDebugTextControls->SetText("T:ballet time \nZ: shot");
        m_pDebugTextControls->Draw();
    }

    if (m_timeScale < 1.0f && m_pDebugTextActive)
    {
        m_pDebugTextActive->Clear();
        m_pDebugTextActive->SetText("ballet time");
        m_pDebugTextActive->Draw();
    }
}

void GameManager::SpawnBullet(DirectX::XMFLOAT2 pos, DirectX::XMFLOAT2 vel)
{
    PlayerBullet* b = new PlayerBullet(pos, {16.0f, 16.0f}, vel);
    b->Initialize();
    m_bullets.push_back(b);
    m_collisionManager.AddObject(b);
}