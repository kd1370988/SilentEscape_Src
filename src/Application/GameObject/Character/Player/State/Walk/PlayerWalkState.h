#pragma once

#include "../Base/PlayerStateBase.h"

// ==========================
// PlayerWalkState Class
// ==========================
class PlayerWalkState : public PlayerStateBase
{
public:
	void Enter(Player* player) override;
	void Update(Player* player) override;
	void Exit(Player* player) override;

private:

	static constexpr float WALKSPEED = 1.8f;
};