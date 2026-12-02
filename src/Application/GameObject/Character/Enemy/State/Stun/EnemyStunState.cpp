#include "EnemyStunState.h"
#include "../../EnemyBase/EnemyBase.h"

#include "../AlertReturn/EnemyAlertReturnState.h"

void EnemyStunState::Enter(EnemyBase* enemy)
{
	enemy->ChangeAnimation(EnemyBase::AnimationType::Stun);
}

void EnemyStunState::Update(EnemyBase * enemy)
{
	m_stunTime -= Engine::Core::Time::GetInstance().GetDeltaTime();

	if (m_stunTime <= 0.0f)
	{
		enemy->ChangeState(std::make_unique<EnemyAlertReturnState>());
		return;
	}
}

void EnemyStunState::Exit(EnemyBase * enemy)
{

}
