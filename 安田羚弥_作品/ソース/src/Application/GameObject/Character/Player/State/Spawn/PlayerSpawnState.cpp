#include "PlayerSpawnState.h"
#include "../../Player.h"

#include "../Idle/PlayerIdleState.h"

void PlayerSpawnState::Enter(Player* player)
{
	player->GetAnimator().Play("Idle", true);
}

void PlayerSpawnState::Update(Player* player)
{
	player->ChangeState(std::make_unique<PlayerIdleState>());
}

void PlayerSpawnState::Exit(Player* player)
{
}
