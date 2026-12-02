#pragma once

// =================================
// Forward Declarations
// =================================
class FrameResource;
class SpriteRenderer;
class TextRenderer;

// ==========================
// UIPass Class
// ==========================
class UIPass
{
public:

	UIPass(ID3D12Device* pDevice,Engine::RootSignature::RootSignature* RootSig,PipelineManager* pipelineManager);
	~UIPass();

	void Execute(ID3D12GraphicsCommandList6* pCmdList, PipelineManager* pipelineManager, FrameResource* pCurrFrameResource);

	void AddSprite(float x,float y, float width, float height, const DirectX::SimpleMath::Color& color,uint32_t textureIdx);

	void AddText(float x, float y, const std::string& text, float fontSize = 24.0f, const DirectX::SimpleMath::Color& color = { 1.0f,1.0f,1.0f,1.0f });

private:

	std::unique_ptr<SpriteRenderer> m_upSpriteRenderer;
	std::unique_ptr<TextRenderer>	m_upTextRenderer;

};
