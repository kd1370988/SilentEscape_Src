#include "PlayerIdleState.h"
#include "../../Player.h"

#include "../Run/PlayerRunState.h"
#include "../Sneak/PlayerSneakState.h"
#include "../Walk/PlayerWalkState.h"

void PlayerIdleState::Enter(Player* player)
{
	player->GetAnimator().CrossFade("Idle",0.2f, true);
	player->PlaySoundVolume(0.0f);
}

void PlayerIdleState::Update(Player* player)
{
	const auto& moveDir = player->GetMoveDir();

	if (moveDir.LengthSquared() > 0.0f)
	{
		if (player->IsDashPressed())
		{
			player->ChangeState(std::make_unique<PlayerRunState>());
		}
		else if (player->IsSneakPressed())
		{
			player->ChangeState(std::make_unique<PlayerSneakState>());
		}
		else
		{
			player->ChangeState(std::make_unique<PlayerWalkState>());
		}

		return;
	}
}

void PlayerIdleState::Exit(Player* player)
{
}
