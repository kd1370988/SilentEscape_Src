#include "Medicine.h"
#include "../../../Character/Player/Player.h"

REGISTER_GAMEOBJECT(Medicine)

Medicine::Medicine()
{}

Medicine::~Medicine()
{}

void Medicine::CollectResources(ResourceCollector& collector)
{
	collector.AddModel("Assets/Models/Item/Medicine/Medicine.glb");
	collector.AddModel("Assets/Models/Item/Medicine/Medicine_PickupAfter.glb");
}

void Medicine::Init()
{
	// 先に一度読み込んでおく
	SetAfterPickup();
	SetBeforePickup();
}

void Medicine::InitAfterLoad()
{}

void Medicine::Update()
{}

void Medicine::Submit()
{
	PickupItem::Submit();
}

void Medicine::Finalize()
{}

void Medicine::DrawImGui()
{
	PickupItem::DrawImGui();

	// 取得前の状態に戻す
	if (ImGui::Button("Reset Before Pickup"))
	{
		SetBeforePickup();
	}
}

void Medicine::Deserialize(const nlohmann::json & jsonObj, Engine::Collision::CollisionManager& collisionManager)
{
	PickupItem::Deserialize(jsonObj,collisionManager);
}

void Medicine::Serialize(nlohmann::json & outJson) const
{
	PickupItem::Serialize(outJson);
}

void Medicine::OnPickup(Player* player)
{
	SetAfterPickup();
	player->SetHasGoalItem(true);

	auto eventManager = App::GetInstance().GetSceneManager().GetCurrentScene()->GetEventManager();
	eventManager.Publish(Engine::Core::Event::EventType::MedicineAcquired);
}

void Medicine::SetBeforePickup()
{
	m_spModel = App::GetInstance().GetResourceManager().GetModelManager().LoadModel("Assets/Models/Item/Medicine/Medicine.glb");
}

void Medicine::SetAfterPickup()
{
	m_spModel = App::GetInstance().GetResourceManager().GetModelManager().LoadModel("Assets/Models/Item/Medicine/Medicine_PickupAfter.glb");
}
