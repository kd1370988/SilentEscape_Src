#pragma once
#include "../EnemyBase/EnemyBase.h"

// ==========================
// WalkerEnemy Class
// ==========================
class WalkerEnemy : public EnemyBase
{
public:

	GENERATE_CLASS_TYPE(WalkerEnemy)

	WalkerEnemy();
	~WalkerEnemy();

	void CollectResources(ResourceCollector& collector) override;
	void Init() override ;
	void InitAfterLoad() override;
	void PreUpdate() override;
	void Update() override;
	void PostUpdate() override;
	void Submit()override;
	void Finalize() override;
	void DrawImGui()override;

	void OnCollision(Engine::Collision::Collider& self, Engine::Collision::Collider& other) override;
	void OnTriggerStay(Engine::Collision::Collider& self, Engine::Collision::Collider& other) override;
	void OnTriggerExit(Engine::Collision::Collider& self, Engine::Collision::Collider& other) override;

	void ChangeAnimation(AnimationType type);

private:
};