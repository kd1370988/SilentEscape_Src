#include "SceneLoader.h"
#include "../../../Renderer/RenderPass/RenderPassManager/RenderPassManager.h"

void SceneLoader::Serialize(nlohmann::json& outJson) const
{
	outJson["CollisionCenterGUID"] = m_pScene->GetCollisionCenterGUID();

	// FPS制限
	outJson["FPSLimit"] = Engine::Core::Time::GetInstance().GetTargetFPS();

	// シーンの環境設定
	nlohmann::json envJson;

	// IBLのファイルパス
	envJson["IBLFilePath"] = m_pScene->GetIBLTextureFilePath();

	// その他環境設定
	m_pScene->GetLightManager().Serialize(envJson);

	outJson["EnvironmentSettings"] = envJson;

	// ポストプロセス設定
	nlohmann::json postProcessJson;

	App::GetInstance().GetRenderer().GetRenderPassManager()->GetPostProcessManager()->Serialize(postProcessJson);

	outJson["PostProcessSettings"] = postProcessJson;

	// ゲームオブジェクト
	outJson["GameObjects"] = nlohmann::json::array();

	auto SerializeRootOnly = [&](const auto& objList)
		{
			for (auto& obj : objList)
			{
				if (obj->GetParent() == nullptr)
				{
					nlohmann::json objJson;
					obj->Serialize(objJson);
					outJson["GameObjects"].push_back(objJson);
				}
			}
		};

	SerializeRootOnly(m_pScene->GetTransparentObjList());
	SerializeRootOnly(m_pScene->GetOpaqueObjList());
	SerializeRootOnly(m_pScene->GetUIObjList());
}

bool SceneLoader::SaveToFile(const std::string & filepath)
{
	std::ofstream ofs(filepath);
	if (!ofs) return false;

	// シリアライズ
	nlohmann::json serial = nlohmann::json::object();
	Serialize(serial);

	// インデント幅を４にして出力
	ofs << serial.dump(4);

	return true;
}

void SceneLoader::Deserialize(const nlohmann::json& jsonObj)
{
	if (jsonObj.contains("CollisionCenterGUID"))
	{
		std::string strGuid = jsonObj["CollisionCenterGUID"].get<std::string>();
		m_pScene->SetCollisionCenterGUID(strGuid);
	}

	// FPS制限
	if (jsonObj.contains("FPSLimit"))
	{
		int fpsLimit = jsonObj["FPSLimit"].get<int>();
		Engine::Core::Time::GetInstance().SetTargetFPS(fpsLimit);
	}

	// 環境設定
	if (jsonObj.contains("EnvironmentSettings"))
	{
		const auto& envJson = jsonObj["EnvironmentSettings"];

		// IBLパス
		if (envJson.contains("IBLFilePath"))
		{
			std::string filePath = envJson["IBLFilePath"].get<std::string>();

			m_pScene->SetIBLTextureFilePath(filePath);

			uint32_t index = 0;
			if (!filePath.empty() && filePath != "Assets/Texture/IBL/")
			{
				index = App::GetInstance().GetResourceManager().GetTextureManager().LoadTexture(filePath, false)->GetDescriptorIndex();
			}
			else
			{
				index = App::GetInstance().GetResourceManager().GetTextureManager().LoadTexture("Assets/Textures/IBL/CloudSkySpecularHDR.dds", false)->GetDescriptorIndex();
			}
			m_pScene->SetIBLTextureIndex(index);
		}

		// その他環境設定
		m_pScene->GetLightManager().Deserialize(envJson);
	}

	// ポストプロセス設定
	if (jsonObj.contains("PostProcessSettings"))
	{
		App::GetInstance().GetRenderer().GetRenderPassManager()->GetPostProcessManager()->Deserialize(jsonObj["PostProcessSettings"]);
	}

	if (!jsonObj.contains("GameObjects")) return;

	for (auto& jsonData : jsonObj["GameObjects"])
	{
		LoadObjectTree(jsonData, nullptr);
	}

	// オブジェクトを割り振り
	m_pScene->AllocatList();
}

