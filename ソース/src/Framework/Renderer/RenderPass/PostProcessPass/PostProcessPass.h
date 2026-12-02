#pragma once

class PostProcessPass
{
public:

	PostProcessPass() {}
	virtual ~PostProcessPass() = default;

	virtual bool Init(PipelineManager* pPipelineManager, Engine::RootSignature::RootSigManager* pRootSigManager) { return false; }

	void SetEnabled(bool enable)
	{
		m_isEnabled = enable;
	}
	bool IsEnabled() const
	{
		return m_isEnabled;
	}

	void SetIntensity(float intensity)
	{
		m_intensity = intensity;
	}
	float GetIntensity() const
	{
		return m_intensity;
	}

	const std::string& GetName() const
	{
		return m_name;
	}

	virtual void DrawImGui();

	virtual void Execute(ID3D12GraphicsCommandList6* pCmdList, RenderTargetManager* pRTManager) = 0;

	virtual void Deserialize(const nlohmann::json& jsonData);
	virtual void Serialize(nlohmann::json& outJson) const;

protected:

	std::string m_name;
	bool		m_isEnabled = true;
	float		m_intensity = 1.0f;

	PipelineState*						  m_pPSO	 = nullptr;
	Engine::RootSignature::RootSignature* m_pRootSig = nullptr;
};