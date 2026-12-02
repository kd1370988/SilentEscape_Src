#pragma once

// =====================================
// Includes
// =====================================

// =====================================
// Forward Declarations
// =====================================
class Graphics;
class ModelManager;
class ShaderManager;
class TextureManager;
class SoundManager;
class EffectManager;

// =====================================
// ResourceManager class
// =====================================
class ResourceManager
{
public:

	enum class ResourceLoadState
	{
		None,
		Loading,
		Completed,
		Failed
	};

	ResourceManager();
	~ResourceManager();

	void InitResource(Graphics* spGraphics);

	ModelManager& GetModelManager()
	{
		return *m_modelManager;
	}

	ShaderManager& GetShaderManager()
	{
		return *m_shaderManager;
	}

	TextureManager& GetTextureManager()
	{
		return *m_textureManager;
	}

	SoundManager& GetSoundManager()
	{
		return *m_soundManager;
	}

	EffectManager& GetEffectManager()
	{
		return *m_effectManager;
	}

	void Term();

private:
	
	std::unique_ptr<TextureManager> m_textureManager;
	std::unique_ptr<ModelManager>   m_modelManager;
	std::unique_ptr<ShaderManager>  m_shaderManager;
	std::unique_ptr<SoundManager>	m_soundManager;
	std::unique_ptr<EffectManager>	m_effectManager;
};