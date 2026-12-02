#pragma once

#include "../PostProcessPass.h"

// ==========================
// SharpenPass Class
// ==========================
class SharpenPass : public PostProcessPass
{
public:

	SharpenPass()
	{
		m_name = "Sharpen";
	}

	bool Init(PipelineManager* pPipelineManager, Engine::RootSignature::RootSigManager* pRootSigManager) override;

	void Execute(ID3D12GraphicsCommandList6* pCmdList, RenderTargetManager* pRTManager) override;

	void DrawImGui() override;

	void Deserialize(const nlohmann::json& jsonData) override;
	void Serialize(nlohmann::json& outJson) const override;

private:

	struct CbSharpen
	{
		float Intensity;
		float ScreenWidth;
		float ScreenHeight;
		float Padding;
	};

	CbSharpen m_cbSharpenData =
	{
		0.15f,
		0.0f,
		0.0f,
		0.0f
	};
};