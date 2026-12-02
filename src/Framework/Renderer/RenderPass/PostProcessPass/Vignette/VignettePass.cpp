#include "VignettePass.h"
#include "../../../RenderTargetManager/RenderTargetManager.h"

bool VignettePass::Init(PipelineManager* pPipelineManager, Engine::RootSignature::RootSigManager* pRootSigManager)
{
	m_pRootSig = pRootSigManager->Find("DefaultPostProcess");

	auto vs = App::GetInstance().GetResourceManager().GetShaderManager().LoadShader("Fullscreen_VS.cso", Shader::Type::Vertex);
	auto ps = App::GetInstance().GetResourceManager().GetShaderManager().LoadShader("PP_Vignette_PS.cso", Shader::Type::Pixel);

	PipelineManager::PipelineDesc desc = {};

	desc.VSID = vs;
	desc.PSID = ps;

	desc.Blend		= PipelineManager::PipelineDesc::BlendMode::Opaque;
	desc.Depth		= PipelineManager::PipelineDesc::DepthMode::Disable;
	desc.Raster		= PipelineManager::PipelineDesc::RasterMode::Solid;
	desc.Topology	= PipelineManager::PipelineDesc::TopologyType::Triangle;

	desc.RootSig = m_pRootSig;

	desc.RTVFormats[0]		= DXGI_FORMAT_R16G16B16A16_FLOAT;
	desc.NumRenderTargets	= 1;

	m_pPSO = pPipelineManager->GetPSO(desc);

	if (m_pPSO) return true;
	return false;
}

void VignettePass::Execute(ID3D12GraphicsCommandList6* pCmdList, RenderTargetManager* pRTManager)
{
	if (!m_isEnabled) return;

	ID3D12DescriptorHeap* heaps[] =
	{
		App::GetInstance().GetGraphics().GetDescriptorPool(Graphics::POOL_TYPE_RES)->GetHeap()
	};
	pCmdList->SetDescriptorHeaps(1, heaps);

	pRTManager->BeginPPPass(pCmdList);

	pCmdList->SetPipelineState(m_pPSO->GetPSO());
	pCmdList->SetGraphicsRootSignature(m_pRootSig->Get());

	pCmdList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

	pCmdList->SetGraphicsRoot32BitConstants(0, 4, &m_cbVignetteData, 0);

	uint32_t sceneColorIndex = pRTManager->GetCurrentInputSRVIndex();

	pCmdList->SetGraphicsRoot32BitConstant(1, sceneColorIndex, 0);

	pCmdList->DrawInstanced(3, 1, 0, 0);

	pRTManager->EndPPPass(pCmdList);
}

void VignettePass::DrawImGui()
{
	ImGui::Text("Vignette Settings");
	ImGui::Separator();

	PostProcessPass::DrawImGui();

	ImGui::DragFloat("Radius",	  &m_cbVignetteData.Radius,    0.1f, 0.0f);
	ImGui::DragFloat("Softness",  &m_cbVignetteData.Softness,  0.1f, 0.0f);
	ImGui::DragFloat("Intensity", &m_cbVignetteData.Intensity, 0.1f, 0.0f);
}

void VignettePass::Deserialize(const nlohmann::json & jsonData)
{
	PostProcessPass::Deserialize(jsonData);

	if (jsonData.contains("Radius"))	m_cbVignetteData.Radius		= jsonData["Radius"];
	if (jsonData.contains("Softness"))	m_cbVignetteData.Softness	= jsonData["Softness"];
	if (jsonData.contains("Intensity"))	m_cbVignetteData.Intensity	= jsonData["Intensity"];
}

void VignettePass::Serialize(nlohmann::json & outJson) const
{
	PostProcessPass::Serialize(outJson);

	outJson["Radius"]	 = m_cbVignetteData.Radius;
	outJson["Softness"]  = m_cbVignetteData.Softness;
	outJson["Intensity"] = m_cbVignetteData.Intensity;
}
