// ==========================
// Includes
// ==========================
#include "UIPass.h"
#include "../../Pipeline/PipelineState.h"
#include "SpriteRenderer/SpriteRenderer.h"
#include "TextRenderer/TextRenderer.h"

UIPass::UIPass(ID3D12Device* pDevice, Engine::RootSignature::RootSignature* pRootSig, PipelineManager* pipelineManager)
{
	m_upSpriteRenderer = std::make_unique<SpriteRenderer>(pDevice, pRootSig, pipelineManager);
	m_upTextRenderer   = std::make_unique<TextRenderer>(pDevice, pRootSig, pipelineManager);
}

UIPass::~UIPass()
{
}

void UIPass::Execute(ID3D12GraphicsCommandList6* pCmdList, PipelineManager* pipelineManager, FrameResource* pCurrFrameResource)
{
	if (m_upSpriteRenderer)
	{
		m_upSpriteRenderer->Execute(pCmdList, pipelineManager, pCurrFrameResource);
	}

	if (m_upTextRenderer)
	{
		m_upTextRenderer->Execute(pCmdList, pipelineManager, pCurrFrameResource);
	}
}

void UIPass::AddSprite
(
	float x,
	float y,
	float width,
	float height,
	const DirectX::SimpleMath::Color& color,
	uint32_t textureIdx
)
{
	if (m_upSpriteRenderer)
	{
		m_upSpriteRenderer->AddSprite(x, y, width, height, color, textureIdx);
	}
}

void UIPass::AddText(float x, float y, const std::string& text, float fontSize, const DirectX::SimpleMath::Color& color)
{
	if (m_upTextRenderer)
	{
		m_upTextRenderer->AddText(x, y, text, fontSize, color);
	}
}
