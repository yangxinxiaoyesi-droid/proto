//==============================================================================
//
//   ステージクラス [game_stage.cpp]
//
//==============================================================================
#include "game_stage.h"
#include "texture.h"
#include "sprite.h"
#include "game.h"

Stage::~Stage()
{
    Finalize();
}

void Stage::Initialize()
{
    // Try to load default background if exists
    SetBackground(nullptr);

    // ステージ用にブロックを配置
    AddBlock({ -700.0f, 300.0f }, { 3400.0f, 300.0f });
    AddBlock({ -700.0f, -1100.0f }, { 3400.0f, 100.0f });
    AddBlock({ -700.0f, -1000.0f }, { 100.0f, 1300.0f });
    AddBlock({ 2600.0f, -1000.0f }, { 100.0f, 1300.0f });

    AddBlock({ -100.0f, -100.0f }, { 500.0f, 75.0f });
    AddBlock({ 800.0f, -100.0f }, { 500.0f, 75.0f });
    AddBlock({ 1600.0f, -100.0f }, { 500.0f, 75.0f });

    AddBlock({ 300.0f, -500.0f }, { 500.0f, 75.0f });
    AddBlock({ 1200.0f, -500.0f }, { 500.0f, 75.0f });

    for (auto block : m_blocks)
    {
        block->Initialize();
    }
}

void Stage::Finalize()
{
    for (auto block : m_blocks)
    {
        if (block)
        {
            block->Finalize();
            delete block;
        }
    }
    m_blocks.clear();
}

void Stage::Update(double elapsed_time)
{
    for (auto block : m_blocks)
    {
        if (block && block->IsUse())
        {
            block->Update(elapsed_time);
        }
    }
}

void Stage::Draw()
{
    if (m_bgTexId != -1)
    {
        for (const auto& r : m_bgRects)
        {
            Sprite_ScrollDraw(m_bgTexId, r.x, r.y, r.w, r.h, (int)r.x, (int)r.y, (int)r.w, (int)r.h, {1.0f,1.0f,1.0f,1.0f});
        }
    }

    for (auto block : m_blocks)
    {
        if (block && block->IsUse())
        {
            block->Draw();
        }
    }
}

void Stage::AddBlock(DirectX::XMFLOAT2 position, DirectX::XMFLOAT2 size, DirectX::XMFLOAT4 color)
{
    Block* newBlock = new Block(position, size);
    newBlock->SetColor(color);
    m_blocks.push_back(newBlock);
}

void Stage::SetBackground(const wchar_t* filePath)
{
    m_bgRects.clear();
    if (filePath == nullptr)
    {
        m_bgTexId = -1;
    }
    else
    {
        m_bgTexId = Texture_Load(filePath);
        if (m_bgTexId != -1)
        {
            m_bgRects.push_back({ -5000.0f, -5000.0f, 10000.0f, 10000.0f });
        }
    }
}
