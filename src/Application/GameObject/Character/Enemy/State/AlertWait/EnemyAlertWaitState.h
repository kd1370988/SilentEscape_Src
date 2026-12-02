#pragma once

// ==========================
// Includes
// ==========================
#include "../Base/EnemyStateBase.h"

// ==========================
// EnemyAlertWaitState Class
// ==========================
class EnemyAlertWaitState : public EnemyStateBase
{
public:

	void Enter(EnemyBase* enemy) override;
	void Update(EnemyBase* enemy) override;
	void Exit(EnemyBase* enemy) override;

	const std::string GetName() override
	{
		return "AlertWaitState";
	}

private:

	static constexpr float ALERT_WAIT_TIME = 4.0f;

	float m_waitTimer = 0.0f;
};