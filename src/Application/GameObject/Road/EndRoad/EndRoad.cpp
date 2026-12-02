#include "EndRoad.h"

REGISTER_GAMEOBJECT(EndRoad)

EndRoad::EndRoad()
{}

EndRoad::~EndRoad()
{}

void EndRoad::CollectResources(ResourceCollector& collector)
{
	collector.AddModel("Assets/Models/Road/EndRoad.glb");
}

void EndRoad::Init()
{
	m_spModel = App::GetInstance().GetResourceManager().GetModelManager().LoadModel("Assets/Models/Road/EndRoad.glb");
}

void EndRoad::PreUpdate()
{}

void EndRoad::Update()
{}

void EndRoad::PostUpdate()
{}

void EndRoad::Submit()
{
	if (!m_spModel || !m_isActive)return;
	GameObject::Submit();
	auto& renderer = App::GetInstance().GetRenderer();
	m_spModel->SubmitModel(m_worldMatrix, m_queueType, m_mobility, &renderer, m_guid);
}

void EndRoad::Finalize()
{
	m_spModel = nullptr;
}

void EndRoad::DrawImGui()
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
