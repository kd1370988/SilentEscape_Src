#include "PlayerSneakState.h"
#include "../../Player.h"

#include "../Idle/PlayerIdleState.h"
#include "../Walk/PlayerWalkState.h"
#include "../Run/PlayerRunState.h"

void PlayerSneakState::Enter(Player* player)
{
	player->GetAnimator().CrossFade("Sneaking", 0.5f, true);
	player->GetAnimator().SetPlaybackSpeed(3.0f);

	m_stateSound.Init("Assets/Sound/SE/Footstep-veryslow.wav");
	m_stateSound.SetVolume(0.8f,0.01f);
	m_stateSound.Update3D(player->GetPos(), DirectX::SimpleMath::Vector3::Up);
	m_stateSound.Play(true, AudioSource::SoundType::UI);
	player->PlaySoundVolume(0.2f);
}

void PlayerSneakState::Update(Player * player)
{
	const auto& moveDir = player->GetMoveDir();

	// サウンド更新
	m_stateSound.Update3D(player->GetPos(), DirectX::SimpleMath::Vector3::Up);

	// ステイト変更処理
	if (moveDir.LengthSquared() == 0.0f)
	{
		player->ChangeState(std::make_unique<PlayerIdleState>());
		return;
	}

	if (!player->IsSneakPressed())
	{
		player->ChangeState(std::make_unique<PlayerWalkState>());
		return;
	}

	if (player->IsDashPressed())
	{
		player->ChangeState(std::make_unique<PlayerRunState>());
		return;
	}

	// 移動処理
	player->Move(moveDir * SNEAKSPEED * Engine::Core::Time::GetInstance().GetDeltaTime());
	player->RotateTo(moveDir);
}

void PlayerSneakState::Exit(Player * player)
{
	player->GetAnimator().SetPlaybackSpeed(1.0f);
	m_stateSound.Stop();
}
