#include "LoadingScene.h"
#include "../../GameObject/UI/Sprite/Sprite.h"
#include "../../GameObject/UI/Loading/LoadingUI.h"

LoadingScene::LoadingScene()
{}

LoadingScene::~LoadingScene()
{}

void LoadingScene::Init(Renderer * pRenderer)
{
	BaseScene::Init(pRenderer);

	auto sprite = std::make_unique<Sprite>();
	sprite->SetTexture("Assets/Textures/Load/LoadBack.dds");
	sprite->Init();
	sprite->SetTextureColor({ 1.0f,1.0f,1.0f,1.0f });

	m_pBackground = sprite.get();
	AddObject(std::move(sprite));

	auto ui = std::make_unique<LoadingUI>();
	ui->Init();

	m_pLoadingUI = ui.get();
	AddObject(std::move(ui));
}

void LoadingScene::Submit()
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

void LoadingScene::Finalize()
{
	BaseScene::Finalize();

	m_pRenderer = nullptr;
	m_addList.clear();
	m_opaqueObjList.clear();
	m_transparentObjList.clear();
	m_uiObjList.clear();
	m_collisionManager.Term();
	m_pBackground = nullptr;
	m_pLoadingUI = nullptr;
}

void LoadingScene::Event()
{
	auto progress = App::GetInstance().GetSceneManager().GetLoadingProgress();
	m_pLoadingUI->SetProgress(progress);
}
