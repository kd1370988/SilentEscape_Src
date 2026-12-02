// ==========================
// Includes
// ==========================
#include "UnlitPass.h"
#include "../../Pipeline/PipelineState.h"
#include "../../FrameResource/FrameResource.h"
#include "../../RenderTargetManager/RenderTargetManager.h"

UnlitPass::UnlitPass()
	:BasePass()
{
}

UnlitPass::~UnlitPass()
{
}

bool UnlitPass::Init
(
	PipelineManager*						pPipelineManager,
	Engine::RootSignature::RootSigManager*	pRootSigManager
)
{
	// ルートシグネチャを取得
	m_pRootSig = pRootSigManager->Find("Graphics");
	if (!m_pRootSig)
	{
		return false;
	}

	// 2. シャドウ描画専用のパイプライン設定
	PipelineManager::PipelineDesc desc = {};
	auto& shaderMng = App::GetInstance().GetResourceManager().GetShaderManager();

	desc.ASID = shaderMng.LoadShader("Mesh_AS.cso", Shader::Type::Amplification);
	desc.MSID = shaderMng.LoadShader("Unlit_MS.cso", Shader::Type::Mesh);
	desc.PSID = shaderMng.LoadShader("Unlit_PS.cso", Shader::Type::Pixel);

	desc.Blend	 = PipelineManager::PipelineDesc::BlendMode::Opaque;
	desc.Depth	 = PipelineManager::PipelineDesc::DepthMode::Enable;
	desc.Raster	 = PipelineManager::PipelineDesc::RasterMode::Solid;
	desc.RootSig = m_pRootSig;

	desc.NumRenderTargets = 1;
	desc.RTVFormats[0]	  = DXGI_FORMAT_R16G16B16A16_UNORM;
	desc.DSVFormat		  = DXGI_FORMAT_D32_FLOAT;

	m_pPSO = pPipelineManager->GetPSO(desc);

	return (m_pPSO != nullptr);
}

void UnlitPass::Execute
(
	ID3D12GraphicsCommandList6*		 pCmdList,
	PipelineManager*				 pipelineManager,
	FrameResource*					 pCurrFrameResource,
	RenderTargetManager*			 pRTManager,
	const std::vector<Render::Item>& renderItems
)
{
	if (renderItems.empty()) return;

	ID3D12DescriptorHeap* heaps[] =
	{
		App::GetInstance().GetGraphics().GetDescriptorPool(Graphics::POOL_TYPE_RES)->GetHeap()
	};
	pCmdList->SetDescriptorHeaps(1, heaps);

	pCmdList->SetGraphicsRootSignature(m_pRootSig->Get());
	pCmdList->SetPipelineState(m_pPSO->GetPSO());
	pCmdList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

	// バインド
	// 0 : カメラ
	pCmdList->SetGraphicsRootConstantBufferView(0, pCurrFrameResource->GetCameraCB().GetGPUAddress(0));

	auto materialBufferIdx = App::GetInstance().GetRenderer().GetMaterialManager()->GetMaterialBufferDescriptorIndex();
	// 4 : マテリアルバッファヒープインデックスセット
	pCmdList->SetGraphicsRoot32BitConstant(4, materialBufferIdx, 0);

	assert(renderItems.size() <= FrameResource::MAX_DRAW_OBJECT);

	auto i = 0;

	pRTManager->BeginUnlitPass(pCmdList);

	// オブジェクト毎の描画設定
	for (auto& item : renderItems)
	{
		Engine::RenderConstants::CbMesh cbMesh = {};
		cbMesh.WorldMat = item.WorldMat;
		if (item.pSkinnedVertexBuffer)
		{
			cbMesh.IsSkinned   = 1;
			cbMesh.VertexIndex = item.pSkinnedVertexBuffer->GetSRVDescriptorIndex();
		}
		else
		{
			cbMesh.IsSkinned   = 0;
			cbMesh.VertexIndex = item.Mesh->GetVerticesBuffer().GetSRVDescriptorIndex();
		}
		cbMesh.MeshletIndex			= item.Mesh->GetMeshletsBuffer().GetSRVDescriptorIndex();
		cbMesh.UniqueIndex			= item.Mesh->GetUniqueIndeicesBuffer().GetSRVDescriptorIndex();
		cbMesh.PrimitiveIndex		= item.Mesh->GetPrimitiveIndicesBuffer().GetSRVDescriptorIndex();
		cbMesh.BoundsIndex			= item.Mesh->GetMeshletBoundsBuffer().GetSRVDescriptorIndex();
		cbMesh.MeshletCount_SubMesh = item.MeshletCount;

		pCurrFrameResource->GetUnlitMeshCB().UpdateBuffer(i, cbMesh);

		pCmdList->SetGraphicsRootConstantBufferView(1, pCurrFrameResource->GetUnlitMeshCB().GetGPUAddress(i));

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

	pRTManager->EndUnlitPass(pCmdList);
}
