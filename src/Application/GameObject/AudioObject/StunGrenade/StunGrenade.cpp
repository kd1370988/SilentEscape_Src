#include "StunGrenade.h"

#include "../../Character/Enemy/EnemyBase/EnemyBase.h"

REGISTER_GAMEOBJECT(StunGrenade)

StunGrenade::StunGrenade()
{}

StunGrenade::~StunGrenade()
{}

void StunGrenade::CollectResources(ResourceCollector & collector)
{
	collector.AddModel("Assets/Models/Item/StunGrenade/StunGrenade.glb");
}

void StunGrenade::Init()
{
	m_spModel = App::GetInstance().GetResourceManager().GetModelManager().LoadModel("Assets/Models/Item/StunGrenade/StunGrenade.glb");

	m_transform.Scale = { 0.1f,0.1f,0.1f };

	AddSound("Fuse", "Assets/Sound/SE/alarm-urgent.mp3",true,true,false,AudioSource::SoundType::StunGrenade);
	//AddSound("Detonate", "Assets/Sound/stun-explosion.wav",true,true,false,AudioSource::SoundType::StunGrenade);

	auto stunCollider = std::make_unique<Engine::Collision::SphereCollider>(*this, Engine::Collision::CollisionState::Trigger, Engine::Collision::Layer::Item, STUN_RADIUS);
	App::GetInstance().GetSceneManager().GetCollisionManager().Add(stunCollider.get());
	AddCollider(std::move(stunCollider));

	m_stunEffect = App::GetInstance().GetResourceManager().GetEffectManager().LoadEffect("Assets/Effects/StunEffect.efk");

	UpdateMatrix();
}

void StunGrenade::PreUpdate()
{}

void StunGrenade::Update()
{
	AudioObjectBase::Update();

	const float deltaTime = Engine::Core::Time::GetInstance().GetDeltaTime();

	m_soundTimer += deltaTime;

	// もしグレネードが壁などに当たらなかった場合に消す
	if (m_soundTimer >= 10.0f)
	{
		Destroy();
	}

	if (m_hasDetonated || !m_hasLanded) return;


	if (m_soundTimer >= FUSE_TIME)
	{
		Detonate();
	}
}

void StunGrenade::PostUpdate()
{
	const float deltaTime = Engine::Core::Time::GetInstance().GetDeltaTime();

	m_velocity.y -= GRAVITY * deltaTime;

	const auto currentPos = GetPos();
	const auto nextPos	  = currentPos + m_velocity * deltaTime;

	const auto  move		 = nextPos - currentPos;
	const float moveDistance = move.Length();

	if (moveDistance > 0.001f)
	{
		const auto rayDir = move / moveDistance;

		const auto hit = App::GetInstance().GetSceneManager().GetCollisionManager().Raycast(
			currentPos,
			rayDir,
			moveDistance,
			Engine::Collision::Layer::Ground
		);

		if (hit.IsHit)
		{
			SetPos(hit.HitPoint + hit.Normal * 0.01f);

			// 当たった時に起動する（初回時のみ）
			OnLanded();

			const float velocityAlongNormal = m_velocity.Dot(hit.Normal);

			if (velocityAlongNormal < 0.0f)
			{
				m_velocity -= (1.0f + RESTITUTION) * velocityAlongNormal * hit.Normal;

				m_velocity *= BOUNCE_DAMPING;

				// 速度が小さくなったら止める
				if (m_velocity.LengthSquared() < 0.01f)
				{
					m_velocity = DirectX::SimpleMath::Vector3::Zero;
				}
			}
			
			return;
		}
	}

	SetPos(nextPos);
}

void StunGrenade::Submit()
{
	if (!m_isActive) return;
	AudioObjectBase::Submit();

	if (m_spModel)
	{
		auto& renderer = App::GetInstance().GetRenderer();
		m_spModel->SubmitModel(m_worldMatrix, m_queueType, m_mobility, &renderer, m_guid);
	}
}

void StunGrenade::Finalize()
{
	AudioObjectBase::Finalize();
}

void StunGrenade::DrawImGui()
{
	AudioObjectBase::DrawImGui();
}

void StunGrenade::OnTriggerEnter(Engine::Collision::Collider& self, Engine::Collision::Collider& other)
{
	// コライダーのオーナーが敵がどうか
	if (other.GetOwner().GetObjectType() != GameObject::ObjectType::Enemy) return;

	auto* enemy = static_cast<EnemyBase*>(&other.GetOwner());

	// 重複登録を防ぐ
	auto it = std::find(m_stunTargets.begin(), m_stunTargets.end(), enemy);

	if(it == m_stunTargets.end())
	{
		m_stunTargets.push_back(enemy);
	}
}

void StunGrenade::OnTriggerExit(Engine::Collision::Collider & self, Engine::Collision::Collider & other)
{
	// コライダーのオーナーが敵がどうか
	if (other.GetOwner().GetObjectType() != GameObject::ObjectType::Enemy) return;

	auto* enemy = static_cast<EnemyBase*>(&other.GetOwner());

	//std::erase(m_stunTargets, enemy);
}

void StunGrenade::OnLanded()
{
	if (m_hasLanded) return;

	m_hasLanded  = true;
	m_soundTimer = 0.0f;

	Play("Fuse");
}

void StunGrenade::Detonate()
{
	if (m_hasDetonated) return;

	Stop("Fuse");
	//Play("Detonate");

	if(m_stunEffect)
	{
		auto& effectManager = App::GetInstance().GetResourceManager().GetEffectManager();

		// すでに再生中のエフェクトがある場合は停止
		if (effectManager.Exists(m_stunEffectHandle))
		{
			effectManager.Stop(m_stunEffectHandle);
		}

		auto worldMat = GetWorldMatrix();

		m_stunEffectHandle = effectManager.Play(m_stunEffect, {m_transform.Pos.x,m_transform.Pos.y, m_transform.Pos.z});
	}

	m_hasDetonated = true;

	const auto grenadePos = GetPos();

	for (auto* enemy : m_stunTargets)
	{
		if (enemy == nullptr || !enemy->IsActive() || enemy->IsDead()) continue;

		// 爆発地点から敵までの距離
		const float distance = (enemy->GetPos() - grenadePos).Length();

		// 距離を０～１に正規化
		const float normalizedDistance = std::clamp(distance / STUN_RADIUS, 0.0f, 1.0f);

		// 中心ほど長く、端ほど短くする
		const float stunDuration = STUN_DURATION - (STUN_DURATION - MIN_STUN_DURATION) * normalizedDistance;

		enemy->Stun(stunDuration);
	}

	m_stunTargets.clear();

	Destroy();
}
