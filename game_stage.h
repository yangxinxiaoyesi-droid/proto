//==============================================================================
//
//   ステージクラス [game_stage.h]
//
//==============================================================================
#ifndef GAME_STAGE_H
#define GAME_STAGE_H

#include <vector>
#include <algorithm>
#include "game_block.h"

class Stage
{
private:
    std::vector<Block*> m_blocks;

public:
    Stage() = default;
    ~Stage();

    void Initialize();
    void Finalize();
    void Update(double elapsed_time);
    void Draw();

    void SetBackground(const wchar_t* filePath);

    // ステージにブロックを配置
    void AddBlock(DirectX::XMFLOAT2 position, DirectX::XMFLOAT2 size, DirectX::XMFLOAT4 color = { 1.0f, 0.0f, 0.0f, 1.0f });
    void RemoveBlock(Block* block)
    {
        auto it = std::find(m_blocks.begin(), m_blocks.end(), block);
        if (it != m_blocks.end())
        {
            m_blocks.erase(it);
        }
    }
    const std::vector<Block*>& GetBlocks() const { return m_blocks; }

    struct BgRect {
        float x, y, w, h;
    };
    std::vector<BgRect>& GetBgRects() { return m_bgRects; }

private:
    int m_bgTexId = -1;
    std::vector<BgRect> m_bgRects;
};

#endif // GAME_STAGE_H
