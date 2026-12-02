#pragma once

#include "../PostProcessPass.h"

// ==========================
// ChromaticAberrationPass Class
// ==========================
class ChromaticAberrationPass : public PostProcessPass
{
public:

	ChromaticAberrationPass()
	{
		m_name = "ChromaticAberration";
	}

	bool Init(PipelineManager* pPipelineManager, Engine::RootSignature::RootSigManager* pRootSigManager) override;

	void Execute(ID3D12GraphicsCommandList6* pCmdList, RenderTargetManager* pRTManager) override;

	void DrawImGui() override;

	void Deserialize(const nlohmann::json& jsonData) override;
	void Serialize(nlohmann::json& outJson) const override;

private:

	struct CbChromaticAberration
	{
		float Intensity;
		float ScreenWidth;
		float ScreenHeight;
		float Padding;
	};

	CbChromaticAberration m_cbChromaticAberrationData =
	{
		0.01f,
		0.0f,
		0.0f,
		0.0f
	};
};