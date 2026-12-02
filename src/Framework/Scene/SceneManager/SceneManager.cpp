// ==========================
// Includes
// ==========================
#include "SceneManager.h"
#include "../BaseScene/BaseScene.h"
#include "../../../Application/Scene/GameScene/GameScene.h"
#include "../../../Application/Scene/LoadingScene/LoadingScene.h"
#include "../../../Application/Scene/TitleScene/TitleScene.h"
#include "../../../Application/Scene/ResultScene/ResultScene.h"
#include "../../../Application/Scene/GameOverScene/GameOverScene.h"

#include "../../Renderer/Raytracing/RaytracingManager.h"

SceneManager::SceneManager()
{
	Engine::Core::DebugUIManager::GetInstance().Register("SceneManager", [this]() {
		this->DrawImGui();
		});
	m_currentFilePath = "";
}

SceneManager::~SceneManager()
{
	Engine::Core::DebugUIManager::GetInstance().Unregister("SceneManager");
}

void SceneManager::StartLoadingScene(SceneType type)
{
	if (m_isLoading || m_hasPendingLoadingRequest) return;

	if (type == SceneType::Loading) return;

	m_pendingLoadingType	   = type;
	m_hasPendingLoadingRequest = true;

	// 現在再生してるエフェクトを止める
	App::GetInstance().GetResourceManager().GetEffectManager().StopAll();
}

void SceneManager::UpdateSceneLoading()
{
	if (!m_isLoading || !m_loadingScene) return;

	// ロード完了後は切り替え処理
	if (m_waitingForFirstSceneRender) return;

	// モデル解析・GPUリソース生成・オブジェクト初期化
	m_loadingScene->UpdateLoading();

	if (m_loadingScene->HasLoadingFailed())
	{
		Engine::Core::DebugUIManager::GetInstance().AddLog("[ERROR] [SceneManager] GameScene loading failed");

		m_loadingFailed = true;
		m_isLoading		= false;
		m_loadState		= LoadState::Failed;

		m_loadingScene.reset();
		return;
	}

	if (!m_loadingScene->IsLoadingComplete()) return;

	// ロード画面を残すため、まだ切り替えはしない
	m_waitingForFirstSceneRender = true;
	m_loadingHoldFrames = 0;
}

float SceneManager::GetLoadingProgress() const
{
	if (!m_loadingScene)
	{
		return m_loadState == LoadState::Completed ? 1.0f : 0.0f;
	}

	return m_loadingScene->GetLoadingProgress();
}

void SceneManager::Init()
{
	StartLoadingScene(SceneType::Title);
}

void SceneManager::PreUpdate()
{
	BeginPendingLoading();

	// 非同期ロードの進行
	UpdateSceneLoading();

	// シーン切り替え
	if (!m_isLoading && m_currentSceneType != m_nextSceneType)
	{
		ChangeScene();
	}

	// セーブ＆ロードのリクエストを裁く
	if (m_currentScene)
	{
		// ロード中は誤操作によるセーブ・ロードを防ぐ
		if(!m_isLoading)
		{
			SaveDialog();
			LoadDialog();
			CreateNewScene();
		}

		m_currentScene->PreUpdate();
	}
}

void SceneManager::Update()
{
	if (m_currentScene)
	{
		m_currentScene->Update();
	}
}

void SceneManager::PostUpdate()
{
	if (m_currentScene)
	{
		m_currentScene->PostUpdate();
	}
}

void SceneManager::Submit()
{
	if (m_currentScene)
	{
		m_currentScene->Submit();
	}

	if (m_loadingOverlayScene)
	{
		m_loadingOverlayScene->Submit();
	}
}

void SceneManager::Term()
{
	if(m_currentScene)
	{
		m_currentScene->Finalize();
		m_currentScene.reset();
	}
}

void SceneManager::AdvanceLoadingState()
{
	if (m_loadState == LoadState::Preparing)
	{
		m_loadState = LoadState::Initializing;
	}
}

