#pragma once

#include "../Base/PlayerStateBase.h"

// ==========================
// PlayerSneakState Class
// ==========================
class PlayerSneakState : public PlayerStateBase
{
public:

	void Enter(Player* player) override;
	void Update(Player* player) override;
	void Exit(Player* player) override;

private:

	static constexpr float SNEAKSPEED = 1.5f;
};