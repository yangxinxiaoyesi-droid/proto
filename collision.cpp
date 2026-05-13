// ===================================================
// 
// collision.cpp “–‚½‚è”»’è
// 
// ===================================================
#include "collision.h"
#include "texture.h"
#include "sprite.h"
#include <algorithm>


bool Collision::CheckBoxCollider(Collider* pCollider1, Collider* pCollider2)
{
	float ALeft = pCollider1->GetColliderPos().x;
	float ARight = pCollider1->GetColliderPos().x + pCollider1->GetColliderSize().x;
	float ATop = pCollider1->GetColliderPos().y;
	float ABottom = pCollider1->GetColliderPos().y + pCollider1->GetColliderSize().y;

	float BLeft = pCollider2->GetColliderPos().x;
	float BRight = pCollider2->GetColliderPos().x + pCollider2->GetColliderSize().x;
	float BTop = pCollider2->GetColliderPos().y;
	float BBottom = pCollider2->GetColliderPos().y + pCollider2->GetColliderSize().y;

	if ((ARight >= BLeft) &&
		(ALeft <= BRight) &&
		(ABottom >= BTop) &&
		(ATop <= BBottom))
	{
		return true; // “–‚½‚Á‚Ä‚¢‚é
	}

	return false;
}

COLLISION_VEC Collision::CheckCollisionDirection(Collider* pCollider1, Collider* pCollider2)
{
	float ALeft = pCollider1->GetColliderPos().x;
	float ARight = pCollider1->GetColliderPos().x + pCollider1->GetColliderSize().x;
	float ATop = pCollider1->GetColliderPos().y;
	float ABottom = pCollider1->GetColliderPos().y + pCollider1->GetColliderSize().y;

	float BLeft = pCollider2->GetColliderPos().x;
	float BRight = pCollider2->GetColliderPos().x + pCollider2->GetColliderSize().x;
	float BTop = pCollider2->GetColliderPos().y;
	float BBottom = pCollider2->GetColliderPos().y + pCollider2->GetColliderSize().y;

	bool isHit =
		(ARight >= BLeft) &&
		(ALeft <= BRight) &&
		(ABottom >= BTop) &&
		(ATop <= BBottom);

	if (!isHit)
		return COLLISION_VEC::NONE;

	// d‚È‚è—Ê
	float overlapLeft = ARight - BLeft;
	float overlapRight = BRight - ALeft;
	float overlapTop = BBottom - ATop;
	float overlapBottom = ABottom - BTop;

	float minOverlap = std::min({ overlapLeft, overlapRight, overlapTop, overlapBottom });

	if (minOverlap == overlapTop)
		return COLLISION_VEC::TOP;       // A‚ªB‚Ì‰º‚©‚ç“–‚½‚Á‚½
	else if (minOverlap == overlapBottom)
		return COLLISION_VEC::BOTTOM;    // A‚ªB‚Ìã‚©‚ç“–‚½‚Á‚½
	else if (minOverlap == overlapLeft)
		return COLLISION_VEC::RIGHT;     // A‚ªB‚Ì‰E‚©‚ç“–‚½‚Á‚½
	else if (minOverlap == overlapRight)
		return COLLISION_VEC::LEFT;      // A‚ªB‚Ì¶‚©‚ç“–‚½‚Á‚½

	return COLLISION_VEC::NONE;
}

bool Collision::CheckCircleCollider(Collider* pCollider1, Collider* pCollider2)
{
	// (‰~A‚Ì’†SÀ•WX - ‰~B‚Ì’†SÀ•WX)‚Ì2æ + (‰~A‚Ì’†SÀ•WY - ‰~B‚Ì’†SÀ•WY)‚Ì2æ
	float distance = (pCollider1->GetColliderPos().x - pCollider2->GetColliderPos().x) * (pCollider1->GetColliderPos().x - pCollider2->GetColliderPos().x) + (pCollider1->GetColliderPos().y - pCollider2->GetColliderPos().y) * (pCollider1->GetColliderPos().y - pCollider2->GetColliderPos().y);

	// (‰~1‚Ì”¼Œa+‰~2‚Ì”¼Œa)‚Ì2æ
	float rSum = (pCollider1->GetColliderSize().x / 2 + pCollider2->GetColliderSize().x / 2);
	rSum *= rSum;

	// 2‚Â‚Ì‰~‚Ì‹——£‚ª”¼Œa‚Ì‡Œv‚ğ‰º‰ñ‚Á‚½
	if (distance <= rSum)
	{
		// “–‚½‚Á‚Ä‚¢‚é
		return true;
	}

	// “–‚½‚Á‚Ä‚¢‚È‚¢
	return false;
}

void Collision::DebugCheckColliderDraw(Collider* pCollider)
{
	static int g_DebugColliderTexId = TextureManager::Instance().Get(TexID::COLLISION);

	Sprite_ScrollDraw(
		g_DebugColliderTexId,
		pCollider->GetColliderPos().x, pCollider->GetColliderPos().y,
		pCollider->GetColliderSize().x, pCollider->GetColliderSize().y,
		0.0f,0.0f,128.0f,128.0f,
		0.0f,
		{ 1.0f, 1.0f, 1.0f, 0.5f }
	);
}