#include "player_bullet.h"
#include "sprite.h"
#include "texture.h"
#include "texture_manager.h"
#include "game_manager.h" // For access to enemies/blocks if needed in the future

PlayerBullet::PlayerBullet(DirectX::XMFLOAT2 position, DirectX::XMFLOAT2 size, DirectX::XMFLOAT2 vel)
    : GameObject(position, size, ObjectTag::BULLET), m_vel(vel), m_lifeTimer(0.0f)
{
    GetColliders().reserve(1);
    AddCollider(GetPosition(), GetSize(), ColliderType::BODY);
}

void PlayerBullet::Initialize()
{
}

void PlayerBullet::Finalize()
{
}

void PlayerBullet::Update(double elapsed_time)
{
    DirectX::XMFLOAT2 pos = GetPosition();
    pos.x += m_vel.x * 60.0f * (float)elapsed_time;
    pos.y += m_vel.y * 60.0f * (float)elapsed_time;
    SetPosition(pos);

    auto& colliders = GetColliders();
    if (!colliders.empty()) {
        colliders[0].SetColliderPos(pos);
    }

    m_lifeTimer += (float)elapsed_time;
    if (m_lifeTimer > 2.0f) // Die after 2 seconds
    {
        SetUse(false);
    }
}

void PlayerBullet::Draw()
{
    DirectX::XMFLOAT2 pos = GetPosition();
    DirectX::XMFLOAT2 size = GetSize();

    int whiteTex = TextureManager::Instance().Get(TexID::WHITE);
    // Draw yellow bullet
    Sprite_ScrollDraw(whiteTex, pos.x, pos.y, size.x, size.y, { 1.0f, 1.0f, 0.0f, 1.0f });
}

void PlayerBullet::OnCollision(const GameObject* otherObject, const Collider* myCollider, const Collider* otherCollider, COLLISION_VEC hitVec)
{
    if (otherObject->GetTag() == ObjectTag::BLOCK || otherObject->GetTag() == ObjectTag::ENEMY_KANABO || otherObject->GetTag() == ObjectTag::ENEMY_KATANA || otherObject->GetTag() == ObjectTag::ENEMY_BOW)
    {
        SetUse(false);
    }
}
