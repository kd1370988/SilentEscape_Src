#include "Window.h"
#include "../App.h"
#include "../imgui/backends/imgui_impl_win32.h"

// ==========================
// Namespace
// ==========================
namespace /* anonymous */
{
	const auto ClassName = TEXT("WindowClass"); // ウィンドウクラス名
}

Window::Window()
{
	m_width  = Engine::Config::DefaultWidth;
	m_height = Engine::Config::DefaultHeight;
}

Window::~Window()
{
}

bool Window::InitWnd()
{
	m_pApp = &App::GetInstance();
	// インスタンスハンドルの取得
	auto _hInst = GetModuleHandle(nullptr);
	if (_hInst == nullptr)
	{
		return false;
	}

	// ウィンドウの設定
	WNDCLASSEX wc = {};
	wc.cbSize		 = sizeof(WNDCLASSEX);
	wc.style		 = CS_HREDRAW | CS_VREDRAW;
	wc.lpfnWndProc	 = WndProc;
	wc.hIcon		 = LoadIcon(_hInst, IDI_APPLICATION);
	wc.hCursor		 = LoadCursor(_hInst, IDC_ARROW);
	wc.hbrBackground = GetSysColorBrush(COLOR_BACKGROUND);
	wc.lpszMenuName  = nullptr;
	wc.lpszClassName = ClassName;
	wc.hIconSm		 = LoadIcon(_hInst, IDI_APPLICATION);

	// ウィンドウクラスの登録
	if (!RegisterClassEx(&wc))
	{
		return false;
	}

	// インスタンスハンドル設定
	m_hInst = _hInst;

	// ウィンドウサイズを設定
	RECT rc = {};
	rc.right  = static_cast<LONG>(m_width);
	rc.bottom = static_cast<LONG>(m_height);

	// ウィンドウサイズを調整
	auto _style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX;
	AdjustWindowRect(&rc, _style, FALSE);

	// ウィンドウの作成
	m_hWnd = CreateWindowEx(
		0,
		ClassName,
		TEXT("SILENT ESCAPE"),
		_style,
		CW_USEDEFAULT,
		CW_USEDEFAULT,
		rc.right - rc.left,
		rc.bottom - rc.top,
		nullptr,
		nullptr,
		m_hInst,
		this);

	if (m_hWnd == nullptr)
	{
		return false;
	}

	// 画面サイズ取得
	GetWindowRect(m_hWnd, &m_windowedRect);

	// 画面スタイル取得
	m_windowedStyle		= GetWindowLong(m_hWnd, GWL_STYLE);
	m_windowedExStyle	= GetWindowLong(m_hWnd, GWL_EXSTYLE);

	// ウィンドウの表示
	ShowWindow(m_hWnd, SW_SHOWNORMAL);

	// ウィンドウの更新
	UpdateWindow(m_hWnd);

	// フォーカスを当てる
	SetFocus(m_hWnd);

	// マウスにウィンドウ登録
	Engine::Core::InputManager::GetInstance().SetWindow(m_hWnd);

	// 正常終了
	return true;
}

void Window::TermWnd()
{
	// ウィンドウの登録を解除
	if (m_hInst != nullptr)
	{
		UnregisterClass(ClassName, m_hInst);
	}

	m_hInst = nullptr;
	m_hWnd  = nullptr;
}

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

bool Window::OpenFileDialog(std::string& filepath, std::string_view title, const char* filters)
{
	// 現在のカレントディレクトリ保存
	auto current = std::filesystem::current_path();

	// ファイル名のみ
	auto filename = std::filesystem::path(filepath).filename();

	// 結果用
	static char fname[1000];
	strcpy_s(fname, sizeof(fname), filename.string().c_str());

	// デフォルトフォルダ
	std::string dir;
	if (filepath.size() == 0)
	{
		dir = current.string() + "\\";
	}
	else {
		auto path = std::filesystem::absolute(filepath);
		dir		  = path.parent_path().string() + "\\";
	}

	OPENFILENAMEA o;
	ZeroMemory(&o, sizeof(o));

	o.lStructSize	  = sizeof(o);		// 構造体サイズ
	o.hwndOwner		  = nullptr;		// 親ウィンドウのハンドル
	o.lpstrInitialDir = dir.c_str();	// 初期フォルダー
	o.lpstrFile		  = fname;			// 取得したファイル名を保存するバッファ
	o.nMaxFile		  = sizeof(fname);	// 取得したファイル名を保存するバッファサイズ
	o.lpstrFilter	  = filters;		// (例) "TXTファイル(*.TXT)\0*.TXT\0全てのファイル(*.*)\0*.*\0";
	o.lpstrDefExt	  = "";
	o.lpstrTitle	  = title.data();
	o.nFilterIndex	  = 1;

	if (GetOpenFileNameA(&o))
	{
		// カレントディレクトリを元に戻す
		std::filesystem::current_path(current);
		// 相対パスへ変換
		filepath = std::filesystem::relative(fname).string();
		return true;
	}
	std::filesystem::current_path(current);	// カレントディレクトリを元に戻す
	return false;
}

