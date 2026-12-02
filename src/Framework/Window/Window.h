#pragma once

// ==========================
// Includes
// ==========================

// ==========================
// Forward Declarations
// ==========================
class App;

// ==========================
// Window Class
// ==========================
class Window
{
public:

	Window();
	~Window();

	bool InitWnd();
	void TermWnd();

	uint32_t GetWidth() const
	{
		return m_width;
	}

	uint32_t GetHeight() const
	{
		return m_height;
	}

	HWND GetHandle() const
	{
		return m_hWnd;
	}

	// ファイルを開くダイアログボックスを表示
	// ・filepath		… 選択されたファイルパスが入る
	// ・title			… ウィンドウのタイトル文字
	// ・filters		… 指定された拡張子のみ表示されるようになる
	static bool OpenFileDialog(std::string& filepath, std::string_view title = "ファイルを開く", const char* filters = "全てのファイル\0*.*\0");

	// ファイル名をつけて保存ダイアログボックスを表示
	// ・filepath		… 選択されたファイルパスが入る
	// ・title			… ウィンドウのタイトル文字
	// ・filters		… 指定された拡張子のみ表示されるようになる
	// ・defExt			… ユーザーが拡張子を入力しなかった場合、これが自動的に付く
	static bool SaveFileDialog(std::string& filepath, std::string_view title = "ファイルを保存", const char* filters = "全てのファイル\0*.*\0", std::string_view defExt = "");

	// タイトルバーの更新
	void UpdateWindowTitle(float fps);

	void ToggleBorderlessFullscreen();
	void SetBorderlessFullscreen(bool enable);

	bool IsBorderlessFullscreen() const
	{
		return m_isBorderlessFullscreen;
	}

private:

	static LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

	HINSTANCE	m_hInst;		// インスタンスハンドル
	HWND		m_hWnd;			// ウィンドウハンドル
	uint32_t	m_width;		// ウィンドウの横幅
	uint32_t	m_height;		// ウィンドウの縦幅
	bool		m_isResizing = false;	// ウィンドウ変更中

	bool m_isBorderlessFullscreen = false;	// ボーダーレスフルスクリーン

	DWORD m_windowedStyle	= 0;
	DWORD m_windowedExStyle = 0;
	RECT  m_windowedRect{};

	uint32_t m_resizeStartWidth  = 0;
	uint32_t m_resizeStartHeight = 0;

	App*		m_pApp = nullptr;			// アプリケーションクラス
};