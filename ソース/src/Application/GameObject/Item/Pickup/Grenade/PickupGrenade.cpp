#include "PickupGrenade.h"
#include "../../../Character/Player/Player.h"
#include "../../../UI/Sprite/Sprite.h"

REGISTER_GAMEOBJECT(PickupGrenade);

PickupGrenade::PickupGrenade()
{}

PickupGrenade::~PickupGrenade()
{}

void PickupGrenade::CollectResources(ResourceCollector & collector)
{}

void PickupGrenade::Init()
{
	auto pickupCollider = std::make_unique<Engine::Collision::SphereCollider>(*this, Engine::Collision::CollisionState::Trigger, Engine::Collision::Layer::Item, 5.0f);
	pickupCollider->SetColliderTag(Engine::Collision::ColliderTag::Pickup);
	App::GetInstance().GetSceneManager().GetCollisionManager().Add(pickupCollider.get());
	AddCollider(std::move(pickupCollider));

	auto upSptire = std::make_unique<Sprite>();
	m_pSprite = upSptire.get();

	m_pSprite->SetSpriteMode(Sprite::SpriteMode::World3D);
	m_pSprite->SetTexture("Assets/Textures/UI/Star.dds");

	AddChild(m_pSprite);
	App::GetInstance().GetSceneManager().GetCurrentScene()->AddObject(std::move(upSptire));
}

void PickupGrenade::InitAfterLoad()
{}

void PickupGrenade::Update()
{}

void PickupGrenade::Submit()
{
	PickupItem::Submit();
}

void PickupGrenade::Finalize()
{
	PickupItem::Finalize();
}

void PickupGrenade::DrawImGui()
{
	PickupItem::DrawImGui();
}

void PickupGrenade::Deserialize(const nlohmann::json & jsonObj, Engine::Collision::CollisionManager & collisionManager)
{
	PickupItem::Deserialize(jsonObj, collisionManager);
}

void PickupGrenade::Serialize(nlohmann::json & outJson) const
{
	PickupItem::Serialize(outJson);
}

void PickupGrenade::OnPickup(Player * player)
{
	player->GetStunGrenade();
	Destroy();
}
