#pragma once

// ==========================
// Includes
// ==========================
#include "../../../Framework/Scene/BaseScene/BaseScene.h"

// ==========================
// ResultScene Class
// ==========================
class ResultScene : public BaseScene
{
public:

	ResultScene();
	~ResultScene();

	void Init(Renderer* pRenderer) override;
	void Submit() override;
	void Finalize() override;

	void Event() override;

	SceneManager::SceneType GetSceneType() override
	{
		return SceneManager::SceneType::Result;
	}

private:

	std::shared_ptr<Engine::GraphicResource::Texture> m_spTex = nullptr;
	AudioSource m_audioSource;

};