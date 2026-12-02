#pragma comment(lib,"dwrite.lib")
#pragma comment(lib,"d2d1.lib")
#pragma comment(lib,"windowscodecs.lib")

#include "FontAtlas.h"

FontAtlas::FontAtlas()
{}

FontAtlas::~FontAtlas()
{}

bool FontAtlas::Init(const std::wstring & fontPath, float fontSize)
{
	if (!CreateDWrite()) return false;
	if (!CreateD2D())	 return false;
	if (!CreateBitMap()) return false;

	// フォントファイルを読み込む
	ComPtr<IDWriteFontFile> pFontFile;

	auto hr = m_pDWriteFactory->CreateFontFileReference(fontPath.c_str(), nullptr, &pFontFile);
	if (FAILED(hr)) return false;

	hr = m_pDWriteFactory->CreateFontFace(DWRITE_FONT_FACE_TYPE_TRUETYPE, 1, pFontFile.GetAddressOf(), 0, DWRITE_FONT_SIMULATIONS_NONE, &m_pFontFace);
	if (FAILED(hr)) return false;

	m_fontSize = fontSize;

	return true;
}

bool FontAtlas::CreateGlyph(uint32_t codePoint)
{
	if (m_glyphs.contains(codePoint)) return true;

	// Unicode code point -> Glyph index
	UINT32 codePoints[] = { codePoint };
	UINT16 glyphIndex = 0;

	auto hr = m_pFontFace->GetGlyphIndices(codePoints, 1, &glyphIndex);

	if (FAILED(hr)) return false;

	// Glyphのメトリクスを取得
	DWRITE_GLYPH_METRICS metrics{};

	hr = m_pFontFace->GetDesignGlyphMetrics(
		&glyphIndex,
		1,
		&metrics);

	if (FAILED(hr)) return false;

	// FontFaceのdesign uintを実際のpixelサイズへ変換
	DWRITE_FONT_METRICS fontMetrics{};
	m_pFontFace->GetMetrics(&fontMetrics);

	const float scale = m_fontSize / static_cast<float>(fontMetrics.designUnitsPerEm);

	// 字形の幅高さ
	const float glyphWidth  = (metrics.advanceWidth - metrics.leftSideBearing - metrics.rightSideBearing) * scale;
	const float glyphHeight = (metrics.advanceHeight - metrics.leftSideBearing - metrics.rightSideBearing) * scale;

	// 字形のベースラインからの位置
	const float glyphTop = metrics.topSideBearing * scale;
	const float glyphBottom = glyphTop + glyphHeight;

	// Glyph size
	const float ascent   = fontMetrics.ascent  * scale;
	const float descent  = fontMetrics.descent * scale;

	// １文字分の描画セルの高さ
	const float cellHeight = ascent + descent + 8.0f;

	// 文字送り幅
	const float advance = metrics.advanceWidth * scale;

	// 描画領域の幅
	const float width = std::max(advance,1.0f);

	// Atlas position
	const float padding = 2.0f;

	// 行を超えたら次の行へ
	if (m_cursor.x + width + padding > ATLAS_WIDTH)
	{
		m_cursor.x = 0.0f;
		m_cursor.y += m_rowHeight + padding;
		m_rowHeight = 0.0f;
	}

	// Atlasに納まりきらない
	if (m_cursor.y + cellHeight > ATLAS_HEIGHT) return false;

	const float x = m_cursor.x;
	const float y = m_cursor.y;

	// Glyph run
	DWRITE_GLYPH_RUN glyphRun{};

	glyphRun.fontFace		= m_pFontFace.Get();
	glyphRun.fontEmSize		= m_fontSize;
	glyphRun.glyphCount		= 1;
	glyphRun.glyphIndices	= &glyphIndex;

	float glyphAdvance = advance;

	glyphRun.glyphAdvances = &glyphAdvance;

	const float baseline = y + ascent + 4.0f;

	// Draw
	m_pD2DRenderTarget->BeginDraw();

	m_pD2DRenderTarget->SetTransform(D2D1::Matrix3x2F::Identity());
	m_pD2DRenderTarget->DrawGlyphRun(D2D1::Point2F(x, baseline), &glyphRun, m_pGlyphBrush.Get(), DWRITE_MEASURING_MODE_NATURAL);

	hr = m_pD2DRenderTarget->EndDraw();

	if (FAILED(hr)) return false;

	// Glyph data
	Glyph glyph{};

	glyph.Width		= width;
	glyph.Height	= cellHeight;
	glyph.Advance	= advance;

	glyph.OffsetX = 0.0f;
	glyph.OffsetY = 0.0f;

	glyph.UVMin = {  x			/ static_cast<float>(ATLAS_WIDTH), y				/ static_cast<float>(ATLAS_HEIGHT) };
	glyph.UVMax = { (x + width) / static_cast<float>(ATLAS_WIDTH),(y + cellHeight)  / static_cast<float>(ATLAS_HEIGHT) };

	m_glyphs.emplace(codePoint, glyph);

	// Advance atlas cursor
	m_cursor.x += width + padding;

	m_rowHeight = std::max(m_rowHeight, cellHeight);

	return true;
}

