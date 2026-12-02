#pragma once

#include "../AudioObjectBase/AudioObjectBase.h"

class StunGrenade : public AudioObjectBase
{
public:

	GENERATE_CLASS_TYPE(StunGrenade)

	StunGrenade();
	~StunGrenade();

	void CollectResources(ResourceCollector& collector) override;
	void Init() override;
	void PreUpdate() override;
	void Update() override;
	void PostUpdate() override;
	void Submit() override;
	void Finalize() override;

	void DrawImGui() override;

	void OnTriggerEnter(Engine::Collision::Collider& self, Engine::Collision::Collider& other) override;
	void OnTriggerExit(Engine::Collision::Collider& self, Engine::Collision::Collider& other) override;

	void Throw(const DirectX::SimpleMath::Vector3& velocity)
	{
		m_velocity		= velocity;
		m_hasLanded		= false;
		m_hasDetonated	= false;
		m_soundTimer	= 0.0f;
	}

private:

	void OnLanded();
	void Detonate();

	static constexpr float FUSE_TIME		 = 3.0f;
	static constexpr float STUN_DURATION	 = 30.0f;
	static constexpr float MIN_STUN_DURATION = 0.5f;
	static constexpr float STUN_RADIUS		 = 2.5f;

	static constexpr float BOUNCE_DAMPING	= 0.5f;
	static constexpr float RESTITUTION		= 0.4f;
	static constexpr float GRAVITY			= 9.8f;

	DirectX::SimpleMath::Vector3 m_velocity = {};
	float m_soundTimer = 0.0f;

	Effekseer::Handle		m_stunEffectHandle = 0;
	std::shared_ptr<Effect>	m_stunEffect;

	bool m_hasLanded = false;
	bool m_hasDetonated = false;

	std::vector<EnemyBase*> m_stunTargets;
};