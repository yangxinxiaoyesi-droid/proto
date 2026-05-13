//==============================================================================
//
//   texture.cpp
//
//==============================================================================
#include "texture.h"
#include <vector>
#include <string>
#include "WICTextureLoader11.h"
#include "direct3d.h"
#include "DirectxTex.h"
using namespace DirectX;
#include "debug_ostream.h"

static constexpr int TEXTURE_MAX = 1024;

struct Texture {
	std::wstring filename;
	unsigned int width = 0;
	unsigned int heigth = 0;
	ID3D11ShaderResourceView* pTexture = nullptr;
};

static Texture g_Textures[TEXTURE_MAX];

// 注意！初期化で外部から設定されるもの。Release不要。
static ID3D11Device* g_pDevice = nullptr;
static ID3D11DeviceContext* g_pContext = nullptr;

void Texture_Initialize(ID3D11Device* pDevice, ID3D11DeviceContext* pContext) {
	// デバイスとデバイスコンテキストの保存
	g_pDevice = pDevice;
	g_pContext = pContext;
}

void Texture_Finalize() {
	Texture_AllRelease();
}

int Texture_Load(const wchar_t* pFileName, bool bMipMap) {
	//すでに読み込んでいたファイル対応
	for (int i = 0; i < TEXTURE_MAX; i++) {
		if (!g_Textures[i].pTexture) continue;

		if (g_Textures[i].filename == pFileName) {
			return i;
		}
	}

	//管理処理
	for (int i = 0; i < TEXTURE_MAX; i++) {
		//空いている場所を探す
		if (g_Textures[i].pTexture) continue;

		//テクスチャのファイルからの読み込み
		TexMetadata metadata;
		ScratchImage image;

		//画像ファイルの読み込み
		HRESULT hrLoad = LoadFromWICFile(pFileName, WIC_FLAGS_NONE, &metadata, image);
		if (FAILED(hrLoad)) {
			MessageBox(nullptr, "画像ファイルの読み込みに失敗しました", "エラー", MB_OK | MB_ICONERROR);
			return -1;
		}

		//画像ファイルのサイズの取得
		g_Textures[i].width = (unsigned int)metadata.width;
		g_Textures[i].heigth = (unsigned int)metadata.height;

		if (bMipMap) {
			//ミップマップを作成する
			ScratchImage mipChain;
			GenerateMipMaps(image.GetImages(), image.GetImageCount(), image.GetMetadata(), TEX_FILTER_DEFAULT, 0, mipChain);
			//TEX_FILTER_BOX | TEX_FILTER_FORCE_NON_WIC
			image = std::move(mipChain);
			metadata = image.GetMetadata();
		}

		//シェーダーリソースビューの作成
		HRESULT hr = CreateShaderResourceView(g_pDevice, image.GetImages(), image.GetImageCount(), metadata, &g_Textures[i].pTexture);

		if (FAILED(hr)) {
			MessageBox(nullptr, "テクスチャの読み込みに失敗しました", "エラー", MB_OK | MB_ICONERROR);
			break;
		}

		//ファイル名を保存
		g_Textures[i].filename = pFileName;

		return i;
	}

	return -1;
}

void Texture_AllRelease() {
	for (Texture& t : g_Textures) {
		// 外部SRVはReleaseしない
		if (t.filename == L"__external_srv__") {
			t.pTexture = nullptr;  // ポインタだけクリア
			t.filename.clear();
			t.width = 0;
			t.heigth = 0;
			continue;
		}
		SAFE_RELEASE(t.pTexture);
		t.filename.clear();
		t.width = 0;
		t.heigth = 0;
	}
}

void Texture_SetTexture(int texture_id) {
	if (texture_id < 0) {
		hal::dout << "指定したtexture_idが不正です" << std::endl;
		return;
	}

	//テクスチャ設定
	g_pContext->PSSetShaderResources(0, 1, &g_Textures[texture_id].pTexture);
}

DirectX::XMUINT2 Texture_GetSize(int texuture_id) {
	return { g_Textures[texuture_id].width,g_Textures[texuture_id].heigth };
}

int Texture_RegisterSRV(ID3D11ShaderResourceView* pSRV, unsigned int width, unsigned int height) {
	if (!pSRV) return -1;

	for (int i = 0; i < TEXTURE_MAX; i++) {
		if (g_Textures[i].pTexture) continue;

		// 空きスロットに登録（所有権は呼び出し側が持つのでAddRefしない）
		g_Textures[i].pTexture = pSRV;
		g_Textures[i].width = width;
		g_Textures[i].heigth = height;
		g_Textures[i].filename = L"__external_srv__";

		return i;
	}

	return -1;
}

void Texture_UpdateSRV(int texture_id, ID3D11ShaderResourceView* pSRV) {
	if (texture_id < 0 || texture_id >= TEXTURE_MAX) return;

	// SRVポインタだけ差し替え（Releaseしない。所有権は外部）
	g_Textures[texture_id].pTexture = pSRV;
}

int Texture_CreateFromBackBuffer(int x, int y, int w, int h) {
	if (w <= 0 || h <= 0) return -1;

	ID3D11Texture2D* pBB = Direct3D_GetBackBufferTexture();
	if (!pBB) return -1;

	D3D11_TEXTURE2D_DESC desc{};
	pBB->GetDesc(&desc);

	desc.Width = w;
	desc.Height = h;
	desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
	desc.Usage = D3D11_USAGE_DEFAULT;
	desc.CPUAccessFlags = 0;
	desc.MiscFlags = 0;

    int bbW = Direct3D_GetBackBufferWidth();
    int bbH = Direct3D_GetBackBufferHeight();

    if (x < 0) x = 0;
    if (y < 0) y = 0;
    if (x + w > bbW) w = bbW - x;
    if (y + h > bbH) h = bbH - y;
    
    if (w <= 0 || h <= 0)
    {
        pBB->Release();
        return -1;
    }

    desc.Width = w;
    desc.Height = h;

	ID3D11Texture2D* pTargetTexture = nullptr;
	HRESULT hr = Direct3D_GetDevice()->CreateTexture2D(&desc, nullptr, &pTargetTexture);
	if (FAILED(hr)) {
		pBB->Release();
		return -1;
	}

	D3D11_BOX box;
	box.left = x;
	box.right = x + w;
	box.top = y;
	box.bottom = y + h;
	box.front = 0;
	box.back = 1;

	Direct3D_GetDeviceContext()->CopySubresourceRegion(pTargetTexture, 0, 0, 0, 0, pBB, 0, &box);
	pBB->Release();

	ID3D11ShaderResourceView* pSRV = nullptr;
	hr = Direct3D_GetDevice()->CreateShaderResourceView(pTargetTexture, nullptr, &pSRV);
	pTargetTexture->Release();

	if (FAILED(hr)) return -1;

	for (int i = 0; i < TEXTURE_MAX; i++) {
		if (g_Textures[i].pTexture) continue;

		g_Textures[i].pTexture = pSRV; // Owns the SRV
		g_Textures[i].width = w;
		g_Textures[i].heigth = h;
		g_Textures[i].filename = L"__captured__";

		return i;
	}

	pSRV->Release();
	return -1;
}
