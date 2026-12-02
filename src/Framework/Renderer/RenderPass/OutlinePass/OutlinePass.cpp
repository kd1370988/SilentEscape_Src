#include "OutlinePass.h"
#include "../../Pipeline/PipelineManager.h"
#include "../../FrameResource/FrameResource.h"
#include "../../RenderTargetManager/RenderTargetManager.h"
#include "../../Pipeline/PipelineState.h"

OutlinePass::OutlinePass()
{}

OutlinePass::~OutlinePass()
{}

bool OutlinePass::Init(PipelineManager* pPipelineManager, Engine::RootSignature::RootSigManager* pRootSigManager)
{
	m_pRootSig = pRootSigManager->Find("Outline");
	if (!m_pRootSig)
	{
		return false;
	}

	PipelineManager::PipelineDesc desc = {};

	auto& shaderMng = App::GetInstance().GetResourceManager().GetShaderManager();
	desc.MSID				= shaderMng.LoadShader("Outline_MS.cso", Shader::Type::Mesh);
	desc.PSID				= shaderMng.LoadShader("Outline_PS.cso", Shader::Type::Pixel);
	desc.Blend				= PipelineManager::PipelineDesc::BlendMode::Opaque;
	desc.Depth				= PipelineManager::PipelineDesc::DepthMode::Disable;
	desc.Raster				= PipelineManager::PipelineDesc::RasterMode::Solid;
	desc.Cull				= PipelineManager::PipelineDesc::CullMode::Front;
	desc.RootSig			= m_pRootSig;
	desc.NumRenderTargets	= 1;
	desc.RTVFormats[0]		= DXGI_FORMAT_R16G16B16A16_UNORM;
	desc.DSVFormat			= DXGI_FORMAT_D32_FLOAT;

	m_pPSO = pPipelineManager->GetPSO(desc);

	return m_pPSO;
}

void OutlinePass::Execute(ID3D12GraphicsCommandList6* pCmdList, PipelineManager* pPipelineManager, FrameResource* pCurrFrameResource, RenderTargetManager* pRTManager, const std::vector<Render::Item>& renderItems)
{
	if (renderItems.empty())return;

	ID3D12DescriptorHeap* heaps[] =
	{
		App::GetInstance().GetGraphics().GetDescriptorPool(Graphics::POOL_TYPE_RES)->GetHeap()
	};
	pCmdList->SetDescriptorHeaps(1, heaps);

	// パス開始
	pRTManager->BeginOutlinePass(pCmdList);

	assert(renderItems.size() <= FrameResource::MAX_DRAW_OBJECT);

	// ================================
	// 共通バッファなどは先に設定する
	// ================================

	// PSO ・ ルートシグネチャ設定
	pCmdList->SetGraphicsRootSignature(m_pRootSig->Get());
	pCmdList->SetPipelineState(m_pPSO->GetPSO());

	// バインド
	// 0 : カメラ
	pCmdList->SetGraphicsRootConstantBufferView(0, pCurrFrameResource->GetCameraCB().GetGPUAddress(0));

	float outlineWidth = 0.02f;
	pCmdList->SetGraphicsRoot32BitConstants(2, 1, &outlineWidth, 0);

	auto gbufferIndex = pRTManager->GetGBufferIndices();
	pCmdList->SetGraphicsRoot32BitConstants(3, 1, &gbufferIndex.OutlineMaskIdx, 0);

	auto i = 0;
	for (const auto& item : renderItems)
	{
		Engine::RenderConstants::CbMesh cbMesh = {};
		cbMesh.WorldMat = item.WorldMat;
		if (item.pSkinnedVertexBuffer)
		{
			cbMesh.IsSkinned = 1;
			cbMesh.VertexIndex = item.pSkinnedVertexBuffer->GetSRVDescriptorIndex();
		}
		else
		{
			cbMesh.IsSkinned = 0;
			cbMesh.VertexIndex = item.Mesh->GetVerticesBuffer().GetSRVDescriptorIndex();
		}
		cbMesh.MeshletIndex			= item.Mesh->GetMeshletsBuffer().GetSRVDescriptorIndex();
		cbMesh.UniqueIndex			= item.Mesh->GetUniqueIndeicesBuffer().GetSRVDescriptorIndex();
		cbMesh.PrimitiveIndex		= item.Mesh->GetPrimitiveIndicesBuffer().GetSRVDescriptorIndex();
		cbMesh.BoundsIndex			= item.Mesh->GetMeshletBoundsBuffer().GetSRVDescriptorIndex();
		cbMesh.MeshletCount_SubMesh = item.MeshletCount;

		pCurrFrameResource->GetOutlineMeshCB().UpdateBuffer(i, cbMesh);

		// サブメッシュの開始メッシュレットインデックスをセット
		uint32_t startOffset = item.StartMeshletIndex;
		pCmdList->SetGraphicsRoot32BitConstants(3, 1, &startOffset, 0);

		pCmdList->SetGraphicsRootConstantBufferView(1, pCurrFrameResource->GetOutlineMeshCB().GetGPUAddress(i));

		// ASを使わず、直接描画
		uint32_t meshletCount = item.MeshletCount;
		pCmdList->DispatchMesh(meshletCount, 1, 1);
		i++;
	}

	pRTManager->EndOutlinePass(pCmdList);
}