bool SceneLoader::LoadFromFile(const std::string & filepath)
{
	m_pScene->Finalize();
	m_pScene->m_sceneImGui.SelectClear();

	nlohmann::json serial;
	if (!ReadSceneJson(filepath, serial))
	{
		Engine::Core::DebugUIManager::GetInstance().AddLog("[ERROR] [BaseScene] Failed to read scene JSON: " + filepath);
		return false;
	}

	Deserialize(serial);

	m_pScene->InitializeObjects();

	return true;
}

bool SceneLoader::PrepareLoading(const std::string& filepath)
{
	m_pScene->m_sceneImGui.SelectClear();

	nlohmann::json serial;
	if (!ReadSceneJson(filepath, serial))
	{
		Engine::Core::DebugUIManager::GetInstance().AddLog("[ERROR] [BaseScene] Failed to read scene JSON: " + filepath);

		m_loadingPhase = LoadingPhase::Failed;
		return false;
	}

	try
	{
		// JSONからオブジェクトを生成し、設定を復元
		Deserialize(serial);

		// モデルのCPU解析を非同期で開始
		BeginLoading();

		return m_loadingPhase != LoadingPhase::Failed;
	}
	catch (const std::exception& e)
	{
		Engine::Core::DebugUIManager::GetInstance().AddLog(std::string("[ERROR] [BaseScene] PrepareLoading failed: ") + e.what());

		m_loadingPhase = LoadingPhase::Failed;
		return false;
	}
}

bool SceneLoader::UpdateLoading()
{
	switch (m_loadingPhase)
	{
	case SceneLoader::LoadingPhase::None:
		return false;

	case SceneLoader::LoadingPhase::LoadingModelData:
		PollResourceLoading();
		break;

	case SceneLoader::LoadingPhase::CreatingGpuResources:
		CreateLoadedModels();
		break;

	case SceneLoader::LoadingPhase::InitializeingObjects:
		m_pScene->InitializeObjects();
		m_loadingPhase = LoadingPhase::Completed;
		break;

	case SceneLoader::LoadingPhase::Completed:
		return true;

	case SceneLoader::LoadingPhase::Failed:
		return false;
	}

	return m_loadingPhase == LoadingPhase::Completed;
}

float SceneLoader::GetLoadingProgress() const
{
	switch (m_loadingPhase)
	{
	case SceneLoader::LoadingPhase::None:
		return 0.0f;

	case SceneLoader::LoadingPhase::LoadingModelData:
	{
		if (m_totalModelCount <= 0) return 0.05f;

		const float ratio = static_cast<float>(m_loadedModelCount) / static_cast<float>(m_totalModelCount);

		// CPU解析は全体の８０％として表示
		return 0.8f * ratio;
	}

	case SceneLoader::LoadingPhase::CreatingGpuResources:
	{
		if (m_modelPathsToCreate.empty()) return 0.8f;

		const float ratio = static_cast<float>(m_nextModelIndex) / static_cast<float>(m_modelPathsToCreate.size());

		return 0.8f + 0.15f * ratio;
	}

	case SceneLoader::LoadingPhase::InitializeingObjects:
		return 0.97f;

	case SceneLoader::LoadingPhase::Completed:
		return 1.0f;

	case SceneLoader::LoadingPhase::Failed:
		return 0.0f;
	}
	return 0.0f;
}

void SceneLoader::StartResourceLoading(const ResourceCollector& collector)
{
	auto& modelManager = App::GetInstance().GetResourceManager().GetModelManager();

	for (const auto& path : collector.GetModels())
	{
		// 同じパスの重複登録を防ぐ
		if (m_modelLoadFutures.contains(path))
		{
			continue;
		}

		m_modelLoadFutures.emplace(path, modelManager.LoadModelDataAsync(path));
	}

	m_totalModelCount = m_modelLoadFutures.size();
}

