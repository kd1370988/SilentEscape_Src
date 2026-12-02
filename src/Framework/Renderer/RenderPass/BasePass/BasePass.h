#pragma once
// ==========================
// Includes
// ==========================
#include "../../Buffer/ConstantBuffer/ConstantBuffer.h"
#include "../../RenderConstants/RenderConstants.h"

// =================================
// Forward Declarations
// =================================
class PipelineManager;
class FrameResource;
class RenderTargetManager;

// ==========================
// BasePass Class
// ==========================
class BasePass
{
public:

	BasePass();
	virtual ~BasePass();

	virtual bool Init(PipelineManager* pPipelineManager, Engine::RootSignature::RootSigManager* pRootSigManager) = 0;

	virtual Render::QueueType GetTargetQueue() const = 0;
		
	virtual void Execute(ID3D12GraphicsCommandList6* pCmdList,PipelineManager* pipelineManager,FrameResource* pCurrFrameResource,RenderTargetManager* pRTManager,const std::vector<Render::Item>& renderItems) = 0;

	virtual void RegisterEvents() {}

protected:

	virtual void Term();

};