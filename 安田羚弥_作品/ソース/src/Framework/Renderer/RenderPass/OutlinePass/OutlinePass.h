#pragma once
#include "../BasePass/BasePass.h"

// =================================
// OutlinePass class
// =================================
class OutlinePass : public BasePass
{
public:

	OutlinePass();
	~OutlinePass() override;

	bool Init(PipelineManager* pPipelineManager, Engine::RootSignature::RootSigManager* pRootSigManager) override;

	Render::QueueType GetTargetQueue() const override
	{
		return Render::QueueType::Outline;
	}

	void Execute(
		ID3D12GraphicsCommandList6* pCmdList,
		PipelineManager* pPipelineManager,
		FrameResource* pCurrFrameResource,
		RenderTargetManager* pRTManager,
		const std::vector<Render::Item>& renderItems) override;

private:

	PipelineState* m_pPSO = nullptr;
	Engine::RootSignature::RootSignature* m_pRootSig = nullptr;
};