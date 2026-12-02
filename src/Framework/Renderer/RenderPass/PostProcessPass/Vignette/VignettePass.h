#pragma once

#include "../PostProcessPass.h"

// ==========================
// VignettePass Class
// ==========================
class VignettePass : public PostProcessPass
{
public:

	VignettePass()
	{
		m_name = "Vignette";
	}

	bool Init(PipelineManager* pPipelineManager, Engine::RootSignature::RootSigManager* pRootSigManager) override;

	void Execute(ID3D12GraphicsCommandList6* pCmdList, RenderTargetManager* pRTManager) override;

	void DrawImGui() override;

	void Deserialize(const nlohmann::json& jsonData) override;
	void Serialize(nlohmann::json& outJson) const override;

private:

	struct CbVignette
	{
		float Intensity;
		float Radius;
		float Softness;
		float Padding;
	};

	CbVignette m_cbVignetteData =
	{
		0.5f,
		0.7f,
		0.3f,
		0.0f
	};
};