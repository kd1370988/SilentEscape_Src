#include "EnemyPatrolState.h"
#include "../../EnemyBase/EnemyBase.h"
#include "../Alert/EnemyAlertState.h"
#include "../../../../PatrolRoute/PatrolRoute.h"
#include "../Chase/EnemyChaseState.h"

void EnemyPatrolState::Enter(EnemyBase* enemy)
{
	enemy->ChangeAnimation(EnemyBase::AnimationType::Walk);
}

void EnemyPatrolState::Update(EnemyBase * enemy)
{
	// ステイト移行処理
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

	// パトロール処理
	auto* patrolRoute = enemy->GetPatrolRoute();

	if (!patrolRoute) return;

	const auto& points = patrolRoute->GetPatrolPoints();

	if (points.empty()) return;

	size_t currentIndex = enemy->GetCurrentPatrolPointIndex();

	if (currentIndex >= points.size())
	{
		currentIndex = 0;
	}

	// 現在向かっているポイント
	const auto& targetPos = points[currentIndex];

	DirectX::SimpleMath::Vector3 direction = targetPos - enemy->GetPos();

	const float distance = direction.Length();

	// 到着した
	if (distance <= ARRIVAL_DISTANCE)
	{
		patrolRoute->GetNextPatrolPoint(enemy->GetCurrentPatrolPointIndex(), enemy->GetPatrolReverse());

		return;
	}

	direction.Normalize();

	const float deltaTime = Engine::Core::Time::GetInstance().GetDeltaTime();

	// 移動
	enemy->Move(direction * PATROLSPEED * deltaTime);

	// 移動方向へ回転
	enemy->RotateTo(direction);
}

void EnemyPatrolState::Exit(EnemyBase * enemy)
{}
