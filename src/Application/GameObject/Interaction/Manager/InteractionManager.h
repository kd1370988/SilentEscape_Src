#pragma once

class Player;
class InteractionUI;

// ==========================
// InteractionManager Class
// ==========================
class InteractionManager
{
public:

	void Term();

	void Update();

	void SetPlayer(Player* pPlayer)
	{
		m_player = pPlayer;
	}

	void SetCurrentTarget(GameObject* pTarget)
	{
		m_currentTarget = pTarget;
	}

	void ClearCurrentTarget(GameObject* pTarget)
	{
		if (m_currentTarget == pTarget)
		{
			m_currentTarget = nullptr;
		}
	}

private:

	Player* m_player = nullptr;

	GameObject*		m_currentTarget = nullptr;
	InteractionUI*	m_currentUI		= nullptr;
};