void SceneManager::OnFrameRendered()
{
	if(m_waitingForFirstSceneRender)
	{
		++m_loadingHoldFrames;

		if (m_loadingHoldFrames >= LOADING_HOLD_FRAME_COUNT)
		{
			CompleteSceneLoading();
		}

		return;
	}

	if (!m_loadingOverlayScene) return;

	++m_loadingHoldFrames;

	if (m_loadingHoldFrames >= LOADING_HOLD_FRAME_COUNT)
	{
		m_loadingOverlayScene->Finalize();
		m_loadingOverlayScene.reset();
		m_loadingHoldFrames = 0;
	}
}

void SceneManager::DrawImGui()
{
	ImGuiFileSaveLoad();

	ImGui::Begin("Engine Control");
	{
		ImGui::Text("FPS : %.1f", Engine::Core::Time::GetInstance().GetFPS());

		// FPS制限の設定
		{
			const char* fpsOptions[] = { "Unlimited", "30", "60", "120" ,"144","240"};

			int currentFPS = 0;

			// 現在のFPS制限を取得
			int targetFPS = Engine::Core::Time::GetInstance().GetTargetFPS();

			switch (targetFPS)
			{
			case 0:   currentFPS = 0; break;
			case 30:  currentFPS = 1; break;
			case 60:  currentFPS = 2; break;
			case 120: currentFPS = 3; break;
			case 144: currentFPS = 4; break;
			case 240: currentFPS = 5; break;
			default:  currentFPS = 0; break;
			}

			if (ImGui::Combo("FPS Limit", &currentFPS, fpsOptions, IM_ARRAYSIZE(fpsOptions)))
			{
				const int fpsValues[] = { 0,30,60,120,144,240 };

				Engine::Core::Time::GetInstance().SetTargetFPS(fpsValues[currentFPS]); 
			}
		}

		const char* sceneNames[] =
		{
			"Title",
			"Game",
			"Result",
			"GameOver",
			"Loading",
			"Editor"
		};

		int currentScene = static_cast<int>(m_loadingTargetType);

		if (ImGui::Combo("Scene", &currentScene, sceneNames, IM_ARRAYSIZE(sceneNames)))
		{
			StartLoadingScene(static_cast<SceneType>(currentScene));
		}
	}
	ImGui::End();

	if (m_currentScene != nullptr)
	{
		m_currentScene->DrawImGui();
	}
}

void SceneManager::SetNextScene(SceneType nextScene)
{
	m_nextSceneType = nextScene;
}

Engine::Collision::CollisionManager& SceneManager::GetCollisionManager()
{
	return m_currentScene->GetCollisionManager();
}

void SceneManager::ChangeScene()
{
	if (m_currentScene)
	{
		auto& renderer = App::GetInstance().GetRenderer();

		renderer.WaitGPU();

		App::GetInstance().GetAudioEngine().StopAllReflectionSounds();

		m_currentScene->Finalize();
		m_currentScene.reset();
		renderer.GetRaytracingManager()->ClearData();
	}

	auto& input = Engine::Core::InputManager::GetInstance();

	switch (m_nextSceneType)
	{
	case SceneManager::SceneType::Title:
		m_currentScene = std::make_unique<TitleScene>();
		input.ChangeMouseMode(SceneType::Title);
		break;

	case SceneManager::SceneType::Loading:
		m_currentScene = std::make_unique<LoadingScene>();
		m_loadState = LoadState::None;
		break;

	case SceneManager::SceneType::Game:
		m_currentScene = std::make_unique<GameScene>();
		m_loadState = LoadState::Preparing;
		input.ChangeMouseMode(SceneType::Game);
		break;

	case SceneManager::SceneType::Result:
		m_currentScene = std::make_unique<ResultScene>();
		input.ChangeMouseMode(SceneType::Result);
		break;

	case SceneManager::SceneType::GameOver:
		m_currentScene = std::make_unique<GameOverScene>();
		input.ChangeMouseMode(SceneType::GameOver);
		break;
	default:
		break;
	}

	m_currentSceneType = m_nextSceneType;

	if(m_currentScene)
	{
		auto& renderer = App::GetInstance().GetRenderer();
		m_currentScene->Init(&renderer);
	}
}

