// ==========================
// Includes
// ==========================
#include "Material.h"
#include "MaterialManager.h"

Material::Material(uint32_t defaultTexIndex, uint32_t defaultNormalIndex)
{
	m_data.BaseColor	= { 1.0f,1.0f,1.0f,1.0f };
	m_data.Metallic		= 0.0f;
	m_data.Roughness	= 0.5f;

	m_data.BaseColorIndex			= defaultTexIndex;
	m_data.NormalIndex				= defaultNormalIndex;
	m_data.MetallicRoughnessIndex	= defaultTexIndex;

	m_data.Reflectivity = 0.5f;
	m_data.Absorption	= 0.5f;
}

void Material::SetTexture(TEXTURE_USAGE usage, uint32_t textureIndex)
{
	switch (usage)
	{
	case Material::TEXTURE_USAGE::BASE_COLOR:
		m_data.BaseColorIndex			= textureIndex;
		break;
	case Material::TEXTURE_USAGE::NORMAL:
		m_data.NormalIndex				= textureIndex;
		break;
	case Material::TEXTURE_USAGE::METALLICROUGHNESS:
		m_data.MetallicRoughnessIndex	= textureIndex;
		break;
	default:
		break;
	}
}

const Material::MaterialData& Material::GetData() const
{
	return m_data;
}

void Material::DrawImGui(MaterialManager& manager, const std::string& materialName)
{
	std::string headerName = m_isDirty ? ("* " + materialName) : materialName;
	if (m_isDirty) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.8f, 0.2f, 1.0f));

	bool isOpen = ImGui::TreeNode(headerName.c_str());

	if (m_isDirty) ImGui::PopStyleColor();

	bool isHovered = ImGui::IsItemHovered();
	float targetHighlight = isHovered ? 1.0f : 0.0f;

	if (m_data.Highlight != targetHighlight)
	{
		m_data.Highlight = targetHighlight;
		manager.UpdateMaterial(m_id, m_data);
	}

	if (isOpen)
	{
		bool isChanged = false;

		if (ImGui::ColorEdit4("Base Color", &m_data.BaseColor.x))			isChanged = true;
		if (ImGui::SliderFloat("Metallic",  &m_data.Metallic, 0.0f, 2.0f))	isChanged = true;
		if (ImGui::SliderFloat("Roughness", &m_data.Roughness, 0.0f, 2.0f)) isChanged = true;

		ImGui::Separator();
		ImGui::Text("Texture Indices (SRV)");

		int texIdx	    = static_cast<int>(m_data.BaseColorIndex);
		int normIdx		= static_cast<int>(m_data.NormalIndex);
		int metRoughIdx = static_cast<int>(m_data.MetallicRoughnessIndex);

		if (ImGui::DragInt("BaseColor Index", &texIdx, 1, 0, 1024))
		{
			m_data.BaseColorIndex = texIdx;
			isChanged = true;
		}
		if (ImGui::DragInt("Normal Index", &normIdx, 1, 0, 1024))
		{
			m_data.NormalIndex = normIdx;
			isChanged = true;
		}
		if (ImGui::DragInt("MetRough Index", &metRoughIdx, 1, 0, 1024))
		{
			m_data.MetallicRoughnessIndex = metRoughIdx;
			isChanged = true;
		}

		ImGui::Separator();
		ImGui::Text("Audio Parameters");
		if (ImGui::SliderFloat("Reflectivity", &m_data.Reflectivity, 0.0f, 1.0f)) isChanged = true;
		if (ImGui::SliderFloat("Absorption",   &m_data.Absorption,   0.0f, 1.0f)) isChanged = true;

		if (isChanged)
		{
			manager.UpdateMaterial(m_id, m_data);
			m_isDirty = true;
		}

		ImGui::Spacing();

		std::string saveButtonName = (m_isDirty ? "* Save Json(" : "Save Json (") + materialName + ")";
		if (ImGui::Button(saveButtonName.c_str()))
		{
			Save();
		}

		ImGui::TreePop();
	}
}

nlohmann::json Material::Serialize() const
{
	nlohmann::json j;

	j["BaseColor"]	= { m_data.BaseColor.x,m_data.BaseColor.y,m_data.BaseColor.z,m_data.BaseColor.w };
	j["Metallic"]	= m_data.Metallic;
	j["Roughness"]	= m_data.Roughness;

	j["Reflectivity"]	= m_data.Reflectivity;
	j["Absorption"]		= m_data.Absorption;

	j["BlendMode"]	= static_cast<int>(m_blendMode);

	return j;
}

void Material::Deserialize(const nlohmann::json& jsonObj)
{
	if (jsonObj.contains("BaseColor"))
	{
		auto c = jsonObj["BaseColor"];
		m_data.BaseColor = DirectX::SimpleMath::Vector4(c[0], c[1], c[2], c[3]);
	}
	if (jsonObj.contains("Metallic"))	m_data.Metallic	 = jsonObj["Metallic"];
	if (jsonObj.contains("Roughness"))	m_data.Roughness = jsonObj["Roughness"];
	
	if (jsonObj.contains("Reflectivity"))	m_data.Reflectivity = jsonObj["Reflectivity"];
	if (jsonObj.contains("Absorption"))		m_data.Absorption	= jsonObj["Absorption"];

	if (jsonObj.contains("BlendMode")) m_blendMode = static_cast<PipelineManager::PipelineDesc::BlendMode>(jsonObj["BlendMode"]);
}

void Material::Save()
{
	if(m_savePath.empty()) return;

	std::filesystem::path pathObj(m_savePath);
	std::filesystem::path dirPath = pathObj.parent_path();

	if (!std::filesystem::exists(dirPath))
	{
		std::filesystem::create_directories(dirPath);
	}

	nlohmann::json j = Serialize();
	std::ofstream file(m_savePath);
	if (file.is_open())
	{
		file << std::setw(4) << j << std::endl;
		m_isDirty = false;
	}
}
