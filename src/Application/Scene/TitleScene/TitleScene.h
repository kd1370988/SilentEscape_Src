#pragma once

// ==========================
// Includes
// ==========================
#include "../../../Framework/Scene/BaseScene/BaseScene.h"

// ==========================
// TitleScene Class
// ==========================
class TitleScene :public BaseScene
{
public:

	TitleScene();
	~TitleScene();

	void Init(Renderer* pRenderer) override;
	void Submit() override;
	void Finalize() override;

	void Event() override;

	SceneManager::SceneType GetSceneType() override
	{
		return SceneManager::SceneType::Title;
	}

private:

	AudioSource m_audioSource;

};
