//==============================================================================
//
//   ブロッククラス [game_block.cpp]
//
//==============================================================================
#include "game_block.h"
#include "sprite.h"
#include "texture.h"
using namespace DirectX;


int Block::m_BlockTexId = -1;

Block::Block(DirectX::XMFLOAT2 position, DirectX::XMFLOAT2 size)
	:GameObject(position, size, ObjectTag::BLOCK)
{
	AddCollider(GetPosition(), GetSize(), ColliderType::BODY);
	m_bodyCollider = &GetColliders().back();
}

void Block::Initialize()
{
	m_BlockTexId = TextureManager::Instance().Get(TexID::WHITE);
}

void Block::Finalize()
{
}

void Block::Update(double elapsed_time)
{
	UpdateColliderPosition();
}

void Block::Draw()
{
	if (IsUse() && m_isVisible)
	{
		int texToDraw = (m_customTexId != -1) ? m_customTexId : m_BlockTexId;
		if (m_useCustomUV)
		{
			Sprite_ScrollDraw(texToDraw, GetPosition().x, GetPosition().y, GetSize().x, GetSize().y, 
				(int)m_customTx, (int)m_customTy, (int)m_customTw, (int)m_customTh, m_color);
		}
		else
		{
			Sprite_ScrollDraw(texToDraw, GetPosition().x, GetPosition().y, GetSize().x, GetSize().y, m_color);
		}
	}
}

void Block::OnCollision(const GameObject* otherObject, const Collider* myCollider, const Collider* otherCollider, COLLISION_VEC hitVec)
{
}

//============================================================
// コライダー追従
//============================================================
void Block::UpdateColliderPosition()
{
	if (m_bodyCollider)
	{
		m_bodyCollider->SetColliderPos(GetPosition());
	}
}