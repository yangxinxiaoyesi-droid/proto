//==============================================================================
//
//   テクスチャ管理 texture_manager.h
//
//==============================================================================
#pragma once
#ifndef TEXTURE_MANAGER_H
#define TEXTURE_MANAGER_H

#include <array>
#include <string>


int Texture_Load(const wchar_t* pFileName, bool bMipMap);
void Texture_AllRelease();

enum TexID {
	TITLE,
	RESULT,
	WHITE,
	COLLISION,
	KATANA,
	MAX
};

class TextureManager {
public:
	static TextureManager& Instance();

	void Initialize();   // 全テクスチャ一括ロード
	void Finalize();     // 全テクスチャ解放
	int Get(TexID id) const; // テクスチャIDからハンドル取得

private:
	TextureManager() { m_handle.fill(-1); } // 未ロードは -1
	~TextureManager() {}

	TextureManager(const TextureManager&) = delete;
	TextureManager& operator=(const TextureManager&) = delete;

private:
	std::array<int, MAX> m_handle{};  // texture.cpp のハンドル (int)
};

#endif
