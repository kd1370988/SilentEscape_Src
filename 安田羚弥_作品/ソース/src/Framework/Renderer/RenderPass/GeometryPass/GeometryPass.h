#pragma once
#include "../BasePass/BasePass.h"

// =================================
// GeometryPass class
// =================================
class GeometryPass : public BasePass
{
public:

	GeometryPass();
	~GeometryPass() override;

	bool Init(PipelineManager* pPipelineManager, Engine::RootSignature::RootSigManager* pRootSigManager) override;

	Render::QueueType GetTargetQueue() const override
	{
		return Render::QueueType::Opaque;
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