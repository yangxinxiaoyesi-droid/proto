#include "enemy.h"
#include "sprite.h"
#include "texture_manager.h"
#include <cmath>

Enemy::Enemy(DirectX::XMFLOAT2 position, DirectX::XMFLOAT2 size)
    : GameObject(position, size, ObjectTag::ENEMY_KATANA)
{
    m_vel = { 0.0f, 0.0f };
    m_color = { 1.0f, 0.0f, 0.0f, 1.0f }; // Red monochrome texture
    m_walkTimer = 0.0f;
    m_direction = 1;
    m_shootTimer = 0.0f;

    GetColliders().reserve(1);
    AddCollider(GetPosition(), GetSize(), ColliderType::BODY);
}

void Enemy::Initialize()
{
}

void Enemy::Finalize()
{
}

void Enemy::Update(double elapsed_time)
{
    // Walk back and forth
    m_walkTimer += (float)elapsed_time;
    if (m_walkTimer > 2.0f) {
        m_direction *= -1;
        m_walkTimer = 0.0f;
    }

    DirectX::XMFLOAT2 pos = GetPosition();
    pos.x += m_direction * 50.0f * (float)elapsed_time; // walk speed
    SetPosition(pos);

    auto& colliders = GetColliders();
    if (!colliders.empty()) {
        colliders[0].SetColliderPos(pos);
    }

    // Shoot bullet
    m_shootTimer += (float)elapsed_time;
    if (m_shootTimer > 1.5f) {
        m_shootTimer = 0.0f;
        Bullet b;
        b.pos = pos;
        b.vel = { m_direction * 200.0f, 0.0f };
        b.active = true;
        m_bullets.push_back(b);
    }

    // Update bullets
    for (auto& b : m_bullets) {
        if (b.active) {
            b.pos.x += b.vel.x * (float)elapsed_time;
            b.pos.y += b.vel.y * (float)elapsed_time;
            // Optionally deactivate offscreen bullets here
        }
    }
}

void Enemy::Draw()
{
    DirectX::XMFLOAT2 pos = GetPosition();
    DirectX::XMFLOAT2 size = GetSize();

    int whiteTex = TextureManager::Instance().Get(TexID::WHITE);
    Sprite_ScrollDraw(whiteTex, pos.x, pos.y, size.x, size.y, m_color);

    // Draw bullets (yellow color)
    for (const auto& b : m_bullets) {
        if (b.active) {
            Sprite_ScrollDraw(whiteTex, b.pos.x, b.pos.y, 10.0f, 10.0f, { 1.0f, 1.0f, 0.0f, 1.0f });
        }
    }
}

void Enemy::OnCollision(const GameObject* otherObject, const Collider* myCollider, const Collider* otherCollider, COLLISION_VEC hitVec)
{
}
