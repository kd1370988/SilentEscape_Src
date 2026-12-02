#pragma once

// ==========================
// Includes
// ==========================
#include "../Base/EnemyStateBase.h"

// ==========================
// EnemyStunState Class
// ==========================
class EnemyStunState : public EnemyStateBase
{
public:

	EnemyStunState(float stunTime)
		:m_stunTime(stunTime)
	{
	}

	void Enter(EnemyBase* enemy) override;
	void Update(EnemyBase* enemy) override;
	void Exit(EnemyBase* enemy) override;

	const std::string GetName() override
	{
		return "StunState";
	}

private:

	float m_stunTime;
};