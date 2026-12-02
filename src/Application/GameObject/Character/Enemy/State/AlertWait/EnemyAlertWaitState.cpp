#include "EnemyAlertWaitState.h"
#include "../../EnemyBase/EnemyBase.h"

#include "../Chase/EnemyChaseState.h"
#include "../Alert/EnemyAlertState.h"
#include "../AlertReturn/EnemyAlertReturnState.h"

void EnemyAlertWaitState::Enter(EnemyBase* enemy)
{
	m_waitTimer = 0.0f;

	enemy->ChangeAnimation(EnemyBase::AnimationType::Alert);
}

void EnemyAlertWaitState::Update(EnemyBase * enemy)
{
	auto playerLastInfo = enemy->GetPlayerLastKnownInfo();

	if (playerLastInfo.IsVisible)
	{
		enemy->ChangeState(std::make_unique<EnemyChaseState>());
		return;
	}

	if (enemy->CheckHearingStimulus())
	{
		enemy->ChangeState(std::make_unique<EnemyAlertState>());
		return;
	}

	auto deltaTime = Engine::Core::Time::GetInstance().GetDeltaTime();

	m_waitTimer += deltaTime;
	if (m_waitTimer >= ALERT_WAIT_TIME)
	{
		enemy->ChangeState(std::make_unique<EnemyAlertReturnState>());

	}
}

void EnemyAlertWaitState::Exit(EnemyBase * enemy)
{}
