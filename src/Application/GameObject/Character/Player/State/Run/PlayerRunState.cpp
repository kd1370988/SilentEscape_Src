#include "PlayerRunState.h"
#include "../../Player.h"

#include "../Idle/PlayerIdleState.h"
#include "../Walk/PlayerWalkState.h"
#include "../Sneak/PlayerSneakState.h"

void PlayerRunState::Enter(Player* player)
{
	player->GetAnimator().CrossFade("Run", 0.15f, true);

	m_stateSound.Init("Assets/Sound/SE/Footstep-middle.wav");
	m_stateSound.SetVolume(0.8f,0.4f);
	m_stateSound.Update3D(player->GetPos(), DirectX::SimpleMath::Vector3::Up);
	m_stateSound.Play(true,AudioSource::SoundType::Footstep);
	player->PlaySoundVolume(0.8f);
}

void PlayerRunState::Update(Player* player)
{
	const auto& moveDir = player->GetMoveDir();

	// サウンド更新
	m_stateSound.Update3D(player->GetPos(), DirectX::SimpleMath::Vector3::Up);

	if (moveDir.LengthSquared() == 0.0f)
	{
		player->ChangeState(std::make_unique<PlayerIdleState>());
		return;
	}

	if (!player->IsDashPressed())
	{
		player->ChangeState(std::make_unique<PlayerWalkState>());
		return;
	}

	if (player->IsSneakPressed())
	{
		player->ChangeState(std::make_unique<PlayerSneakState>());
		return;
	}

	player->Move(moveDir * RUN_SPEED * Engine::Core::Time::GetInstance().GetDeltaTime());
	player->RotateTo(moveDir);
}

void PlayerRunState::Exit(Player* player)
{
	m_stateSound.Stop();
}
