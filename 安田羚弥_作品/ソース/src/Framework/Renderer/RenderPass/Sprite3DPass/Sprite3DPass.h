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
// Sprite3DPass Class
// ==========================
class Sprite3DPass
{
public:

	Sprite3DPass(ID3D12Device* pDevice, Engine::RootSignature::RootSignature* RootSig, PipelineManager* pipelineManager);
	~Sprite3DPass();

	void Execute(ID3D12GraphicsCommandList6* pCmdList, PipelineManager* pipelineManager, RenderTargetManager* pRTManager, FrameResource* pCurrFrameResource);

	void AddSprite(const DirectX::SimpleMath::Vector3& position, const DirectX::SimpleMath::Vector2& size, const DirectX::SimpleMath::Vector4& color, uint32_t textureIndex);

private:

	void CreatePSO(PipelineManager* pipelineManager);

	const size_t m_maxVertexCount = 2048;

	struct Sprite3DVertex
	{
		DirectX::SimpleMath::Vector3 Position;
		DirectX::SimpleMath::Vector2 Size;
		DirectX::SimpleMath::Vector4 Color;
		uint32_t					 TextureIndex;
	};
	std::vector<Sprite3DVertex> m_spriteVertices;

	ComPtr<ID3D12Device>	m_pDevice;

	VertexBuffer						  m_vertexBuffer;
	Engine::RootSignature::RootSignature* m_pRootSig;
	PipelineState* m_pPSO = nullptr;

};