void SceneManager::BeginPendingLoading()
{
	if (!m_hasPendingLoadingRequest) return;

	m_hasPendingLoadingRequest = false;

	auto& renderer = App::GetInstance().GetRenderer();

	auto nextScene = CreateScene(m_pendingLoadingType);

	if (!nextScene)
	{
		Engine::Core::DebugUIManager::GetInstance().AddLog("[ERROR] [SceneManager] Failed to create target scene.");

		return;
	}

	const std::string filePath = nextScene->GetSceneFilePath();

	if (filePath.empty())
	{
		Engine::Core::DebugUIManager::GetInstance().AddLog("[ERROR] [SceneManager] Scene file path is empty.");

		return;
	}

	m_loadingTargetType = m_pendingLoadingType;

	m_isLoading		= true;
	m_loadingFailed = false;
	m_loadState		= LoadState::Preparing;

	SetNextScene(SceneType::Loading);
	ChangeScene();

	m_loadingScene = std::move(nextScene);
	m_loadingScene->Init(&renderer);

	if (!m_loadingScene->PrepareLoading(filePath))
	{
		Engine::Core::DebugUIManager::GetInstance().AddLog("[ERROR] [SceneManager] Failed to prepare target scene.");

		m_loadingFailed = true;
		m_isLoading		= false;
		m_loadState		= LoadState::Failed;
		m_loadingScene.reset();
	}
}

void SceneManager::CompleteSceneLoading()
{
	if (!m_loadingScene) return;

	auto& renderer = App::GetInstance().GetRenderer();
	renderer.WaitGPU();
	
	m_loadingOverlayScene = std::move(m_currentScene);

	m_currentScene		= std::move(m_loadingScene);
	m_currentSceneType	= m_nextSceneType;

	Engine::Core::InputManager::GetInstance().ChangeMouseMode(m_loadingTargetType);

	m_isLoading					 = false;
	m_waitingForFirstSceneRender = false;
	m_loadState					 = LoadState::Completed;

	m_loadingHoldFrames = 0;
}

std::unique_ptr<BaseScene> SceneManager::CreateScene(SceneType type)
{
	switch (type)
	{
	case SceneType::Title:
		return std::make_unique<TitleScene>();

	case SceneType::Game:
		return std::make_unique<GameScene>();

	case SceneType::Result:
		return std::make_unique<ResultScene>();

	case SceneType::GameOver:
		return std::make_unique<GameOverScene>();

	default:
		return nullptr;
	}
}

