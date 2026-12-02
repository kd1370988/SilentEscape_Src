#pragma once
#include "../Base/PlayerStateBase.h"

// ==========================
// PlayerIdleState class
// ==========================
class PlayerIdleState : public PlayerStateBase
{
public:
	void Enter(Player* player) override;
	void Update(Player* player) override;
	void Exit(Player* player) override;
};