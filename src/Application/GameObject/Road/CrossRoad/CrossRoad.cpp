#include "CrossRoad.h"

REGISTER_GAMEOBJECT(CrossRoad)

CrossRoad::CrossRoad()
{}

CrossRoad::~CrossRoad()
{}

void CrossRoad::CollectResources(ResourceCollector& collector)
{
	collector.AddModel("Assets/Models/Road/CrossRoad.glb");
}

void CrossRoad::Init()
{
	m_spModel = App::GetInstance().GetResourceManager().GetModelManager().LoadModel("Assets/Models/Road/CrossRoad.glb");
}

void CrossRoad::PreUpdate()
{}

void CrossRoad::Update()
{}

void CrossRoad::PostUpdate()
{}

void CrossRoad::Submit()
{
	if (!m_spModel || !m_isActive)return;
	GameObject::Submit();
	auto& renderer = App::GetInstance().GetRenderer();
	m_spModel->SubmitModel(m_worldMatrix, m_queueType, m_mobility, &renderer, m_guid);
}

void CrossRoad::Finalize()
{
	m_spModel = nullptr;
}

void CrossRoad::DrawImGui()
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