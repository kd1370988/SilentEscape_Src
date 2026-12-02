#pragma once

// ==========================
// Includes
// ==========================
#include "../Base/EnemyStateBase.h"

class NavigationNode;

// ==========================
// EnemyAlertState Class
// ==========================
class EnemyAlertState : public EnemyStateBase
{
public:

	void Enter(EnemyBase* enemy) override;
	void Update(EnemyBase* enemy) override;
	void Exit(EnemyBase* enemy) override;

	void DebugDraw(EnemyBase* enemy) override;

	const std::string GetName() override
	{
		return "AlertState";
	}

private:

	void BuildPath(EnemyBase* enemy);
	void CheckPath(EnemyBase* enemy);

	static constexpr float NODE_REACH_DISTANCE = 0.5f;
	static constexpr float ALERT_SPEED		   = 4.0f;
	static constexpr float REPATH_INTERVAL	   = 5.0f;

	std::vector<NavigationNode*> m_path;

	size_t m_pathIndex = 0;

	float m_repathTimer = 0.0f;
};