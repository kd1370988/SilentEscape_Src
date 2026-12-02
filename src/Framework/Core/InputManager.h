#pragma once

#include <Mouse.h>
#include <Keyboard.h>

namespace Engine::Core
{
	class InputManager
	{
	public:

		// マウス
		const DirectX::Mouse::State&		GetMouseState() const	{ return m_mouseState; }
		DirectX::Mouse&						GetMouse()				{ return m_mouse; }
		DirectX::Mouse::ButtonStateTracker& GetMouseTracker()		{ return m_mouseTracker; }

		void ChangeMouseMode(SceneManager::SceneType type)
		{
			// マウスの状態遷移
			switch (type)
			{
			case SceneManager::SceneType::Title:
			case SceneManager::SceneType::Result:
			case SceneManager::SceneType::GameOver:
				m_mouse.SetMode(DirectX::Mouse::MODE_ABSOLUTE);
				HideCursor();
				break;

			case SceneManager::SceneType::Editor:
				m_mouse.SetMode(DirectX::Mouse::MODE_ABSOLUTE);
				DrawCursor();
				break;

			case SceneManager::SceneType::Game:
				m_mouse.SetMode(DirectX::Mouse::MODE_RELATIVE);
				HideCursor();
				break;
			default:
				break;
			}
		}


		// キーボード
		const DirectX::Keyboard::State&			 GetKeyboardState() const	{ return m_keyboardState; }
		DirectX::Keyboard&						 GetKeyboard()				{ return m_keyboard; }
		DirectX::Keyboard::KeyboardStateTracker& GetKeyboardTracker()		{ return m_keyboardTracker; }
		
		void SetWindow(HWND hWnd);

		void ProcessMessage(UINT message, WPARAM wParam, LPARAM lParam);

		void Update();

	private:

		void HideCursor()
		{
			while (ShowCursor(FALSE) >= 0);
		}

		void DrawCursor()
		{
			while (ShowCursor(TRUE) < 0);
		}


		DirectX::Mouse::State			   m_mouseState   = {};
		DirectX::Mouse					   m_mouse		  = {};
		DirectX::Mouse::ButtonStateTracker m_mouseTracker = {};

		DirectX::Keyboard::State				m_keyboardState		= {};
		DirectX::Keyboard						m_keyboard			= {};
		DirectX::Keyboard::KeyboardStateTracker m_keyboardTracker	= {};

	private:

		InputManager()
		{
		}

	public:
		static InputManager& GetInstance()
		{
			static InputManager instance;
			return instance;
		}
	};
}