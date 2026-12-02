#include "EnemyAlertReturnState.h"
#include "../../EnemyBase/EnemyBase.h"
#include "../../../../Navigation/Manager/NavigationManager.h"
#include "../../../../Navigation/Node/NavigationNode.h"
#include "../../../../PatrolRoute/PatrolRoute.h"

#include "../Patrol/EnemyPatrolState.h"
#include "../Alert/EnemyAlertState.h"

void EnemyAlertReturnState::Enter(EnemyBase* enemy)
{
	BuildPath(enemy);
	CheckPath(enemy);

	enemy->ChangeAnimation(EnemyBase::AnimationType::Walk);
}

void EnemyAlertReturnState::Update(EnemyBase * enemy)
{
	if (enemy->CheckHearingStimulus())
	{
		enemy->ChangeState(std::make_unique<EnemyAlertState>());
		return;
	}

	if (m_pathIndex < m_path.size())
	{
		auto* targetNode = m_path[m_pathIndex];

		if (!targetNode)
		{
			++m_pathIndex;
			return;
		}

		auto targetDir = targetNode->GetPos() - enemy->GetPos();

		if (targetDir.LengthSquared() <= NODE_REACH_DISTANCE * NODE_REACH_DISTANCE)
		{
			++m_pathIndex;
			return;
		}

		targetDir.Normalize();

		const float deltaTime = Engine::Core::Time::GetInstance().GetDeltaTime();

		enemy->Move(targetDir * ALERT_RETURN_SPEED * deltaTime);
		enemy->RotateTo(targetDir);

		return;
	}

	// A*終了
	auto* patrolRoute = enemy->GetPatrolRoute();

	if (!patrolRoute)
	{
		enemy->ChangeState(std::make_unique<EnemyPatrolState>());
		return;
	}

	const auto& points = patrolRoute->GetPatrolPoints();

	if (points.empty())
	{
		enemy->ChangeState(std::make_unique<EnemyPatrolState>());
		return;
	}

	size_t index = enemy->GetCurrentPatrolPointIndex();

	if (index >= points.size())
	{
		enemy->ChangeState(std::make_unique<EnemyPatrolState>());
		return;
	}

	// 巡回ポイントへ移動
	auto targetDir = points[index] - enemy->GetPos();

	if (targetDir.LengthSquared() <= NODE_REACH_DISTANCE * NODE_REACH_DISTANCE)
	{
		// 巡回ルートに復帰
		enemy->ChangeState(std::make_unique<EnemyPatrolState>());
		return;
	}

	targetDir.Normalize();

	const float deltaTime = Engine::Core::Time::GetInstance().GetDeltaTime();

	enemy->Move(targetDir * ALERT_RETURN_SPEED * deltaTime);
	enemy->RotateTo(targetDir);
}

void EnemyAlertReturnState::Exit(EnemyBase * enemy)
{}

void EnemyAlertReturnState::DebugDraw(EnemyBase * enemy)
{}

void EnemyAlertReturnState::BuildPath(EnemyBase * enemy)
{
	m_path.clear();
	m_pathIndex = 0;

	auto* navigationManager = enemy->GetNavigationManager();
	if (!navigationManager) return;

	auto* patrolRoute = enemy->GetPatrolRoute();
	if (!patrolRoute) return;

	const auto& points = patrolRoute->GetPatrolPoints();
	if (points.empty()) return;

	size_t patrolIndex = enemy->GetCurrentPatrolPointIndex() - 1;

	if (patrolIndex >= points.size())
	{
		patrolIndex = 0;
		enemy->GetCurrentPatrolPointIndex() = 0;
	}

	// StartとGoalを計算
	auto* start = navigationManager->FindNearestNode(enemy->GetPos());
	auto* goal  = navigationManager->FindNearestNode(points[patrolIndex]);

	if (!start || !goal) return;

	m_path = navigationManager->FindPathAster(start, goal);
}

void EnemyAlertReturnState::CheckPath(EnemyBase* enemy)
{
	// 最初のNodeに到達している場合は次のNodeへ
	if (m_path.size() >= 2)
	{
		const auto enemyPos = enemy->GetPos();

		const auto firstNodePos  = m_path[0]->GetPos();
		const auto secondNodePos = m_path[1]->GetPos();

		const auto firstToSecondDir = secondNodePos - firstNodePos;
		const auto firstToEnemyDir  = enemyPos - firstNodePos;

		// 線分上のどの位置にいるかを計算
		const float segmentLengthSq = firstToSecondDir.LengthSquared();

		if (segmentLengthSq > 0.001f)
		{
			float t = firstToEnemyDir.Dot(firstToSecondDir) / segmentLengthSq;

			// Start～次のNodeの間にいる
			if (t >= 0.0f && t <= 1.0f)
			{
				m_pathIndex = 1;

				DirectX::SimpleMath::Vector3 rayOrigin = enemyPos;
				rayOrigin.y += 0.4f;

				DirectX::SimpleMath::Vector3 targetPos = secondNodePos;
				targetPos.y += 0.4f;

				DirectX::SimpleMath::Vector3 toTarget = targetPos - rayOrigin;

				float distance = toTarget.Length();

				if (distance > 0.001f)
				{
					DirectX::SimpleMath::Vector3 rayDir = toTarget / distance;

					auto collisionLayer = Engine::Collision::Layer::Ground;

					auto hit = App::GetInstance().GetSceneManager().GetCollisionManager().Raycast(rayOrigin, rayDir, distance, collisionLayer);

					if (hit.IsHit)
					{
						// 障害物がある場合は最初のNodeに戻る
						m_pathIndex = 0;
					}
				}
			}
		}
	}
}
