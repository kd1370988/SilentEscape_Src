#pragma once

class SceneLoader
{
public:

	SceneLoader(BaseScene* pScene)
		:m_pScene(pScene)
	{}
	~SceneLoader()
	{
		m_pScene = nullptr;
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

	virtual bool PrepareLoading(const std::string& filepath);

	bool UpdateLoading();

	bool IsLoadingComplete() const { return m_loadingPhase == LoadingPhase::Completed; }
	bool HasLoadingFailed() const { return m_loadingPhase == LoadingPhase::Failed; }
	float GetLoadingProgress() const;

	GameObject* LoadObjectTree(const nlohmann::json& jsonData, GameObject* parent);

private:

	void StartResourceLoading(const ResourceCollector& collector);
	void PollResourceLoading();
	bool CreateLoadedModels();

	static bool ReadSceneJson(const std::string& filepath, nlohmann::json& outJson);
	void BeginLoading();


	enum class LoadingPhase
	{
		None,
		LoadingModelData,
		CreatingGpuResources,
		InitializeingObjects,
		Completed,
		Failed
	};

	BaseScene* m_pScene = nullptr;

	// シーン読み込み状況
	LoadingPhase m_loadingPhase = LoadingPhase::None;
	size_t		 m_totalModelCount = 0;
	size_t		 m_loadedModelCount = 0;

	// シーンオブジェクトモデル読み込み用
	std::unordered_map<std::string, std::future<std::unique_ptr<ResModel>>> m_modelLoadFutures;
	std::unordered_map<std::string, std::unique_ptr<ResModel>>				m_loadedModelData;
	std::vector<std::string> m_modelPathsToCreate;
	size_t					 m_nextModelIndex = 0;
};