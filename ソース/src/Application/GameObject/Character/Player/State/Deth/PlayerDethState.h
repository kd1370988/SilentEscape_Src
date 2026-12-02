#pragma once

#include "../Base/PlayerStateBase.h"

// ==========================
// PlayerDethState Class
// ==========================
class PlayerDethState : public PlayerStateBase
{
public:

	void Enter(Player* player) override;
	void Update(Player* player) override;
	void Exit(Player* player) override;

private:

};