//==============================================================================
//
//   プレイヤークラス [game_player.cpp]
//
//==============================================================================
#include "game.h"
#include "game_player.h"
#include "texture.h"
#include "sprite.h"
#include "key_logger.h"
#include "game_manager.h"

static XMFLOAT2 dir{};
static float g_add = 0.0f; // 必要なら残す（現在は未使用）
 
Player::Player(DirectX::XMFLOAT2 position, DirectX::XMFLOAT2 size)
	: GameObject(position, size, ObjectTag::PLAYER)
{
	//当たり判定の分だけ事前に容量確保
	GetColliders().reserve(2);

	// BODY用の当たり判定を生成
	AddCollider({ GetPosition().x + 20.0f, GetPosition().y }, { 60.0f,80.0f }, ColliderType::BODY);
	m_bodyCollider = &GetColliders().back();

	// ATTACK用の当たり判定を生成（存在は維持するが使用しない）
	AddCollider(GetPosition(), GetSize(), ColliderType::ATTACK);
	m_attackCollider = &GetColliders().back();

	m_state = PLAYER_STATE_FALL;
	m_isJump = false;
	m_canDoubleJump = true;
	m_isGround = false;
	m_attackCollider->SetActive(false);

	// デフォルトの当たり判定オフセット/サイズ（旧 Katana 用設定を採用）
	m_colliderOffset = {85.0f,10.0f};
	m_attackCollider->SetColliderSize({50.0f,60.0f});
}

void Player::Initialize()
{
	m_textureId =TextureManager::Instance().Get(TexID::KATANA);

	m_state = PLAYER_STATE_FALL;
	m_isJump = false;
	m_isGround = false;
	m_attackCollider->SetActive(false);

	// 初期のコライダー調整はコンストラクタで済ませているが念のため位置更新
	UpdateColliderPosition();
}

void Player::Finalize()
{
}

void Player::Update(double elapsed_time)
{
	switch (m_state)
	{
	case PLAYER_STATE_NONE:
		break;
	case PLAYER_STATE_IDLE:
		PlayerIdle();
		break;
	case PLAYER_STATE_WALK:
		PlayerWalk();
		break;
	case PLAYER_STATE_JUMP:
		PlayerJump();
		break;
	case PLAYER_STATE_FALL:
		PlayerFall();
		break;
	default:
		break;
	}

	if (!m_isGround && m_state != PLAYER_STATE_JUMP && m_state != PLAYER_STATE_FALL)
	{
		m_isJump = true;
		m_state = PLAYER_STATE_FALL;
	}
	m_isGround = false;

	if (KeyLogger_IsTrigger(KK_Z))
	{
		float bx = GetPosition().x + GetSize().x * 0.5f;
		float by = GetPosition().y + GetSize().y * 0.5f;
		float vx = (KeyLogger_IsPressed(KK_A)) ? -10.0f : 10.0f;
		GameManager::instance().SpawnBullet({bx, by}, {vx, 0.0f});
	}

	auto pos = GetPosition();
	pos.x += m_vel.x;
	pos.y += m_vel.y;
	SetPosition(pos);

	UpdateColliderPosition();
}

void Player::Draw()
{
	if (IsUse())
	{
		Sprite_ScrollDraw(m_textureId, GetPosition().x, GetPosition().y, GetSize().x, GetSize().y, { 0.3f,0.3f,0.7f,1.0f });
	}
}

//============================================================
// 当たり判定時の処理
//============================================================
void Player::OnCollision(const GameObject* otherObject, const Collider* myCollider, const Collider* otherCollider,COLLISION_VEC hitVec)
{
	if (!myCollider || !otherCollider|| !otherObject) return;

	ColliderType myType = myCollider->GetType();
	ColliderType otherType = otherCollider->GetType();

	//ブロック
	if (myType == ColliderType::BODY &&
		otherType == ColliderType::BODY &&
		otherObject->GetTag() == ObjectTag::BLOCK)
	{
		if (m_state == PLAYER_STATE_FALL)
		{
			if (hitVec == COLLISION_VEC::BOTTOM)
			{
				m_vel.y = 0.0f;
				m_isJump = false;
				m_canDoubleJump = true;
				m_isGround = true;
				auto pos = GetPosition();
				pos.y = otherObject->GetPosition().y - GetSize().y;
				SetPosition(pos);
				m_state = PLAYER_STATE_IDLE;
			}
		}

		if (hitVec == COLLISION_VEC::TOP)
		{
			m_vel.y = 0.0f;
			auto pos = GetPosition();
			pos.y = otherObject->GetPosition().y + otherObject->GetSize().y;
			SetPosition(pos);
		}

		if (hitVec == COLLISION_VEC::LEFT)
		{
			m_vel.x = 0.0f;
			auto pos = GetPosition();
			//pos.x = otherObject->GetPosition().x + otherObject->GetSize().x;
			pos.x = otherObject->GetPosition().x + otherObject->GetSize().x - 20.0f;
			SetPosition(pos);
		}
		if (hitVec == COLLISION_VEC::RIGHT)
		{
			m_vel.x = 0.0f;
			auto pos = GetPosition();
			//pos.x = otherObject->GetPosition().x - GetSize().x;
			pos.x = otherObject->GetPosition().x - m_bodyCollider->GetColliderSize().x - 20.0f;
			SetPosition(pos);
		}
	}

	// 敵への攻撃判定は撤廃（攻撃機能を削除）
	// 敵の攻撃（敵からプレイヤーへのダメージ）はここで処理されるままにする
	if (myType == ColliderType::BODY &&
		otherType == ColliderType::ATTACK &&
		otherObject->GetTag() == ObjectTag::ENEMY_KATANA)
	{
		// ダメージ処理（既存）
	}
}

