// ==========================
// Includes
// ==========================
#include "TransparentPass.h"
#include "../../../ResourceManager/Model/Mesh/Mesh.h"
#include "../../Pipeline/PipelineState.h"
#include "../../FrameResource/FrameResource.h"

TransparentPass::TransparentPass()
	:BasePass()
{
}

TransparentPass::~TransparentPass()
{
}

void TransparentPass::Execute
(
	ID3D12GraphicsCommandList6* pCmdList,
	PipelineManager* pipelineManager,
	FrameResource* pCurrFrameResource,
	RenderTargetManager* pRTManager,
	const std::vector<Render::Item>& renderItems
)
{	
	//if (renderItems.empty()) return;

	//ID3D12DescriptorHeap* heaps[] =
	//{
	//	App::GetInstance().GetGraphics().GetDescriptorPool(Graphics::POOL_TYPE_RES)->GetHeap()
	//};
	//pCmdList->SetDescriptorHeaps(1, heaps);
	//
	//auto* materialManager = App::GetInstance().GetRenderer().GetMaterialManager();

	//assert(renderItems.size() <= FrameResource::MAX_DRAW_OBJECT);

	//auto i=0;

	//// オブジェクト毎の描画設定
	//for (auto& item : renderItems)
	//{
	//	Engine::RenderConstants::CbMesh cbMesh;
	//	cbMesh.WorldMat = item.WorldMat;
	//	if (item.pCurrentMatrices && item.pModelBones)
	//	{
	//		// スキニングあり
	//		cbMesh.IsSkinned = 1;

	//		const auto& currentMatrices = *item.pCurrentMatrices;
	//		const auto& modelBones		= *item.pModelBones;

	//		size_t boneCount = std::min(modelBones.size(), size_t(256));
	//		for (size_t b = 0; b < boneCount; ++b)
	//		{
	//			int nodeIdx			   = modelBones[b].NodeIndex;

	//			if(nodeIdx >= 0 && nodeIdx < currentMatrices.size())
	//			{
	//				cbMesh.BoneMatrices[b] = modelBones[b].InverseBindMatrix * currentMatrices[nodeIdx];
	//			}
	//			else
	//			{
	//				// アニメーション行列が無い場合は単位行列を入れておく
	//				cbMesh.BoneMatrices[b] = DirectX::SimpleMath::Matrix::Identity;
	//			}
	//		}
	//	}
	//	else
	//	{
	//		// スキニング無し
	//		cbMesh.IsSkinned = 0;
	//		for (int b = 0; b < 256; ++b) 
	//		{
	//			cbMesh.BoneMatrices[b] = DirectX::SimpleMath::Matrix::Identity;
	//		}
	//	}
	//	cbMesh.MeshletIndex		= item.Mesh->GetMeshletsBuffer().GetDescriptorIndex();
	//	cbMesh.UniqueIndex		= item.Mesh->GetUniqueIndeicesBuffer().GetDescriptorIndex();
	//	cbMesh.PrimitiveIndex	= item.Mesh->GetPrimitiveIndicesBuffer().GetDescriptorIndex();
	//	cbMesh.VertexIndex		= item.Mesh->GetVerticesBuffer().GetDescriptorIndex();

	//	pCurrFrameResource->GetMeshCB().UpdateBuffer(i, cbMesh);
	//	
	//	PipelineManager::PipelineDesc desc = {};

	//	desc.VSID = item.Mesh->GetVSID();
	//	desc.MSID = item.Mesh->GetMSID();

	//	desc.Depth = PipelineManager::PipelineDesc::DepthMode::Enable;
	//	desc.Raster = PipelineManager::PipelineDesc::RasterMode::Solid;
	//	desc.RTVFormats[0] = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
	//	desc.DSVFormat = DXGI_FORMAT_D32_FLOAT;
	//	desc.NumRenderTargets = 1;

	//	// PSO ・ ルートシグネチャ設定
	//	auto pso = pipelineManager->GetPSO(desc);
	//	pCmdList->SetPipelineState(pso->GetPSO());

	//	// トポロジー設定
	//	pCmdList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

	//	// バインド
	//	// 0 : カメラ 2 : ライト
	//	pCmdList->SetGraphicsRootConstantBufferView(0, pCurrFrameResource->GetCameraCB().GetGPUAddress(0));
	//	pCmdList->SetGraphicsRootConstantBufferView(2, pCurrFrameResource->GetDirLightCB().GetGPUAddress(0));
	//	pCmdList->SetGraphicsRootConstantBufferView(3, pCurrFrameResource->GetAmbientCB().GetGPUAddress(0));

	//	auto materialBufferIdx = materialManager->GetMaterialBufferDescriptorIndex();
	//	// 4 : マテリアルバッファヒープインデックスセット
	//	pCmdList->SetGraphicsRoot32BitConstant(4, materialBufferIdx, 0);

	//	// 5 : 使うマテリアルIDセット
	//	pCmdList->SetGraphicsRoot32BitConstant(5, item.MaterialID, 0);

	//	auto vbView = item.Mesh->GetVertexBufferView();
	//	auto ibView = item.Mesh->GetIndexBufferView();
	//	// メッシュ描画
	//	pCmdList->IASetVertexBuffers(0, 1, &vbView);
	//	pCmdList->IASetIndexBuffer(&ibView);

	//	pCmdList->SetGraphicsRootConstantBufferView(1, pCurrFrameResource->GetMeshCB().GetGPUAddress(i));

	//	if (desc.MSID != 0)
	//	{
	//		uint32_t meshletCount = item.Mesh->GetMeshletCount();
	//		pCmdList->DispatchMesh(meshletCount, 1, 1);
	//	}
	//	else
	//	{
	//		pCmdList->DrawIndexedInstanced(item.IndexCount, 1, item.StartIndex, item.BaseVertex, 0);
	//	}
	//	i++;
	//}
}
