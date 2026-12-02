// ==========================
// Includes
// ==========================
#include "ResourceManager.h"

ResourceManager::ResourceManager()
{
}

ResourceManager::~ResourceManager()
{
}

void ResourceManager::InitResource(Graphics* pGraphics)
{
	m_modelManager   = std::make_unique<ModelManager>();
	m_textureManager = std::make_unique<TextureManager>(pGraphics);
	m_shaderManager  = std::make_unique<ShaderManager>();
	m_soundManager	 = std::make_unique<SoundManager>();
	m_effectManager	 = std::make_unique<EffectManager>();
}

void ResourceManager::Term()
{
	// マネージャーの解放
	m_modelManager->Term();
	m_textureManager->Term();
	m_shaderManager->Term();
	m_soundManager->Term();
	m_effectManager->Term();
}
