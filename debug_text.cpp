/*==============================================================================

   Direct3D11用 デバックテキスト表示 [debug_text.cpp]


==============================================================================*/
#include "debug_text.h"
#include "WICTextureLoader11.h"
#include "direct3d.h" // ADDED
using namespace DirectX;
#include <D3Dcompiler.h>
using namespace Microsoft::WRL;

#pragma comment(lib, "d3dcompiler.lib")
#pragma comment(lib, "d2d1.lib") // ADDED
#pragma comment(lib, "dwrite.lib") // ADDED


namespace hal
{
	ComPtr<ID2D1Factory> DebugText::m_pD2DFactory;
	ComPtr<ID2D1RenderTarget> DebugText::m_pD2DRenderTarget;
	ComPtr<IDWriteFactory> DebugText::m_pDWriteFactory;
	ComPtr<IDWriteTextFormat> DebugText::m_pTextFormat;
	int DebugText::m_InstanceCount = 0;

	DebugText::DebugText(ID3D11Device* pDevice, ID3D11DeviceContext* pContext, const wchar_t* pFontTextureFileName, UINT screenWidth, UINT screenHeight, float offsetX, float offsetY, ULONG maxLine, ULONG maxCharactersPerLine, float lineSpacing, float characterSpacing)
		: m_pDevice(pDevice), m_pContext(pContext), m_OffsetX(offsetX), m_OffsetY(offsetY), m_MaxLine(maxLine), m_MaxCharactersPerLine(maxCharactersPerLine), m_LineSpacing(lineSpacing), m_CharacterSpacing(characterSpacing)
	{
		InitD2D(pDevice);
		m_InstanceCount++;

		if (!m_LineSpacing) {
			m_LineSpacing = 24.0f; // Default line spacing
		}

		m_TextLines.emplace_back();
	}

	DebugText::~DebugText()
	{
		m_InstanceCount--;
		if (m_InstanceCount <= 0) {
			CleanupD2D();
		}
	}

	void DebugText::SetText(const char* pText, XMFLOAT4 color)
	{		
		m_TextLines.back().strings.emplace_back(color); // 新しい文字列を追加

		for(; *pText; pText++) {
	
			if (*pText == '\n') {
				m_TextLines.emplace_back(); // 行を増やす
				m_TextLines.back().strings.emplace_back(color); // 新しい文字列を追加
			}
			else if (*pText == '\r') {
				// 改行コード '\r' は無視
			}
			else if (*pText == '\t') {
				while (m_TextLines.back().characterCount % 4 != 0) {
					if (m_MaxCharactersPerLine && m_TextLines.back().characterCount >= m_MaxCharactersPerLine) {
						m_TextLines.emplace_back(); // 行を増やす
						m_TextLines.back().strings.emplace_back(color); // 新しい文字列を追加
						break;
					}
					m_TextLines.back().strings.back().characters += ' '; // タブはスペースに置き換え
					m_TextLines.back().characterCount++;
					m_TextLines.back().spaceCount++;
				}
			}
			else {
				if (m_MaxCharactersPerLine && m_TextLines.back().characterCount >= m_MaxCharactersPerLine) {
					m_TextLines.emplace_back(); // 行を増やす
					m_TextLines.back().strings.emplace_back(color); // 新しい文字列を追加
				}

				if (*pText >= ' ' && *pText <= '~') {
					m_TextLines.back().strings.back().characters += *pText;
					*pText != ' ' ? m_CharacterCount++ : m_TextLines.back().spaceCount++;
					m_TextLines.back().characterCount++;
				}
				else {
					m_TextLines.back().strings.back().characters += '?'; // 不明な文字は '?' で置き換え
					m_CharacterCount++;
					m_TextLines.back().characterCount++;
				}
			}
		}

		int last_line_count = m_TextLines.back().characterCount ? 0 : -1;

		while(m_MaxLine && m_TextLines.size() + last_line_count > m_MaxLine) {
			ULONG remove_character_count = m_TextLines.front().characterCount - m_TextLines.front().spaceCount;
			m_CharacterCount -= remove_character_count; // 古い行の文字数を減らす
			m_TextLines.pop_front(); // 古い行を削除
		}
	}

