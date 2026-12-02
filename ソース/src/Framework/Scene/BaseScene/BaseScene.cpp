// ==========================
// Includes
// ==========================
#include "BaseScene.h"
#include "../../GameObject/GameObject.h"
#include "../../Renderer/RenderPass/RenderPassManager/RenderPassManager.h"
#include "../../../Application/GameObject/Camera/ObjectTrackingCamera.h"

BaseScene::BaseScene()
	:m_sceneImGui(this),m_sceneLoader(this)
{
	m_iblTextureIndex = App::GetInstance().GetResourceManager().GetTextureManager().LoadTexture("Assets/Textures/IBL/CloudSkySpecularHDR.dds", false)->GetDescriptorIndex();
}

BaseScene::~BaseScene()
{
}

void BaseScene::ClearScene()
{
	// オブジェクトをすべて破棄
	m_addList.clear();
	m_opaqueObjList.clear();
	m_transparentObjList.clear();
	m_uiObjList.clear();

	// メインカメラ関連をクリア
	m_pMainObjectTrackingCamera = nullptr;
	m_spGameCamera.reset();

	// シーンの関連マネージャーを初期化
	m_collisionManager.Term();
	m_interactionManager.Term();
	m_lightManager.Term();

	// シーンのファイルパスをクリア
	m_sceneFilePath.clear();
}

ResourceCollector BaseScene::CollectSceneResources()
{
	ResourceCollector collector;

	for (auto& obj : m_opaqueObjList)
	{
		obj->CollectResources(collector);
	}
	for (auto& obj : m_transparentObjList)
	{
		obj->CollectResources(collector);
	}
	for (auto& obj : m_uiObjList)
	{
		obj->CollectResources(collector);
	}

	return collector;
}

void BaseScene::Init(Renderer* pRenderer)
{
	pRenderer->GetRenderPassManager()->RegisterEvent();
	m_iblFilePath = "Assets/Texture/IBL/";
}

void BaseScene::PreUpdate()
{
	// 不要なオブジェクトを削除
	Erase();

	// 追加オブジェクト割り振り	
	AllocatList();

	// エディタモード中は更新停止
	if (App::GetInstance().GetMode()) return;

	// 各オブジェクト前更新
	{
		for (auto& obj : m_opaqueObjList)
		{
			if (!obj->IsActive()) continue;
			obj->PreUpdate();
		}

		for (auto& obj : m_transparentObjList)
		{
			if (!obj->IsActive()) continue;
			obj->PreUpdate();
		}

		for (auto& obj : m_uiObjList)
		{
			if (!obj->IsActive()) continue;
			obj->PreUpdate();
		}
	}
}

void BaseScene::Update()
{
	// エディタモード中は更新停止
	if (App::GetInstance().GetMode()) return;

	// 各シーン固有アップデート
	Event();

	// 各オブジェクト更新
	{
		for (auto& obj : m_opaqueObjList)
		{
			if (!obj->IsActive()) continue;
			obj->Update();
		}

		for (auto& obj : m_transparentObjList)
		{
			if (!obj->IsActive()) continue;
			obj->Update();
		}

		for (auto& obj : m_uiObjList)
		{
			if (!obj) continue;
			if (!obj->IsActive()) continue;
			obj->Update();
		}
	}
}

void BaseScene::PostUpdate()
{
	// エディタモード中は更新停止
	if (App::GetInstance().GetMode()) return;

	// 各オブジェクト後更新	
	{
		for (auto& obj : m_opaqueObjList)
		{
			if (!obj->IsActive()) continue;
			obj->PostUpdate();
		}

		for (auto& obj : m_transparentObjList)
		{
			if (!obj->IsActive()) continue;
			obj->PostUpdate();
		}

		for (auto& obj : m_uiObjList)
		{
			if (!obj->IsActive()) continue;
			obj->PostUpdate();
		}
	}

	// 当たり判定処理
	{
		DirectX::SimpleMath::Vector3 activePoint = { 0,0,0 };

		// 中心オブジェクトが存在していればその位置をアクティブポイントにする
		if (auto centerObj = FindObjectByGuid(m_collisionCenterGuid))
		{
			if (centerObj->IsActive() && !centerObj->IsDead())
			{
				activePoint = centerObj->GetPos();
			}
		}

		m_collisionManager.Update(activePoint);
	}

	// インタラクション処理
	m_interactionManager.Update();
}

void BaseScene::Finalize()
{
	for (auto& obj : m_opaqueObjList)
	{
		obj->Finalize();
	}

	for (auto& obj : m_transparentObjList)
	{
		obj->Finalize();
	}

	for (auto& obj : m_uiObjList)
	{
		obj->Finalize();
	}
}

void BaseScene::DrawImGui()
{
	m_sceneImGui.DrawImGui();
}

