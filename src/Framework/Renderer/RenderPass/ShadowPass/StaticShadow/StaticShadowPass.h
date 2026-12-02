#pragma once

#include "../../BasePass/BasePass.h"

// =================================
// ShadowPass class
// =================================
class StaticShadowPass : public BasePass
{
public:

	StaticShadowPass();
	~StaticShadowPass() override;

	bool Init(PipelineManager* pPipelineManager, Engine::RootSignature::RootSigManager* pRootSigManager) override;

	Render::QueueType GetTargetQueue() const override
	{
		return Render::QueueType::StaticShadow;
	}

	void Execute(
		ID3D12GraphicsCommandList6* pCmdList,
		PipelineManager* pPipelineManager,
		FrameResource* pCurrFrameResource,
		RenderTargetManager* pRTManager,
		const std::vector<Render::Item>& renderItems) override;

	void RegisterEvents() override;

private:

	void UpdateBuffer(FrameResource* pCurrFrameResource);

	PipelineState* m_pPSO = nullptr;
	Engine::RootSignature::RootSignature* m_pRootSig = nullptr;

	// 描画するかどうか
	bool m_isGenerated = false;
};