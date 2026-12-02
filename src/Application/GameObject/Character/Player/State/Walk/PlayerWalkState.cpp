#include "PlayerWalkState.h"
#include "../../Player.h"

#include "../Idle/PlayerIdleState.h"
#include "../Run/PlayerRunState.h"
#include "../Sneak/PlayerSneakState.h"

void PlayerWalkState::Enter(Player* player)
{
	player->GetAnimator().CrossFade("Walk", 0.2f, true);

	m_stateSound.Init("Assets/Sound/SE/Footstep-slow.wav");
	m_stateSound.SetVolume(0.8f,0.2f);
	m_stateSound.Update3D(player->GetPos(), DirectX::SimpleMath::Vector3::Up);
	m_stateSound.Play(true, AudioSource::SoundType::Footstep);
	player->PlaySoundVolume(0.5f);
}

void PlayerWalkState::Update(Player* player)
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

	if (player->IsDashPressed())
	{
		player->ChangeState(std::make_unique<PlayerRunState>());
		return;
	}

	if (player->IsSneakPressed())
	{
		player->ChangeState(std::make_unique<PlayerSneakState>());
		return;
	}

	// 移動処理
	player->Move(moveDir * WALKSPEED * Engine::Core::Time::GetInstance().GetDeltaTime());
	player->RotateTo(moveDir);
}

void PlayerWalkState::Exit(Player* player)
{
	m_stateSound.Stop();
}
