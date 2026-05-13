//==============================================================================
//
//   ブロッククラス [game_block.h]
//
//==============================================================================
#ifndef GAME_BLOCK_H
#define GAME_BLOCK_H

#include <DirectXMath.h>
#include "game_object.h"

class Block : public GameObject
{
private:
    static constexpr float BLOCK_SIZE_W = 64.0f;
    static constexpr float BLOCK_SIZE_H = 64.0f;

public:
    Block(DirectX::XMFLOAT2 position, DirectX::XMFLOAT2 size);
    ~Block() override = default;

    void Initialize() override;
    void Finalize() override;
    void Update(double elapsed_time) override;
    void Draw() override;
    void OnCollision(const GameObject* otherObject, const Collider* myCollider, const Collider* otherCollider, COLLISION_VEC hitVec) override;

    void SetCustomTexture(int texID) { m_customTexId = texID; }
    int GetCustomTexture() const { return m_customTexId; }
    void SetCustomUV(float tx, float ty, float tw, float th) { 
        m_customTx = tx; m_customTy = ty; 
        m_customTw = tw; m_customTh = th; 
        m_useCustomUV = true; 
    }

    void RemoveCollider() {
        if (m_bodyCollider) {
            GetColliders().clear();
            m_bodyCollider = nullptr;
        }
    }

    void SetVisible(bool v) { m_isVisible = v; }
    void SetColor(DirectX::XMFLOAT4 color) { m_color = color; }
    void SetColor(float r, float g, float b, float a = 1.0f) { m_color = { r, g, b, a }; }

private:
    void UpdateColliderPosition();

private:
    static int m_BlockTexId;
    int m_customTexId = -1;
    float m_customTx = 0.0f;
    float m_customTy = 0.0f;
    float m_customTw = 0.0f;
    float m_customTh = 0.0f;
    bool m_useCustomUV = false;
    bool m_isVisible = true;
    DirectX::XMFLOAT4 m_color = { 1.0f, 0.0f, 0.0f, 1.0f }; // default red
    Collider* m_bodyCollider = nullptr;
};

#endif // GAME_BLOCK_H
