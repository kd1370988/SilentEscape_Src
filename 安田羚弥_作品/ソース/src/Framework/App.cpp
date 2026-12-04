// ==========================
// Includes
// ==========================
#include "App.h"

#include "Renderer/Camera/EditorCamera/EditorCamera.h"
#include "Scene/BaseScene/BaseScene.h"

void App::Run()
{
	// 初期化に成功した場合のみループを実行
	if (InitApp())
	{
		MainLoop();
	}

	// 初期化に失敗した場合、またはループ終了後に終了処理を実行
	TermApp();
}

void App::OnMsgProc(HWND hWnd, UINT msg, WPARAM wp, LPARAM lp)
{
	// キーボードの処理
	if ((msg == WM_KEYDOWN)
		|| (msg == WM_SYSKEYDOWN)
		|| (msg == WM_KEYUP)
		|| (msg == WM_SYSKEYUP))
	{
		DWORD mask = (1 << 29);

		auto isKeyDown = (msg == WM_KEYDOWN || msg == WM_SYSKEYDOWN);
		auto isAltDown = ((lp & mask) != 0);
		auto keyCode   = uint32_t(wp);

		if (isKeyDown)
		{
			switch (keyCode)
			{
			case VK_ESCAPE:
			{
				PostQuitMessage(0);
			}
			break;
			}
		}

	}
}

void App::ChangeEditorMode()
{
	// モードが切り替わったかどうかを記録
	bool modeChanged = false;

	// エディタモード中のみ、ImGuiでモード切替UIを表示
	if(m_isEditorMode)
	{
		ImGui::Begin("Editor Settings");
		ImGui::Text("Camera Mode:");
		ImGui::SameLine();

		if (m_isEditorMode)
		{
			// 現在のモードを緑色のボタンで表示する
			ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.2f, 0.6f, 0.2f, 1.0f));

			if (ImGui::Button(" [ Editor ] "))
			{
				m_isEditorMode = false;
				modeChanged = true;
			}

			ImGui::PopStyleColor();
		}
		else
		{
			// ゲームモードを青色のボタンで表示する
			ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.2f, 0.4f, 0.8f, 1.0f));
			if (ImGui::Button(" [ Game ] "))
			{
				m_isEditorMode = true;
				modeChanged = true;
			}
			ImGui::PopStyleColor();
		}
		ImGui::End();
	}

	// Tabキーでモード切り替えを行う
	auto& inputManager = Engine::Core::InputManager::GetInstance();
	auto& keyTracker   = inputManager.GetKeyboardTracker();

	if (keyTracker.pressed.Tab)
	{
		m_isEditorMode = !m_isEditorMode;
		modeChanged = true;
	}

	// モードが切り替わった場合はマウスの入力モードも切り替える
	if (modeChanged)
	{
		if (m_isEditorMode)
		{
			// エディタモードではエディタ用のマウス操作にする
			inputManager.ChangeMouseMode(SceneManager::SceneType::Editor);
		}
		else
		{
			// ゲームモードでは現在のシーンに応じたマウス操作にする
			inputManager.ChangeMouseMode(m_sceneManager.GetCurrentScene()->GetSceneType());
		}
	}
}

void App::SetMainCamera()
{
	std::shared_ptr<Camera> activeCamera = nullptr;

	if (m_isEditorMode)
	{
		// エディタモードではエディタ用カメラを使用する
		activeCamera = m_spEditorCamera;
	}
	else
	{
		// ゲームモードでは現在のシーンのカメラを使用する
		if (auto currentScene = m_sceneManager.GetCurrentScene())
		{
			activeCamera = currentScene->GetMainGameCamera();
		}
	}

	// 有効なカメラが存在する場合のみ、レンダラーに設定する
	if (activeCamera)
	{
		m_renderer.SetActiveCamera(activeCamera);
	}
}

void App::OnResize(uint32_t width, uint32_t height)
{
	// ウィンドウサイズが0の場合はリサイズ処理を行わない
	if (width == 0 || height == 0) return;

	// レンダラーのリサイズ処理を行う
	if (!m_renderer.OnResize(width, height)) return;

	// アスペクト比を計算してカメラに設定する
	float aspectRatio = static_cast<float>(width) / static_cast<float>(height);

	// エディタカメラとゲームカメラのアスペクト比を更新する
	if (m_spEditorCamera)
	{
		//m_spEditorCamera->SetAspectRatio(aspectRatio);
	}

	// 現在のシーンのカメラのアスペクト比を更新する
	if (auto currentScene = m_sceneManager.GetCurrentScene())
	{
		if (auto gameCamera = currentScene->GetMainGameCamera())
		{
			//gameCamera->SetAspectRatio(aspectRatio);
		}
	}
}

