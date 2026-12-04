#pragma once

// ==========================
// Includes
// ==========================
#include <dwrite.h>
#include <d2d1.h>
#include <wincodec.h>

// ==========================
// FontAtlas Class
// ==========================
class FontAtlas
{
public:

	static constexpr UINT ATLAS_WIDTH = 512;
	static constexpr UINT ATLAS_HEIGHT = 512;

	struct Glyph
	{
		DirectX::SimpleMath::Vector2 UVMin;
		DirectX::SimpleMath::Vector2 UVMax;

		float Width;
		float Height;
		float Advance;

		float OffsetX;
		float OffsetY;
	};

	FontAtlas();
	~FontAtlas();

	bool Init(const std::wstring& fontPath, float fontSize);

	bool CreateGlyph(uint32_t codePoint);

	const Glyph* GetGlyph(uint32_t codePoint) const;

	bool GetPixelData(std::vector<uint8_t>& outData) const;

	bool SaveToFile(const std::wstring& filepath);

private:

	bool CreateDWrite();
	bool CreateD2D();
	bool CreateBitMap();

	ComPtr<IDWriteFactory>			m_pDWriteFactory;
	ComPtr<IDWriteFontCollection>	m_pFontCollection;
	ComPtr<IDWriteFontFace>			m_pFontFace;
	ComPtr<IDWriteTextFormat>		m_pTextFormat;

	ComPtr<ID2D1Factory>			m_pD2DFactory;

	ComPtr<IWICImagingFactory>	m_pWICFactory;
	ComPtr<IWICBitmap>			m_pWICBitmap;
	ComPtr<ID2D1RenderTarget>	m_pD2DRenderTarget;

	ComPtr<ID2D1SolidColorBrush> m_pGlyphBrush;

	DirectX::SimpleMath::Vector2 m_cursor	 = { 0.0f,0.0f };
	float						 m_rowHeight = 0.0f;

	std::unordered_map<uint32_t, Glyph> m_glyphs;

	float m_fontSize = 0.0f;
};