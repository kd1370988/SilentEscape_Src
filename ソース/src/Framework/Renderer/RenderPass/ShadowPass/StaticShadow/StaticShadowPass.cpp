#include "StaticShadowPass.h"
#include "../../../RenderTargetManager/RenderTargetManager.h"
#include "../../../FrameResource/FrameResource.h"
#include "../../../Pipeline/PipelineState.h"

StaticShadowPass::StaticShadowPass()
{
}

StaticShadowPass::~StaticShadowPass()
{
}

bool StaticShadowPass::Init(PipelineManager* pPipelineManager, Engine::RootSignature::RootSigManager* pRootSigManager)
{
	// ルートシグネチャを取得
	m_pRootSig = pRootSigManager->Find("StaticShadow");
	if (!m_pRootSig)
	{
		return false;
	}

	// 2. シャドウ描画専用のパイプライン設定
	PipelineManager::PipelineDesc desc = {};
	auto& shaderMng = App::GetInstance().GetResourceManager().GetShaderManager();

	desc.ASID = shaderMng.LoadShader("StaticShader_AS.cso", Shader::Type::Amplification);
	desc.MSID = shaderMng.LoadShader("StaticShadow_MS.cso", Shader::Type::Mesh);

	desc.Blend	 = PipelineManager::PipelineDesc::BlendMode::Opaque;
	desc.Depth	 = PipelineManager::PipelineDesc::DepthMode::Enable;
	desc.Raster	 = PipelineManager::PipelineDesc::RasterMode::Solid;
	desc.RootSig = m_pRootSig;

	desc.NumRenderTargets = 0;
	desc.RTVFormats[0]	  = DXGI_FORMAT_UNKNOWN;
	desc.DSVFormat		  = DXGI_FORMAT_D32_FLOAT; 

	m_pPSO = pPipelineManager->GetPSO(desc);

	return (m_pPSO != nullptr);
}

void StaticShadowPass::Execute(ID3D12GraphicsCommandList6* pCmdList, PipelineManager* pPipelineManager, FrameResource* pCurrFrameResource, RenderTargetManager* pRTManager, const std::vector<Render::Item>& renderItems)
{
	if (m_isGenerated) return;
	if (renderItems.empty()) return;

	UpdateBuffer(pCurrFrameResource);

	ID3D12DescriptorHeap* heaps[] =
	{
		App::GetInstance().GetGraphics().GetDescriptorPool(Graphics::POOL_TYPE_RES)->GetHeap()
	};
	pCmdList->SetDescriptorHeaps(1, heaps);

	pCmdList->SetGraphicsRootSignature(m_pRootSig->Get());
	pCmdList->SetPipelineState(m_pPSO->GetPSO());
	pCmdList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

	pCmdList->SetGraphicsRootConstantBufferView(0, pCurrFrameResource->GetStaticShadowCB().GetGPUAddress(0));

	auto cbIndex = 0;

	pRTManager->BeginStaticShadowPass(pCmdList);

	for (const auto& item : renderItems)
	{
		// メッシュの更新
		Engine::RenderConstants::CbMesh cbMesh;
		cbMesh.WorldMat				= item.WorldMat;
		cbMesh.MeshletIndex			= item.Mesh->GetMeshletsBuffer().GetSRVDescriptorIndex();
		cbMesh.UniqueIndex			= item.Mesh->GetUniqueIndeicesBuffer().GetSRVDescriptorIndex();
		cbMesh.PrimitiveIndex		= item.Mesh->GetPrimitiveIndicesBuffer().GetSRVDescriptorIndex();
		cbMesh.VertexIndex			= item.Mesh->GetVerticesBuffer().GetSRVDescriptorIndex();
		cbMesh.BoundsIndex			= item.Mesh->GetMeshletBoundsBuffer().GetSRVDescriptorIndex();
		cbMesh.MeshletCount_SubMesh = item.MeshletCount;

		// 更新
		pCurrFrameResource->GetStaticShadowMesh().UpdateBuffer(cbIndex, cbMesh);

		pCmdList->SetGraphicsRootConstantBufferView(1, pCurrFrameResource->GetStaticShadowMesh().GetGPUAddress(cbIndex));

		// メッシュレットオフセットをセット
		uint32_t startOffset = item.StartMeshletIndex;
		pCmdList->SetGraphicsRoot32BitConstants(2, 1, &startOffset, 0);

		// 描画 
		pCmdList->DispatchMesh(item.MeshletCount, 1, 1);

		cbIndex++;
	}

	pRTManager->EndStaticShadowPass(pCmdList);

	// 生成完了
	m_isGenerated = true;
}

void StaticShadowPass::RegisterEvents()
{
	auto& eventMng = App::GetInstance().GetSceneManager().GetCurrentScene()->GetEventManager();

	// オブジェクトが更新されたとき
	eventMng.Subscribe(Engine::Core::Event::EventType::StaticMeshUpdated, [this]() {
		this->m_isGenerated = false;
		});

	// 太陽の向きが変わった時
	eventMng.Subscribe(Engine::Core::Event::EventType::LightDirectionChanged, [this]() {
		this->m_isGenerated = false;
		});
}

void StaticShadowPass::UpdateBuffer(FrameResource* pCurrFrameResource)
{
	
}
