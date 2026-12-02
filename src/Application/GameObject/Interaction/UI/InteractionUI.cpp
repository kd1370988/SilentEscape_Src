#include "InteractionUI.h"

REGISTER_GAMEOBJECT(InteractionUI);

void InteractionUI::Init()
{}

void InteractionUI::InitAfterLoad()
{
	auto scene = m_pOwnerScene;

	auto object = scene->FindObjectByGuid(m_textGuid);

	if (object && object->GetObjectType() == GameObject::ObjectType::Text)
	{
		m_text = object;
	}
}

void InteractionUI::Deserialize(const nlohmann::json & jsonObj, Engine::Collision::CollisionManager& collisionManager)
{
	GameObject::Deserialize(jsonObj,collisionManager);

	if (jsonObj.contains("TextGUID"))
	{
		auto guidStr = jsonObj["TextGUID"].get<std::string>();
		m_textGuid.FromString(guidStr);
	}
}

void InteractionUI::Serialize(nlohmann::json & outJson) const
{
	GameObject::Serialize(outJson);

	outJson["TextGUID"] = m_textGuid.ToString();
}

void InteractionUI::DrawImGui()
{
	GameObject::DrawImGui();

	auto scene = App::GetInstance().GetSceneManager().GetCurrentScene();

	std::string textName = "None";

	if (m_text)
	{
		textName = m_text->GetName();
	}

	ImGui::Text("Text : ");
	ImGui::SameLine();

	ImGui::Button(textName.c_str(), ImVec2(-FLT_MIN, 0));

	if (ImGui::BeginDragDropTarget())
	{
		if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("GAMEOBJECT_GUID"))
		{
			IM_ASSERT(payload->DataSize == sizeof(Engine::Util::Guid));

			auto droppedGuid = *(const Engine::Util::Guid*)payload->Data;

			auto object = scene->FindObjectByGuid(droppedGuid);

			if (object && object->GetObjectType() == GameObject::ObjectType::Text)
			{
				m_textGuid	= droppedGuid;
				m_text		= object;
			}
		}

		ImGui::EndDragDropTarget();
	}

	if (ImGui::Button("ClearText"))
	{
		m_text = nullptr;
		m_textGuid = {};
	}
}

void InteractionUI::Show()
{
	if (!m_text) return;

	m_text->SetActive(true);
}

void InteractionUI::Hide()
{
	if (!m_text) return;

	m_text->SetActive(false);
}