void SceneManager::ImGuiFileSaveLoad()
{
	auto& input		= Engine::Core::InputManager::GetInstance();
	auto& kbState	= input.GetKeyboardState();
	auto& kbTracker = input.GetKeyboardTracker();

	// ImGuiがキー入力を占有している時はショートカットキー無効
	bool isImGuiUsingKeyboard = ImGui::GetIO().WantCaptureKeyboard;

	bool pressCtrlS		 = false;
	bool pressCtrlShiftS = false;
	bool pressCtrlL		 = false;
	bool pressCtrlN		 = false;

	// ショートカットキーの入力判断
	if (!isImGuiUsingKeyboard)
	{
		bool isCtrlDown  = kbState.IsKeyDown(DirectX::Keyboard::Keys::LeftControl) ||
						   kbState.IsKeyDown(DirectX::Keyboard::Keys::RightControl);
		bool isShiftDown = kbState.IsKeyDown(DirectX::Keyboard::Keys::LeftShift) ||
						   kbState.IsKeyDown(DirectX::Keyboard::Keys::RightShift);

		if (isCtrlDown)
		{
			if (isShiftDown)
			{
				pressCtrlShiftS = kbTracker.pressed.IsKeyDown(DirectX::Keyboard::S);
			}
			else
			{
				pressCtrlS = kbTracker.pressed.IsKeyDown(DirectX::Keyboard::S);
				pressCtrlL = kbTracker.pressed.IsKeyDown(DirectX::Keyboard::L);
				pressCtrlN = kbTracker.pressed.IsKeyDown(DirectX::Keyboard::N);
			}
		}
	}

	// メニューバー描画
	if (ImGui::BeginMainMenuBar())
	{
		if (ImGui::BeginMenu("File"))
		{
			// 新規シーン
			if (ImGui::MenuItem("New Scene", "Ctrl+N") || pressCtrlN)
			{
				m_newSceneRequested = true;
			}

			// セーブ
			if (ImGui::MenuItem("Save Scene", "Ctrl+S") || pressCtrlS)
			{
				m_saveRequested = true;
			}

			if (ImGui::MenuItem("Save Scene As...", "Ctrl+Shift+S") || pressCtrlShiftS)
			{
				m_saveAsRequested = true;
			}

			ImGui::Separator();

			// ロード
			if (ImGui::MenuItem("Load Scene...", "Ctrl+L") || pressCtrlL)
			{
				m_loadRequested = true;
			}

			ImGui::EndMenu();
		}
		ImGui::EndMainMenuBar();
	}

	// メニューを閉じていてもショートカットを動かす
	if (pressCtrlN)			m_newSceneRequested = true;
	if (pressCtrlS)			m_saveRequested		= true;
	if (pressCtrlShiftS)	m_saveAsRequested	= true;
	if (pressCtrlL)			m_loadRequested		= true;
}

void SceneManager::SaveDialog()
{
	const char* jsonFilter = "JSON Files (*.json)\0*.json\0All Files (*.*)\0*.*\0";
	if (m_saveRequested)
	{
		m_saveRequested = false;

		if (!m_currentFilePath.empty())
		{
			if (m_currentScene->SaveToFile(m_currentFilePath))
			{
				Engine::Core::DebugUIManager::GetInstance().AddLog("[INFO] Save Corrected\n");
			}
		}
		else
		{
			m_saveAsRequested = true;
		}
	}

	if (m_saveAsRequested)
	{
		m_saveAsRequested = false;

		std::string dummyPath = "Assets/Data/Json/scene.json";
		if (Window::SaveFileDialog(dummyPath, "Save New Scene", jsonFilter, "json"))
		{
			m_currentFilePath = dummyPath;
			if (m_currentScene->SaveToFile(m_currentFilePath))
			{
				Engine::Core::DebugUIManager::GetInstance().AddLog("[INFO] Save Corrected\n");
			}
		}
	}
}

void SceneManager::LoadDialog()
{
	if (!m_loadRequested) return;
	m_loadRequested = false;

	std::string targetPath;

	if (!m_currentFilePath.empty())
	{
		targetPath = m_currentFilePath;
	}
	else
	{
		targetPath = "Assets/Data/Json/";
	}

	if (Window::OpenFileDialog(targetPath, "Open Scene", Engine::Config::Filter::Scene))
	{
		m_currentFilePath = targetPath;
		if (m_currentScene->LoadFromFile(m_currentFilePath))
		{
			Engine::Core::DebugUIManager::GetInstance().AddLog("[INFO] " + m_currentFilePath + "File Load Corrected\n");
		}
	}
}

void SceneManager::CreateNewScene()
{
	if (!m_newSceneRequested) return;

	m_newSceneRequested = false;

	auto& renderer = App::GetInstance().GetRenderer();

	renderer.WaitGPU();

	m_currentScene->Finalize();

	m_currentScene->ClearScene();
	renderer.GetRaytracingManager()->ClearData();
}