const FontAtlas::Glyph* FontAtlas::GetGlyph(uint32_t codePoint) const
{
	auto it = m_glyphs.find(codePoint);

	if (it == m_glyphs.end()) return nullptr;

	return &it->second;
}

bool FontAtlas::GetPixelData(std::vector<uint8_t>& outData) const
{
	if (!m_pWICBitmap) return false;

	ComPtr<IWICBitmapLock> pLock;

	WICRect rect{};
	rect.X = 0;
	rect.Y = 0;
	rect.Width = ATLAS_WIDTH;
	rect.Height = ATLAS_HEIGHT;

	auto hr = m_pWICBitmap->Lock(&rect, WICBitmapLockRead, &pLock);

	if (FAILED(hr)) return false;

	UINT stride = 0;
	UINT dataSize = 0;
	BYTE* pData = nullptr;

	hr = pLock->GetStride(&stride);
	if (FAILED(hr)) return false;

	hr = pLock->GetDataPointer(&dataSize, &pData);

	if (FAILED(hr)) return false;

	outData.resize(dataSize);

	memcpy(outData.data(), pData, dataSize);

	return true;
}

bool FontAtlas::SaveToFile(const std::wstring& filepath)
{
	if (!m_pWICFactory || !m_pWICBitmap) return false;

	ComPtr<IWICStream> pStream;
	auto hr = m_pWICFactory->CreateStream(&pStream);
	if (FAILED(hr)) return false;

	hr = pStream->InitializeFromFilename(filepath.c_str(), GENERIC_WRITE);
	if (FAILED(hr)) return false;

	ComPtr<IWICBitmapEncoder> pEncoder;
	hr = m_pWICFactory->CreateEncoder(GUID_ContainerFormatPng, nullptr, &pEncoder);
	if (FAILED(hr)) return false;

	hr = pEncoder->Initialize(pStream.Get(), WICBitmapEncoderNoCache);
	if (FAILED(hr)) return false;

	ComPtr<IWICBitmapFrameEncode> pFrame;
	hr = pEncoder->CreateNewFrame(&pFrame, nullptr);
	if (FAILED(hr)) return false;

	hr = pFrame->Initialize(nullptr);
	if (FAILED(hr)) return false;

	hr = pFrame->SetSize(ATLAS_WIDTH, ATLAS_HEIGHT);
	if (FAILED(hr)) return false;

	WICPixelFormatGUID format = GUID_WICPixelFormat32bppBGRA;

	hr = pFrame->SetPixelFormat(&format);
	if (FAILED(hr)) return false;

	hr = pFrame->WriteSource(m_pWICBitmap.Get(), nullptr);
	if (FAILED(hr)) return false;

	hr = pFrame->Commit();
	if (FAILED(hr)) return false;

	hr = pEncoder->Commit();
	if (FAILED(hr)) return false;

	return true;
}

bool FontAtlas::CreateDWrite()
{
	auto hr = DWriteCreateFactory(
		DWRITE_FACTORY_TYPE_SHARED,
		__uuidof(IDWriteFactory),
		reinterpret_cast<IUnknown**>(m_pDWriteFactory.GetAddressOf()));

	return SUCCEEDED(hr);
}

bool FontAtlas::CreateD2D()
{
	auto hr = D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, m_pD2DFactory.GetAddressOf());

	return SUCCEEDED(hr);
}

bool FontAtlas::CreateBitMap()
{
	auto hr = CoCreateInstance(
		CLSID_WICImagingFactory, 
		nullptr, 
		CLSCTX_INPROC_SERVER,
		IID_PPV_ARGS(m_pWICFactory.GetAddressOf()));

	if (FAILED(hr)) return false;

	const UINT atlasWidth  = 512;
	const UINT atlasHeight = 512;

	hr = m_pWICFactory->CreateBitmap(
		atlasWidth,
		atlasHeight,
		GUID_WICPixelFormat32bppPBGRA,
		WICBitmapCacheOnLoad,
		m_pWICBitmap.GetAddressOf());

	if (FAILED(hr)) return false;

	hr = m_pD2DFactory->CreateWicBitmapRenderTarget(
		m_pWICBitmap.Get(),
		D2D1::RenderTargetProperties(
			D2D1_RENDER_TARGET_TYPE_DEFAULT,
			D2D1::PixelFormat(
				DXGI_FORMAT_B8G8R8A8_UNORM,
				D2D1_ALPHA_MODE_PREMULTIPLIED)),
		m_pD2DRenderTarget.GetAddressOf());

	if (FAILED(hr)) return false;

	hr = m_pD2DRenderTarget->CreateSolidColorBrush(D2D1::ColorF(D2D1::ColorF::White), m_pGlyphBrush.GetAddressOf());

	if (FAILED(hr)) return false;

	return true;
}
