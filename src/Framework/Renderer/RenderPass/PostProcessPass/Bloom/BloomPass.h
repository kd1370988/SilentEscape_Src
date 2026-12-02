#pragma once

#include "../PostProcessPass.h"

// ==========================
// BloomPass class
// ==========================
class BloomPass : public PostProcessPass
{
public:

	BloomPass()
	{
		m_name		= "Bloom";
		m_intensity = 0.1f;
	}

	bool Init(PipelineManager* pPipelineManager, Engine::RootSignature::RootSigManager* pRootSigManager) override;

	void Execute(ID3D12GraphicsCommandList6* pCmdList, RenderTargetManager* pRTManager) override;

	void DrawImGui() override;

	void Deserialize(const nlohmann::json& jsonData) override;
	void Serialize(nlohmann::json& outJson) const override;

private:

	struct CbBloom
	{
		float Threshold;
		float Knee;
		float Intensity;
		float Padding;
	};

	CbBloom m_cbBloomData =
	{
		1.0f,
		0.5f,
		0.5f,
		0.0f
	};

	struct CbBlur
	{
		float TexelX;
		float TexelY;
		float Horizontal;
		float Vertical;
	};
	CbBlur m_cbBlurData{};

	PipelineState* m_pBrightPSO		= nullptr;
	PipelineState* m_pBlurPSO		= nullptr;
	PipelineState* m_pCompositePSO	= nullptr;

};