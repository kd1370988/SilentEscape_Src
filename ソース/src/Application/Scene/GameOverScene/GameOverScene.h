#pragma once

// ==========================
// Includes
// ==========================
#include "../../../Framework/Scene/BaseScene/BaseScene.h"

// ==========================
// GameOverScene Class
// ==========================
class GameOverScene : public BaseScene
{
public:

	GameOverScene();
	~GameOverScene();

	void Init(Renderer* pRenderer) override;
	void Submit() override;
	void Finalize() override;

	void Event() override;

	SceneManager::SceneType GetSceneType() override
	{
		return SceneManager::SceneType::GameOver;
	}

private:

	std::shared_ptr<Engine::GraphicResource::Texture> m_spTex = nullptr;
	AudioSource m_audioSource;

};