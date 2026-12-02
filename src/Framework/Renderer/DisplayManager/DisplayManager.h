#pragma once
#include "../ColorTarget/ColorTarget.h"

class DisplayManager
{
public:

	DisplayManager();
	~DisplayManager();

	bool Init(
		ID3D12CommandQueue* pCommandQueue,
		IDXGIFactory6* pFactory,
		ID3D12Device* pDevice,
		DescriptorPool* pRtvPool,
		HWND hWnd,
		uint32_t width,
		uint32_t height,
		DXGI_FORMAT format);

	void Term();

	bool OnResize(ID3D12Device* pDevice, DescriptorPool* pRtvPool,uint32_t width, uint32_t height);

	void Present(uint32_t syncInterval);

	ColorTarget* GetCurrentBackBuffer()			   { return &m_backBuffers[m_frameIndex]; }
	uint32_t	 GetCurrentBackBufferIndex() const { return m_frameIndex; }
	DXGI_FORMAT	 GetFormat()				 const { return m_format; }

	IDXGISwapChain4* GetSwapChain() const
	{
		return m_pSwapChain.Get();
	}

private:

	ComPtr<IDXGISwapChain4>  m_pSwapChain;
	ColorTarget				 m_backBuffers[Engine::Config::FrameCount];

	uint32_t	m_frameIndex = 0;
	DXGI_FORMAT m_format	 = DXGI_FORMAT_UNKNOWN;
	HWND		m_hWnd		 = nullptr;
};