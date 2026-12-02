#include "TitleScene.h"

TitleScene::TitleScene()
{
	SetSceneFilePath("Assets/Data/Json/TitleScene.json");
}

TitleScene::~TitleScene()
{
	m_pRenderer = nullptr;
}

void TitleScene::Init(Renderer* pRenderer)
{
	BaseScene::Init(pRenderer);
	m_pRenderer = pRenderer;
	//LoadFromFile("Assets/Data/Json/TitleScene.json");

	m_audioSource.Init("Assets/Sound/BGM/ks013.wav");
	m_audioSource.SetVolume(0.1f);
	m_audioSource.Play(true, AudioSource::SoundType::BGM);
}

void TitleScene::Submit()
{
	for (auto& obj : m_opaqueObjList)
	{
		obj->Submit();
	}

	for (auto& obj : m_transparentObjList)
	{
		obj->Submit();
	}

	for (auto& obj : m_uiObjList)
	{
		obj->Submit();
	}
}

void TitleScene::Finalize()
{
	BaseScene::Finalize();

	m_audioSource.Stop();
	m_collisionManager.Term();
	m_opaqueObjList.clear();
	m_transparentObjList.clear();
	m_uiObjList.clear();
}

void TitleScene::Event()
{
}
