//==============================================================================
//
//   当たり判定の管理 [CollisionManager.h]
//
//==============================================================================
#include <vector>
#include <algorithm>
#include "game_object.h"
#include "collision.h"

class CollisionManager
{
private:
    std::vector<GameObject*> m_objects; // 当たり判定を行うオブジェクトのリスト
    Collision m_collision;              // 実際の当たり判定処理を持つクラス

public:
    CollisionManager() = default;
    ~CollisionManager() = default;

    void AddObject(GameObject* obj) { m_objects.push_back(obj); } // オブジェクト追加
    void RemoveObject(GameObject* obj)
    {
        auto it = std::find(m_objects.begin(), m_objects.end(), obj);
        if (it != m_objects.end())
        {
            m_objects.erase(it);
        }
    }
    void Update();
    void Draw();
};
