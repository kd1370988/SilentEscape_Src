#include "EnemyAttackState.h"
#include "../../EnemyBase/EnemyBase.h"
#include "../Chase/EnemyChaseState.h"
#include "../AlertReturn/EnemyAlertReturnState.h"

#include "../../../Player/Player.h"

void EnemyAttackState::Enter(EnemyBase* enemy)
{
	m_timer = 0.0f;
	m_hasAttacked = false;

	enemy->ChangeAnimation(EnemyBase::AnimationType::Attack);
}

void EnemyAttackState::Update(EnemyBase * enemy)
{
	const float deltaTime = Engine::Core::Time::GetInstance().GetDeltaTime();

	m_timer += deltaTime;

	// 攻撃が当たるタイミング
	if (!m_hasAttacked && m_timer >= ATTACKTIME)
	{
		m_hasAttacked = true;

		const auto playerInfo = enemy->GetPlayerLastKnownInfo();
		const auto enemyPos   = enemy->GetPos();

		const auto toPlayer = playerInfo.Position - enemyPos;

		if(playerInfo.IsVisible && toPlayer.LengthSquared() <= ATTACK_RANGE * ATTACK_RANGE)
		{
			auto pPlayer = playerInfo.pPlayer;
			if (!pPlayer) return;

			if (pPlayer->GetObjectType() == GameObject::ObjectType::Player)
			{
				auto player = static_cast<Player*>(pPlayer);

				player->Deth();
			}

			enemy->ChangeState(std::make_unique<EnemyAlertReturnState>());
			return;
		}
		else
		{
			enemy->ChangeState(std::make_unique<EnemyChaseState>());
			return;
		}
	}


}

void EnemyAttackState::Exit(EnemyBase * enemy)
{}
