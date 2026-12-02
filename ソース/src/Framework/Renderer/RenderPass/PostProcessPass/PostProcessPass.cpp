#include "PostProcessPass.h"

void PostProcessPass::DrawImGui()
{
	ImGui::Checkbox("Enabled", &m_isEnabled);
}

void PostProcessPass::Deserialize(const nlohmann::json& jsonData)
{
	if (jsonData.contains("Name"))	  m_name	  = jsonData["Name"];
	if (jsonData.contains("Enabled")) m_isEnabled = jsonData["Enabled"];
}

void PostProcessPass::Serialize(nlohmann::json & outJson) const
{
	outJson["Name"]		= m_name;
	outJson["Enabled"]	= m_isEnabled;
}
