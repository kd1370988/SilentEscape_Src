#include "InteractionManager.h"
#include "../../Character/Player/Player.h"
#include "../../Item/Pickup/PickupItem.h"
#include "../UI/InteractionUI.h"

void InteractionManager::Term()
{
	m_currentTarget = nullptr;
	m_currentUI		= nullptr;
	m_player		= nullptr;
}

void InteractionManager::Update()
{
	// 前回のUIを隠す
	if (m_currentUI)
	{
		m_currentUI->Hide();
		m_currentUI = nullptr;
	}

	if (!m_player || !m_currentTarget) return;

	for (auto child : m_currentTarget->GetChildren())
	{
		if (child->GetObjectType() == GameObject::ObjectType::InteractionUI)
		{
			m_currentUI = static_cast<InteractionUI*>(child);
			break;
		}
	}

	if(m_currentUI)
	{
		m_currentUI->Show();
	}

	auto& keyboardTrack = Engine::Core::InputManager::GetInstance().GetKeyboardTracker();

	if (keyboardTrack.pressed.E)
	{
		if (m_currentTarget->GetObjectType() == GameObject::ObjectType::PickupItem)
		{
			auto& item = static_cast<PickupItem&>(*m_currentTarget);

			item.OnPickup(m_player);

			m_currentTarget = nullptr;
		}
	}
}