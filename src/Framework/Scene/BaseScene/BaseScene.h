#pragma once
// ==========================
// Includes
// ==========================
#include "../../GameObject/GameObject.h"
#include "../../Graphics/Light/LightManager.h"
#include "../../../Application/GameObject/Interaction/Manager/InteractionManager.h"
#include "ImGui/SceneImGui.h"
#include "Loader/SceneLoader.h"
#include <Framework/Utility/Guid.h>

// =================================
// Forward Declarations
// =================================
class Renderer;
class EnemyBase;
class ObjectTrackingCamera;

// ==========================
// BaseScene Class
// ==========================
class BaseScene
{
public:

	BaseScene();
	virtual ~BaseScene();

	void ClearScene();

	virtual void Init(Renderer* pRenderer);
	void		 PreUpdate();
	void		 Update();
	void		 PostUpdate();
	virtual void Submit() {}
	virtual void Finalize();
	
	virtual void DrawImGui();

	const std::vector<std::unique_ptr<GameObject>>& GetOpaqueObjList() const 
	{
		return m_opaqueObjList;
	}
	const std::vector<std::unique_ptr<GameObject>>& GetTransparentObjList() const 
	{
		return m_transparentObjList;
	}
	const std::vector<std::unique_ptr<GameObject>>& GetUIObjList() const 
	{
		return m_uiObjList;
	}

	void AddObject(std::unique_ptr<GameObject> obj)
	{
		m_addList.emplace_back(std::move(obj));
	}

	// Json : Serialize / Deserialize
	// クラス内容をデータ化
	void Serialize(nlohmann::json& outJson) const;
	// ファイルへ保存
	bool SaveToFile(const std::string& filepath);

	// データからクラス内容を設定
	void Deserialize(const nlohmann::json& jsonObj);
	// ファイルから読み込み
	bool LoadFromFile(const std::string& filepath);

	bool PrepareLoading(const std::string& filepath);

	bool UpdateLoading();

	bool IsLoadingComplete() const { return m_sceneLoader.IsLoadingComplete(); }
	bool HasLoadingFailed() const  { return m_sceneLoader.HasLoadingFailed();    }
	float GetLoadingProgress() const { return m_sceneLoader.GetLoadingProgress(); }

	// コリジョンマネージャーを取得
	Engine::Collision::CollisionManager& GetCollisionManager()
	{
		return m_collisionManager;
	}

	// インタラクションマネージャーを取得
	InteractionManager& GetInteractionManager()
	{
		return m_interactionManager;
	}

	// イベントマネージャーを取得
	Engine::Core::Event::EventManager& GetEventManager()
	{
		return m_eventManager;
	}

	// アンビエントマネージャーを取得
	Engine::Light::LightManager& GetLightManager()
	{
		return m_lightManager;
	}

	// オブジェクト検索関数
	GameObject* FindObjectByGuid(const Engine::Util::Guid& targetGuid);

	GameObject* FindObjectByType(GameObject::ObjectType targetType)
	{
		std::function<GameObject* (GameObject*)> searchFunc =
			[&](GameObject* node)->GameObject*
			{
				if (!node) return nullptr;

				if (node->GetObjectType() == targetType)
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

		auto searchList =
			[&](const std::vector<std::unique_ptr<GameObject>>& list) -> GameObject*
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

	std::vector<std::unique_ptr<GameObject>>* GetObjectList(GameObject* object);

	void SetMainCamera(ObjectTrackingCamera* camera);

	ObjectTrackingCamera* GetMainObjectTrackingCamera() const
	{
		return m_pMainObjectTrackingCamera;
	}

	std::shared_ptr<Camera> GetMainGameCamera() const 
	{
		if(auto camera = m_spGameCamera; camera)
		{
			return camera;
		}
		else
		{
			return nullptr;
		}
	}

	// シーンのファイルパスを取得
	void SetSceneFilePath(const std::string& filePath)
	{
		m_sceneFilePath = filePath;
	}
	const std::string& GetSceneFilePath() const
	{
		return m_sceneFilePath;
	}

	// IBLテクスチャのインデックスを取得
	uint32_t GetIBLTextureIndex() const
	{
		return m_iblTextureIndex;
	}
	void SetIBLTextureIndex(uint32_t index)
	{
		m_iblTextureIndex = index;
	}

	std::string GetIBLTextureFilePath() const
	{
		return m_iblFilePath;
	}
	void SetIBLTextureFilePath(const std::string path)
	{
		m_iblFilePath = path;
	}

	std::string GetCollisionCenterGUID() const
	{
		return m_collisionCenterGuid.ToString();
	}
	void SetCollisionCenterGUID(const std::string Guid)
	{
		m_collisionCenterGuid.FromString(Guid);
	}

	virtual SceneManager::SceneType GetSceneType() = 0;

protected:

	// 派生先での更新処理	
	virtual void Event() {}

	ResourceCollector CollectSceneResources();

	Renderer* m_pRenderer = nullptr;

	// シーン上のオブジェクトを管理するためのベクター
	std::vector<std::unique_ptr<GameObject>> m_addList;				// 一時保管用
	std::vector<std::unique_ptr<GameObject>> m_opaqueObjList;		// 不透明オブジェクト
	std::vector<std::unique_ptr<GameObject>> m_transparentObjList;	// 半透明オブジェクト
	std::vector<std::unique_ptr<GameObject>> m_uiObjList;			// 2Dオブジェクト

	// シーンの当たり判定を管理する
	// インタラクトを管理
	// イベントを管理する
	// シーンの環境を管理する
	Engine::Collision::CollisionManager m_collisionManager;
	InteractionManager					m_interactionManager;
	Engine::Core::Event::EventManager	m_eventManager;
	Engine::Light::LightManager			m_lightManager;

	ObjectTrackingCamera*	m_pMainObjectTrackingCamera = nullptr;
	std::shared_ptr<Camera> m_spGameCamera;

	// シーンのIBLテクスチャインデックス/ファイルパス
	uint32_t	m_iblTextureIndex = 0;
	std::string m_iblFilePath = "";

private:

	std::unique_ptr<GameObject> CreateGameObject(const nlohmann::json& jsonData);
	void InitializeObjects();

	GameObject* LoadObjectTree(const nlohmann::json& jsonData, GameObject* parent)
	{
		return m_sceneLoader.LoadObjectTree(jsonData, parent);
	}

	void AllocatList();
	void Erase();

	enum class LoadingPhase
	{
		None,
		LoadingModelData,
		CreatingGpuResources,
		InitializeingObjects,
		Completed,
		Failed
	};

	SceneImGui  m_sceneImGui;
	SceneLoader m_sceneLoader;

	// 当たり判定の中心オブジェクトのGUID
	Engine::Util::Guid m_collisionCenterGuid;

	// シーンパス
	std::string m_sceneFilePath;

private:
	friend class SceneImGui;
	friend class SceneLoader;
};