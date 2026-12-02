#include "LightEffectFlicker.h"

void LightEffectFlicker::Update()
{
	const float deltaTime = Engine::Core::Time::GetInstance().GetDeltaTime();

	m_timer += deltaTime;

	if (m_timer >= m_updateInterval)
	{
		m_timer = 0.0f;

		m_triggerd = true;

		// 新しいIntensityを決める
		m_targetIntensity = Engine::Core::Random::RangeFloat(m_minIntensity, m_maxIntensity);

		// Intensityが低い程更新間隔を長くする
		float t = 1.0f - m_targetIntensity;

		m_updateInterval = m_minInterval + (m_maxInterval - m_minInterval) * t;
	}

	// 目標値に近づける
	if (m_targetIntensity <= 0.0f)
	{
		m_intensityMultiplier = 0.0f;
	}
	else if (m_intensityMultiplier > m_targetIntensity)
	{
		m_intensityMultiplier = 0.0f;
	}
	else
	{
		m_intensityMultiplier = std::lerp(m_intensityMultiplier, m_targetIntensity, TRANSITION_SPEED * deltaTime);
	}

	// 暗くなっている時だけライトの色を変える
	if (m_intensityMultiplier < 0.3f)
	{
		m_color = m_effectColor;
	}
	else
	{
		m_color = m_normalColor;
	}
}

float LightEffectFlicker::GetIntensityMultiplier() const
{
	return m_intensityMultiplier;
}

void LightEffectFlicker::DrawImGui()
{
	ImGui::Text("Flicker Effect");
	ImGui::DragFloat("Min Intensity", &m_minIntensity, 0.01f, 0.0f, 1.0f);
	ImGui::DragFloat("Max Intensity", &m_maxIntensity, 0.01f, 0.0f, 1.0f);
	ImGui::DragFloat("Min Interval", &m_minInterval, 0.01f, 0.01f, 5.0f);
	ImGui::DragFloat("Max Interval", &m_maxInterval, 0.01f, 0.01f, 5.0f);
	ImGui::ColorEdit3("NormalColor", &m_normalColor.x);
	ImGui::ColorEdit3("EffectColor", &m_effectColor.x);
}

void LightEffectFlicker::Serialize(nlohmann::json& outJson) const
{
	outJson = {
		{"MinIntensity", m_minIntensity},
		{"MaxIntensity", m_maxIntensity},
		{"MinInterval", m_minInterval},
		{"MaxInterval", m_maxInterval}
	};
}

void LightEffectFlicker::Deserialize(const nlohmann::json & jsonData)
{
	if (jsonData.contains("MinIntensity"))	m_minIntensity = jsonData["MinIntensity"];
	if (jsonData.contains("MaxIntensity"))	m_maxIntensity = jsonData["MaxIntensity"];
	if (jsonData.contains("MinInterval"))	m_minInterval  = jsonData["MinInterval"];
	if (jsonData.contains("MaxInterval"))	m_maxInterval  = jsonData["MaxInterval"];
}
