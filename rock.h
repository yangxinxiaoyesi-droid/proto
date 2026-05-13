#ifndef ROCK_H
#define ROCK_H

#include "game_object.h"
#include <DirectXMath.h>

class Rock : public GameObject
{
private:
    DirectX::XMFLOAT2 m_vel{};
    int m_textureId{-1};
    float m_rot{0.0f};

    static constexpr float GRAVITY{ 9.8f * 0.1f };
    static constexpr float ROLL_SPEED{ 3.0f };

public:
    Rock(DirectX::XMFLOAT2 position, DirectX::XMFLOAT2 size);
    ~Rock() override = default;

    void Initialize() override;
    void Finalize() override;
    void Update(double elapsed_time) override;
    void Draw() override;
    void OnCollision(const GameObject* otherObject, const Collider* myCollider, const Collider* otherCollider, COLLISION_VEC hitVec) override;
};

#endif // ROCK_H
