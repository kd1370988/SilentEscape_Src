#pragma once

// =================================
// Forward Declarations
// =================================
class EnemyBase;

// =================================
// EnemyStateBase
// =================================
class EnemyStateBase
{
public:

	virtual ~EnemyStateBase() = default;

	virtual void Enter(EnemyBase* enemy)	= 0;
	virtual void Update(EnemyBase* enemy)	= 0;
	virtual void Exit(EnemyBase* enemy)	= 0;

	virtual void DebugDraw(EnemyBase* enemy) {}

	virtual const std::string GetName() = 0;

protected:

	AudioSource m_stateSound;
};