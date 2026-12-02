#include "StartRoad.h"
#include "../../Character/Player/Player.h"

REGISTER_GAMEOBJECT(StartRoad)

StartRoad::StartRoad()
{}

StartRoad::~StartRoad()
{}

void StartRoad::CollectResources(ResourceCollector& collector)
{
	collector.AddModel("Assets/Models/Road/StartRoad.glb");
}

void StartRoad::Init()
{
	m_spModel = App::GetInstance().GetResourceManager().GetModelManager().LoadModel("Assets/Models/Road/StartRoad.glb");
}

void StartRoad::PreUpdate()
{}

void StartRoad::Update()
{}

void StartRoad::PostUpdate()
{}

void StartRoad::Submit()
{
	if (!m_spModel || !m_isActive)return;
	GameObject::Submit();
	auto& renderer = App::GetInstance().GetRenderer();
	m_spModel->SubmitModel(m_worldMatrix, m_queueType, m_mobility, &renderer, m_guid);
}

void StartRoad::Finalize()
{
	m_spModel = nullptr;
}

void StartRoad::DrawImGui()
{
	GameObject::DrawImGui();

	if (m_spModel)
	{
		auto* pMatManager = App::GetInstance().GetRenderer().GetMaterialManager();
		if (pMatManager)
		{
			ImGui::Spacing();

			m_spModel->DrawImGui(*pMatManager, "Map_Model");
		}
	}
}

void StartRoad::OnTriggerEnter(Engine::Collision::Collider& self, Engine::Collision::Collider& other)
{
	// 範囲に入ったのがプレイヤーか確認
	if (other.GetOwner().GetObjectType() != GameObject::ObjectType::Player) return;

	auto& player = static_cast<Player&>(other.GetOwner());

	// プレイヤーがゲームクリア用のアイテムを所持しているか確認
	if (!player.HasGoalItem()) return;

	// ゲームクリア (シーンをリザルトに移行)
	App::GetInstance().GetSceneManager().StartLoadingScene(SceneManager::SceneType::Result);
}
