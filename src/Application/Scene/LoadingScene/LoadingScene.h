#pragma once

// ==========================
// Includes
// ==========================
#include "../../../Framework/Scene/BaseScene/BaseScene.h"

class Sprite;
class LoadingUI;

// ==========================
// LoadingScene Class
// ==========================
class LoadingScene : public BaseScene
{
public:

	LoadingScene();
	~LoadingScene();

	void Init(Renderer* pRenderer) override;
	void Submit() override;
	void Finalize() override;

	void Event() override;

	SceneManager::SceneType GetSceneType() override
	{
		return SceneManager::SceneType::Loading;
	}

private:

	Sprite*		m_pBackground	= nullptr;
	LoadingUI*	m_pLoadingUI	= nullptr;
	
};