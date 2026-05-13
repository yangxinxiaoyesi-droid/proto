#ifndef ENEMY_H
#define ENEMY_H

#include "game_object.h"
#include <DirectXMath.h>
#include <vector>

struct Bullet {
    DirectX::XMFLOAT2 pos;
    DirectX::XMFLOAT2 vel;
    bool active;
};

class Enemy : public GameObject
{
private:
    DirectX::XMFLOAT2 m_vel{};
    DirectX::XMFLOAT4 m_color{};
    float m_walkTimer{};
    int m_direction{}; // 1 for right, -1 for left
    float m_shootTimer{};
    std::vector<Bullet> m_bullets;

public:
    Enemy(DirectX::XMFLOAT2 position, DirectX::XMFLOAT2 size);
    ~Enemy() override = default;

    void Initialize() override;
    void Finalize() override;
    void Update(double elapsed_time) override;
    void Draw() override;
    void OnCollision(const GameObject* otherObject, const Collider* myCollider, const Collider* otherCollider, COLLISION_VEC hitVec) override;
};

#endif // ENEMY_H
