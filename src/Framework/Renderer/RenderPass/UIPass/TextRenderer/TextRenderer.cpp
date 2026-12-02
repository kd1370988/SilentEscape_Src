#include "TextRenderer.h"
#include "FontAtlas/FontAtlas.h"
#include "../../../FrameResource/FrameResource.h"

namespace
{
	static std::vector<uint32_t> UTF8ToCodePoints(const std::string& text)
	{
		std::vector<uint32_t> codePoints;

		for (size_t i = 0; i < text.size();)
		{
			uint8_t c = static_cast<uint8_t>(text[i]);

			if (c < 0x80)
			{
				// 1byte
				codePoints.push_back(c);
				i += 1;
			}
			else if ((c & 0xE0) == 0xC0)
			{
				// 2bytes
				if (i + 1 >= text.size()) break;

				uint32_t cp = 
					((c & 0x1F) << 6) | 
					(static_cast<uint8_t>(text[i + 1]) & 0x3F);

				codePoints.push_back(cp);
				i += 2;
			}
			else if ((c & 0xF0) == 0xE0)
			{
				// 3bytes
				if (i + 2 >= text.size()) break;

				uint32_t cp = 
					((c & 0x0F) << 12) |
					((static_cast<uint8_t>(text[i + 1]) & 0x3F) << 6) | 
					(static_cast<uint8_t>(text[i + 2]) & 0x3F);

				codePoints.push_back(cp);
				i += 3;
			}
			else if ((c & 0xF8) == 0xF0)
			{
				// 4bytes
				if (i + 3 >= text.size()) break;

				uint32_t cp =
					((c & 0x07) << 18) |
					((static_cast<uint8_t>(text[i + 1]) & 0x3F) << 12) |
					((static_cast<uint8_t>(text[i + 2]) & 0x3F) << 6) |
					(static_cast<uint8_t>(text[i + 3]) & 0x3F);

				codePoints.push_back(cp);
				i += 4;
			}
			else
			{
				// 不正なUTF-8
				++i;
			}
		}
		return codePoints;
	}
}

TextRenderer::TextRenderer(ID3D12Device* pDevice, Engine::RootSignature::RootSignature* pRootSig, PipelineManager* pPipelineManager)
	:m_pDevice(pDevice),m_pRootSig(pRootSig)
{
	m_cbUIConfig.CreateBuffer(m_pDevice.Get(), Engine::Config::FrameCount);

	m_vertexBuffer.CreateBuffer(m_pDevice.Get(), m_maxVertexCount, (TextVertex*)nullptr);

	CreatePSO(pPipelineManager);

	m_upFontAtlas = std::make_unique<FontAtlas>();
	if (!m_upFontAtlas->Init(L"Assets/Font/TsukuhouShogoMin-OFL.ttf", 32.0f))
	{

	}

	if (!CreateFontTexture())
	{
	}
}

TextRenderer::~TextRenderer()
{
	m_texts.clear();
	m_vertices.clear();
}

void TextRenderer::Execute(ID3D12GraphicsCommandList6 * pCmdList, PipelineManager * pPipelineManager, FrameResource * pCurrFrameResource)
{
	// 描画するものがなければリターン
	if (m_texts.empty())return;

	if (m_fontAtlasDirty)
	{
		if (UpdateFontTexture())
		{
			m_fontAtlasDirty = false;
		}
	}

	BuildVertices();

	if (m_vertices.empty())return;

	// ウィンドウサイズ取得
	float windowWidth  = static_cast<float>(App::GetInstance().GetWindow().GetWidth());
	float windowHeight = static_cast<float>(App::GetInstance().GetWindow().GetHeight());

	D3D12_VIEWPORT	viewport = { 0.0f, 0.0f,
								 windowWidth, windowHeight, 0.0f, 1.0f };

	D3D12_RECT		scissor = { 0, 0,
								 static_cast<LONG>(windowWidth), static_cast<LONG>(windowHeight) };

	pCmdList->RSSetViewports(1, &viewport);
	pCmdList->RSSetScissorRects(1, &scissor);

	uint32_t frameIndex = pCurrFrameResource->GetFrameIndex();

	CbUIConfig cbUI;
	cbUI.OrthoMatrix = DirectX::SimpleMath::Matrix::CreateOrthographicOffCenter(
		0.0f, windowWidth,
		windowHeight, 0.0f,
		0.0f, 1.0f);

	m_cbUIConfig.UpdateBuffer(frameIndex, cbUI);

	// ヒープをセット
	ID3D12DescriptorHeap* heaps[] =
	{
		App::GetInstance().GetGraphics().GetDescriptorPool(Graphics::POOL_TYPE_RES)->GetHeap()
	};
	pCmdList->SetDescriptorHeaps(_countof(heaps), heaps);

	// 頂点バッファの更新
	size_t vertexCount = std::min(m_vertices.size(), m_maxVertexCount);
	m_vertexBuffer.UpdateRaw(m_vertices.data(), sizeof(TextVertex) * vertexCount);

	// PSO・ルートシグネチャ設定
	pCmdList->SetPipelineState(m_pPSO->GetPSO());
	pCmdList->SetGraphicsRootSignature(m_pRootSig->Get());

	// バッファ設定
	pCmdList->SetGraphicsRootConstantBufferView(0, m_cbUIConfig.GetGPUAddress(frameIndex));

	pCmdList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
	pCmdList->IASetVertexBuffers(0, 1, &m_vertexBuffer.GetView());

	// ドロー
	pCmdList->DrawInstanced(static_cast<UINT>(vertexCount), 1, 0, 0);

	// 描画リストクリア
	m_vertices.clear();
	m_texts.clear();
}

