//==============================================================================
//
//   テクスチャ管理　texture_manager.cpp
//
//==============================================================================
#include "texture_manager.h"

// シングルトン実装
TextureManager& TextureManager::Instance() {
    static TextureManager instance;
    return instance;
}

// 全テクスチャ読み込み
void TextureManager::Initialize() {
    // 既存ハンドルをクリアしておく（再初期化時の古いインデックス参照を防ぐ）
    m_handle.fill(-1);

    // TexID とパスの組
    static const std::pair<TexID, const wchar_t*> s_textures[] = {

		{ TITLE, L"resource/texture/title.png" },
		{ RESULT, L"resource/texture/result.png" },
		{ WHITE, L"resource/texture/white.png" },
		{ COLLISION, L"resource/texture/collision.png" },
		{ KATANA, L"resource/texture/katana.png" },

    };

    // 一括読み込み
    for (const auto& entry : s_textures) {
        m_handle[entry.first] = Texture_Load(entry.second, false);
    }
}

// 全テクスチャ解放
void TextureManager::Finalize() {
    Texture_AllRelease();
    // 解放したのでハンドルもリセット
    m_handle.fill(-1);
}

// テクスチャハンドル取得
int TextureManager::Get(TexID id) const {
    return m_handle[id];
}