	void DebugText::Draw()
	{
		if( !m_CharacterCount){
			return; 
		}

		if (!m_pD2DRenderTarget) return;

		m_pD2DRenderTarget->BeginDraw();

		float startY = m_OffsetY;

		for (const auto& strings : m_TextLines) {
			float currentX = m_OffsetX;
			for (const auto& string : strings.strings) {
				if (string.characters.empty()) continue;

				// Convert to wide string
				int size_needed = MultiByteToWideChar(CP_UTF8, 0, &string.characters[0], (int)string.characters.size(), NULL, 0);
				std::wstring wstr(size_needed, 0);
				MultiByteToWideChar(CP_UTF8, 0, &string.characters[0], (int)string.characters.size(), &wstr[0], size_needed);

				// Recreate brush with current color
				m_pBrush.Reset();
				m_pD2DRenderTarget->CreateSolidColorBrush(
					D2D1::ColorF(string.color.x, string.color.y, string.color.z, string.color.w),
					m_pBrush.ReleaseAndGetAddressOf()
				);

				ComPtr<IDWriteTextLayout> pTextLayout;
				m_pDWriteFactory->CreateTextLayout(
					wstr.c_str(),
					(UINT32)wstr.length(),
					m_pTextFormat.Get(),
					4096.0f,
					4096.0f,
					pTextLayout.GetAddressOf()
				);

				m_pD2DRenderTarget->DrawTextLayout(
					D2D1::Point2F(currentX, startY),
					pTextLayout.Get(),
					m_pBrush.Get()
				);

				DWRITE_TEXT_METRICS metrics;
				pTextLayout->GetMetrics(&metrics);
				currentX += metrics.widthIncludingTrailingWhitespace;
			}
			startY += m_LineSpacing;
		}

		m_pD2DRenderTarget->EndDraw();
	}

	void DebugText::Clear()
	{
		m_TextLines.clear();
		m_TextLines.emplace_back();
		m_CharacterCount = 0;
	}

	void DebugText::InitD2D(ID3D11Device* pDevice)
	{
		if (m_pD2DFactory) return;

		HRESULT hr = D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, m_pD2DFactory.GetAddressOf());
		if (FAILED(hr)) return;

		hr = DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory), reinterpret_cast<IUnknown**>(m_pDWriteFactory.GetAddressOf()));
		if (FAILED(hr)) return;

		hr = m_pDWriteFactory->CreateTextFormat(
			L"BIZ UDPGothic",
			NULL,
			DWRITE_FONT_WEIGHT_BOLD,
			DWRITE_FONT_STYLE_NORMAL,
			DWRITE_FONT_STRETCH_NORMAL,
			24.0f,
			L"ja-JP",
			m_pTextFormat.GetAddressOf()
		);
		if (FAILED(hr)) return;

		ID3D11Texture2D* pBackBuffer = Direct3D_GetBackBufferTexture();
		if (pBackBuffer) {
			ComPtr<IDXGISurface> pSurface;
			hr = pBackBuffer->QueryInterface(IID_PPV_ARGS(&pSurface));
			if (SUCCEEDED(hr)) {
				D2D1_RENDER_TARGET_PROPERTIES props = D2D1::RenderTargetProperties(
					D2D1_RENDER_TARGET_TYPE_DEFAULT,
					D2D1::PixelFormat(DXGI_FORMAT_UNKNOWN, D2D1_ALPHA_MODE_PREMULTIPLIED)
				);
				m_pD2DFactory->CreateDxgiSurfaceRenderTarget(pSurface.Get(), &props, m_pD2DRenderTarget.GetAddressOf());
			}
			pBackBuffer->Release();
		}
	}

	void DebugText::CleanupD2D()
	{
		m_pD2DRenderTarget.Reset();
		m_pTextFormat.Reset();
		m_pDWriteFactory.Reset();
		m_pD2DFactory.Reset();
	}
}