#include "InputManager.h"

void Engine::Core::InputManager::SetWindow(HWND hWnd)
{
	m_mouse.SetWindow(hWnd);
}

void Engine::Core::InputManager::ProcessMessage(UINT message, WPARAM wParam, LPARAM lParam)
{
	// マウス
	switch (message)
	{
	case WM_ACTIVATE:
	case WM_ACTIVATEAPP:
	case WM_INPUT:
	case WM_MOUSEMOVE:
	case WM_LBUTTONDOWN:
	case WM_LBUTTONUP:
	case WM_RBUTTONDOWN:
	case WM_RBUTTONUP:
	case WM_MBUTTONDOWN:
	case WM_MBUTTONUP:
	case WM_MOUSEWHEEL:
	case WM_XBUTTONDOWN:
	case WM_XBUTTONUP:
	case WM_MOUSEHOVER:
		DirectX::Mouse::ProcessMessage(message, wParam, lParam);
	};

	// Keyboard
	switch (message)
	{
	case WM_ACTIVATE:
	case WM_ACTIVATEAPP:
		DirectX::Keyboard::ProcessMessage(message, wParam, lParam);
		break;

	case WM_SYSKEYDOWN:
		/*
		if (wParam == VK_RETURN && (lParam & 0x60000000) == 0x20000000)
		{
		// This is where you'd implement the classic ALT+ENTER hotkey for fullscreen toggle
		...
		}
		*/
		DirectX::Keyboard::ProcessMessage(message, wParam, lParam);
		break;

	case WM_KEYDOWN:
	case WM_KEYUP:
	case WM_SYSKEYUP:
		DirectX::Keyboard::ProcessMessage(message, wParam, lParam);
		break;
	}
}

void Engine::Core::InputManager::Update()
{
	m_keyboardState = m_keyboard.GetState();
	m_keyboardTracker.Update(m_keyboardState);

	m_mouseState = m_mouse.GetState();
	m_mouseTracker.Update(m_mouseState);
}
