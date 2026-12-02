#pragma once

// ==========================
// Includes
// ==========================
#include "../../../Buffer/VertexBuffer/VertexBuffer.h"
#include "../../../Buffer/ConstantBuffer/ConstantBuffer.h"

// =================================
// Forward Declarations
// =================================
class FrameResource;

// ==========================
// SpriteRenderer Class
// ==========================
class SpriteRenderer
{
public:

	SpriteRenderer(ID3D12Device* pDevice, Engine::RootSignature::RootSignature* pRootSig, PipelineManager* pPipelineManager);
	~SpriteRenderer();

	void Execute(ID3D12GraphicsCommandList6* pCmdList, PipelineManager* pPipelineManager, FrameResource* pCurrFrameResource);

	void AddSprite(float x, float y, float width, float height, const DirectX::SimpleMath::Color& color, uint32_t textureIdx);

private:

	void CreatePSO(PipelineManager* pipelineManager);

	// 正投影行列
	struct alignas(256) CbUIConfig
	{
		DirectX::SimpleMath::Matrix OrthoMatrix;
	};

	// 2D描画用頂点構造体
	struct SpriteVertex
	{
		DirectX::SimpleMath::Vector2 Pos;
		DirectX::SimpleMath::Vector2 UV;
		DirectX::SimpleMath::Color	 Color;
		uint32_t					 TextureIndex;
	};

	// デバイス
	ComPtr<ID3D12Device> m_pDevice;

	// 頂点リスト
	std::vector<SpriteVertex> m_spriteVertices;

	VertexBuffer			   m_vertexBuffer;

	// バッファ
	ConstantBuffer<CbUIConfig> m_cbUIConfig;

	Engine::RootSignature::RootSignature* m_pRootSig;
	PipelineState* m_pPSO;

	// スプライトの上限 (6頂点 ＊ 上限数)
	const size_t m_maxVertexCount = 6 * 1000;

};