void TextRenderer::AddText(float x, float y, const std::string & text, float fontSize, const DirectX::SimpleMath::Color & color)
{
	TextData data;

	data.X			= x;
	data.Y			= y;
	data.Text		= text;
	data.FontSize	= fontSize;
	data.Color		= color;

	const auto codePoints = UTF8ToCodePoints(text);

	for (uint32_t codePoint : codePoints)
	{
		if (m_upFontAtlas->GetGlyph(codePoint)) continue;

		if (m_upFontAtlas->CreateGlyph(codePoint))
		{
			m_fontAtlasDirty = true;
		}
	}

	m_texts.push_back(std::move(data));
}

void TextRenderer::CreatePSO(PipelineManager * pipelineManager)
{
	static const D3D12_INPUT_ELEMENT_DESC inputElementDescs[] = {
		{ "POSITION", 0, DXGI_FORMAT_R32G32_FLOAT,       0,  0, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
		{ "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT,       0,  8, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
		{ "COLOR",    0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 16, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
		{ "TEXINDEX", 0, DXGI_FORMAT_R32_UINT,           0, 32, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 }
	};

	PipelineManager::PipelineDesc desc = {};
	desc.VSID = App::GetInstance().GetResourceManager().GetShaderManager().LoadShader("UI_VS.cso", Shader::Type::Vertex);
	desc.PSID = App::GetInstance().GetResourceManager().GetShaderManager().LoadShader("UI_PS.cso", Shader::Type::Pixel);

	desc.Blend		= PipelineManager::PipelineDesc::BlendMode::Alpha;
	desc.Depth		= PipelineManager::PipelineDesc::DepthMode::Disable;
	desc.Raster		= PipelineManager::PipelineDesc::RasterMode::Solid;
	desc.Topology	= PipelineManager::PipelineDesc::TopologyType::Triangle;

	desc.InputLayout.pInputElementDescs = inputElementDescs;
	desc.InputLayout.NumElements		= _countof(inputElementDescs);

	desc.RootSig = m_pRootSig;

	desc.RTVFormats[0] =	 DXGI_FORMAT_R8G8B8A8_UNORM;
	desc.DSVFormat			= DXGI_FORMAT_D32_FLOAT;
	desc.NumRenderTargets	= 1;

	m_pPSO = pipelineManager->GetPSO(desc);
}

bool TextRenderer::CreateFontTexture()
{
	std::vector<uint8_t> pixels;

	if (!m_upFontAtlas->GetPixelData(pixels)) return false;

	auto& graphics = App::GetInstance().GetGraphics();
	auto  handle   = graphics.GetDescriptorPool(Graphics::POOL_TYPE_RES)->AllocHandle();

	return m_fontTexture.CreateFromMemory(m_pDevice.Get(), std::move(handle), FontAtlas::ATLAS_WIDTH, FontAtlas::ATLAS_HEIGHT, DXGI_FORMAT_B8G8R8A8_UNORM, pixels.data(), graphics);
}

bool TextRenderer::UpdateFontTexture()
{
	std::vector<uint8_t> pixels;

	if(!m_upFontAtlas->GetPixelData(pixels)) return false;

	auto& graphics = App::GetInstance().GetGraphics();

	return m_fontTexture.UpdateFromMemory(FontAtlas::ATLAS_WIDTH, FontAtlas::ATLAS_HEIGHT, pixels.data(), graphics);
}

void TextRenderer::BuildVertices()
{
	m_vertices.clear();

	const float windowWidth  = static_cast<float>(App::GetInstance().GetWindow().GetWidth()) / Engine::Config::DefaultWidth;
	const float windowHeight = static_cast<float>(App::GetInstance().GetWindow().GetHeight()) / Engine::Config::DefaultHeight;

	for (const auto& text : m_texts)
	{
		float cursorX = text.X * windowWidth;
		float cursorY = text.Y * windowHeight;

		float scale = text.FontSize / BASE_FONT_SIZE;

		const auto codePoints = UTF8ToCodePoints(text.Text);

		for (uint32_t codePoint : codePoints)
		{
			const auto* glyph = m_upFontAtlas->GetGlyph(codePoint);

			if (!glyph) continue;

			const uint32_t textureIndex = m_fontTexture.GetDescriptorIndex();

			// Glyphの描画位置
			float left   = cursorX + glyph->OffsetX * scale;
			float top	 = cursorY + glyph->OffsetY * scale;
			float right  = left    + glyph->Width   * scale;
			float bottom = top     + glyph->Height  * scale;

			TextVertex v0 =
			{
				{left,top},
				{glyph->UVMin.x,glyph->UVMin.y},
				text.Color,
				textureIndex
			};

			TextVertex v1 =
			{
				{right,top},
				{glyph->UVMax.x,glyph->UVMin.y},
				text.Color,
				textureIndex
			};

			TextVertex v2 =
			{
				{right,bottom},
				{glyph->UVMax.x,glyph->UVMax.y},
				text.Color,
				textureIndex
			};

			TextVertex v3 =
			{
				{left,bottom},
				{glyph->UVMin.x,glyph->UVMax.y},
				text.Color,
				textureIndex
			};

			// Triangle 1
			m_vertices.push_back(v0);
			m_vertices.push_back(v1);
			m_vertices.push_back(v2);

			// Triangle 2
			m_vertices.push_back(v0);
			m_vertices.push_back(v2);
			m_vertices.push_back(v3);

			// 次の文字
			cursorX += glyph->Advance * scale;
		}
	}
}
