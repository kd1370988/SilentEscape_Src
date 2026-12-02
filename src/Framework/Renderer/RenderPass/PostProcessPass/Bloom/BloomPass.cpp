#include "BloomPass.h"
#include "../../../RenderTargetManager/RenderTargetManager.h"

bool BloomPass::Init(PipelineManager* pPipelineManager, Engine::RootSignature::RootSigManager* pRootSigManager)
{
	// 共通ルートシグネチャ
	m_pRootSig = pRootSigManager->Find("DefaultPostProcess");
	if (!m_pRootSig) return false;

	// VS
	auto vs = App::GetInstance().GetResourceManager().GetShaderManager().LoadShader("Fullscreen_VS.cso", Shader::Type::Vertex);

	// ----------------------------
	// Bright Pass
	// ----------------------------
	{
		PipelineManager::PipelineDesc desc = {};

		desc.VSID = vs;
		desc.PSID = App::GetInstance().GetResourceManager().GetShaderManager().LoadShader("PP_BloomBright_PS.cso", Shader::Type::Pixel);

		desc.Blend		= PipelineManager::PipelineDesc::BlendMode::Opaque;
		desc.Depth		= PipelineManager::PipelineDesc::DepthMode::Disable;
		desc.Raster		= PipelineManager::PipelineDesc::RasterMode::Solid;
		desc.Topology	= PipelineManager::PipelineDesc::TopologyType::Triangle;

		desc.RootSig = m_pRootSig;

		desc.RTVFormats[0]		= DXGI_FORMAT_R16G16B16A16_FLOAT;
		desc.NumRenderTargets	= 1;

		m_pBrightPSO = pPipelineManager->GetPSO(desc);

		if (!m_pBrightPSO) return false;
	}

	// ----------------------------
	// Blur
	// ----------------------------
	{
		PipelineManager::PipelineDesc desc = {};

		desc.VSID = vs;
		desc.PSID = App::GetInstance().GetResourceManager().GetShaderManager().LoadShader("PP_BloomBlur_PS.cso", Shader::Type::Pixel);

		desc.Blend		= PipelineManager::PipelineDesc::BlendMode::Opaque;
		desc.Depth		= PipelineManager::PipelineDesc::DepthMode::Disable;
		desc.Raster		= PipelineManager::PipelineDesc::RasterMode::Solid;
		desc.Topology	= PipelineManager::PipelineDesc::TopologyType::Triangle;

		desc.RootSig = m_pRootSig;

		desc.RTVFormats[0]		= DXGI_FORMAT_R16G16B16A16_FLOAT;
		desc.NumRenderTargets	= 1;

		m_pBlurPSO = pPipelineManager->GetPSO(desc);

		if (!m_pBlurPSO) return false;
	}

	// ----------------------------
	// Composite
	// ----------------------------
	{
		PipelineManager::PipelineDesc desc = {};

		desc.VSID = vs;
		desc.PSID = App::GetInstance().GetResourceManager().GetShaderManager().LoadShader("PP_BloomComposite_PS.cso", Shader::Type::Pixel);

		desc.Blend		= PipelineManager::PipelineDesc::BlendMode::Opaque;
		desc.Depth		= PipelineManager::PipelineDesc::DepthMode::Disable;
		desc.Raster		= PipelineManager::PipelineDesc::RasterMode::Solid;
		desc.Topology	= PipelineManager::PipelineDesc::TopologyType::Triangle;

		desc.RootSig = m_pRootSig;

		desc.RTVFormats[0]		= DXGI_FORMAT_R16G16B16A16_FLOAT;
		desc.NumRenderTargets	= 1;

		m_pCompositePSO = pPipelineManager->GetPSO(desc);

		if (!m_pCompositePSO) return false;
	}

	return true;
}

