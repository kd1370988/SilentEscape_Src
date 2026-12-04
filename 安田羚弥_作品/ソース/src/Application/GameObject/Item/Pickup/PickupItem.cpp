#include "PickupItem.h"

PickupItem::PickupItem()
{}

PickupItem::~PickupItem()
{}

void PickupItem::Submit()
{
	if (!m_spModel || !m_isActive)return;
	GameObject::Submit();
	auto& renderer = App::GetInstance().GetRenderer();
	m_spModel->SubmitModel(m_worldMatrix, m_queueType, m_mobility, &renderer, m_guid);
}

void PickupItem::DrawImGui()
{
	GameObject::DrawImGui();

	if (m_spModel)
	{
		auto* pMatManager = App::GetInstance().GetRenderer().GetMaterialManager();
		if (pMatManager)
		{
			ImGui::Spacing();

			m_spModel->DrawImGui(*pMatManager, "PickupItem_Model");
		}
	}
}

void PickupItem::Deserialize(const nlohmann::json& jsonObj, Engine::Collision::CollisionManager& collisionManager)
{
	GameObject::Deserialize(jsonObj,collisionManager);
}

void PickupItem::Serialize(nlohmann::json & outJson) const
{
	GameObject::Serialize(outJson);
}

void PickupItem::OnPickup(Player* player)
{
	Destroy();
}
