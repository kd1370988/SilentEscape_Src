#include "WalkerEnemy.h"

#include "../State/Patrol/EnemyPatrolState.h"

REGISTER_GAMEOBJECT(WalkerEnemy)

WalkerEnemy::WalkerEnemy()
{

}

WalkerEnemy::~WalkerEnemy()
{
}

void WalkerEnemy::CollectResources(ResourceCollector& collector)
{
	collector.AddModel("Assets/Models/Enemy/Walker/WalkerEnemy1_S.glb");
}

void WalkerEnemy::Init()
{
	EnemyBase::Init();

	m_spModel = App::GetInstance().GetResourceManager().GetModelManager().LoadModel("Assets/Models/Enemy/Walker/WalkerEnemy1_S.glb");

	m_hearingRadius = 3.0f;

	ChangeState(std::make_unique<EnemyPatrolState>());
}

void WalkerEnemy::InitAfterLoad()
{
	EnemyBase::InitAfterLoad();
}

void WalkerEnemy::PreUpdate()
{
	EnemyBase::PreUpdate();
}

void WalkerEnemy::Update()
{
	if (!m_isActive) return;

	EnemyBase::Update();
}

void WalkerEnemy::PostUpdate()
{
	if (!m_isActive) return;

	EnemyBase::PostUpdate();

	UpdateMatrix();
}

void WalkerEnemy::Submit()
{
	if (!m_isActive) return;

	EnemyBase::Submit();
}

void WalkerEnemy::Finalize()
{
}

void WalkerEnemy::DrawImGui()
{
	EnemyBase::DrawImGui();

	ImGui::Text("Hearing Radius : %.2f", m_hearingRadius);

	if (m_spModel)
	{
		auto* pMatManager = App::GetInstance().GetRenderer().GetMaterialManager();
		if (pMatManager)
		{
			ImGui::Spacing();

			m_spModel->DrawImGui(*pMatManager, "WalkerEnemy_Model");
		}
	}
}

void WalkerEnemy::OnCollision(Engine::Collision::Collider& self, Engine::Collision::Collider& other)
{
}

void WalkerEnemy::OnTriggerStay(Engine::Collision::Collider& self, Engine::Collision::Collider& other)
{
	// プレイヤーが入ってきたらレイキャストをして見えてるか判断
	if (self.GetTag() != Engine::Collision::ColliderTag::Vision) return;
	if (other.GetOwner().GetObjectType() != GameObject::ObjectType::Player) return;

	auto objectPos = other.GetOwner().GetPos();
	objectPos.y += 1.0f;

	// レイを準備
	DirectX::SimpleMath::Vector3 rayOrigin = m_transform.Pos + DirectX::SimpleMath::Vector3(0.0f, 1.0f, 0.0f);

	// 敵 -> プレイヤー
	DirectX::SimpleMath::Vector3 toPlayer = objectPos - rayOrigin;
	float						 distance = toPlayer.Length();

	if (distance <= 0.001f) return;

	DirectX::SimpleMath::Vector3 rayDir	= toPlayer / distance;

	auto collisionLayer = Engine::Collision::Layer::Player | Engine::Collision::Layer::Ground;
	auto hit			= App::GetInstance().GetSceneManager().GetCollisionManager().Raycast(rayOrigin, rayDir, distance, collisionLayer);

	// 当たったレイの中で一番近いオブジェクトがプレイヤーか調べる
	if (hit.IsHit && hit.HitObject != nullptr && hit.HitObject->GetObjectType() == GameObject::ObjectType::Player)
	{
		// プレイヤーの情報を更新
		m_playerLastKnownInfo.pPlayer   = &other.GetOwner();
		m_playerLastKnownInfo.IsVisible = true;
		m_playerLastKnownInfo.Position  = hit.HitObject->GetPos();
		m_playerLastKnownInfo.Direction = other.GetOwner().GetWorldMatrix().Forward();
		m_playerLastKnownInfo.Direction.Normalize();
	}
	else
	{
		// 視界から離れたらフラグを戻す
		m_playerLastKnownInfo.pPlayer   = nullptr;
		m_playerLastKnownInfo.IsVisible = false;
	}
}

void WalkerEnemy::OnTriggerExit(Engine::Collision::Collider& self, Engine::Collision::Collider& other)
{
	// プレイヤーが入ってきたらレイキャストをして見えてるか判断
	if (self.GetTag() != Engine::Collision::ColliderTag::Vision) return;
	if (other.GetOwner().GetObjectType() != GameObject::ObjectType::Player) return;

	m_playerLastKnownInfo.pPlayer	= nullptr;
	m_playerLastKnownInfo.IsVisible = false;
}

void WalkerEnemy::ChangeAnimation(AnimationType type)
{
	if (m_currentAnimationType == type) return;

	m_animator.SetPlaybackSpeed(1.0f);

	switch (type)
	{
	case EnemyBase::AnimationType::Idle:
		break;
	case EnemyBase::AnimationType::Walk:
		m_animator.CrossFade("Walk", 0.5f, true);
		break;
	case EnemyBase::AnimationType::Run:
		m_animator.CrossFade("Run", 0.5f, true);
		break;
	case EnemyBase::AnimationType::Attack:
		m_animator.CrossFade("Attack", 0.5f, false);
		m_animator.SetPlaybackSpeed(1.5f);
		break;
	case EnemyBase::AnimationType::Alert:
		m_animator.CrossFade("Alert", 0.5f, false);
		break;

	case EnemyBase::AnimationType::Stun:
		m_animator.CrossFade("Stun_Loop", 0.5f, true);
		break;

	}

	m_currentAnimationType = type;
}
