#pragma once

// =================================
// Forward Declarations
// =================================
class FrameResource;
class FontAtlas;

// ==========================
// TextRenderer Class
// ==========================
class TextRenderer
{
public:

	TextRenderer(ID3D12Device* pDevice, Engine::RootSignature::RootSignature* pRootSig, PipelineManager* pPipelineManager);
	~TextRenderer();

	void Execute(ID3D12GraphicsCommandList6* pCmdList, PipelineManager* pPipelineManager, FrameResource* pCurrFrameResource);

	void AddText(float x, float y, const std::string& text, float fontSize, const DirectX::SimpleMath::Color& color);

private:

	void CreatePSO(PipelineManager* pipelineManager);

	bool CreateFontTexture();
	bool UpdateFontTexture();

	void BuildVertices();

	static constexpr float BASE_FONT_SIZE = 32.0f;

	// 正投影行列
	struct alignas(256) CbUIConfig
	{
		DirectX::SimpleMath::Matrix OrthoMatrix;
	};

	struct TextData
	{
		float X;
		float Y;

		std::string Text;

		float FontSize;

		DirectX::SimpleMath::Color Color;
	};

	struct TextVertex
	{
		DirectX::SimpleMath::Vector2 Pos;
		DirectX::SimpleMath::Vector2 UV;
		DirectX::SimpleMath::Color	 Color;
		uint32_t					 TextureIndex;
	};

	// デバイス
	ComPtr<ID3D12Device> m_pDevice;

	// バッファ
	ConstantBuffer<CbUIConfig> m_cbUIConfig;

	// テキストデータ
	std::vector<TextData> m_texts;

	// 頂点データ
	std::vector<TextVertex> m_vertices;

	VertexBuffer m_vertexBuffer;

	Engine::RootSignature::RootSignature* m_pRootSig;
	PipelineState*						  m_pPSO;

	// 文字の上限 (6頂点 ＊ 上限数)
	const size_t m_maxVertexCount = 6 * 1000;

	// 文字のテクスチャ
	Engine::GraphicResource::Texture m_fontTexture;
	bool							 m_fontAtlasDirty = false;

	// フォントアトラス
	std::unique_ptr<FontAtlas> m_upFontAtlas;
};