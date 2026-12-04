#pragma once

#include "../Base/LightEffectBase.h"

// ==========================
// LightEffectFlicker class
// ==========================
class LightEffectFlicker : public LightEffectBase
{
public:

	void Update() override;

	float GetIntensityMultiplier() const override;

	bool ConsumeTrigger() override
	{
		if (!m_triggerd) return false;

		m_triggerd = false;
		return true;
	}

	const DirectX::SimpleMath::Vector3& GetColor() const override
	{
		return m_color;
	}

	void DrawImGui() override;

	void Serialize(nlohmann::json& outJson) const override;
	void Deserialize(const nlohmann::json& jsonData) override;

private:

	static constexpr float TRANSITION_SPEED = 20.0f;

	// 更新関係
	float m_timer				= 0.0f;
	float m_updateInterval		= 1.0f;

	// 強度
	float m_intensityMultiplier = 1.0f;
	float m_targetIntensity		= 1.0f;

	// 最大最小強度
	float m_minIntensity = 0.0f;
	float m_maxIntensity = 1.0f;

	// 最大最小間隔
	float m_minInterval = 0.05f;
	float m_maxInterval = 0.5f;

	// エフェクトカラー
	DirectX::SimpleMath::Vector3 m_normalColor = { 1.0f,1.0f,1.0f };
	DirectX::SimpleMath::Vector3 m_effectColor = { 1.0f,1.0f,1.0f };

	bool m_triggerd = false;
};