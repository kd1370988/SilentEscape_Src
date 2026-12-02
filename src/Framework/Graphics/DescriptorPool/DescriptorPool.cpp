// ==========================
// Includes
// ==========================
#include "DescriptorPool.h"

// ==========================
// DescriptorHandle Class
// ==========================

DescriptorHandle::DescriptorHandle
(
	DescriptorPool* pPool,
	uint32_t index,
	D3D12_CPU_DESCRIPTOR_HANDLE handleCPU,
	D3D12_GPU_DESCRIPTOR_HANDLE handleGPU
)
	: m_pool(pPool)
	, m_index(index)
	, m_handleCPU(handleCPU)
	, m_handleGPU(handleGPU)
{
	if (m_pool)
	{
		m_pool->AddRef();
	}
}

DescriptorHandle::~DescriptorHandle()
{
	if (m_pool)
	{
		m_pool->FreeHandle(m_index);
		m_pool->Release();
	}
}

DescriptorHandle::DescriptorHandle(DescriptorHandle&& other) noexcept
	: m_pool(other.m_pool)
	, m_index(other.m_index)
	, m_handleCPU(other.m_handleCPU)
	, m_handleGPU(other.m_handleGPU)
{
	// 移動元を無効化
	other.m_pool		  = nullptr;
	other.m_index		  = UINT32_MAX;
	other.m_handleCPU.ptr = 0;
	other.m_handleGPU.ptr = 0;
}

DescriptorHandle& DescriptorHandle::operator=(DescriptorHandle&& other) noexcept
{
	if (this != &other)
	{
		if (m_pool)
		{
			m_pool->FreeHandle(m_index);
			m_pool->Release();
		}

		// 所有権の移動
		m_pool		= other.m_pool;
		m_index		= other.m_index;
		m_handleCPU = other.m_handleCPU;
		m_handleGPU = other.m_handleGPU;

		// 移動元を無効化
		other.m_pool		  = nullptr;
		other.m_index		  = UINT32_MAX;
		other.m_handleCPU.ptr = 0;
		other.m_handleGPU.ptr = 0;
	}
	return *this;
}

// ==========================
// DescriptorPool Class
// ==========================

DescriptorPool::DescriptorPool()
	: m_refCount(1)
	, m_pool()
	, m_pHeap()
	, m_descriptorSize(0)
{
}

DescriptorPool::~DescriptorPool()
{
	m_pool.Term();
	m_pHeap.Reset();
	m_descriptorSize = 0;
}

void DescriptorPool::AddRef()
{
	m_refCount.fetch_add(1, std::memory_order_relaxed);
}

void DescriptorPool::Release()
{
	long previousCount = m_refCount.fetch_sub(1, std::memory_order_acq_rel);
	if (previousCount == 1)
	{
		delete this;
	}
}

uint32_t DescriptorPool::GetCount() const
{
	return m_refCount;
}

DescriptorHandle DescriptorPool::AllocHandle()
{
	uint32_t allocatedIndex = 0;

	// インデックス確保
	auto pRawItemValue = m_pool.Alloc([&](uint32_t i, DescriptorHandle* pHandle)
		{
			allocatedIndex = i;
		});

	if (!pRawItemValue)
	{
		return DescriptorHandle();
	}

	// CPUアドレス計算
	D3D12_CPU_DESCRIPTOR_HANDLE handleCPU = m_pHeap->GetCPUDescriptorHandleForHeapStart();
	handleCPU.ptr += static_cast<SIZE_T>(m_descriptorSize) * allocatedIndex;

	// GPUアドレス計算（シェーダー可視な場合のみ）
	D3D12_GPU_DESCRIPTOR_HANDLE handleGPU = {};
	if (m_isShaderVisible)
	{
		handleGPU = m_pHeap->GetGPUDescriptorHandleForHeapStart();
		handleGPU.ptr += static_cast<SIZE_T>(m_descriptorSize) * allocatedIndex;
	}

	// 値を流し込む
	return DescriptorHandle(this, allocatedIndex, handleCPU, handleGPU);
}

void DescriptorPool::FreeHandle(uint32_t index)
{
	auto itemPtr = m_pool.GetValueFromIndex(index);
	m_pool.Free(itemPtr);
}

uint32_t DescriptorPool::GetAvailableHandleCount() const
{
	return m_pool.GetAvailableCount();
}

uint32_t DescriptorPool::GetAllocatedHandleCount() const
{
	return m_pool.GetUsedCount();
}

uint32_t DescriptorPool::GetHandleCount() const
{
	return m_pool.GetSize();
}

ID3D12DescriptorHeap* const DescriptorPool::GetHeap() const
{
	return m_pHeap.Get();
}

bool DescriptorPool::Create(ID3D12Device* pDevice, const D3D12_DESCRIPTOR_HEAP_DESC* pDesc, DescriptorPool** ppPool)
{
	// 引数チェック
	if (pDevice == nullptr || pDesc == nullptr || ppPool == nullptr)
	{
		return false;
	}

	// インスタンス生成
	auto instance = new(std::nothrow) DescriptorPool();
	if (instance == nullptr)
	{
		return false;
	}

	// ディスクリプタヒープを生成
	auto hr = pDevice->CreateDescriptorHeap(
		pDesc,
		IID_PPV_ARGS(instance->m_pHeap.GetAddressOf()));
	if (FAILED(hr))
	{
		instance->Release();
		return false;
	}

	// プール初期化
	if (!instance->m_pool.Init(pDesc->NumDescriptors))
	{
		instance->Release();
		return false;
	}

	// フラグをキャッシュ
	instance->m_isShaderVisible = (pDesc->Flags & D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE) != 0;

	// ディスクリプタの加算サイズを取得
	instance->m_descriptorSize = pDevice->GetDescriptorHandleIncrementSize(pDesc->Type);

	// インスタンスを設定
	*ppPool = instance;

	// 正常終了
	return true;
}