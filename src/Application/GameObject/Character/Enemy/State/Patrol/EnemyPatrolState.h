#pragma once

// ==========================
// Includes
// ==========================
#include "../Base/EnemyStateBase.h"

// ==========================
// EnemyPatrolState Class
// ==========================
class EnemyPatrolState : public EnemyStateBase
{
public:

	void Enter(EnemyBase* enemy) override;
	void Update(EnemyBase* enemy) override;
	void Exit(EnemyBase* enemy) override;

	const std::string GetName() override
	{
		return "PatrolState";
	}

private:

	static constexpr float ARRIVAL_DISTANCE = 0.1f;
	static constexpr float PATROLSPEED		= 2.0f;

};