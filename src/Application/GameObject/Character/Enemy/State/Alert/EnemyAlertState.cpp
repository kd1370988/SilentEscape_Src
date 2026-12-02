#include "EnemyAlertState.h"
#include "../../EnemyBase/EnemyBase.h"
#include "../../../../Navigation/Manager/NavigationManager.h"
#include "../../../../Navigation/Node/NavigationNode.h"

#include "../AlertWait/EnemyAlertWaitState.h"
#include "../Chase/EnemyChaseState.h"

void EnemyAlertState::Enter(EnemyBase* enemy)
{
	m_path.clear();
	m_pathIndex = 0;

	BuildPath(enemy);
	CheckPath(enemy);

	enemy->ChangeAnimation(EnemyBase::AnimationType::Walk);
}

void EnemyAlertState::Update(EnemyBase * enemy)
{
	auto playerLastInfo = enemy->GetPlayerLastKnownInfo();

	if (playerLastInfo.IsVisible)
	{
		enemy->ChangeState(std::make_unique<EnemyChaseState>());
		return;
	}

	auto deltaTime = Engine::Core::Time::GetInstance().GetDeltaTime();

	m_repathTimer += deltaTime;
	if (m_repathTimer >= REPATH_INTERVAL)
	{
		if (enemy->CheckHearingStimulus())
		{
			enemy->ChangeState(std::make_unique<EnemyAlertState>());
			return;
		}
	}

	const auto enemyPos = enemy->GetPos();

	// A*経路を移動
	if (m_pathIndex < m_path.size())
	{

		auto* targetNode = m_path[m_pathIndex];

		if (!targetNode)
		{
			++m_pathIndex;
			return;
		}

		const auto targetPos = targetNode->GetPos();

		auto targetDir = targetPos - enemyPos;

		// Nodeに到達したか
		if (targetDir.LengthSquared() <= NODE_REACH_DISTANCE * NODE_REACH_DISTANCE)
		{
			++m_pathIndex;

			// 最後のNodeまで到達
			if (m_pathIndex >= m_path.size())
			{
				++m_pathIndex;
				return;
			}

			return;
		}

		// 移動方向
		targetDir.Normalize();

		// 移動
		enemy->Move(targetDir * ALERT_SPEED * deltaTime);
		enemy->RotateTo(targetDir);

		return;
	}

	// 最後のNode到着後音の発生位置に移動
	const auto alertPos = enemy->GetAlertPos();

	auto targetDir = alertPos - enemyPos;

	// 警戒地点に到着
	if (targetDir.LengthSquared() <= NODE_REACH_DISTANCE * NODE_REACH_DISTANCE)
	{
		enemy->ChangeState(std::make_unique<EnemyAlertWaitState>());
		return;
	}

	targetDir.Normalize();

	enemy->Move(targetDir * ALERT_SPEED * deltaTime);
	enemy->RotateTo(targetDir);
}

void EnemyAlertState::Exit(EnemyBase* enemy)
{}

void EnemyAlertState::DebugDraw(EnemyBase * enemy)
{
	if (!enemy->GetIsDebug()) return;
	if (m_path.empty()) return;

	auto& renderer = App::GetInstance().GetRenderer();

	renderer.AddLine(enemy->GetPos(), m_path[0]->GetPos(), DirectX::SimpleMath::Color(1.0f, 0.5f, 0.0f, 1.0f));
	for (size_t i = 0; i + 1 < m_path.size(); ++i)
	{
		auto* current	= m_path[i];
		auto* next		= m_path[i + 1];

		if (!current || !next) continue;

		renderer.AddLine(current->GetPos(), next->GetPos(), DirectX::SimpleMath::Color(1.0f, 0.5f, 0.0f, 1.0f));
	}
	renderer.AddLine(m_path[m_path.size()-1]->GetPos(), enemy->GetAlertPos(), DirectX::SimpleMath::Color(1.0f, 0.5f, 0.0f, 1.0f));
}

void EnemyAlertState::BuildPath(EnemyBase * enemy)
{
	m_path.clear();
	m_pathIndex = 0;

	auto* navigationManager = enemy->GetNavigationManager();
	if (!navigationManager) return;

	// 警戒する目的地
	auto targetPos = enemy->GetAlertPos();

	auto* start = navigationManager->FindNearestNode(enemy->GetPos());
	auto* goal  = navigationManager->FindNearestNode(targetPos);

	if (!start || !goal) return;

	m_path = navigationManager->FindPathAster(start, goal);
}

void EnemyAlertState::CheckPath(EnemyBase* enemy)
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
	else
	{
		// Nodeが1つしかない場合は、警戒地点までの直線上に障害物があるかを確認
		if (m_path.size() == 1)
		{
			DirectX::SimpleMath::Vector3 rayOrigin = enemy->GetPos();
			rayOrigin.y += 0.4f;

			DirectX::SimpleMath::Vector3 targetPos = enemy->GetAlertPos();
			targetPos.y += 0.4f;

			DirectX::SimpleMath::Vector3 toTarget = targetPos - rayOrigin;

			float distance = toTarget.Length();

			if (distance > 0.001f)
			{
				DirectX::SimpleMath::Vector3 rayDir = toTarget / distance;

				auto collisionLayer = Engine::Collision::Layer::Ground;

				auto hit = App::GetInstance().GetSceneManager().GetCollisionManager().Raycast(rayOrigin, rayDir, distance, collisionLayer);

				if (!hit.IsHit)
				{
					// 障害物がない場合は直接警戒地点に向かう
					m_pathIndex = 1;
				}
			}
		}
	}
}
