#include "Sprite3DPass.h"
#include "../../FrameResource/FrameResource.h"
#include "../../RenderTargetManager/RenderTargetManager.h"

Sprite3DPass::Sprite3DPass(ID3D12Device* pDevice, Engine::RootSignature::RootSignature* RootSig, PipelineManager* pipelineManager)
	:m_pDevice(pDevice), m_pRootSig(RootSig)
{
	m_vertexBuffer.CreateBuffer(m_pDevice.Get(), m_maxVertexCount, (Sprite3DVertex*)nullptr);

	CreatePSO(pipelineManager);
}

Sprite3DPass::~Sprite3DPass()
{
	m_vertexBuffer.Term();
}

void Sprite3DPass::Execute(ID3D12GraphicsCommandList6 * pCmdList, PipelineManager * pipelineManager, RenderTargetManager* pRTManager, FrameResource * pCurrFrameResource)
{
	if (m_spriteVertices.empty())return;

	// 頂点バッファ更新
	const size_t vertexCount = std::min(m_spriteVertices.size(), m_maxVertexCount);

	m_vertexBuffer.UpdateRaw(m_spriteVertices.data(), sizeof(Sprite3DVertex) * vertexCount);

	// デスクリプタヒープ設定
	ID3D12DescriptorHeap* heaps[] =
	{
		App::GetInstance().GetGraphics().GetDescriptorPool(Graphics::POOL_TYPE_RES)->GetHeap()
	};
	pCmdList->SetDescriptorHeaps(1, heaps);

	pRTManager->BeginSprite3DPass(pCmdList);

	// PSO
	pCmdList->SetPipelineState(m_pPSO->GetPSO());
	pCmdList->SetGraphicsRootSignature(m_pRootSig->Get());

	// 頂点バッファ
	pCmdList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
	pCmdList->IASetVertexBuffers(0, 1, &m_vertexBuffer.GetView());

	// フレームリソースからカメラバッファのGPUアドレス設定
	pCmdList->SetGraphicsRootConstantBufferView(0, pCurrFrameResource->GetCameraCB().GetGPUAddress(0));

	// 描画
	pCmdList->DrawInstanced(static_cast<UINT>(vertexCount), 1, 0, 0);

	pRTManager->EndSprite3DPass(pCmdList);

	m_spriteVertices.clear();
}

void Sprite3DPass::AddSprite(const DirectX::SimpleMath::Vector3 & position, const DirectX::SimpleMath::Vector2 & size, const DirectX::SimpleMath::Vector4 & color, uint32_t textureIndex)
{
	if (m_spriteVertices.size() + 6 > m_maxVertexCount)return;

	Sprite3DVertex vertex =
	{
		position,
		size,
		color,
		textureIndex
	};

	for (int i = 0; i < 6; ++i)
	{
		m_spriteVertices.push_back(vertex);
	}
}

void Sprite3DPass::CreatePSO(PipelineManager * pipelineManager)
{
	static const D3D12_INPUT_ELEMENT_DESC inputElementDescs[] = {
		{ "POSITION",	0, DXGI_FORMAT_R32G32B32_FLOAT,		0,   0, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
		{"SIZE",		0, DXGI_FORMAT_R32G32_FLOAT,		0,  12, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
		{"COLOR",		0, DXGI_FORMAT_R32G32B32A32_FLOAT,	0,  20, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
		{"TEXINDEX",	0, DXGI_FORMAT_R32_UINT,			0,  36, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 }, 
	};

	PipelineManager::PipelineDesc desc = {};
	desc.VSID = App::GetInstance().GetResourceManager().GetShaderManager().LoadShader("Sprite3D_VS.cso", Shader::Type::Vertex);
	desc.PSID = App::GetInstance().GetResourceManager().GetShaderManager().LoadShader("Sprite3D_PS.cso", Shader::Type::Pixel);

	desc.Blend		= PipelineManager::PipelineDesc::BlendMode::Alpha;
	desc.Depth		= PipelineManager::PipelineDesc::DepthMode::Enable;
	desc.Raster		= PipelineManager::PipelineDesc::RasterMode::Solid;
	desc.Cull		= PipelineManager::PipelineDesc::CullMode::None;
	desc.Topology	= PipelineManager::PipelineDesc::TopologyType::Triangle;

	desc.InputLayout.pInputElementDescs = inputElementDescs;
	desc.InputLayout.NumElements		= _countof(inputElementDescs);

	desc.RootSig = m_pRootSig;

	desc.RTVFormats[0]		= DXGI_FORMAT_R16G16B16A16_FLOAT;
	desc.DSVFormat			= DXGI_FORMAT_D32_FLOAT;
	desc.NumRenderTargets	= 1;

	m_pPSO = pipelineManager->GetPSO(desc);
}
