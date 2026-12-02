#pragma once

// ==========================
// ResourceCollector Class
// ==========================
class ResourceCollector
{
public:

	void AddModel(const std::string& path)
	{
		if (!path.empty())
		{
			m_models.insert(path);
		}
	}

	void AddTexture(const std::string& path)
	{
		if (path.empty())
		{
			m_textures.insert(path);
		}
	}

	const auto& GetModels() const
	{
		return m_models;
	}

	const auto& GetTextures() const
	{
		return m_textures;
	}


private:

	std::unordered_set<std::string> m_models;
	std::unordered_set<std::string> m_textures;

};