#pragma once
#include "../Base/PlayerStateBase.h"

// ==========================
// PlayerSpawnState class
// ==========================
class PlayerSpawnState : public PlayerStateBase
{
public:
	void Enter(Player* player) override;
	void Update(Player* player) override;
	void Exit(Player* player) override;
};