/*==============================================================================

   Direct3D11用 デバックテキスト表示 [debug_text.h]
														 Author : Youhei Sato
														 Date   : 2025/06/15
--------------------------------------------------------------------------------

==============================================================================*/
#ifndef DEBUG_TEXT_H
#define DEBUG_TEXT_H

#include <d3d11.h>
#include <unordered_map>
#include <string>
#include <tuple>
#include <list>
#include <wrl/client.h> // Microsoft::WRL::ComPtrを使用する場合は必要
#include <DirectXMath.h>
#include <d2d1_1.h>
#include <dwrite.h>

namespace hal
{
	class DebugText
	{
	private:
		// 注意！初期化で外部から設定されるもの。Release不要。
		ID3D11Device* m_pDevice = nullptr;
		ID3D11DeviceContext* m_pContext = nullptr;

		float m_OffsetX{ 0.0f }; // オフセットX座標
		float m_OffsetY{ 0.0f }; // オフセットY座標
		ULONG m_MaxLine{ 0 }; // 最大行数
		ULONG m_MaxCharactersPerLine{ 0 }; // 1行あたりの最大文字数
		float m_LineSpacing{ 0.0f }; // 行間隔
		float m_CharacterSpacing{ 0.0f }; // 文字間隔

		struct Characters {
			Characters(const DirectX::XMFLOAT4& color) : color(color) {}
			std::string characters;
			DirectX::XMFLOAT4 color{ 1.0f, 1.0f, 1.0f, 1.0f };
		};

		struct LineStrings {
			std::list<Characters> strings;
			ULONG characterCount{ 0 };
			ULONG spaceCount{ 0 };
		};

		std::list<LineStrings> m_TextLines; // 表示するテキスト行のリスト
		UINT m_CharacterCount{ 0 }; // 現在の文字数（空白文字、改行文字、タブ文字を除く)

		// Direct2D / DirectWrite
		static Microsoft::WRL::ComPtr<ID2D1Factory> m_pD2DFactory;
		static Microsoft::WRL::ComPtr<ID2D1RenderTarget> m_pD2DRenderTarget;
		static Microsoft::WRL::ComPtr<IDWriteFactory> m_pDWriteFactory;
		static Microsoft::WRL::ComPtr<IDWriteTextFormat> m_pTextFormat;
		static int m_InstanceCount;

		Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> m_pBrush;

		static void InitD2D(ID3D11Device* pDevice);
		static void CleanupD2D();

	public:
		DebugText() = delete;
		DebugText(ID3D11Device* pDevice, ID3D11DeviceContext* pContext, const wchar_t* pFontTextureFileName, UINT screenWidth, UINT screenHeight, float offsetX = 0.0f, float offsetY = 0.0f, ULONG maxLine = 0, ULONG maxCharactersPerLine = 0, float lineSpacing = 0.0f, float characterSpacing = 0.0f);
		~DebugText();

		// ※一万文字くらいまで登録可能（空白文字、改行文字、タブ文字を除く）
		void SetText(const char* pText, DirectX::XMFLOAT4 color = { 1.0f, 1.0f, 1.0f, 1.0f });

		void Draw();

		void Clear(); // 登録されているテキストをクリア

	private:
	};
}
#endif // DEBUG_TEXT_H