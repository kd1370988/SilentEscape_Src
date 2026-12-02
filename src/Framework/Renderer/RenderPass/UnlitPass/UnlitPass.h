#pragma once

// ==========================
// Includes
// ==========================
#include "../BasePass/BasePass.h"

// ==========================
// OpaquePass Class
// ==========================
class UnlitPass : public BasePass
{
public:
	UnlitPass();
	~UnlitPass();

	bool Init(PipelineManager* pPipelineManager, Engine::RootSignature::RootSigManager* pRootSigManager) override;

	Render::QueueType GetTargetQueue() const override
	{
		return Render::QueueType::Unlit;
	}

	void Execute(
		ID3D12GraphicsCommandList6* pCmdList,
		PipelineManager* pipelineManager,
		FrameResource* pCurrFrameResource,
		RenderTargetManager* pRTManager,
		const std::vector<Render::Item>& renderItems) override;

private:

	PipelineState* m_pPSO = nullptr;
	Engine::RootSignature::RootSignature* m_pRootSig = nullptr;
};