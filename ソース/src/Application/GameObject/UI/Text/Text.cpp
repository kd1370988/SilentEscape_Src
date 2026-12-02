#include "Text.h"

REGISTER_GAMEOBJECT(Text);

namespace
{
	static int InputTextCallback(ImGuiInputTextCallbackData* data)
	{
		if (data->EventFlag == ImGuiInputTextFlags_CallbackResize)
		{
			std::string* str = static_cast<std::string*>(data->UserData);

			str->resize(data->BufTextLen);

			data->Buf	  = str->data();
			data->BufSize = static_cast<int>(str->capacity() + 1);
		}

		return 0;
	}
}

Text::Text()
{
	m_queueType = Render::QueueType::UI;
}

void Text::Submit()
{
	if (!m_isActive) return;

	GameObject::Submit();

	auto& renderer = App::GetInstance().GetRenderer();

	renderer.AddText(m_transform.Pos.x, m_transform.Pos.y, m_text, m_fontSize, m_fontColor);
}

void Text::Deserialize(const nlohmann::json & jsonObj, Engine::Collision::CollisionManager& collisionManager)
{
	GameObject::Deserialize(jsonObj,collisionManager);

	if (jsonObj.contains("Text"))	  m_text	 = jsonObj["Text"].get<std::string>();
	if (jsonObj.contains("FontSize")) m_fontSize = jsonObj["FontSize"].get<float>();
	if (jsonObj.contains("FontColor"))
	{
		const auto& color = jsonObj["FontColor"];

		m_fontColor.x = color[0].get<float>();
		m_fontColor.y = color[1].get<float>();
		m_fontColor.z = color[2].get<float>();
		m_fontColor.w = color[3].get<float>();
	}
}

void Text::Serialize(nlohmann::json & outJson) const
{
	GameObject::Serialize(outJson);

	outJson["Text"]		= m_text;
	outJson["FontSize"] = m_fontSize;

	outJson["FontColor"] =
	{
		m_fontColor.x,
		m_fontColor.y,
		m_fontColor.z,
		m_fontColor.w
	};
}

void Text::DrawImGui()
{
	GameObject::DrawImGui();

	if (m_text.capacity() < 256)
	{
		m_text.reserve(256);
	}

	ImGui::InputText("Text", m_text.data(), m_text.capacity() + 1, ImGuiInputTextFlags_CallbackResize, InputTextCallback, &m_text);

	ImGui::DragFloat("FontSize", &m_fontSize, 1.0f, 8.0f, 120.0f,"%.0f");

	ImGui::ColorEdit4("FontColor", &m_fontColor.x);
}
