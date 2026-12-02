#include "GameScene.h"

GameScene::GameScene()
{
	SetSceneFilePath("Assets/Data/Json/GameScene.json");
}

GameScene::~GameScene()
{
}

void GameScene::Init(Renderer* pRenderer)
{
	BaseScene::Init(pRenderer);
	m_pRenderer = pRenderer;

	m_audioSource.Init("Assets/Sound/BGM/MusMus-BGM-151.ogg");
	m_audioSource.SetVolume(0.05f);
	m_audioSource.Play(true, AudioSource::SoundType::BGM);
}

void GameScene::Submit()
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

void GameScene::Finalize()
{
	BaseScene::Finalize();

	m_pRenderer = nullptr;
	m_addList.clear();
	m_opaqueObjList.clear();
	m_transparentObjList.clear();
	m_uiObjList.clear();
	m_collisionManager.Term();
}

void GameScene::Event()
{
}
