#pragma once

// ==========================
// LightEffectBase Class
// ==========================
class LightEffectBase
{
public:

	virtual ~LightEffectBase() = default;

	virtual void Update() = 0;

	virtual float GetIntensityMultiplier() const
	{
		return 1.0f;
	}

	virtual bool ConsumeTrigger()
	{
		return false;
	}

	virtual const DirectX::SimpleMath::Vector3& GetColor() const
	{
		return m_color;
	}

	virtual void DrawImGui() {}

	virtual void Serialize(nlohmann::json& outJson) const {}
	virtual void Deserialize(const nlohmann::json& jsonData) {}

protected:

	DirectX::SimpleMath::Vector3 m_color = { 1.0f,1.0f,1.0f };

};