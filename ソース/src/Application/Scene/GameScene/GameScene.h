#pragma once

// ==========================
// Includes
// ==========================
#include "../../../Framework/Scene/BaseScene/BaseScene.h"

// ==========================
// GameScene Class
// ==========================
class GameScene : public BaseScene
{
public:

	GameScene();
	~GameScene();

	void Init(Renderer* pRenderer) override;
	void Submit() override;
	void Finalize() override;

	void Event() override;

	SceneManager::SceneType GetSceneType() override
	{
		return SceneManager::SceneType::Game;
	}

private:

	std::shared_ptr<Engine::GraphicResource::Texture> m_spTex = nullptr;
	AudioSource m_audioSource;

};