#include "DynamicCSMPass.h"
#include "../../../RenderTargetManager/RenderTargetManager.h"
#include "../../../FrameResource/FrameResource.h"
#include "../../../Pipeline/PipelineState.h"

DynamicCSMPass::DynamicCSMPass()
{
}

DynamicCSMPass::~DynamicCSMPass()
{
}

bool DynamicCSMPass::Init(PipelineManager* pPipelineManager, Engine::RootSignature::RootSigManager* pRootSigManager)
{
	m_pRootSig = pRootSigManager->Find("CSM");
	if (!m_pRootSig)
	{
		return false;
	}

	// 2. シャドウ描画専用のパイプライン設定
	PipelineManager::PipelineDesc desc = {};
	auto& shaderMng = App::GetInstance().GetResourceManager().GetShaderManager();

	desc.ASID = shaderMng.LoadShader("CSMShader_AS.cso", Shader::Type::Amplification);
	desc.MSID = shaderMng.LoadShader("Shadow_MS.cso", Shader::Type::Mesh);

	desc.Blend		= PipelineManager::PipelineDesc::BlendMode::Opaque;
	desc.Depth		= PipelineManager::PipelineDesc::DepthMode::Enable;
	desc.Raster		= PipelineManager::PipelineDesc::RasterMode::Solid;
	desc.RootSig	= m_pRootSig;

	desc.NumRenderTargets = 0;
	desc.RTVFormats[0]	  = DXGI_FORMAT_UNKNOWN;
	desc.DSVFormat		  = DXGI_FORMAT_D32_FLOAT; // 深度フォーマットは環境に合わせてください

	m_pPSO = pPipelineManager->GetPSO(desc);

	return (m_pPSO != nullptr);
}

void DynamicCSMPass::Execute
(
	ID3D12GraphicsCommandList6* pCmdList,
	PipelineManager* pPipelineManager,
	FrameResource* pCurrFrameResource,
	RenderTargetManager* pRTManager,
	const std::vector<Render::Item>& renderItems
)
{
	if (renderItems.empty())return;
	auto dirLightData = App::GetInstance().GetSceneManager().GetCurrentScene()->GetLightManager().GetDirLightData();
	if (dirLightData.Intensity >= 0.0f || dirLightData.LightColor == DirectX::SimpleMath::Vector3(0.0f,0.0f,0.0f)) return;

	ID3D12DescriptorHeap* heaps[] =
	{
		App::GetInstance().GetGraphics().GetDescriptorPool(Graphics::POOL_TYPE_RES)->GetHeap()
	};
	pCmdList->SetDescriptorHeaps(1, heaps);

	pCmdList->SetGraphicsRootSignature(m_pRootSig->Get());
	pCmdList->SetPipelineState(m_pPSO->GetPSO());
	pCmdList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

	// ライト行列セット
	pCmdList->SetGraphicsRootConstantBufferView(0, pCurrFrameResource->GetCSCB().GetGPUAddress(0));

	auto cbIndex = 0;

	for (int i = 0; i < Engine::RenderConstants::NUM_CASCADES; ++i)
	{
		pRTManager->BeginShadowPass(pCmdList, i);

		// カスケード数をセット
		pCmdList->SetGraphicsRoot32BitConstants(2, 1, &i, 0);

		for (const auto& item : renderItems)
		{
			// メッシュの更新
			Engine::RenderConstants::CbMesh cbMesh;
			cbMesh.WorldMat = item.WorldMat;
			if (item.pSkinnedVertexBuffer)
			{
				cbMesh.IsSkinned	= 1;
				cbMesh.VertexIndex = item.pSkinnedVertexBuffer->GetSRVDescriptorIndex();
			}
			else
			{
				cbMesh.IsSkinned	= 0;
				cbMesh.VertexIndex	= item.Mesh->GetVerticesBuffer().GetSRVDescriptorIndex();
			}
			cbMesh.MeshletIndex			= item.Mesh->GetMeshletsBuffer().GetSRVDescriptorIndex();
			cbMesh.UniqueIndex			= item.Mesh->GetUniqueIndeicesBuffer().GetSRVDescriptorIndex();
			cbMesh.PrimitiveIndex		= item.Mesh->GetPrimitiveIndicesBuffer().GetSRVDescriptorIndex();
			cbMesh.BoundsIndex			= item.Mesh->GetMeshletBoundsBuffer().GetSRVDescriptorIndex();
			cbMesh.MeshletCount_SubMesh = item.MeshletCount;

			// 更新
			pCurrFrameResource->GetShadowMesh().UpdateBuffer(cbIndex, cbMesh);

			pCmdList->SetGraphicsRootConstantBufferView(1, pCurrFrameResource->GetShadowMesh().GetGPUAddress(cbIndex));
			
			uint32_t startOffset = item.StartMeshletIndex;
			pCmdList->SetGraphicsRoot32BitConstants(3, 1, &startOffset, 0);

			// 描画 
			uint32_t asGroupCount = (item.MeshletCount + 31) / 32;
			pCmdList->DispatchMesh(asGroupCount, 1, 1);

			cbIndex++;
		}

		pRTManager->EndShadowPass(pCmdList, i);
	}
}
