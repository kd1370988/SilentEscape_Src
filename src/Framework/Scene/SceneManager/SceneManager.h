#pragma once
#include <Framework/Core/Collision/CollisionManager.h>

// =================================
// Forward Declarations
// =================================
class BaseScene;

// ==========================
// SceneManager Class
// ==========================
class SceneManager
{
public:

	enum class SceneType
	{
		Title,
		Game,
		Result,
		GameOver,

		Loading,
		Editor,
	};

	SceneManager();
	~SceneManager();

	void StartLoadingScene(SceneType type);
	void UpdateSceneLoading();

	bool  IsLoading()			const { return m_isLoading; }
	bool  HasLoadingFailed()	const { return m_loadingFailed; }
	float GetLoadingProgress()	const;

	void Init();
	void PreUpdate();
	void Update();
	void PostUpdate();
	void Submit();
	void Term();

	void AdvanceLoadingState();

	void OnFrameRendered();

	void SetNextScene(SceneType nextScene);

	BaseScene* GetCurrentScene() const
	{
		return m_currentScene.get();
	}

	Engine::Collision::CollisionManager& GetCollisionManager();

private:

	enum class LoadState
	{
		None,
		Preparing,
		Initializing,
		Completed,
		Failed
	};

	void DrawImGui();

	void ChangeScene();
	
	void BeginPendingLoading();
	void CompleteSceneLoading();

	std::unique_ptr<BaseScene> CreateScene(SceneType type);

	void ImGuiFileSaveLoad();
	void SaveDialog();
	void LoadDialog();
	void CreateNewScene();

	std::unique_ptr<BaseScene> m_currentScene		= nullptr;
	std::unique_ptr<BaseScene> m_loadingScene		= nullptr;
	SceneType				   m_currentSceneType	= SceneType::Title;
	SceneType				   m_nextSceneType		= m_currentSceneType;

	bool m_isLoading	 = false;
	bool m_loadingFailed = false;

	std::unique_ptr<BaseScene> m_loadingOverlayScene;

	// ロード完了後の表示維持フレーム数
	static constexpr int LOADING_HOLD_FRAME_COUNT = 10;

	int			m_loadingHoldFrames = 0;

	bool		m_waitingForFirstSceneRender = false;

	bool		m_hasPendingLoadingRequest = false;
	SceneType	m_pendingLoadingType	   = SceneType::Game;

	SceneType	m_loadingTargetType = SceneType::Game;

	LoadState	m_loadState = LoadState::None;

	// 現在開いているファイルのパスを記憶する
	std::string m_currentFilePath	= "";
	bool		m_newSceneRequested = false;
	bool		m_saveRequested		= false;
	bool		m_saveAsRequested	= false;
	bool		m_loadRequested		= false;
};