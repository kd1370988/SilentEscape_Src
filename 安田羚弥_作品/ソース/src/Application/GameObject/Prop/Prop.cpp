#include "Prop.h"

REGISTER_GAMEOBJECT(Prop)

Prop::Prop()
{
	m_modelFilePath = "Assets/Models/Prop/Sack/Prop1.glb";
}

Prop::~Prop()
{}

void Prop::CollectResources(ResourceCollector& collector)
{
	collector.AddModel(m_modelFilePath);
}

void Prop::Init()
{
	m_spModel = App::GetInstance().GetResourceManager().GetModelManager().LoadModel(m_modelFilePath);
}

void Prop::PreUpdate()
{}

void Prop::Update()
{}

void Prop::PostUpdate()
{}

void Prop::Submit()
{
	if (!m_spModel || !m_isActive)return;
	GameObject::Submit();
	auto& renderer = App::GetInstance().GetRenderer();
	m_spModel->SubmitModel(m_worldMatrix, m_queueType, m_mobility, &renderer, m_guid);
}

void Prop::Finalize()
{}

void Prop::DrawImGui()
{
	GameObject::DrawImGui();

	if (ImGui::Button("Select Model File..."))
	{
		std::string targetPath = "Assets/Models/Prop/";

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

			m_spModel->DrawImGui(*pMatManager, "Prop_Model");
		}
	}
}

void Prop::Deserialize(const nlohmann::json & jsonObj, Engine::Collision::CollisionManager& collisionManager)
{
	GameObject::Deserialize(jsonObj,collisionManager);

	if (jsonObj.contains("ModelFilePath"))
	{
		m_modelFilePath = jsonObj["ModelFilePath"].get<std::string>();
	}
	else
	{
		m_modelFilePath = "Assets/Models/Prop/Sack/Prop1.glb";
	}
}

void Prop::Serialize(nlohmann::json & outJson) const
{
	GameObject::Serialize(outJson);

	outJson["ModelFilePath"] = m_modelFilePath;
}
