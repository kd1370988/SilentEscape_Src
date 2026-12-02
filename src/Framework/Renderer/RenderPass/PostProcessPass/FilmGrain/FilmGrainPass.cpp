#include "FilmGrainPass.h"
#include "../../../RenderTargetManager/RenderTargetManager.h"

bool FilmGrainPass::Init(PipelineManager* pPipelineManager, Engine::RootSignature::RootSigManager* pRootSigManager)
{
	m_pRootSig = pRootSigManager->Find("DefaultPostProcess");

	auto vs = App::GetInstance().GetResourceManager().GetShaderManager().LoadShader("Fullscreen_VS.cso", Shader::Type::Vertex);
	auto ps = App::GetInstance().GetResourceManager().GetShaderManager().LoadShader("PP_FilmGrain_PS.cso", Shader::Type::Pixel);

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

void FilmGrainPass::Execute(ID3D12GraphicsCommandList6* pCmdList, RenderTargetManager* pRTManager)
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

	auto screenWidth  = static_cast<float>(App::GetInstance().GetWindow().GetWidth());
	auto screenHeight = static_cast<float>(App::GetInstance().GetWindow().GetHeight());

	m_cbFilmGrainData.ScreenWidth   = screenWidth;
	m_cbFilmGrainData.ScreenHeight  = screenHeight;
	m_cbFilmGrainData.Time		   += Engine::Core::Time::GetInstance().GetDeltaTime();
	if (m_cbFilmGrainData.Time > 1000.0f)
	{
		m_cbFilmGrainData.Time -= 1000.0f;
	}

	pCmdList->SetGraphicsRoot32BitConstants(0, 4, &m_cbFilmGrainData, 0);

	uint32_t sceneColorIndex = pRTManager->GetCurrentInputSRVIndex();

	pCmdList->SetGraphicsRoot32BitConstant(1, sceneColorIndex, 0);

	pCmdList->DrawInstanced(3, 1, 0, 0);

	pRTManager->EndPPPass(pCmdList);
}

void FilmGrainPass::DrawImGui()
{
	ImGui::Text("FilmGrain Settings");
	ImGui::Separator();

	PostProcessPass::DrawImGui();

	ImGui::DragFloat("Intensity", &m_cbFilmGrainData.Intensity, 0.01f, 0.0f);
}

void FilmGrainPass::Deserialize(const nlohmann::json & jsonData)
{
	PostProcessPass::Deserialize(jsonData);

	if (jsonData.contains("Intensity"))	m_cbFilmGrainData.Intensity = jsonData["Intensity"];
}

void FilmGrainPass::Serialize(nlohmann::json & outJson) const
{
	PostProcessPass::Serialize(outJson);

	outJson["Intensity"] = m_cbFilmGrainData.Intensity;
}