void BloomPass::Execute(ID3D12GraphicsCommandList6* pCmdList, RenderTargetManager* pRTManager)
{
	if (!m_isEnabled) return;

	ID3D12DescriptorHeap* heaps[] =
	{
		App::GetInstance().GetGraphics().GetDescriptorPool(Graphics::POOL_TYPE_RES)->GetHeap()
	};
	pCmdList->SetDescriptorHeaps(1, heaps);

	// --------------------------------
	// Bright Pass
	// --------------------------------
	{
		pRTManager->BeginBloomBright(pCmdList);

		pCmdList->SetPipelineState(m_pBrightPSO->GetPSO());
		pCmdList->SetGraphicsRootSignature(m_pRootSig->Get());

		pCmdList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

		// Bloom parameters
		pCmdList->SetGraphicsRoot32BitConstants(0, 4, &m_cbBloomData, 0);

		auto sceneColorIndex = pRTManager->GetCurrentInputSRVIndex();
		pCmdList->SetGraphicsRoot32BitConstant(1, sceneColorIndex, 0);

		pCmdList->DrawInstanced(3, 1, 0, 0);

		pRTManager->EndBloomBright(pCmdList);
	}

	// --------------------------------
	// Blur Horizontal
	// --------------------------------
	{
		pRTManager->BeginBlurH(pCmdList);

		pCmdList->SetPipelineState(m_pBlurPSO->GetPSO());
		pCmdList->SetGraphicsRootSignature(m_pRootSig->Get());

		pCmdList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

		// Blur parameters
		m_cbBlurData.TexelX		= 1.0f / static_cast<float>(App::GetInstance().GetWindow().GetWidth());
		m_cbBlurData.TexelY		= 1.0f / static_cast<float>(App::GetInstance().GetWindow().GetHeight());
		m_cbBlurData.Horizontal = 1.0f;
		m_cbBlurData.Vertical	= 0.0f;

		// Bloom parameters
		pCmdList->SetGraphicsRoot32BitConstants(0, 4, &m_cbBlurData, 0);

		auto bloomBrightIndex = pRTManager->GetBloomBrightSRVIndex();
		pCmdList->SetGraphicsRoot32BitConstant(1, bloomBrightIndex, 0);

		pCmdList->DrawInstanced(3, 1, 0, 0);

		pRTManager->EndBlurH(pCmdList);
	}

	// --------------------------------
	// Blur Vertical
	// --------------------------------
	{
		pRTManager->BeginBlurV(pCmdList);

		pCmdList->SetPipelineState(m_pBlurPSO->GetPSO());
		pCmdList->SetGraphicsRootSignature(m_pRootSig->Get());

		pCmdList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

		// Blur parameters
		m_cbBlurData.TexelX		= 1.0f / static_cast<float>(App::GetInstance().GetWindow().GetWidth());
		m_cbBlurData.TexelY		= 1.0f / static_cast<float>(App::GetInstance().GetWindow().GetHeight());
		m_cbBlurData.Horizontal = 0.0f;
		m_cbBlurData.Vertical	= 1.0f;

		// Bloom parameters
		pCmdList->SetGraphicsRoot32BitConstants(0, 4, &m_cbBlurData, 0);

		auto bloomBrightIndex = pRTManager->GetBloomBrightSRVIndex();
		pCmdList->SetGraphicsRoot32BitConstant(1, bloomBrightIndex, 0);

		pCmdList->DrawInstanced(3, 1, 0, 0);

		pRTManager->EndBlurV(pCmdList);
	}

	// --------------------------------
	// Blur Vertical
	// --------------------------------
	{
		pRTManager->BeginBlurV(pCmdList);

		pCmdList->SetPipelineState(m_pBlurPSO->GetPSO());
		pCmdList->SetGraphicsRootSignature(m_pRootSig->Get());

		pCmdList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

		// Blur parameters
		m_cbBlurData.TexelX		= 1.0f / static_cast<float>(App::GetInstance().GetWindow().GetWidth());
		m_cbBlurData.TexelY		= 1.0f / static_cast<float>(App::GetInstance().GetWindow().GetHeight());
		m_cbBlurData.Horizontal = 0.0f;
		m_cbBlurData.Vertical	= 1.0f;

		// Bloom parameters
		pCmdList->SetGraphicsRoot32BitConstants(0, 4, &m_cbBlurData, 0);

		auto bloomBrightIndex = pRTManager->GetBloomBrightSRVIndex();
		pCmdList->SetGraphicsRoot32BitConstant(1, bloomBrightIndex, 0);

		pCmdList->DrawInstanced(3, 1, 0, 0);

		pRTManager->EndBlurV(pCmdList);
	}

	// --------------------------------
	// Composite
	// --------------------------------
	{
		pRTManager->BeginPPPass(pCmdList);

		pCmdList->SetPipelineState(m_pCompositePSO->GetPSO());
		pCmdList->SetGraphicsRootSignature(m_pRootSig->Get());

		pCmdList->IASetPrimitiveTopology(
			D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST
		);

		// Bloom parameters
		pCmdList->SetGraphicsRoot32BitConstants(
			0,
			4,
			&m_cbBloomData,
			0
		);

		// SceneColor
		auto sceneColorIndex = pRTManager->GetCurrentInputSRVIndex();

		// Blur V
		auto bloomIndex = pRTManager->GetBlurVSRVIndex();

		pCmdList->SetGraphicsRoot32BitConstant(
			1,
			sceneColorIndex,
			0
		);

		pCmdList->SetGraphicsRoot32BitConstant(
			1,
			bloomIndex,
			1
		);

		pCmdList->DrawInstanced(3, 1, 0, 0);

		pRTManager->EndPPPass(pCmdList);
	}
}

void BloomPass::DrawImGui()
{
	ImGui::Text("Bloom Settings");
	ImGui::Separator();

	PostProcessPass::DrawImGui();

	ImGui::DragFloat("Threshold",	&m_cbBloomData.Threshold, 0.1f, 0.0f);
	ImGui::DragFloat("Knee",		&m_cbBloomData.Knee,	  0.1f);
	ImGui::DragFloat("Intensity",	&m_cbBloomData.Intensity, 0.1f);
}

void BloomPass::Deserialize(const nlohmann::json& jsonData)
{
	PostProcessPass::Deserialize(jsonData);

	if (jsonData.contains("Threshold")) m_cbBloomData.Threshold = jsonData["Threshold"];
	if (jsonData.contains("Knee"))		m_cbBloomData.Knee		= jsonData["Knee"];
	if (jsonData.contains("Intensity")) m_cbBloomData.Intensity = jsonData["Intensity"];
}

void BloomPass::Serialize(nlohmann::json & outJson) const
{
	PostProcessPass::Serialize(outJson);

	outJson["Threshold"] = m_cbBloomData.Threshold;
	outJson["Knee"]		 = m_cbBloomData.Knee;
	outJson["Intensity"] = m_cbBloomData.Intensity;
}
