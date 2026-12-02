#include "LightingPass.h"
#include "../../Pipeline/PipelineManager.h"
#include "../../Pipeline/PipelineState.h"
#include "../../RenderTargetManager/RenderTargetManager.h"
#include "../../FrameResource/FrameResource.h"

LightingPass::LightingPass()
	:BasePass()
{
}

LightingPass::~LightingPass()
{
}

bool LightingPass::Init(PipelineManager* pPipelineManager, Engine::RootSignature::RootSigManager* pRootSigManager)
{
	m_pRootSig = pRootSigManager->Find("DeferredLighting");
	if (!m_pRootSig)
	{
		return false;
	}

	PipelineManager::PipelineDesc desc = {};

	desc.VSID = App::GetInstance().GetResourceManager().GetShaderManager().LoadShader("Fullscreen_VS.cso", Shader::Type::Vertex);
	desc.PSID = App::GetInstance().GetResourceManager().GetShaderManager().LoadShader("DeferredLighting_PS.cso", Shader::Type::Pixel);

	desc.Blend	  = PipelineManager::PipelineDesc::BlendMode::Opaque;
	desc.Depth	  = PipelineManager::PipelineDesc::DepthMode::Disable;
	desc.Raster   = PipelineManager::PipelineDesc::RasterMode::Solid;
	desc.Topology = PipelineManager::PipelineDesc::TopologyType::Triangle;

	desc.RootSig = m_pRootSig;

	desc.RTVFormats[0]	  = DXGI_FORMAT_R16G16B16A16_FLOAT;
	desc.NumRenderTargets = 1;

	m_pPSO = pPipelineManager->GetPSO(desc);

	return m_pPSO;
}

void LightingPass::Execute
(
	ID3D12GraphicsCommandList6* pCmdList,
	PipelineManager* pipelineManager,
	FrameResource* pCurrFrameResource,
	RenderTargetManager* pRTManager,
	const std::vector<Render::Item>& renderItems
)
{
	pRTManager->BeginLightingPass(pCmdList);

	ID3D12DescriptorHeap* heaps[] =
	{
		App::GetInstance().GetGraphics().GetDescriptorPool(Graphics::POOL_TYPE_RES)->GetHeap()
	};
	pCmdList->SetDescriptorHeaps(1, heaps);

	pCmdList->SetPipelineState(m_pPSO->GetPSO());
	pCmdList->SetGraphicsRootSignature(m_pRootSig->Get());

	// 0 : カメラ 2 : ライト
	pCmdList->SetGraphicsRootConstantBufferView(0, pCurrFrameResource->GetCameraCB().GetGPUAddress(0));
	pCmdList->SetGraphicsRootConstantBufferView(1, pCurrFrameResource->GetDirLightCB().GetGPUAddress(0));
	pCmdList->SetGraphicsRootConstantBufferView(2, pCurrFrameResource->GetAmbientCB().GetGPUAddress(0));

	auto gBufferIndices = pRTManager->GetGBufferIndices();

	uint32_t configData[11];
	configData[0]  = gBufferIndices.AlbedoIdx;
	configData[1]  = gBufferIndices.NormalIdx;
	configData[2]  = gBufferIndices.MetallicIdx;
	configData[3]  = gBufferIndices.DepthIdx;
	configData[4]  = pRTManager->GetShadowMap(0)->GetHandleSRV().GetIndex();
	configData[5]  = pRTManager->GetShadowMap(1)->GetHandleSRV().GetIndex();
	configData[6]  = pRTManager->GetShadowMap(2)->GetHandleSRV().GetIndex();
	configData[7]  = pRTManager->GetStaticShadowMap()->GetHandleSRV().GetIndex();
	configData[8]  = pRTManager->GetRayLighting()->GetHandleSRV().GetIndex();
	configData[9]  = App::GetInstance().GetSceneManager().GetCurrentScene()->GetIBLTextureIndex();
	configData[10] = pRTManager->GetReflectionMap()->GetHandleSRV().GetIndex();

	pCmdList->SetGraphicsRoot32BitConstants(3, 11, &configData, 0);

	pCmdList->SetGraphicsRootConstantBufferView(4, pCurrFrameResource->GetCSCB().GetGPUAddress(0));

	pCmdList->SetGraphicsRootConstantBufferView(5, pCurrFrameResource->GetStaticShadowCB().GetGPUAddress(0));

	pCmdList->SetGraphicsRootConstantBufferView(6, pCurrFrameResource->GetPointLightsCB().GetGPUAddress(0));
	pCmdList->SetGraphicsRootConstantBufferView(7, pCurrFrameResource->GetSpotLightsCB().GetGPUAddress(0));
	pCmdList->SetGraphicsRootConstantBufferView(8, pCurrFrameResource->GetCapsuleLightsCB().GetGPUAddress(0));

	pCmdList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

	pCmdList->DrawInstanced(3, 1, 0, 0);

	pRTManager->EndLightingPass(pCmdList);
}