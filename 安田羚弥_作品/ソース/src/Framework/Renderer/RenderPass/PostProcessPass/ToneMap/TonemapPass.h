#pragma once
#include "../PostProcessPass.h"

class TonemapPass : public PostProcessPass
{
public:

	TonemapPass()
	{
		m_name		= "Tone Mapping";
		m_intensity = 1.0f;

		m_cbTonemapData.TonemapType		= TonemapType::None;
		m_cbTonemapData.ColorSpace		= ColorSpaceType::BT709;
		m_cbTonemapData.BaseLuminance	= 100.0f;
		m_cbTonemapData.MaxLuminance	= 1000.0f;
	}

	bool Init(PipelineManager* pPipelineManager, Engine::RootSignature::RootSigManager* pRootSigManger)override;

	void DrawImGui() override;

	void Execute(ID3D12GraphicsCommandList6* pCmdList, RenderTargetManager* pRTManager) override;

	void Deserialize(const nlohmann::json& jsonData);
	void Serialize(nlohmann::json& outJson) const;

private:

	enum class TonemapType
	{
		None,
		Reinhard,
		GT,
		ACES
	};

	enum class ColorSpaceType
	{
		BT709,
		BT2100_PQ
	};

	struct CbTonemap
	{
		TonemapType TonemapType;
		ColorSpaceType ColorSpace;
		float BaseLuminance;
		float MaxLuminance;
	} m_cbTonemapData;

};