#include "ColorGradingPass.h"
#include "../../../RenderTargetManager/RenderTargetManager.h"

bool ColorGradingPass::Init(PipelineManager* pPipelineManager, Engine::RootSignature::RootSigManager* pRootSigManager)
{
	m_pRootSig = pRootSigManager->Find("DefaultPostProcess");

	auto vs = App::GetInstance().GetResourceManager().GetShaderManager().LoadShader("Fullscreen_VS.cso", Shader::Type::Vertex);
	auto ps = App::GetInstance().GetResourceManager().GetShaderManager().LoadShader("PP_ColorGrading_PS.cso", Shader::Type::Pixel);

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

void ColorGradingPass::Execute(ID3D12GraphicsCommandList6* pCmdList, RenderTargetManager* pRTManager)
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

	pCmdList->SetGraphicsRoot32BitConstants(0, 4, &m_cbColorGradingData, 0);

	uint32_t sceneColorIndex = pRTManager->GetCurrentInputSRVIndex();

	pCmdList->SetGraphicsRoot32BitConstant(1, sceneColorIndex, 0);

	pCmdList->DrawInstanced(3, 1, 0, 0);

	pRTManager->EndPPPass(pCmdList);
}

void ColorGradingPass::DrawImGui()
{
	ImGui::Text("ColorGrading Settings");
	ImGui::Separator();

	PostProcessPass::DrawImGui();

	ImGui::DragFloat("Brightness",	&m_cbColorGradingData.Brightness, 0.01f, -1.0f, 1.0f);
	ImGui::DragFloat("Contrast",	&m_cbColorGradingData.Contrast,   0.01f,  0.0f, 3.0f);
	ImGui::DragFloat("Saturation",	&m_cbColorGradingData.Saturation, 0.01f,  0.0f, 3.0f);
}

void ColorGradingPass::Deserialize(const nlohmann::json & jsonData)
{
	PostProcessPass::Deserialize(jsonData);

	if (jsonData.contains("Brightness"))	m_cbColorGradingData.Brightness = jsonData["Brightness"];
	if (jsonData.contains("Contrast"))		m_cbColorGradingData.Contrast   = jsonData["Contrast"];
	if (jsonData.contains("Saturation"))	m_cbColorGradingData.Saturation = jsonData["Saturation"];
}

void ColorGradingPass::Serialize(nlohmann::json & outJson) const
{
	PostProcessPass::Serialize(outJson);

	outJson["Brightness"]	= m_cbColorGradingData.Brightness;
	outJson["Contrast"]		= m_cbColorGradingData.Contrast;
	outJson["Saturation"]	= m_cbColorGradingData.Saturation;
}
