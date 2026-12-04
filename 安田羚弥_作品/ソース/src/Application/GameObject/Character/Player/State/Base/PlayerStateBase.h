#pragma once

// =================================
// Forward Declarations
// =================================
class Player;

// =================================
// PlayerStateBase
// =================================
class PlayerStateBase
{
public:

	virtual ~PlayerStateBase() = default;

	virtual void Enter(Player* player) = 0;
	virtual void Update(Player* player) = 0;
	virtual void Exit(Player* player) = 0;

protected:

	AudioSource m_stateSound;
};