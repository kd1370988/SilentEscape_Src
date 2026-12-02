#pragma once

// ==========================
// Includes
// ==========================
#include "../../Buffer/VertexBuffer/VertexBuffer.h"
#include "../../Buffer/ConstantBuffer/ConstantBuffer.h"

// =================================
// Forward Declarations
// =================================
class FrameResource;

// ==========================
// LinePass Class
// ==========================
class LinePass
{
public:

	LinePass(ID3D12Device* pDevice, Engine::RootSignature::RootSignature* RootSig,PipelineManager* pipelineManager);
	~LinePass();

	void Execute(ID3D12GraphicsCommandList6* pCmdList, PipelineManager* pipelineManager,FrameResource* pCurrFrameResource);

	void AddLine(const DirectX::SimpleMath::Vector3& start, const DirectX::SimpleMath::Vector3& end,const DirectX::SimpleMath::Vector4& color)
	{
		m_linePoses.push_back({color,start});	
		m_linePoses.push_back({color,end});
	}

private:

	void CreatePSO(PipelineManager* pipelineManager);

	struct LineVertex
	{
		DirectX::XMFLOAT4 Color;
		DirectX::XMFLOAT3 Position;
		float _padding;
	};
	std::vector<LineVertex> m_linePoses;

	ComPtr<ID3D12Device>	m_pDevice;


	VertexBuffer						  m_vertexBuffer;
	Engine::RootSignature::RootSignature* m_pRootSig;
	PipelineState*						  m_pPSO = nullptr;

	const size_t m_maxVertexCount = 2048;
};