#pragma once

#define NOMINMAX

class EditorCamera;

// =====================================
// Includes
// =====================================
#include "Graphics/Graphics.h"
#include "Window/Window.h"
#include "ResourceManager/ResourceManager.h"
#include "Renderer/Renderer.h"
#include "Scene/SceneManager/SceneManager.h"
#include "Audio/AudioEngine/AudioEngine.h"

// =====================================
// App Class
// =====================================
class App
{
public:
	
	void Run();

	Window& GetWindow()
	{
		return m_window;
	}

	Graphics& GetGraphics()
	{
		return m_graphics;
	}

	ResourceManager& GetResourceManager()
	{
		return m_resourceManager;
	}

	Renderer& GetRenderer()
	{
		return m_renderer;
	}

	SceneManager& GetSceneManager()
	{
		return m_sceneManager;
	}

	AudioEngine& GetAudioEngine()
	{
		return m_audioEngine;
	}

	void OnMsgProc(HWND hWnd, UINT msg, WPARAM wp, LPARAM lp);

	bool GetMode() const
	{
		return m_isEditorMode;
	}

	void OnResize(uint32_t width, uint32_t height);

private:

	bool InitApp();
	void TermApp();
	void MainLoop();

	void ChangeEditorMode();
	void SetMainCamera();

	Window 			m_window;			// ウィンドウクラス
	Graphics		m_graphics;			// グラフィックスクラス
	Renderer		m_renderer;			// レンダラークラス
	ResourceManager	m_resourceManager;	// リソースマネージャークラス
	SceneManager	m_sceneManager;		// シーンマネージャークラス
	AudioEngine		m_audioEngine;		// オーディオマネージャークラス

	// エディタ用
	bool						  m_isEditorMode = false;
	std::shared_ptr<EditorCamera> m_spEditorCamera;

private:

	App()  {}
	~App() {}

public:
	static App& GetInstance() {
		static App* Instance = new App();
		return *Instance;
	}

	static void DestroyInstance() {
		App* Instance = &GetInstance();
		delete Instance;
	}
};