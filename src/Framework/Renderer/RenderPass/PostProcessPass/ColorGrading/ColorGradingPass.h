#pragma once

#include "../PostProcessPass.h"

// ==========================
// ColorGradingPass Class
// ==========================
class ColorGradingPass : public PostProcessPass
{
public:

	ColorGradingPass()
	{
		m_name = "ColorGrading";
	}

	bool Init(PipelineManager* pPipelineManager, Engine::RootSignature::RootSigManager* pRootSigManager) override;

	void Execute(ID3D12GraphicsCommandList6* pCmdList, RenderTargetManager* pRTManager) override;

	void DrawImGui() override;

	void Deserialize(const nlohmann::json& jsonData) override;
	void Serialize(nlohmann::json& outJson) const override;

private:

	struct CbColorGrading
	{
		float Brightness;
		float Contrast;
		float Saturation;
		float Padding;
	};

	CbColorGrading m_cbColorGradingData =
	{
		0.0f,
		1.0f,
		1.0f,
		0.0f
	};
};