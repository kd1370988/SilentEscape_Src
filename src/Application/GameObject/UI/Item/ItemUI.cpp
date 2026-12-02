#include "ItemUI.h"
#include "../Text/Text.h"

REGISTER_GAMEOBJECT(ItemUI);

ItemUI::ItemUI()
{}

ItemUI::~ItemUI()
{}

void ItemUI::Init()
{
	m_queueType = Render::QueueType::UI;

	m_spGrenadeTexture = App::GetInstance().GetResourceManager().GetTextureManager().LoadTexture("Assets/Textures/UI/GrenadeTex.dds",false);

	auto upCountText = std::make_unique<Text>();
	upCountText->Init();
	DirectX::SimpleMath::Vector3 offset = { 65,70,0 };
	upCountText->SetPos(m_transform.Pos + offset);
	upCountText->SetFontSize(20);
	m_pGrenadeCountText = upCountText.get();

	m_pOwnerScene->AddObject(std::move(upCountText));
}

void ItemUI::PreUpdate()
{}

void ItemUI::Update()
{}

void ItemUI::PostUpdate()
{}

void ItemUI::Submit()
{
	if (!m_spGrenadeTexture || !m_isActive) return;
	auto& renderer = App::GetInstance().GetRenderer();

	if (m_grenadeCount <= 0)
	{
		m_texColor = { 0.5f,0.5f,0.5f,0.7f };
	}
	else
	{
		m_texColor = { 1.0f,1.0f,1.0f,1.0f };
	}

	m_spGrenadeTexture->SubmitTexture(&renderer, m_transform.Pos.x, m_transform.Pos.y, m_transform.Scale.x, m_transform.Scale.y, m_texColor);
}

void ItemUI::Finalize()
{}

void ItemUI::DrawImGui()
{
	GameObject::DrawImGui();
}

void ItemUI::Deserialize(const nlohmann::json & jsonObj, Engine::Collision::CollisionManager & collisionManager)
{
	GameObject::Deserialize(jsonObj, collisionManager);
}

void ItemUI::Serialize(nlohmann::json & outJson) const
{
	GameObject::Serialize(outJson);
}

void ItemUI::SetGrenadeCount(uint32_t count)
{
	m_grenadeCount = count;

	if (m_pGrenadeCountText)
	{
		std::string countStr = "\xC3\x97" + std::to_string(m_grenadeCount);

		m_pGrenadeCountText->SetText(countStr);
	}
}
