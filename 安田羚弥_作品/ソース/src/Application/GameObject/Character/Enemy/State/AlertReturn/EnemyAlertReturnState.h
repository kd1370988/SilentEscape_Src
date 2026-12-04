#pragma once

// ==========================
// Includes
// ==========================
#include "../Base/EnemyStateBase.h"

class NavigationNode;

// ==========================
// EnemyAlertReturnState Class
// ==========================
class EnemyAlertReturnState : public EnemyStateBase
{
public:

	void Enter(EnemyBase* enemy) override;
	void Update(EnemyBase* enemy) override;
	void Exit(EnemyBase* enemy) override;

	void DebugDraw(EnemyBase* enemy) override;

	const std::string GetName() override
	{
		return "AlertReturnState";
	}

private:

	void BuildPath(EnemyBase* enemy);
	void CheckPath(EnemyBase* enemy);

	static constexpr float NODE_REACH_DISTANCE = 0.5f;
	static constexpr float ALERT_RETURN_SPEED  = 2.0f;

	std::vector<NavigationNode*> m_path;

	size_t m_pathIndex = 0;
};