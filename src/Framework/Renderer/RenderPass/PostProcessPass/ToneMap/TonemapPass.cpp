#include "TonemapPass.h"
#include "../../../RenderTargetManager/RenderTargetManager.h"

bool TonemapPass::Init(PipelineManager* pPipelineManager, Engine::RootSignature::RootSigManager* pRootSigManger)
{
	m_pRootSig = pRootSigManger->Find("DefaultPostProcess");
	if (!m_pRootSig)
	{
		return false;
	}

	PipelineManager::PipelineDesc desc = {};

	desc.VSID	= App::GetInstance().GetResourceManager().GetShaderManager().LoadShader("Fullscreen_VS.cso", Shader::Type::Vertex);
	desc.PSID	= App::GetInstance().GetResourceManager().GetShaderManager().LoadShader("PP_ToneMap_PS.cso", Shader::Type::Pixel);

	desc.Blend		= PipelineManager::PipelineDesc::BlendMode::Opaque;
	desc.Depth		= PipelineManager::PipelineDesc::DepthMode::Disable;
	desc.Raster		= PipelineManager::PipelineDesc::RasterMode::Solid;
	desc.Topology	= PipelineManager::PipelineDesc::TopologyType::Triangle;

	desc.RootSig = m_pRootSig;

	desc.RTVFormats[0]	  = DXGI_FORMAT_R8G8B8A8_UNORM;
	desc.NumRenderTargets = 1;

	m_pPSO = pPipelineManager->GetPSO(desc);

	return m_pPSO;
}

void TonemapPass::DrawImGui()
{
	// ラジオボタンやコンボボックス用の文字列定義
	const char* tonemapTypes[] = { "None", "Reinhard", "Gran Turismo (GT)", "ACES" };
	const char* colorSpaces[] = { "SDR (BT.709)", "HDR (BT.2100 PQ)" };

	ImGui::Text("Tonemap Settings");
	ImGui::Separator();

	PostProcessPass::DrawImGui();

	// 1. トーンマップタイプの切り替え (Comboボックス)
	int tonemapType = static_cast<int>(m_cbTonemapData.TonemapType);
	if (ImGui::Combo("Type", &tonemapType, tonemapTypes, IM_ARRAYSIZE(tonemapTypes)))
	{
		m_cbTonemapData.TonemapType = static_cast<TonemapType>(tonemapType);
	}

	// 2. 色空間の切り替え (Comboボックス)
	int colorSpace = static_cast<int>(m_cbTonemapData.ColorSpace);
	if (ImGui::Combo("Color Space", &colorSpace, colorSpaces, IM_ARRAYSIZE(colorSpaces)))
	{
		m_cbTonemapData.ColorSpace = static_cast<ColorSpaceType>(colorSpace);
	}

	// 3. 輝度の調整 (スライダー)
	ImGui::SliderFloat("Base Luminance", &m_cbTonemapData.BaseLuminance, 1.0f, 400.0f, "%.1f nits");

	// MaxLuminanceをいじることで、画面の全体の明るさ（露出）を擬似的にコントロールできます
	ImGui::SliderFloat("Max Luminance", &m_cbTonemapData.MaxLuminance, 1.0f, 2000.0f, "%.1f nits");
}

void TonemapPass::Execute(ID3D12GraphicsCommandList6* pCmdList, RenderTargetManager* pRTManager)
{
	if (!m_isEnabled) return;

	pRTManager->BindBackBuffer(pCmdList);

	ID3D12DescriptorHeap* heaps[] =
	{
		App::GetInstance().GetGraphics().GetDescriptorPool(Graphics::POOL_TYPE_RES)->GetHeap()
	};
	pCmdList->SetDescriptorHeaps(1, heaps);

	pCmdList->SetPipelineState(m_pPSO->GetPSO());
	pCmdList->SetGraphicsRootSignature(m_pRootSig->Get());
	pCmdList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

	pCmdList->SetGraphicsRoot32BitConstants(0, 4, &m_cbTonemapData, 0);

	uint32_t inputTexIdx = pRTManager->GetCurrentInputSRVIndex();
	pCmdList->SetGraphicsRoot32BitConstants(1, 1, &inputTexIdx, 0);

	pCmdList->DrawInstanced(3, 1, 0, 0);
}

void TonemapPass::Deserialize(const nlohmann::json& jsonData)
{
	PostProcessPass::Deserialize(jsonData);

	if (jsonData.contains("TonemapType"))
	{
		m_cbTonemapData.TonemapType = static_cast<TonemapType>(jsonData["TonemapType"].get<int>());
	}

	if (jsonData.contains("ColorSpace"))
	{
		m_cbTonemapData.ColorSpace = static_cast<ColorSpaceType>(jsonData["ColorSpace"].get<int>());
	}

	if (jsonData.contains("BaseLuminance")) m_cbTonemapData.BaseLuminance = jsonData["BaseLuminance"];
	if (jsonData.contains("MaxLuminance"))	m_cbTonemapData.MaxLuminance  = jsonData["MaxLuminance"];
}

void TonemapPass::Serialize(nlohmann::json & outJson) const
{
	PostProcessPass::Serialize(outJson);

	outJson["TonemapType"]	 = static_cast<int>(m_cbTonemapData.TonemapType);
	outJson["ColorSpace"]	 = static_cast<int>(m_cbTonemapData.ColorSpace);
	outJson["BaseLuminance"] = m_cbTonemapData.BaseLuminance;
	outJson["MaxLuminance"]  = m_cbTonemapData.MaxLuminance;
}