bool Window::SaveFileDialog(std::string& filepath, std::string_view title, const char* filters, std::string_view defExt)
{
	// 現在のカレントディレクトリ保存
	auto current = std::filesystem::current_path();
	// ファイル名のみ
	auto filename = std::filesystem::path(filepath).filename();

	// 結果用
	static char fname[1000];
	strcpy_s(fname, sizeof(fname), filename.string().c_str());

	// デフォルトフォルダ
	std::string dir;
	if (filepath.size() == 0)
	{
		dir = current.string() + "\\";
	}
	else {
		auto path = std::filesystem::absolute(filepath);
		dir		  = path.parent_path().string() + "\\";
	}

	OPENFILENAMEA o;
	ZeroMemory(&o, sizeof(o));

	o.lStructSize	  = sizeof(o);		// 構造体サイズ
	o.hwndOwner		  = nullptr;		// 親ウィンドウのハンドル
	o.lpstrInitialDir = dir.c_str();	// 初期フォルダー
	o.lpstrFile		  = fname;			// 取得したファイル名を保存するバッファ
	o.nMaxFile		  = sizeof(fname);	// 取得したファイル名を保存するバッファサイズ
	o.lpstrFilter	  = filters;		// (例) "TXTファイル(*.TXT)\0*.TXT\0全てのファイル(*.*)\0*.*\0";
	o.lpstrDefExt	  = defExt.data();
	o.lpstrTitle	  = title.data();
	o.nFilterIndex	  = 1;
	o.Flags			  = OFN_FILEMUSTEXIST | OFN_OVERWRITEPROMPT;

	if (GetSaveFileNameA(&o))
	{
		// カレントディレクトリを元に戻す
		std::filesystem::current_path(current);
		// 相対パスへ変換
		filepath = std::filesystem::relative(fname).string();
		return true;
	}
	std::filesystem::current_path(current);	// カレントディレクトリを元に戻す
	return false;
}

void Window::UpdateWindowTitle(float fps)
{
	std::wstring title = std::format(L"SILENT ESCAPE - FPS : {:.1f}", fps);
	SetWindowTextW(m_hWnd, title.c_str());
}

void Window::ToggleBorderlessFullscreen()
{
	SetBorderlessFullscreen(!m_isBorderlessFullscreen);
}

void Window::SetBorderlessFullscreen(bool enable)
{
	if (m_isBorderlessFullscreen == enable) return;

	if (enable)
	{
		// 現在のウィンドウ状態を保存
		GetWindowRect(m_hWnd, &m_windowedRect);

		m_windowedStyle   = GetWindowLong(m_hWnd, GWL_STYLE);
		m_windowedExStyle = GetWindowLong(m_hWnd, GWL_EXSTYLE);

		// ボーダーを消す
		SetWindowLong(m_hWnd, GWL_STYLE, WS_POPUP | WS_VISIBLE);
		SetWindowLong(m_hWnd, GWL_EXSTYLE, 0);

		// 現在のモニターを取得
		HMONITOR monitor = MonitorFromWindow(m_hWnd, MONITOR_DEFAULTTONEAREST);

		MONITORINFO monitorInfo{};
		monitorInfo.cbSize = sizeof(MONITORINFO);

		GetMonitorInfo(monitor, &monitorInfo);
		
		const RECT& rect = monitorInfo.rcMonitor;

		m_isBorderlessFullscreen = true;

		SetWindowPos(m_hWnd, HWND_TOP,
				rect.left, rect.top,
				rect.right - rect.left, rect.bottom - rect.top,
				SWP_FRAMECHANGED | SWP_SHOWWINDOW);
	}
	else
	{
		m_isBorderlessFullscreen = false;

		// 通常ウィンドに戻す
		SetWindowLong(m_hWnd, GWL_STYLE, m_windowedStyle);
		SetWindowLong(m_hWnd, GWL_EXSTYLE, m_windowedExStyle);

		SetWindowPos(m_hWnd, nullptr, 
			m_windowedRect.left,
			m_windowedRect.top, 
			m_windowedRect.right - m_windowedRect.left, 
			m_windowedRect.bottom - m_windowedRect.top,
			SWP_FRAMECHANGED | SWP_NOZORDER | SWP_SHOWWINDOW);
	}
}

