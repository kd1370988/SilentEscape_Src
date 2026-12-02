#pragma once
#include "../BasePass/BasePass.h"

class LightingPass : public BasePass
{
public:

	LightingPass();
	~LightingPass() override;

	bool Init(PipelineManager* pPipelineManager, Engine::RootSignature::RootSigManager* pRootSigManager) override;

	Render::QueueType GetTargetQueue() const override
	{
		return Render::QueueType::Lighting;
	}

	void Execute(
		ID3D12GraphicsCommandList6* pCmdList,
		PipelineManager* pipelineManager,
		FrameResource* pCurrFrameResource,
		RenderTargetManager* pRTManager,
		const std::vector<Render::Item>& renderItems)override;

private:

	Engine::RootSignature::RootSignature* m_pRootSig = nullptr;
	PipelineState*						  m_pPSO	 = nullptr;
};