void BaseScene::Serialize(nlohmann::json& outJson) const
{
	m_sceneLoader.Serialize(outJson);
}

bool BaseScene::SaveToFile(const std::string& filepath)
{
	return m_sceneLoader.SaveToFile(filepath);
}

void BaseScene::Deserialize(const nlohmann::json& jsonObj)
{
	m_sceneLoader.Deserialize(jsonObj);
}

bool BaseScene::LoadFromFile(const std::string& filepath)
{
	return m_sceneLoader.LoadFromFile(filepath);
}

bool BaseScene::PrepareLoading(const std::string& filepath)
{
	return m_sceneLoader.PrepareLoading(filepath);
}

bool BaseScene::UpdateLoading()
{
	return m_sceneLoader.UpdateLoading();
}

GameObject* BaseScene::FindObjectByGuid(const Engine::Util::Guid& targetGuid)
{
	std::function <GameObject* (GameObject*)> searchFunc = [&](GameObject* node) ->GameObject*
		{
			if (!node) return nullptr;

			if (node->GetGuid() == targetGuid)
			{
				return node;
			}

			for (auto* child : node->GetChildren())
			{
				if (auto result = searchFunc(child))
				{
					return result;
				}
			}
			return nullptr;
		};

	auto searchList = [&](const std::vector<std::unique_ptr<GameObject>>& list) -> GameObject*
		{
			for (const auto& obj : list)
			{
				if (auto result = searchFunc(obj.get()))
				{
					return result;
				}
			}
			return nullptr;
		};

	if (auto result = searchList(m_opaqueObjList))
	{
		return result;
	}
	if (auto result = searchList(m_transparentObjList))
	{
		return result;
	}
	if (auto result = searchList(m_uiObjList))
	{
		return result;
	}

	return nullptr;
}

std::vector<std::unique_ptr<GameObject>>* BaseScene::GetObjectList(GameObject* object)
{
	if (!object) return nullptr;

	switch (object->GetQueueType())
	{
	case Render::QueueType::Opaque:
	case Render::QueueType::Unlit:
		return &m_opaqueObjList;

	case Render::QueueType::Transparent:
		return &m_transparentObjList;

	case Render::QueueType::UI:
		return &m_uiObjList;

	default:
		return nullptr;
	}
	return nullptr;
}

void BaseScene::SetMainCamera(ObjectTrackingCamera* camera)
{
	m_pMainObjectTrackingCamera = camera;

	if (camera) m_spGameCamera = camera->GetCamera();
}

std::unique_ptr<GameObject> BaseScene::CreateGameObject(const nlohmann::json& jsonData)
{
	if (!jsonData.contains("Type"))
	{
		return nullptr;
	}

	std::string className = jsonData["Type"];

	auto obj = Engine::Core::ObjectFactory::Create(className);

	return std::move(obj);
}

void BaseScene::InitializeObjects()
{
	// オブジェクトをすべて読みこんだ後に初期化
	for (auto& obj : m_opaqueObjList)
	{
		obj->Init();
	}
	for (auto& obj : m_transparentObjList)
	{
		obj->Init();
	}
	for (auto& obj : m_uiObjList)
	{
		obj->Init();
	}

	// 初期化後の接続処理
	for (auto& obj : m_opaqueObjList)
	{
		obj->InitAfterLoad();
	}
	for (auto& obj : m_transparentObjList)
	{
		obj->InitAfterLoad();
	}
	for (auto& obj : m_uiObjList)
	{
		obj->InitAfterLoad();
	}
}

void BaseScene::AllocatList()
{
	for (auto& obj : m_addList)
	{
		switch (obj->GetQueueType())
		{
		case Render::QueueType::Opaque:
		case Render::QueueType::Unlit:
			m_opaqueObjList.push_back(std::move(obj));
			break;

		case Render::QueueType::Transparent:
			m_transparentObjList.push_back(std::move(obj));
			break;

		case Render::QueueType::UI:
			m_uiObjList.push_back(std::move(obj));
			break;

		default:
			break;
		}
	}

	// 振り分け終了したら空にする
	m_addList.clear();
}

void BaseScene::Erase()
{
	auto EraseObjects = [&](auto& objects)
		{
			objects.erase(
				std::remove_if(objects.begin(), objects.end(),
					[&](const std::unique_ptr<GameObject>& obj)
					{
						if (!obj->IsDead())
						{
							return false;
						}

						if (m_sceneImGui.GetSelctObject() == obj.get())
						{
							m_sceneImGui.SelectClear();
						}

						return true;
					}),
				objects.end()
			);
		};

	EraseObjects(m_opaqueObjList);
	EraseObjects(m_transparentObjList);
	EraseObjects(m_uiObjList);
}