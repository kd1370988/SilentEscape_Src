#include "DisplayManager.h"

DisplayManager::DisplayManager()
{
}

DisplayManager::~DisplayManager()
{
	Term();
}

bool DisplayManager::Init
(
	ID3D12CommandQueue* pCommandQueue,
	IDXGIFactory6* pFactory,
	ID3D12Device* pDevice,
	DescriptorPool* pRtvPool,
	HWND hWnd,
	uint32_t width,
	uint32_t height,
	DXGI_FORMAT format
)
{
	m_format = format;
	m_hWnd	 = hWnd;

	// スワップチェインの設定
	DXGI_SWAP_CHAIN_DESC1 desc = {};
	desc.Width				= width;
	desc.Height				= height;
	desc.Format				= m_format;
	desc.SampleDesc.Count	= 1;
	desc.BufferUsage		= DXGI_USAGE_RENDER_TARGET_OUTPUT;
	desc.BufferCount		= Engine::Config::FrameCount;
	desc.SwapEffect			= DXGI_SWAP_EFFECT_FLIP_DISCARD;

	// スワップチェインの生成
	ComPtr<IDXGISwapChain1> pSwapChain1;
	auto hr = pFactory->CreateSwapChainForHwnd(
		pCommandQueue,
		m_hWnd,
		&desc,
		nullptr,
		nullptr,
		pSwapChain1.GetAddressOf());
	if (FAILED(hr))
	{
		return false;
	}

	// IDXGISwapChain4 を取得
	hr = pSwapChain1.As(&m_pSwapChain);
	if (FAILED(hr))
	{
		return false;
	}

	hr = pFactory->MakeWindowAssociation(m_hWnd, DXGI_MWA_NO_ALT_ENTER);
	if (FAILED(hr))
	{
		return false;
	}

	// バックバッファ番号取得
	m_frameIndex = m_pSwapChain->GetCurrentBackBufferIndex();

	// バックバッファ生成
	for (uint32_t i = 0; i < Engine::Config::FrameCount; ++i)
	{
		if (!m_backBuffers[i].InitFromBackBuffer(pDevice, pRtvPool, false, i, m_pSwapChain.Get()))
		{
			return false;
		}
	}

	return true;
}

void DisplayManager::Term()
{
	for (auto& buffer : m_backBuffers)
	{
		buffer.Term();
	}
	m_pSwapChain.Reset();
}

bool DisplayManager::OnResize(ID3D12Device* pDevice, DescriptorPool* pRtvPool, uint32_t width, uint32_t height)
{
	if (!m_pSwapChain)
	{
		return false;
	}

	for (auto& buffer : m_backBuffers)
	{
		buffer.Term();
	}


	auto hr = m_pSwapChain->ResizeBuffers(
		Engine::Config::FrameCount,
		width,
		height,
		m_format,
		0);
	if (FAILED(hr))
	{
		return false;
	}

	m_frameIndex = m_pSwapChain->GetCurrentBackBufferIndex();

	for (uint32_t i = 0; i < Engine::Config::FrameCount; ++i)
	{
		if (!m_backBuffers[i].InitFromBackBuffer(pDevice, pRtvPool, false, i, m_pSwapChain.Get()))
		{
			return false;
		}
	}

	return true;
}

void DisplayManager::Present(uint32_t syncInterval)
{
	if (m_pSwapChain)
	{
		auto hr = m_pSwapChain->Present(syncInterval, 0);

		if (hr == DXGI_ERROR_DEVICE_REMOVED ||
			hr == DXGI_ERROR_DEVICE_RESET ||
			hr == DXGI_ERROR_DEVICE_HUNG)
		{
			OutputDebugStringA(
				"[Renderer] Device lost during Present. Dumping DRED.\n");

			App::GetInstance().GetGraphics().DumpDred();
		}
		else if (FAILED(hr))
		{
			char message[128]{};

			sprintf_s(
				message,
				"[Renderer] Present failed: HRESULT=0x%08X\n",
				static_cast<unsigned int>(hr));

			OutputDebugStringA(message);

			App::GetInstance().GetGraphics().DumpD3D12Messages();
		}
		m_frameIndex = m_pSwapChain->GetCurrentBackBufferIndex();
	}
}
