//==============================================================================
//
//   Bullet [bullet.h]
//
//==============================================================================
#ifndef PLAYER_BULLET_H
#define PLAYER_BULLET_H

#include "game_object.h"

class PlayerBullet : public GameObject
{
private:
    DirectX::XMFLOAT2 m_vel{};
    float m_lifeTimer{};

public:
    PlayerBullet(DirectX::XMFLOAT2 position, DirectX::XMFLOAT2 size, DirectX::XMFLOAT2 vel);
    ~PlayerBullet() = default;

    void Initialize() override;
    void Finalize() override;
    void Update(double elapsed_time) override;
    void Draw() override;

    DirectX::XMFLOAT2 GetVelocity() const { return m_vel; }

    void OnCollision(const GameObject* otherObject, const Collider* myCollider, const Collider* otherCollider, COLLISION_VEC hitVec) override;
};

#endif // BULLET_H
