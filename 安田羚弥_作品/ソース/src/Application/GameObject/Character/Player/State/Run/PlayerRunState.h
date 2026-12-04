#pragma once
#include "../Base/PlayerStateBase.h"

// ==========================
// PlayerRunState Class
// ==========================
class PlayerRunState : public PlayerStateBase
{
public:
	void Enter(Player* player) override;
	void Update(Player* player) override;
	void Exit(Player* player) override;

private:

	static constexpr float RUN_SPEED = 7.0f;
};