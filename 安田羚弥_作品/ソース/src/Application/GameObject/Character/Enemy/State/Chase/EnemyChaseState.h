#pragma once

// ==========================
// Includes
// ==========================
#include "../Base/EnemyStateBase.h"

class NavigationNode;

// ==========================
// EnemyChaseState Class
// ==========================
class EnemyChaseState : public EnemyStateBase
{
public:

	void Enter(EnemyBase* enemy) override;
	void Update(EnemyBase* enemy) override;
	void Exit(EnemyBase* enemy) override;

	const std::string GetName() override
	{
		return "ChaseState";
	}

private:

	static constexpr float NODE_REACH_DISTANCE = 0.5f;
	static constexpr float CHASESPEED		   = 8.0f;
	static constexpr float ATTACKRANGE		   = 5.0f;
};