bool App::InitApp()
{
	// ウィンドウの初期化
	if (!m_window.InitWnd())
	{
		return false;
	}

	// WindowのImGui登録
	Engine::Core::DebugUIManager::GetInstance().Register(
		"Window",
		[this]()
		{
			// ウィンドウが閉じている場合は描画を終了する
			if (!ImGui::Begin("Window"))
			{
				ImGui::End();
				return;
			}

			// 現在のフルスクリーン状態を取得する
			bool fullscreen = m_window.IsBorderlessFullscreen();

			// ボーダーレスフルスクリーンの切り替え処理をする
			if (ImGui::Checkbox("Borderless Fullscreen", &fullscreen))
			{
				m_window.SetBorderlessFullscreen(fullscreen);
			}

			// 現在のウィンドウ解像度を表示する
			ImGui::Text("Resolution: %u x %u", m_window.GetWidth(), m_window.GetHeight());

			ImGui::End();
		});


	// D3Dの初期化処理
	m_graphics.SetWindowHandle(m_window.GetHandle());
	if (!m_graphics.InitD3D())
	{
		return false;
	}

	// タイマー初期化
	Engine::Core::Time::GetInstance().Init();

	// リソースマネージャー
	m_resourceManager.InitResource(&m_graphics);

	// レンダラークラス初期化
	if (!m_renderer.InitRenderer(&m_graphics, m_window.GetHandle(), m_window.GetWidth(), m_window.GetHeight()))
	{
		return false;
	}

	// エフェクト初期化
	m_resourceManager.GetEffectManager().Init();

	// サウンドエンジン初期化
	m_audioEngine.Init();

	// シーンマネージャー
	m_sceneManager.Init();

	// エディタカメラの生成
	m_spEditorCamera = std::make_shared<EditorCamera>();

	return true;
}

void App::TermApp()
{
	// GPUで実行中の処理が完了するまで待機する
	// 描画リソースを解放する前に、GPUによる仕様が終わっていることを保証する
	m_renderer.WaitGPU();

	// ImGuiのUI管理システムを終了する
	Engine::Core::DebugUIManager::GetInstance().Term();

	// コマンドアロケータとコマンドリストをリセットする
	auto* pCmdList  = m_renderer.GetCommandList();
	auto* pCmdAlloc = m_renderer.GetCommandAllocator();

	pCmdAlloc->Reset();
	pCmdList->Reset(pCmdAlloc, nullptr);
	pCmdList->Close();

	// シーンマネージャー終了処理
	m_sceneManager.Term();

	// レンダラー終了処理
	m_renderer.Term();

	// リソースマネージャー終了処理
	m_resourceManager.Term();

	// D3Dの終了処理
	m_graphics.TermD3D();

	// ウィンドウの終了処理
	m_window.TermWnd();
}

void App::MainLoop()
{
	MSG msg = {};

	// WM_QUITを受け取るまでApplicationを実行する
	while (WM_QUIT != msg.message)
	{
		// ウィンドウメッセージがある場合は、メッセージ処理を優先する
		if (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE) == TRUE)
		{
			// メッセージ処理
			TranslateMessage(&msg);
			DispatchMessage(&msg);
		}
		else
		{
			// 時間更新
			auto& time = Engine::Core::Time::GetInstance();
			time.Update();

			// ImGuiフレーム開始
			Engine::Core::DebugUIManager::GetInstance().BeginFrame();

			// インプット更新
			Engine::Core::InputManager::GetInstance().Update();

			// サウンド更新
			m_resourceManager.GetSoundManager().Update();
			m_audioEngine.Update();

			// エディタモード中はエディタカメラを更新する
			if (m_isEditorMode && m_spEditorCamera)
			{
				m_spEditorCamera->Update();
			}

			// シーン更新処理
			m_sceneManager.PreUpdate();
			m_sceneManager.Update();
			m_sceneManager.PostUpdate();

			// エフェクト更新
			m_resourceManager.GetEffectManager().Update();

			// ImGuiの構築
			Engine::Core::DebugUIManager::GetInstance().DrawRegisteredUIs();

			//モード選択
			ChangeEditorMode();

			// ImGui描画
			Engine::Core::DebugUIManager::GetInstance().EndFrame();

			// カメラ登録
			SetMainCamera();

			// シーンのオブジェクトを描画キューに登録
			m_sceneManager.Submit();

			// レンダリング
			m_renderer.RenderScene(m_sceneManager.GetCurrentScene());

			// 描画完了後のシーン処理を実行
			m_sceneManager.OnFrameRendered();

			// 非同期で進行するシーン読み込み処理を更新
			m_sceneManager.AdvanceLoadingState();

			// FPSの更新タイミングでウィンドウタイトルを更新する
			if (time.IsFPSUpdated())
			{
				m_window.UpdateWindowTitle(time.GetFPS());
			}

			// フレームレートを調整
			time.WaitForFrame();
		}
	}
}
