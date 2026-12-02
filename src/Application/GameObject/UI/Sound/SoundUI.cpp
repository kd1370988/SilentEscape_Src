#include "SoundUI.h"

REGISTER_GAMEOBJECT(SoundUI)

SoundUI::SoundUI()
{}

SoundUI::~SoundUI()
{}

void SoundUI::Init()
{
	m_queueType = Render::QueueType::UI;
	
	m_spBarTexture = App::GetInstance().GetResourceManager().GetTextureManager().GetDefaultWhite();

	for (int i = 0; i < BARCOUNT; ++i)
	{
		m_barPhase[i] = Engine::Core::Random::RangeFloat(0.0f, DirectX::XM_2PI);
	}
}

void SoundUI::PreUpdate()
{}

void SoundUI::Update()
{
	const float deltaTime = Engine::Core::Time::GetInstance().GetDeltaTime();

	m_time += deltaTime;

	for (int i = 0; i < BARCOUNT; ++i)
	{
		// 波形
		float wave1 = std::sin(m_time * 2.3f + i * 0.75f + m_barPhase[i]);
		float wave2 = std::sin(m_time * 4.7f + i * 1.31f + m_barPhase[i] * 1.7f);
		float wave3 = std::sin(m_time * 1.1f + i * 0.37f + m_barPhase[i] * 0.5f);

		float wave = wave1 * 0.5f + wave2 * 0.3f + wave3 * 0.2f;
		wave = wave * 0.5f + 0.5f;

		const float minHeight = 5.0f;

		// 最終的な目標値
		const float targetHeight = minHeight + (m_maxHeight - minHeight) * wave * m_soundVolume;
		const float smoothSpeed  = 10.0f;

		m_barHeights[i] += (targetHeight - m_barHeights[i]) * smoothSpeed * deltaTime;
	}

	if (m_soundVolume < 0.5f)
	{
		const float t = m_soundVolume / 0.5f;

		m_barColor = DirectX::SimpleMath::Vector4::Lerp(m_lowColor, m_midColor, t);
	}
	else
	{
		const float t = (m_soundVolume - 0.5f) / 0.5f;

		m_barColor = DirectX::SimpleMath::Vector4::Lerp(m_midColor, m_highColor, t);
	}
}

void SoundUI::PostUpdate()
{}

void SoundUI::Submit()
{
	if (!m_isActive) return;

	GameObject::Submit();
	auto& renderer = App::GetInstance().GetRenderer();

	const float totalWidth = BARCOUNT * m_barWidth + (BARCOUNT - 1) * m_barSpacing;
	const float startX	   = m_transform.Pos.x - totalWidth * 0.5f;

	for (int i = 0; i < BARCOUNT; ++i)
	{
		const float height = m_barHeights[i];

		if (height <= 0.0f) continue;

		const float x = startX + i * (m_barWidth + m_barSpacing);
		const float y = m_transform.Pos.y - height * 0.5f;

		if(m_spBarTexture)
		{
			m_spBarTexture->SubmitTexture(&renderer, x, y, m_barWidth, height, m_barColor);
		}
	}
}

void SoundUI::Finalize()
{}

void SoundUI::DrawImGui()
{
	GameObject::DrawImGui();

	ImGui::Separator();
	ImGui::Text("Sound UI");

	ImGui::DragFloat("Bar Width",   &m_barWidth,   0.1f, 1.0f, 50.0f);
	ImGui::DragFloat("Bar Spacing", &m_barSpacing, 0.1f, 0.0f, 50.0f);
	ImGui::DragFloat("Max Height",  &m_maxHeight,  0.5f, 1.0f, 200.0f);
	ImGui::ColorEdit4("Low Color",  &m_lowColor.x);
	ImGui::ColorEdit4("Mid Color",  &m_midColor.x);
	ImGui::ColorEdit4("High Color", &m_highColor.x);
}

void SoundUI::Deserialize(const nlohmann::json & jsonObj, Engine::Collision::CollisionManager& collisionManager)
{
	GameObject::Deserialize(jsonObj,collisionManager);

	if (jsonObj.contains("BarWidth"))	m_barWidth	 = jsonObj["BarWidth"];
	if (jsonObj.contains("BarSpacing"))	m_barSpacing = jsonObj["BarSpacing"];
	if (jsonObj.contains("MaxHeight"))	m_maxHeight	 = jsonObj["MaxHeight"];

	if (jsonObj.contains("LowColor"))
	{
		auto color = jsonObj["LowColor"];
		m_lowColor = { color[0], color[1], color[2], color[3] };
	}
	if (jsonObj.contains("MidColor"))
	{
		auto color = jsonObj["MidColor"];
		m_midColor = { color[0], color[1], color[2], color[3] };
	}
	if (jsonObj.contains("HighColor"))
	{
		auto color = jsonObj["HighColor"];
		m_highColor = { color[0], color[1], color[2], color[3] };
	}
}

void SoundUI::Serialize(nlohmann::json & outJson) const
{
	GameObject::Serialize(outJson);

	outJson["BarWidth"]		= m_barWidth;
	outJson["BarSpacing"]	= m_barSpacing;
	outJson["MaxHeight"]	= m_maxHeight;

	outJson["LowColor"]		= { m_lowColor.x,  m_lowColor.y,  m_lowColor.z , m_lowColor.w };
	outJson["MidColor"]		= { m_midColor.x,  m_midColor.y,  m_midColor.z , m_midColor.w };
	outJson["HighColor"]	= { m_highColor.x, m_highColor.y, m_highColor.z ,m_highColor.w };
}