//============================================================
//プレイヤーの状態
//============================================================
//------------------------------------------------------------
//　停止
//------------------------------------------------------------
void Player::PlayerIdle()
{
	m_vel.x *= FRICTION_FORCE * FRICTION_FORCE * FRICTION_FORCE;
	if (m_vel.x < 0.01 && m_vel.x > -0.01)
	{
		m_vel.x = 0.0f;
	}
	m_vel.y = 0.0f;

	if (KeyLogger_IsPressed(KK_A) || KeyLogger_IsPressed(KK_D))
	{
		m_state = PLAYER_STATE_WALK;
	}

	if (KeyLogger_IsTrigger(KK_SPACE))
	{
		m_state = PLAYER_STATE_JUMP;
		m_vel.y = JUMP_POWER;
		m_isJump = true;
	}
}

//------------------------------------------------------------
//　歩く
//------------------------------------------------------------
void Player::PlayerWalk()
{
	if (KeyLogger_IsPressed(KK_A))
	{
		m_vel.x = -WALK_SPEED;
	}
	else if (KeyLogger_IsPressed(KK_D))
	{
		m_vel.x = WALK_SPEED;
	}
	else
	{
		m_state = PLAYER_STATE_IDLE;
	}

	if (KeyLogger_IsTrigger(KK_SPACE))
	{
		m_state = PLAYER_STATE_JUMP;
		m_vel.y = JUMP_POWER;
		m_isJump = true;
	}
}

//------------------------------------------------------------
//　走る
//------------------------------------------------------------
void Player::PlayerRun()
{
}

//------------------------------------------------------------
//　ジャンプ
//------------------------------------------------------------
void Player::PlayerJump()
{
	m_vel.x *= FRICTION_FORCE;
	if (m_vel.x < 0.01 && m_vel.x > -0.01)
	{
		m_vel.x = 0.0f;
	}

	m_vel.y += GRAVITY;

	if (m_vel.y >= 0.0f)
	{
		m_state = PLAYER_STATE_FALL;
	}

	if (KeyLogger_IsPressed(KK_A))
	{
		m_vel.x = -WALK_SPEED;
	}
	if (KeyLogger_IsPressed(KK_D))
	{
		m_vel.x = WALK_SPEED; 
	}

	if (KeyLogger_IsTrigger(KK_SPACE))
	{
		if (m_isJump && m_canDoubleJump)
		{
			m_state = PLAYER_STATE_JUMP;
			m_vel.y = JUMP_POWER;
			m_canDoubleJump = false;
		}
	}
}

//------------------------------------------------------------
//　落下
//------------------------------------------------------------
void Player::PlayerFall()
{
	m_vel.x *= FRICTION_FORCE;
	if (m_vel.x < 0.01 && m_vel.x > -0.01)
	{
		m_vel.x = 0.0f;
	}

	m_vel.y += GRAVITY;

	//速度上限
	if (m_vel.y >= 30.0f)
	{
		m_vel.y = 30.0f;
	}

	if (KeyLogger_IsPressed(KK_A))
	{
		m_vel.x = -WALK_SPEED;
	}
	if (KeyLogger_IsPressed(KK_D))
	{
		m_vel.x = WALK_SPEED;
	}

	if (KeyLogger_IsTrigger(KK_SPACE))
	{
		if (m_isJump && m_canDoubleJump)
		{
			m_state = PLAYER_STATE_JUMP;
			m_vel.y = JUMP_POWER;
			m_canDoubleJump = false;
		}
	}

	if (GetPosition().y > 350)
	{
		m_isJump = false;
		m_canDoubleJump = true;
		SetPosition({ GetPosition().x, 350.0f });
		m_state = PLAYER_STATE_WALK;
	}
}

//============================================================
// コライダー追従
//============================================================
void Player::UpdateColliderPosition()
{
	if (m_bodyCollider)
	{
		m_bodyCollider->SetColliderPos({ GetPosition().x + 20.0f, GetPosition().y });
	}
	// 攻撃用コライダーは存在するが使用しないため位置だけ追従
	if (m_attackCollider)
	{
		m_attackCollider->SetColliderPos({ GetPosition().x + m_colliderOffset.x, GetPosition().y + m_colliderOffset.y });
	}
}
