#include "EnemyChaseState.h"
#include "../../EnemyBase/EnemyBase.h"
#include "../AlertReturn/EnemyAlertReturnState.h"
#include "../Attack/EnemyAttackState.h"

void EnemyChaseState::Enter(EnemyBase* enemy)
{
	enemy->ChangeAnimation(EnemyBase::AnimationType::Run);
}

void EnemyChaseState::Update(EnemyBase * enemy)
{
	auto playerLastInfo = enemy->GetPlayerLastKnownInfo();

	if (!playerLastInfo.IsVisible)
	{
		enemy->ChangeState(std::make_unique<EnemyAlertReturnState>());
		return;
	}

	const auto enemyPos		= enemy->GetPos();
	const auto targetDir	= playerLastInfo.Position - enemyPos;

	const float distancceSq = targetDir.LengthSquared();

	if (distancceSq <= ATTACKRANGE * ATTACKRANGE)
	{
		enemy->ChangeState(std::make_unique<EnemyAttackState>());
		return;
	}

	auto moveDir = targetDir;
	moveDir.Normalize();

	const float deltaTime = Engine::Core::Time::GetInstance().GetDeltaTime();

	// 移動
	enemy->Move(targetDir * CHASESPEED * deltaTime);

	// 移動方向へ回転
	enemy->RotateTo(targetDir);
}

void EnemyChaseState::Exit(EnemyBase * enemy)
{}
