#include "GeometryPass.h"
#include "../../Pipeline/PipelineManager.h"
#include "../../FrameResource/FrameResource.h"
#include "../../RenderTargetManager/RenderTargetManager.h"
#include "../../Pipeline/PipelineState.h"

GeometryPass::GeometryPass()
	:BasePass()
{
}

GeometryPass::~GeometryPass()
{
}

bool GeometryPass::Init(PipelineManager* pPipelineManager, Engine::RootSignature::RootSigManager* pRootSigManager)
{
	m_pRootSig = pRootSigManager->Find("Graphics");
	if (!m_pRootSig)
	{
		return false;
	}

	PipelineManager::PipelineDesc desc = {};

	auto& shaderMng = App::GetInstance().GetResourceManager().GetShaderManager();
	desc.ASID			  = shaderMng.LoadShader("Mesh_AS.cso", Shader::Type::Amplification);
	desc.MSID			  = shaderMng.LoadShader("GBuffer_Opaque_MS.cso", Shader::Type::Mesh);
	desc.PSID			  = shaderMng.LoadShader("GBuffer_Opaque_PS.cso", Shader::Type::Pixel);
	desc.Blend			  = PipelineManager::PipelineDesc::BlendMode::Opaque;
	desc.Depth			  = PipelineManager::PipelineDesc::DepthMode::Enable;
	desc.Raster			  = PipelineManager::PipelineDesc::RasterMode::Solid;
	desc.RootSig		  = m_pRootSig;
	desc.NumRenderTargets = 4;
	desc.RTVFormats[0]	  = DXGI_FORMAT_R8G8B8A8_UNORM;
	desc.RTVFormats[1]	  = DXGI_FORMAT_R16G16B16A16_FLOAT;
	desc.RTVFormats[2]	  = DXGI_FORMAT_R8G8B8A8_UNORM;
	desc.RTVFormats[3]	  = DXGI_FORMAT_R8_UNORM;
	desc.DSVFormat		  = DXGI_FORMAT_D32_FLOAT;

	m_pPSO = pPipelineManager->GetPSO(desc);

	return m_pPSO;
}

void GeometryPass::Execute
(
	ID3D12GraphicsCommandList6* pCmdList,
	PipelineManager* pPipelineManager,
	FrameResource* pCurrFrameResource,
	RenderTargetManager* pRTManager,
	const std::vector<Render::Item>& renderItems
)
{
	if (renderItems.empty())return;

	ID3D12DescriptorHeap* heaps[] =
	{
		App::GetInstance().GetGraphics().GetDescriptorPool(Graphics::POOL_TYPE_RES)->GetHeap()
	};
	pCmdList->SetDescriptorHeaps(1, heaps);

	// パス開始
	pRTManager->BeginGBufferPass(pCmdList);

	auto* materialManager = App::GetInstance().GetRenderer().GetMaterialManager();

	assert(renderItems.size() <= FrameResource::MAX_DRAW_OBJECT);

	// ================================
	// 共通バッファなどは先に設定する
	// ================================

	// PSO ・ ルートシグネチャ設定
	pCmdList->SetGraphicsRootSignature(m_pRootSig->Get());
	pCmdList->SetPipelineState(m_pPSO->GetPSO());

	// トポロジー設定
	pCmdList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

	// バインド
	// 0 : カメラ 2 : ライト
	pCmdList->SetGraphicsRootConstantBufferView(0, pCurrFrameResource->GetCameraCB().GetGPUAddress(0));

	auto materialBufferIdx = materialManager->GetMaterialBufferDescriptorIndex();
	// 4 : マテリアルバッファヒープインデックスセット
	pCmdList->SetGraphicsRoot32BitConstant(4, materialBufferIdx, 0);

	auto i = 0;
	for (auto& item : renderItems)
	{
		Engine::RenderConstants::CbMesh cbMesh = {};
		cbMesh.WorldMat = item.WorldMat;
		if (item.pSkinnedVertexBuffer)
		{
			cbMesh.IsSkinned	= 1;
			cbMesh.VertexIndex	= item.pSkinnedVertexBuffer->GetSRVDescriptorIndex();
		}
		else
		{
			cbMesh.IsSkinned	= 0;
			cbMesh.VertexIndex	= item.Mesh->GetVerticesBuffer().GetSRVDescriptorIndex();
		}
		cbMesh.MeshletIndex		    = item.Mesh->GetMeshletsBuffer().GetSRVDescriptorIndex();
		cbMesh.UniqueIndex		    = item.Mesh->GetUniqueIndeicesBuffer().GetSRVDescriptorIndex();
		cbMesh.PrimitiveIndex	    = item.Mesh->GetPrimitiveIndicesBuffer().GetSRVDescriptorIndex();
		cbMesh.BoundsIndex		    = item.Mesh->GetMeshletBoundsBuffer().GetSRVDescriptorIndex();
		cbMesh.MeshletCount_SubMesh = item.MeshletCount;

		if (item.Mobility == Render::Mobility::Dynamic)
		{
			cbMesh.IsOutlineTarget = true;
		}
		else
		{
			cbMesh.IsOutlineTarget = item.IsOutlineTarget;
		}

		if (item.IsOutlineTarget)
		{

		}

		pCurrFrameResource->GetMeshCB().UpdateBuffer(i, cbMesh);

		pCmdList->SetGraphicsRootConstantBufferView(1, pCurrFrameResource->GetMeshCB().GetGPUAddress(i));

		// 5 : 使うマテリアルIDセット
		pCmdList->SetGraphicsRoot32BitConstant(5, item.MaterialID, 0);

		// サブメッシュの開始メッシュレットインデックスをセット
		uint32_t startOffset = item.StartMeshletIndex;
		pCmdList->SetGraphicsRoot32BitConstants(6, 1, &startOffset, 0);

		// ASでディスパッチ描画
		uint32_t asGroupCount = (item.MeshletCount + 31) / 32;
		pCmdList->DispatchMesh(asGroupCount, 1, 1);
		i++;
	}

	pRTManager->EndGBufferPass(pCmdList);
}
