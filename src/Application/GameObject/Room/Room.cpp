#include "Room.h"

REGISTER_GAMEOBJECT(Room)

Room::Room()
{
}

Room::~Room()
{}

void Room::CollectResources(ResourceCollector& collector)
{
	collector.AddModel(m_modelFilePath);
}

void Room::Init()
{
	m_spModel = App::GetInstance().GetResourceManager().GetModelManager().LoadModel(m_modelFilePath);
}

void Room::PreUpdate()
{}

void Room::Update()
{}

void Room::PostUpdate()
{}

void Room::Submit()
{
	if (!m_spModel || !m_isActive)return;
	GameObject::Submit();
	auto& renderer = App::GetInstance().GetRenderer();
	m_spModel->SubmitModel(m_worldMatrix, m_queueType, m_mobility, &renderer, m_guid);
}

void Room::Finalize()
{}

void Room::DrawImGui()
{
	GameObject::DrawImGui();

	if (ImGui::Button("Select Model File..."))
	{
		std::string targetPath = "Assets/Models/Room/";

		if (Window::OpenFileDialog(targetPath, "Open Model For Collider", Engine::Config::Filter::Model))
		{
			m_modelFilePath = targetPath;

			auto spModel = App::GetInstance().GetResourceManager().GetModelManager().LoadModel(targetPath);
			if (spModel)
			{
				m_spModel = spModel;
			}
		}
	}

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

void Room::Deserialize(const nlohmann::json& jsonObj, Engine::Collision::CollisionManager& collisionManager)
{
	GameObject::Deserialize(jsonObj,collisionManager);

	if (jsonObj.contains("ModelFilePath"))
	{
		m_modelFilePath = jsonObj["ModelFilePath"].get<std::string>();
	}
	else
	{
		m_modelFilePath = "Assets/Models/Room/Room1.glb";
	}
}

void Room::Serialize(nlohmann::json & outJson) const
{
	GameObject::Serialize(outJson);

	outJson["ModelFilePath"] = m_modelFilePath;
}
