#include "StraightRoad.h"

REGISTER_GAMEOBJECT(StraightRoad)

StraightRoad::StraightRoad()
{}

StraightRoad::~StraightRoad()
{}

void StraightRoad::CollectResources(ResourceCollector& collector)
{
	collector.AddModel("Assets/Models/Road/StraightRoad.glb");
}

void StraightRoad::Init()
{
	m_spModel = App::GetInstance().GetResourceManager().GetModelManager().LoadModel("Assets/Models/Road/StraightRoad.glb");
}

void StraightRoad::PreUpdate()
{}

void StraightRoad::Update()
{}

void StraightRoad::PostUpdate()
{}

void StraightRoad::Submit()
{
	if (!m_spModel || !m_isActive)return;
	GameObject::Submit();
	auto& renderer = App::GetInstance().GetRenderer();
	m_spModel->SubmitModel(m_worldMatrix, m_queueType, m_mobility, &renderer, m_guid);
}

void StraightRoad::Finalize()
{
	m_spModel = nullptr;
}

void StraightRoad::DrawImGui()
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
