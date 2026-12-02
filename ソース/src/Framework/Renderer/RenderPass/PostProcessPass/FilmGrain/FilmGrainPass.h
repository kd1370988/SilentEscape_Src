#pragma once

#include "../PostProcessPass.h"

// ==========================
// FilmGrainPass Class
// ==========================
class FilmGrainPass : public PostProcessPass
{
public:

	FilmGrainPass()
	{
		m_name = "FilmGrain";
	}

	bool Init(PipelineManager* pPipelineManager, Engine::RootSignature::RootSigManager* pRootSigManager) override;

	void Execute(ID3D12GraphicsCommandList6* pCmdList, RenderTargetManager* pRTManager) override;

	void DrawImGui() override;

	void Deserialize(const nlohmann::json& jsonData) override;
	void Serialize(nlohmann::json& outJson) const override;

private:

	struct CbFilmGrain
	{
		float Intensity;
		float Time;
		float ScreenWidth;
		float ScreenHeight;
	};

	CbFilmGrain m_cbFilmGrainData =
	{
		0.03f,
		0.0f,
		0.0f,
		0.0f
	};
};