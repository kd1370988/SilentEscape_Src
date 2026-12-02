#pragma once

// ==========================
// Includes
// ==========================
#include "../../BasePass/BasePass.h"
// =================================
// Forward Declarations
// =================================
class FrameResource;
class RaytracingManager;

// ==========================
// RaytracingPass class
// ==========================
class CloseRayLightingPass :public BasePass
{
public:

	CloseRayLightingPass(RaytracingManager* pRayManager,ID3D12Device5* pDevice);
	~CloseRayLightingPass() override;

	bool Init(PipelineManager* pPipelineManager, Engine::RootSignature::RootSigManager* pRootSigManager) override;

	Render::QueueType GetTargetQueue() const override
	{
		return Render::QueueType::CloseRaytracing;
	}

	void Execute(
		ID3D12GraphicsCommandList6* pCmdList,
		PipelineManager* pPipelineManager,
		FrameResource* pCurrFrameResource,
		RenderTargetManager* pRTManager,
		const std::vector<Render::Item>& renderItems) override;

private:

	void CreateRaytracingPipelineState(ID3D12RootSignature* globalRootSig, D3D12_SHADER_BYTECODE csoData);
	void BuildShaderBindingTable();

	RaytracingManager* m_pRayManager = nullptr;

	ComPtr<ID3D12Device5>		m_pDevice5;
	ComPtr<ID3D12StateObject>	m_rtStateObject;
	ComPtr<ID3D12RootSignature> m_rtRootSignature;

	// シェーダーテーブル用
	ComPtr<ID3D12Resource>   m_sbtBuffer;
	D3D12_DISPATCH_RAYS_DESC m_dispatchDesc = {};

	uint32_t m_width = 0;
	uint32_t m_height = 0;
};