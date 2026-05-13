#include "rock.h"
#include "sprite.h"
#include "texture.h"
#include "texture_manager.h"
#include <cmath>

Rock::Rock(DirectX::XMFLOAT2 position, DirectX::XMFLOAT2 size)
    : GameObject(position, size, ObjectTag::ENEMY_KANABO)
{
    m_vel = { 0.0f, 0.0f };
    GetColliders().reserve(1);
    AddCollider(GetPosition(), GetSize(), ColliderType::BODY);
}

void Rock::Initialize()
{
    m_textureId = Texture_Load(L"resource/texture/iwa.png");
}

void Rock::Finalize()
{
}

void Rock::Update(double elapsed_time)
{
    m_vel.y += GRAVITY;
    if (m_vel.y > 30.0f) m_vel.y = 30.0f;

    DirectX::XMFLOAT2 pos = GetPosition();
    pos.x += m_vel.x * 60.0 * elapsed_time; // Using elapsed_time for smooth movement
    pos.y += m_vel.y;

    m_rot += m_vel.x * 0.05f * 60.0f * (float)elapsed_time;

    SetPosition(pos);

    auto& colliders = GetColliders();
    if (!colliders.empty()) {
        colliders[0].SetColliderPos(pos);
    }
}

void Rock::Draw()
{
    DirectX::XMFLOAT2 pos = GetPosition();
    DirectX::XMFLOAT2 size = GetSize();

    if (m_textureId != -1)
    {
        DirectX::XMUINT2 texSize = Texture_GetSize(m_textureId);
        Sprite_ScrollDraw(m_textureId, pos.x, pos.y, size.x, size.y, 0, 0, texSize.x, texSize.y, m_rot, {1.0f, 1.0f, 1.0f, 1.0f});
    }
    else
    {
        int whiteTex = TextureManager::Instance().Get(TexID::WHITE);
        Sprite_ScrollDraw(whiteTex, pos.x, pos.y, size.x, size.y, { 0.5f, 0.5f, 0.5f, 1.0f });
    }
}

void Rock::OnCollision(const GameObject* otherObject, const Collider* myCollider, const Collider* otherCollider, COLLISION_VEC hitVec)
{
    if (otherObject->GetTag() == ObjectTag::BLOCK)
    {
        DirectX::XMFLOAT2 pos = GetPosition();
        if (hitVec == COLLISION_VEC::TOP)
        {
            float hit_y = otherCollider->GetColliderPos().y - otherCollider->GetColliderSize().y / 2.0f - myCollider->GetColliderSize().y / 2.0f;
            pos.y = hit_y;
            m_vel.y = 0.0f;

            if (m_vel.x == 0.0f) {
                // Determine direction to roll based on relative position or just constant
                m_vel.x = -ROLL_SPEED; 
            }
        }
        else if (hitVec == COLLISION_VEC::BOTTOM)
        {
            float hit_y = otherCollider->GetColliderPos().y + otherCollider->GetColliderSize().y / 2.0f + myCollider->GetColliderSize().y / 2.0f;
            pos.y = hit_y + 0.1f;
            m_vel.y = 0.0f;
        }
        else if (hitVec == COLLISION_VEC::LEFT)
        {
            float hit_x = otherCollider->GetColliderPos().x + otherCollider->GetColliderSize().x / 2.0f + myCollider->GetColliderSize().x / 2.0f;
            pos.x = hit_x;
            m_vel.x *= -1.0f;
        }
        else if (hitVec == COLLISION_VEC::RIGHT)
        {
            float hit_x = otherCollider->GetColliderPos().x - otherCollider->GetColliderSize().x / 2.0f - myCollider->GetColliderSize().x / 2.0f;
            pos.x = hit_x;
            m_vel.x *= -1.0f;
        }

        SetPosition(pos);
        auto& colliders = GetColliders();
        if (!colliders.empty()) {
            colliders[0].SetColliderPos(pos);
        }
    }
}
