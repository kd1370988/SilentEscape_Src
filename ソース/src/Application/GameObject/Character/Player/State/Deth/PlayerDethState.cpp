#include "PlayerDethState.h"
#include "../../Player.h"

void PlayerDethState::Enter(Player* player)
{
	player->GetAnimator().CrossFade("Deth", 0.2f, false);
	player->GetAnimator().SetPlaybackSpeed(2.0f);
}

void PlayerDethState::Update(Player * player)
{
	if (player->GetAnimator().IsFinished())
	{
		App::GetInstance().GetSceneManager().StartLoadingScene(SceneManager::SceneType::GameOver);
	}
}

void PlayerDethState::Exit(Player * player)
{
}
