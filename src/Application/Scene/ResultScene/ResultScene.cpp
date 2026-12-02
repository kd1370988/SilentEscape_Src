#include "ResultScene.h"

ResultScene::ResultScene()
{
	SetSceneFilePath("Assets/Data/Json/ResultScene.json");
}

ResultScene::~ResultScene()
{}

void ResultScene::Init(Renderer* pRenderer)
{
	BaseScene::Init(pRenderer);
	m_pRenderer = pRenderer;

	m_audioSource.Init("Assets/Sound/BGM/ks013.wav");
	m_audioSource.SetVolume(0.1f);
	m_audioSource.Play(true, AudioSource::SoundType::BGM);
}

void ResultScene::Submit()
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

void ResultScene::Finalize()
{
	BaseScene::Finalize();

	m_audioSource.Stop();
	m_pRenderer = nullptr;
	m_addList.clear();
	m_opaqueObjList.clear();
	m_transparentObjList.clear();
	m_uiObjList.clear();
	m_collisionManager.Term();
}

void ResultScene::Event()
{}
