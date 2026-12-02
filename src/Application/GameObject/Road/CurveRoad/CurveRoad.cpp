#include "CurveRoad.h"

REGISTER_GAMEOBJECT(CurveRoad)

CurveRoad::CurveRoad()
{}

CurveRoad::~CurveRoad()
{}

void CurveRoad::CollectResources(ResourceCollector& collector)
{
	collector.AddModel("Assets/Models/Road/CurveRoad.glb");
}

void CurveRoad::Init()
{
	m_spModel = App::GetInstance().GetResourceManager().GetModelManager().LoadModel("Assets/Models/Road/CurveRoad.glb");
}

void CurveRoad::PreUpdate()
{}

void CurveRoad::Update()
{}

void CurveRoad::PostUpdate()
{}

void CurveRoad::Submit()
{
	if (!m_spModel || !m_isActive)return;
	GameObject::Submit();
	auto& renderer = App::GetInstance().GetRenderer();
	m_spModel->SubmitModel(m_worldMatrix, m_queueType, m_mobility, &renderer, m_guid);
}

void CurveRoad::Finalize()
{
	m_spModel = nullptr;
}

void CurveRoad::DrawImGui()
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