void SceneLoader::PollResourceLoading()
{
	for (auto it = m_modelLoadFutures.begin(); it != m_modelLoadFutures.end();)
	{
		auto& future = it->second;

		if (future.wait_for(std::chrono::seconds(0)) != std::future_status::ready)
		{
			++it;
			continue;
		}

		std::unique_ptr<ResModel> model;

		try
		{
			model = future.get();
		}
		catch (const std::exception& e)
		{
			Engine::Core::DebugUIManager::GetInstance().AddLog(std::string("[ERROR] [BaseScene] Async model loading failed: ") + e.what());

			m_loadingPhase = LoadingPhase::Failed;
			return;
		}
		catch (...)
		{
			Engine::Core::DebugUIManager::GetInstance().AddLog("[ERROR] [BaseScene] Async model loading failed: unknown exception");

			m_loadingPhase = LoadingPhase::Failed;
			return;
		}

		if (!model)
		{
			Engine::Core::DebugUIManager::GetInstance().AddLog("[ERROR] [BaseScene] Failed to load model: " + it->first);

			m_loadingPhase = LoadingPhase::Failed;
			return;
		}

		m_loadedModelData.emplace(it->first, std::move(model));
		++m_loadedModelCount;

		it = m_modelLoadFutures.erase(it);
	}

	// まだ未完了のモデルがある
	if (!m_modelLoadFutures.empty())
	{
		return;
	}

	// CPU解析完了後、GPU作成段階へ進む
	m_modelPathsToCreate.clear();

	for (const auto& [path, modelData] : m_loadedModelData)
	{
		m_modelPathsToCreate.push_back(path);
	}

	m_nextModelIndex = 0;
	m_loadingPhase = LoadingPhase::CreatingGpuResources;
}

bool SceneLoader::CreateLoadedModels()
{
	// 全てのモデルを作成済み
	if (m_nextModelIndex >= m_modelPathsToCreate.size())
	{
		m_loadedModelData.clear();
		m_loadingPhase = LoadingPhase::InitializeingObjects;
		return true;
	}

	const std::string& path = m_modelPathsToCreate[m_nextModelIndex];

	auto it = m_loadedModelData.find(path);

	if (it == m_loadedModelData.end() || !it->second)
	{
		Engine::Core::DebugUIManager::GetInstance().AddLog("[ERROR] [BaseScene] Model data is missing: " + path);

		m_loadingPhase = LoadingPhase::Failed;
		return false;
	}

	try
	{
		auto& modelManager = App::GetInstance().GetResourceManager().GetModelManager();

		modelManager.CreateModelFromData(path, std::move(*it->second));

		++m_nextModelIndex;
	}
	catch (const std::exception& e)
	{
		Engine::Core::DebugUIManager::GetInstance().AddLog(std::string("[ERROR] [BaseScene] GPU model creation failed: ") + e.what());

		m_loadingPhase = LoadingPhase::Failed;
		return false;
	}

	return false;
}

bool SceneLoader::ReadSceneJson(const std::string& filepath, nlohmann::json& outJson)
{
	try
	{
		std::ifstream file(filepath);

		if (!file.is_open()) return false;

		file >> outJson;
		return true;
	}
	catch (const std::exception&)
	{
		return false;
	}
}

void SceneLoader::BeginLoading()
{
	m_modelLoadFutures.clear();
	m_loadedModelData.clear();

	m_modelPathsToCreate.clear();
	m_nextModelIndex = 0;

	m_loadedModelCount = 0;
	m_totalModelCount = 0;
	m_loadingPhase = LoadingPhase::LoadingModelData;

	// シーン内で必要なリソースを収集
	ResourceCollector collecor = m_pScene->CollectSceneResources();

	// モデルのCPU解析を非同期で開始
	StartResourceLoading(collecor);

	// モデルが０件なら次の段階に進める
	if (m_modelLoadFutures.empty())
	{
		m_loadingPhase = LoadingPhase::CreatingGpuResources;
	}
}

GameObject* SceneLoader::LoadObjectTree(const nlohmann::json& jsonData, GameObject* parent)
{
	auto obj = m_pScene->CreateGameObject(jsonData);

	if (!obj)return nullptr;

	GameObject* objPtr = obj.get();

	// Sceneの設定
	obj->SetOwnerScene(m_pScene);

	// データ読み込み
	obj->Deserialize(jsonData, m_pScene->GetCollisionManager());

	if (parent != nullptr)
	{
		objPtr->SetParentKeepLocal(parent);
	}

	m_pScene->AddObject(std::move(obj));

	if (jsonData.contains("Children"))
	{
		for (const auto& childJson : jsonData["Children"])
		{
			LoadObjectTree(childJson, objPtr);
		}
	}

	return objPtr;
}
