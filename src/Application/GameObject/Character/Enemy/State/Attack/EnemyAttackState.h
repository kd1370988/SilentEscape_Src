#pragma once

// ==========================
// Includes
// ==========================
#include "../Base/EnemyStateBase.h"

// ==========================
// EnemyAttackState Class
// ==========================
class EnemyAttackState : public EnemyStateBase
{
public:

	void Enter(EnemyBase* enemy) override;
	void Update(EnemyBase* enemy) override;
	void Exit(EnemyBase* enemy) override;

	const std::string GetName() override
	{
		return "AttackState";
	}

private:

	static constexpr float ATTACK_RANGE = 5.0f;
	static constexpr float ATTACKTIME   = 0.8f;

	float m_timer		= 0.0f;
	bool  m_hasAttacked = false;


};