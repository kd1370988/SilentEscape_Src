#if defined(DEBUG) || defined(_DEBUG)
	#define _CRTDBG_MAP_ALLOC
	#include <crtdbg.h>
#endif

// ==========================
// Includes
// ==========================
#include "Framework/App.h"

// エントリーポイント
int WINAPI WinMain(HINSTANCE hInstance,
	HINSTANCE,
	LPSTR,
	int nCmdShow)
{
	//_CrtSetBreakAlloc(21115);
#if defined(DEBUG) || defined(_DEBUG)
	_CrtSetDbgFlag(_CRTDBG_ALLOC_MEM_DF | _CRTDBG_LEAK_CHECK_DF);
#endif

	// アプリケーション実行
	{
		App::GetInstance().Run();

		App::DestroyInstance();
	}

	return 0;
}
