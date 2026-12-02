#pragma once

// ==========================
// Includes
// ==========================
#include <ResourceUploadBatch.h>
#include "DescriptorPool/DescriptorPool.h"

class BufferPool;

// ==========================
// Graphics Class
// ==========================
class Graphics
{
public:

	enum BUFFER_POOL_TYPE
	{
		BUFFER_POOL_TYPE_CPU,
		BUFFER_POOL_TYPE_GPU,

		BUFFER_POOL_TYPE_NUM
	};

	enum POOL_TYPE
	{
		POOL_TYPE_RES = 0,
		POOL_TYPE_SMP = 1,
		POOL_TYPE_RTV = 2,
		POOL_TYPE_DSV = 3,
		POOL_TYPE_IMGUI = 4,
		POOL_COUNT = 5,
	};

	Graphics();
	~Graphics();

	void SetWindowHandle(HWND hWnd)
	{
		m_hWnd = hWnd;
	}

	ID3D12Device8* GetDevice() const
	{
		return m_pDevice.Get();
	}

	bool IsSupportRaytracing() const;

	bool IsSupportMeshShader() const;

	DescriptorPool* GetDescriptorPool(POOL_TYPE type);

	BufferPool* GetBufferPool(BUFFER_POOL_TYPE type);

	IDXGIFactory6* GetFactory() const
	{
		return m_pFactory.Get();
	}

	DirectX::ResourceUploadBatch& GetResourceUploadBatch()
	{
		return *m_resourceUploadBatch;
	}

	bool IsSupportHDR() const;
	float GetMaxLuminance() const;
	float GetMinLuminance() const;
	void CheckSupportHDR();

	void SetMaxLuminance(float maxLumin)
	{
		m_maxLuminance = maxLumin;
	}
	void SetMinLuminance(float minLumin)
	{
		m_minLuminance = minLumin;
	}

	uint32_t GetWidth() const
	{
		return m_width;
	}
	uint32_t GetHeight() const
	{
		return m_height;
	}

	void SetSize(uint32_t width, uint32_t height)
	{
		m_width = width;
		m_height = height;
	}

	bool InitD3D();
	void TermD3D();	

	void UploadResource(std::function<void(DirectX::ResourceUploadBatch&)> func);

	void DumpDred();
	void DumpD3D12Messages();

private:

	struct FeatureFlags
	{
		bool Raytracing;
		bool MeshShader;
	};

	void CheckFeatureSupport();

	ComPtr<ID3D12Device8>       m_pDevice;						// メッシュシェーダ用デバイス
	FeatureFlags                m_isFeatureFlags;				// 対応している機能のフラグ
	DescriptorPool*				m_descriptorPool[POOL_COUNT];	// デスクリプタハンドル
	ComPtr<IDXGIFactory6>		m_pFactory;						// ファクトリー

	std::shared_ptr<BufferPool>	m_spBufferPool[BUFFER_POOL_TYPE_NUM];	// バッファプール

	HWND		m_hWnd;			// ウィンドウハンドル
	uint32_t	m_width;		// ウィンドウの横幅
	uint32_t	m_height;		// ウィンドウの縦幅

	std::unique_ptr<DirectX::ResourceUploadBatch> m_resourceUploadBatch;

	// HDRディスプレイのサポートフラグと輝度値
	bool m_supportHDR;
	float m_maxLuminance;
	float m_minLuminance;

	UINT64 m_lastInfoMessageIndex = 0;
};
