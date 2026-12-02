#pragma once

// ==========================
// Includes
// ==========================
#include "Pool.h"

// ==========================
// DescriptorHandle Class
// ==========================
class DescriptorPool;
class DescriptorHandle
{
public:

	DescriptorHandle() = default;

	DescriptorHandle(
		DescriptorPool* pPool,
		uint32_t index,
		D3D12_CPU_DESCRIPTOR_HANDLE handleCPU,
		D3D12_GPU_DESCRIPTOR_HANDLE handleGPU);

	~DescriptorHandle();

	// コピー禁止
	DescriptorHandle(const DescriptorHandle&) = delete;
	DescriptorHandle& operator=(const DescriptorHandle&) = delete;

	// ムーブのみ許可
	DescriptorHandle(DescriptorHandle&& other) noexcept;
	DescriptorHandle& operator=(DescriptorHandle&& other) noexcept;

	uint32_t GetIndex() const
	{
		return m_index;
	}

	bool HasCPU() const
	{
		return m_handleCPU.ptr != 0;
	}

	bool HasGPU() const
	{
		return m_handleGPU.ptr != 0;
	}

	D3D12_CPU_DESCRIPTOR_HANDLE m_handleCPU = {};
	D3D12_GPU_DESCRIPTOR_HANDLE m_handleGPU = {};

private:

	DescriptorPool* m_pool  = nullptr;
	uint32_t		m_index = UINT32_MAX;
};

// ==========================
// DescriptorPool Class
// ==========================
class DescriptorPool
{
public:
	static bool Create(
		ID3D12Device* pDevice,
		const D3D12_DESCRIPTOR_HEAP_DESC* pDesc,
		DescriptorPool** ppPool);

	void AddRef();

	void Release();

	uint32_t GetCount() const;

	DescriptorHandle AllocHandle();

	uint32_t GetAvailableHandleCount() const;

	uint32_t GetAllocatedHandleCount() const;

	uint32_t GetHandleCount() const;

	ID3D12DescriptorHeap* const GetHeap() const;

	D3D12_GPU_DESCRIPTOR_HANDLE GetHandleGPU(uint32_t index) const
	{
		D3D12_GPU_DESCRIPTOR_HANDLE handle = m_pHeap->GetGPUDescriptorHandleForHeapStart();
		handle.ptr += static_cast<UINT64>(index) * m_descriptorSize;
		return handle;
	}

private:

	DescriptorPool();
	~DescriptorPool();

	void FreeHandle(uint32_t index);

	std::atomic<uint32_t>			m_refCount;
	Pool<DescriptorHandle>			m_pool;
	ComPtr<ID3D12DescriptorHeap>	m_pHeap;
	uint32_t						m_descriptorSize;
	bool							m_isShaderVisible;

private:
	DescriptorPool(const DescriptorPool&) = delete;
	void operator=(const DescriptorPool&) = delete;

	friend class DescriptorHandle;
};