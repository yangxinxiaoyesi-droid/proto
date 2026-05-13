//======================================================================================
// 
// テクスチャの管理 [texture.h]
// 
//======================================================================================
#ifndef TEXTURE_H
#define TEXTURE_H

#include <d3d11.h>
#include <DirectXmath.h>
#include "texture_manager.h"

void Texture_Initialize(ID3D11Device* pDevice, ID3D11DeviceContext* pContext);
void Texture_Finalize();

//テクスチャの読み込み
//
//引数
//pFileName		画像ファイル名
//bMipMap		MipMapを作るときはtrue
//
//戻り値		テクスチャ管理番号。読み込めなかった場合は-1。
//
int Texture_Load(const wchar_t* pFileName, bool bMipMap = true);

void Texture_AllRelease();

void Texture_SetTexture(int texture_id);

DirectX::XMUINT2 Texture_GetSize(int texuture_id);

// 外部SRVを一時テクスチャとして登録（動画再生用）
int Texture_RegisterSRV(ID3D11ShaderResourceView* pSRV, unsigned int width, unsigned int height);

// 登録済みSRVを更新（毎フレーム動画テクスチャが変わるため）
void Texture_UpdateSRV(int texture_id, ID3D11ShaderResourceView* pSRV);

// バックバッファの一部をキャプチャして新しいテクスチャとして登録する
int Texture_CreateFromBackBuffer(int x, int y, int w, int h);

#endif // TEXTURE_H