LRESULT Window::WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
	auto window = reinterpret_cast<Window*>(GetWindowLongPtr(hWnd, GWLP_USERDATA));

	if (msg == WM_SYSKEYDOWN && wParam == VK_RETURN)
	{
		if (window)
		{
			window->ToggleBorderlessFullscreen();
		}

		return 0;
	}

	if (ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam)) return true;

	// インプットにメッセージ送信
	Engine::Core::InputManager::GetInstance().ProcessMessage(msg, wParam, lParam);


	switch (msg)
	{
	case WM_CREATE:
	{
		auto pCreateStruct = reinterpret_cast<LPCREATESTRUCT>(lParam);
		auto pUserData = reinterpret_cast<LONG_PTR>(pCreateStruct->lpCreateParams);
		SetWindowLongPtr(hWnd, GWLP_USERDATA, pUserData);
		break;
	}

	case WM_DESTROY:
	{
		PostQuitMessage(0);
		break;
	}

	case WM_MOVE:
	{
		break;
	}

	case WM_DISPLAYCHANGE:
	{
		break;
	}

	case WM_ENTERSIZEMOVE:
	{
		if (window)
		{
			window->m_isResizing = true;

			window->m_resizeStartWidth  = window->m_width;
			window->m_resizeStartHeight = window->m_height;
		}
		break;
	}

	case WM_EXITSIZEMOVE:
	{
		if (window)
		{
			window->m_isResizing = false;

			const bool sizeChanged = window->m_width != window->m_resizeStartWidth || window->m_height != window->m_resizeStartHeight;

			Engine::Core::DebugUIManager::GetInstance().AddLog(
				"[DEBUG] WM_EXITSIZEMOVE : " +
				std::to_string(window->m_width) + " x " +
				std::to_string(window->m_height) +
				" | fullscreen=" +
				std::to_string(window->m_isBorderlessFullscreen)
			);

			if (sizeChanged)
			{
				if (window->m_pApp)
				{
					window->m_pApp->OnResize(window->m_width, window->m_height);
				}
			}
		}
		break;
	}

	case WM_SIZE:
	{
		if (window)
		{
			if (wParam == SIZE_MINIMIZED) break;

			RECT clientRect{};
			GetClientRect(window->m_hWnd, &clientRect);

			window->m_width  = clientRect.right - clientRect.left;
			window->m_height = clientRect.bottom - clientRect.top;

			Engine::Core::DebugUIManager::GetInstance().AddLog(
				"[DEBUG] WM_SIZE : " +
				std::to_string(window->m_width) + " x " +
				std::to_string(window->m_height) +
				" | resizing=" +
				std::to_string(window->m_isResizing) +
				" | fullscreen=" +
				std::to_string(window->m_isBorderlessFullscreen));

			// ボーダーレス切り替え
			if (!window->m_isResizing && window->m_pApp)
			{
				Engine::Core::DebugUIManager::GetInstance().AddLog(
					"[DEBUG] WM_SIZE -> App::OnResize()");

				window->m_pApp->OnResize(window->m_width, window->m_height);
			}
		}
		break;	
	}

	default:
		break;
	}

	if (window && window->m_pApp)
	{
		window->m_pApp->OnMsgProc(hWnd, msg, wParam, lParam);
	}

	return DefWindowProc(hWnd, msg, wParam, lParam);
}
