#pragma once

// ==========================
// Includes
// ==========================
#include "../BasePass/BasePass.h"

// ==========================
// TransparentPass Class
// ==========================
class TransparentPass : public BasePass
{
public:

	TransparentPass();
	~TransparentPass();

	Render::QueueType GetTargetQueue() const override
	{
		return Render::QueueType::Transparent;
	}

	void Execute(
		ID3D12GraphicsCommandList6* pCmdList,
		PipelineManager* pipelineManager,
		FrameResource* pCurrFrameResource,
		RenderTargetManager* pRTManager,
		const std::vector<Render::Item>& renderItems) override;

};