#include "ObjectiveManager.h"

#include "../UI/Text/Text.h"

REGISTER_GAMEOBJECT(ObjectiveManager);

ObjectiveManager::ObjectiveManager()
{
	m_queueType = Render::QueueType::UI;
}

void ObjectiveManager::Init()
{
	auto& eventMnager = m_pOwnerScene->GetEventManager();

	eventMnager.Subscribe(
		Engine::Core::Event::EventType::MedicineAcquired,
		[this]()
		{
			OnMedicineAcquired();
		});
	
	eventMnager.Subscribe(
		Engine::Core::Event::EventType::EscapeCompleted,
		[this]()
		{
			OnEscapeCompleted();
		});
}

void ObjectiveManager::InitAfterLoad()
{
	auto currentScene = m_pOwnerScene;

	auto medicineObject = currentScene->FindObjectByGuid(m_getMedicineTextGUID);
	if (medicineObject && medicineObject->GetObjectType() == GameObject::ObjectType::Text)
	{
		m_getMedicineText = static_cast<Text*>(medicineObject);
	}

	auto escapeObject = currentScene->FindObjectByGuid(m_escapeTextGUID);
	if (escapeObject && escapeObject->GetObjectType() == GameObject::ObjectType::Text)
	{
		m_escapeText = static_cast<Text*>(escapeObject);
		m_escapeText->SetActive(false);
	}
}

void ObjectiveManager::Update()
{}

void ObjectiveManager::DrawImGui()
{
	GameObject::DrawImGui();

	auto scene = App::GetInstance().GetSceneManager().GetCurrentScene();

	// Medicine Text
	{
		std::string medicineTextName = "None";

		if (m_hasMedicineTextGUID)
		{
			if (m_getMedicineText)
			{
				medicineTextName = m_getMedicineText->GetName();
			}
			else
			{
				auto object = scene->FindObjectByGuid(m_getMedicineTextGUID);
				if(object && object->GetObjectType() == GameObject::ObjectType::Text)
				{
					m_getMedicineText = static_cast<Text*>(object);
					medicineTextName  = m_getMedicineText->GetName();
				}
			}
		}

		ImGui::Text("Medicine Acquired Text : ");
		ImGui::SameLine();

		ImGui::Button(medicineTextName.c_str(), ImVec2(-FLT_MIN, 0));

		if (ImGui::BeginDragDropTarget())
		{
			if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("GAMEOBJECT_GUID"))
			{
				IM_ASSERT(payload->DataSize == sizeof(Engine::Util::Guid));

				auto droppedGuid = *(const Engine::Util::Guid*)payload->Data;

				m_getMedicineTextGUID = droppedGuid;
				m_hasMedicineTextGUID = true;
			}

			ImGui::EndDragDropTarget();
		}

		if (m_hasMedicineTextGUID)
		{
			if (ImGui::Button("Clear Medicine Text"))
			{
				m_getMedicineText	  = nullptr;
				m_getMedicineTextGUID = {};
			}
		}
	}

	// Escape Text
	{
		std::string escapeTextName = "None";

		if (m_hasEscapeTextGUID)
		{
			if (m_escapeText)
			{
				escapeTextName = m_escapeText->GetName();
			}
			else
			{
				auto object = scene->FindObjectByGuid(m_escapeTextGUID);
				if (object && object->GetObjectType() == GameObject::ObjectType::Text)
				{
					m_escapeText	= static_cast<Text*>(object);
					escapeTextName	= m_escapeText->GetName();
				}
			}
		}

		ImGui::Text("Escape Text : ");
		ImGui::SameLine();

		ImGui::Button(escapeTextName.c_str(), ImVec2(-FLT_MIN, 0));

		if (ImGui::BeginDragDropTarget())
		{
			if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("GAMEOBJECT_GUID"))
			{
				IM_ASSERT(payload->DataSize == sizeof(Engine::Util::Guid));

				auto droppedGuid = *(const Engine::Util::Guid*)payload->Data;

				m_escapeTextGUID	= droppedGuid;
				m_hasEscapeTextGUID = true;
			}

			ImGui::EndDragDropTarget();
		}

		if (m_hasEscapeTextGUID)
		{
			if (ImGui::Button("Clear Escape Text"))
			{
				m_escapeText = nullptr;
				m_escapeTextGUID = {};
			}
		}
	}
}

void ObjectiveManager::Deserialize(const nlohmann::json & jsonObj, Engine::Collision::CollisionManager& collisionManager)
{
	GameObject::Deserialize(jsonObj,collisionManager);

	if (jsonObj.contains("HasMedicineTextGUID")) m_hasMedicineTextGUID = jsonObj["HasMedicineTextGUID"];

	if (jsonObj.contains("GetMedicineTextGUID"))
	{
		std::string strGUID = jsonObj["GetMedicineTextGUID"].get<std::string>();
		m_getMedicineTextGUID.FromString(strGUID);
	}

	if (jsonObj.contains("HasEscapeTextGUID")) m_hasEscapeTextGUID = jsonObj["HasEscapeTextGUID"];

	if (jsonObj.contains("EscapeTextGUID"))
	{
		std::string strGUID = jsonObj["EscapeTextGUID"].get<std::string>();
		m_escapeTextGUID.FromString(strGUID);
	}
}

void ObjectiveManager::Serialize(nlohmann::json & outJson) const
{
	GameObject::Serialize(outJson);

	outJson["HasMedicineTextGUID"] = m_hasMedicineTextGUID;
	outJson["GetMedicineTextGUID"] = m_getMedicineTextGUID.ToString();

	outJson["HasEscapeTextGUID"] = m_hasEscapeTextGUID;
	outJson["EscapeTextGUID"]	 = m_escapeTextGUID.ToString();
}

void ObjectiveManager::OnMedicineAcquired()
{
	if (m_getMedicineText)
		m_getMedicineText->SetActive(false);

	if (m_escapeText)
	{
		m_escapeText->SetActive(true);
	}
}

void ObjectiveManager::OnEscapeCompleted()
{}
