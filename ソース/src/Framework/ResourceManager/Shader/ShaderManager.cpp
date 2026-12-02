// ==========================
// Includes
// ==========================
#include "ShaderManager.h"

ShaderManager::ShaderManager()
{
}

ShaderManager::ShaderID ShaderManager::LoadShader(const std::string& name,Shader::Type type)
{
	std::string key = name + "_" + std::to_string((int)type);

	auto IDit = m_nameToID.find(key);
	if (IDit != m_nameToID.end())
	{
		auto it = m_shaders.find(IDit->second);
		if (it != m_shaders.end())
		{
			return IDit->second;
		}
	}

	auto shader = std::make_shared<Shader>();

	std::filesystem::path filepath = "Assets/Shaders/Compiled/" + name;

	if (!shader->Load(filepath,type))
	{
		assert(false && "シェーダーの読み込みに失敗");
		return m_invalidID;
	}

	ShaderID id = m_nextID;

	shader->SetID(id);

	m_nameToID[key] = id;
	m_shaders[id]   = shader;

	m_nextID++;
	return id;
}

const Shader* ShaderManager::GetShader(ShaderID id) const
{
	auto it = m_shaders.find(id);
	if (it != m_shaders.end())
	{
		return it->second.get();
	}

	assert(false && "シェーダーが見つかりませんでした");
	return nullptr;
}

void ShaderManager::Term()
{
	m_shaders.clear();
	m_nameToID.clear();
}
